// Regras do negócio: registar, alterar, pesquisar e resumir pedidos.
#pragma once

#include <optional>
#include <vector>

#include "pedido.hpp"

namespace servicos {

struct Resumo {
    int total = 0;
    int porEstado[NUM_ESTADOS] = {0, 0, 0, 0};
    std::int64_t valorPorEstado[NUM_ESTADOS] = {0, 0, 0, 0};
    int emAtraso = 0;
    std::int64_t valorEmAtraso = 0;
    int aVencerEm7Dias = 0;                  // em aberto, prazo entre hoje e daqui a 7 dias
    std::int64_t valorEmAberto = 0;          // pendentes + em curso
};

class Gestor {
public:
    explicit Gestor(std::vector<Pedido> iniciais = {});

    // Lançam std::invalid_argument com a mensagem de erro se os dados forem inválidos.
    int adicionar(const std::string& cliente, const std::string& descricao, const Data& prazo, std::int64_t valor,
                  Estado estado = Estado::Pendente);
    bool alterarEstado(int id, Estado novo);
    bool editar(int id, const std::optional<std::string>& descricao, const std::optional<Data>& prazo,
                const std::optional<std::int64_t>& valor);
    bool remover(int id);

    const Pedido* obter(int id) const;
    const std::vector<Pedido>& todos() const { return pedidos_; }
    std::vector<Pedido> listar(std::optional<Estado> filtro = std::nullopt) const;   // por prazo, depois por id
    std::vector<Pedido> pesquisar(const std::string& cliente) const;
    Resumo resumo(const Data& hoje) const;

private:
    Pedido* procurar(int id);
    std::vector<Pedido> pedidos_;
    int proximoId_ = 1;
};

}  // namespace servicos
