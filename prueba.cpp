// La ejecuta ConectorCheck, en el repositorio de GeraSQL, que arranca un servidor de verdad
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>

#include "gerasql.hpp"

template <class F>
static void falla(const std::string &texto, F accion) {
    try {
        accion();
    } catch (const std::exception &e) {
        if (std::string(e.what()).find(texto) == std::string::npos) {
            throw;
        }
        return;
    }
    throw std::logic_error("Debió fallar: " + texto);
}

static void probar() {

    const gerasql::Datos datos{"127.0.0.1", std::atoi(std::getenv("PUERTO")), std::getenv("HUELLA"),
                               std::getenv("CLAVE_DE_RED"), "admin", std::getenv("CLAVE")};

    auto mala = datos;
    mala.huella = std::string(64, '0');
    falla("Huella desconocida", [&] { gerasql::Conexion c(mala); });
    mala = datos;
    mala.password = "contraseña-mala";
    falla("incorrectos", [&] { gerasql::Conexion c(mala); });

    gerasql::Conexion db(datos);
    using Filas = std::vector<gerasql::Fila>;

    db.query("CREATE TABLE clientes (id INT PRIMARY KEY, nombre TEXT)");
    const std::string ataque = "Ñandú 'x'); DROP TABLE clientes; --";
    assert(db.query("INSERT INTO clientes VALUES (?, ?)", 1, ataque).mensaje.find("insertado") != std::string::npos);
    db.query("INSERT INTO clientes VALUES (?, ?)", -2, nullptr);
    assert((db.query("SELECT * FROM clientes WHERE nombre = ?", ataque).filas == Filas{{{"id", "1"}, {"nombre", ataque}}}));
    assert((db.query("SELECT nombre FROM clientes WHERE id = ?", -2).filas == Filas{{{"nombre", std::nullopt}}}));
    assert(db.query("SELECT id FROM clientes WHERE id = ?", 99).filas.empty());

    // Un ? entre comillas es texto, y un literal de C++ no se confunde con un booleano
    assert((db.query("SELECT 'it''s ?' AS a, ? AS b", "?").filas == Filas{{{"a", "it's ?"}, {"b", "?"}}}));
    falla("no coincide", [&] { db.query("SELECT ?"); });
    falla("no admitido", [&] { db.query("SELECT ?", std::nan("")); });
    falla("nulo", [&] { db.query(std::string("SELECT 1\0", 9)); });

    db.query("CREATE TABLE tipos (i INT, f FLOAT, b BOOL, x BLOB)");
    db.query("INSERT INTO tipos VALUES (?, ?, ?, ?)", -7, 0.5, true, gerasql::Bytes{0, 255});
    assert((db.query("SELECT * FROM tipos").filas
            == Filas{{{"i", "-7"}, {"f", "0.5"}, {"b", "true"}, {"x", std::string("\0\xff", 2)}}}));

    // Un error no corta la conexión
    falla("", [&] { db.query("SELECT * FROM no_existe"); });

    const std::string largo(5000, 'x');
    db.query("CREATE TABLE largos (id INT PRIMARY KEY, s TEXT)");
    for (int i = 0; i < 20; i++) {
        db.query("INSERT INTO largos VALUES (?, ?)", i, largo.substr(0, 2000));
    }
    assert(db.query("SELECT s FROM largos").filas == Filas(20, {{"s", largo.substr(0, 2000)}}));
}

int main() {
    try {
        probar();
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
