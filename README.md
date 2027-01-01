<p align="center"><b>English</b> · <a href="https://github.com/OmarAguilar22/gerasql-cpp/blob/master/README.es.md">Español</a></p>

# gerasql-cpp

GeraSQL connector for C++17. It is a single header on top of the [C connector](https://github.com/OmarAguilar22/gerasql-c), which must sit next to it.

## Install

```
git clone https://github.com/OmarAguilar22/gerasql-c.git ../gerasql-c
make -C ../gerasql-c
g++ -std=c++17 -I../gerasql-c -I. app.cpp ../gerasql-c/libgerasql.a -lssl -lcrypto
```

## Use

The server must be running and listening on the network. It shows the fingerprint (`huella`) when it starts, and the network key is in its `llave.red` file. Do not write the key or the password in your code.

```cpp
#include "gerasql.hpp"

gerasql::Conexion db({"192.168.0.10", 5454, std::getenv("HUELLA"), std::getenv("CLAVE_DE_RED"),
                      "ana", std::getenv("CLAVE")});

for (const auto &fila : db.query("SELECT * FROM pedidos WHERE cliente = ?", nombre).filas) {
    std::cout << fila.at("id").value_or("NULL") << "\n";
}
```

- Pass values with `?`, without quotes. **Do not paste user input into the SQL:** it would allow SQL injection.
- `query` returns the rows (`filas`) of a `SELECT` or, for anything else, the server's message (`mensaje`). Errors are `gerasql::Error`.
- A connection cannot be used from two threads at the same time.
- If two columns have the same name, only the last one is kept: use `AS`.

| GeraSQL | C++17 |
|---|---|
| `BLOB` | `std::string` with the bytes |
| `NULL` | `std::nullopt` |
| Everything else | `std::string` with the value |

## Test

The tests need a real server. First build with `make`. From the GeraSQL folder, already compiled:

```
java -cp "target/classes;target/test-classes" com.gerasql.ConectorCheck ../gerasql-cpp/prueba
```

On Linux and macOS, the separator is `:` instead of `;`.

## License

[MIT](https://github.com/OmarAguilar22/gerasql-cpp/blob/master/LICENSE): anyone can use, modify and distribute it.
