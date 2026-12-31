// Conector de GeraSQL para C++17, sobre el conector de C (gerasql-c).
// Una conexión no se puede usar desde dos hilos a la vez
#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "gerasql.h"

namespace gerasql {

struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Datos {
    std::string host;
    int port;
    std::string huella;
    std::string clave_de_red;
    std::string usuario;
    std::string password;
};

using Bytes = std::vector<unsigned char>;
using Valor = std::variant<std::nullptr_t, bool, long long, double, std::string, Bytes>;

// NULL es std::nullopt; un BLOB trae sus bytes y lo demás, el valor como texto
using Fila = std::map<std::string, std::optional<std::string>>;

// Las filas de un SELECT o, en lo demás, el mensaje del servidor
struct Resultado {
    std::vector<Fila> filas;
    std::string mensaje;
};

class Conexion {
public:
    explicit Conexion(const Datos &d) : db(nullptr, gerasql_cerrar) {
        const gerasql_datos datos{d.host.c_str(), d.port, d.huella.c_str(), d.clave_de_red.c_str(),
                                  d.usuario.c_str(), d.password.c_str()};
        char error[GERASQL_MAX_ERROR];
        db.reset(gerasql_conectar(&datos, error));
        if (!db) {
            throw Error(error);
        }
    }

    // Cada ? del SQL se sustituye por un valor, ya escapado
    template <class... T>
    Resultado query(const std::string &sql, const T &...valores) {
        return ejecutar(sql, {Valor(valores)...});
    }

private:
    std::unique_ptr<gerasql_conexion, decltype(&gerasql_cerrar)> db;

    Resultado ejecutar(const std::string &sql, const std::vector<Valor> &valores) {

        // Cortar el SQL en un carácter nulo podría quitarle el WHERE
        if (sql.find('\0') != std::string::npos) {
            throw std::invalid_argument("El SQL contiene un carácter nulo");
        }

        std::vector<gerasql_valor> lista;
        for (const Valor &valor : valores) {
            lista.push_back(std::visit([](const auto &v) { return convertir(v); }, valor));
        }

        const std::unique_ptr<gerasql_resultado, decltype(&gerasql_liberar)> r(
            gerasql_query(db.get(), sql.c_str(), lista.size(), lista.data()), gerasql_liberar);

        if (!r) {
            throw Error(gerasql_error(db.get()));
        }

        Resultado resultado{{}, gerasql_mensaje(r.get())};

        for (std::size_t f = 0; f < gerasql_filas(r.get()); f++) {
            Fila fila;
            for (std::size_t c = 0; c < gerasql_columnas(r.get()); c++) {
                std::size_t largo;
                const char *valor = gerasql_celda(r.get(), f, c, &largo);
                fila[gerasql_nombre(r.get(), c)] = valor ? std::optional(std::string(valor, largo)) : std::nullopt;
            }
            resultado.filas.push_back(std::move(fila));
        }

        return resultado;
    }

    static gerasql_valor convertir(std::nullptr_t) { return gerasql_nulo(); }
    static gerasql_valor convertir(bool v) { return gerasql_bool(v); }
    static gerasql_valor convertir(long long v) { return gerasql_int(v); }
    static gerasql_valor convertir(double v) { return gerasql_float(v); }
    static gerasql_valor convertir(const Bytes &v) { return gerasql_bytes(v.data(), v.size()); }

    static gerasql_valor convertir(const std::string &v) {
        gerasql_valor valor = gerasql_texto(v.c_str());
        valor.largo = v.size();
        return valor;
    }
};

}  // namespace gerasql
