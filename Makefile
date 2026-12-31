# La carpeta del conector de C
GERASQL_C ?= ../gerasql-c
CXXFLAGS ?= -O2 -Wall -Wextra

prueba: prueba.cpp gerasql.hpp $(GERASQL_C)/libgerasql.a
	$(CXX) -std=c++17 $(CXXFLAGS) -I$(GERASQL_C) -o $@ $< $(GERASQL_C)/libgerasql.a $(LDFLAGS) -lssl -lcrypto

$(GERASQL_C)/libgerasql.a:
	$(MAKE) -C $(GERASQL_C)

clean:
	rm -f prueba

.PHONY: clean
