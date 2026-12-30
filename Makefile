CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
FONTES    = pedido.cpp repositorio.cpp gestor.cpp

all: gestor

gestor: $(FONTES) main.cpp *.hpp
	$(CXX) $(CXXFLAGS) $(FONTES) main.cpp -o gestor

testes: $(FONTES) testes.cpp *.hpp
	$(CXX) $(CXXFLAGS) $(FONTES) testes.cpp -o testes

teste: testes
	./testes

# Testes com deteção de erros de memória e comportamento indefinido
sanitizar: $(FONTES) testes.cpp *.hpp
	$(CXX) -std=c++17 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer $(FONTES) testes.cpp -o testes_san
	./testes_san

limpar:
	rm -f gestor testes testes_san *.tmp

.PHONY: all teste sanitizar limpar
