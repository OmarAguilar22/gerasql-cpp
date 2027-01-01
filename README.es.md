<p align="center"><a href="https://github.com/OmarAguilar22/gerasql-cpp/blob/master/README.md">English</a> · <b>Español</b></p>

# gerasql-cpp

Conector de GeraSQL para C++17. Es una sola cabecera sobre el [conector de C](https://github.com/OmarAguilar22/gerasql-c), que hace falta tener al lado.

## Instalar

```
git clone https://github.com/OmarAguilar22/gerasql-c.git ../gerasql-c
make -C ../gerasql-c
g++ -std=c++17 -I../gerasql-c -I. app.cpp ../gerasql-c/libgerasql.a -lssl -lcrypto
```

## Usar

El servidor debe estar en marcha y escuchando por red. La huella la muestra al arrancar, y la clave de red está en su archivo `llave.red`. No escribas la clave ni la contraseña en el código.

```cpp
#include "gerasql.hpp"

gerasql::Conexion db({"192.168.0.10", 5454, std::getenv("HUELLA"), std::getenv("CLAVE_DE_RED"),
                      "ana", std::getenv("CLAVE")});

for (const auto &fila : db.query("SELECT * FROM pedidos WHERE cliente = ?", nombre).filas) {
    std::cout << fila.at("id").value_or("NULL") << "\n";
}
```

- Pasa los valores con `?`, sin comillas. **No pegues en el SQL datos escritos por un usuario:** permitiría una inyección SQL.
- `query` devuelve las `filas` de un `SELECT` o, en lo demás, el `mensaje` del servidor. Los errores son `gerasql::Error`.
- Una conexión no se puede usar desde dos hilos a la vez.
- Si dos columnas se llaman igual, solo queda la última: usa `AS`.

| GeraSQL | C++17 |
|---|---|
| `BLOB` | `std::string` con los bytes |
| `NULL` | `std::nullopt` |
| Lo demás | `std::string` con el valor |

## Probar

Las pruebas necesitan un servidor de verdad. Compila antes con `make`. Desde la carpeta de GeraSQL, ya compilado:

```
java -cp "target/classes;target/test-classes" com.gerasql.ConectorCheck ../gerasql-cpp/prueba
```

En Linux y macOS, el separador es `:` en vez de `;`.

## Licencia

[MIT](https://github.com/OmarAguilar22/gerasql-cpp/blob/master/LICENSE): cualquiera puede usarlo, modificarlo y distribuirlo.
