CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
FONTES    = src/pedido.cpp src/repositorio.cpp src/gestor.cpp

all: gestor

gestor: $(FONTES) src/main.cpp src/*.hpp
	$(CXX) $(CXXFLAGS) $(FONTES) src/main.cpp -o gestor

testes: $(FONTES) tests/testes.cpp src/*.hpp
	$(CXX) $(CXXFLAGS) -Isrc $(FONTES) tests/testes.cpp -o testes

teste: testes
	./testes

# Testes com deteção de erros de memória e comportamento indefinido
sanitizar: $(FONTES) tests/testes.cpp src/*.hpp
	$(CXX) -std=c++17 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -Isrc $(FONTES) tests/testes.cpp -o testes_san
	./testes_san

limpar:
	rm -f gestor testes testes_san *.tmp

.PHONY: all teste sanitizar limpar
