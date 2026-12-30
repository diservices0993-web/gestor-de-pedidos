#include "gestor.hpp"

#include <algorithm>
#include <stdexcept>

namespace servicos {

Gestor::Gestor(std::vector<Pedido> iniciais) : pedidos_(std::move(iniciais)) {
    for (const Pedido& p : pedidos_) proximoId_ = std::max(proximoId_, p.id + 1);
}

Pedido* Gestor::procurar(int id) {
    auto it = std::find_if(pedidos_.begin(), pedidos_.end(), [id](const Pedido& p) { return p.id == id; });
    return it == pedidos_.end() ? nullptr : &*it;
}

const Pedido* Gestor::obter(int id) const {
    auto it = std::find_if(pedidos_.begin(), pedidos_.end(), [id](const Pedido& p) { return p.id == id; });
    return it == pedidos_.end() ? nullptr : &*it;
}

int Gestor::adicionar(const std::string& cliente, const std::string& descricao, const Data& prazo, std::int64_t valor,
                      Estado estado) {
    Pedido p;
    p.id = proximoId_;
    p.cliente = aparar(semQuebras(cliente));
    p.descricao = aparar(semQuebras(descricao));
    p.prazo = prazo;
    p.valor = valor;
    p.estado = estado;
    if (const std::string erro = validar(p); !erro.empty()) throw std::invalid_argument(erro);
    pedidos_.push_back(p);
    return proximoId_++;
}

bool Gestor::alterarEstado(int id, Estado novo) {
    Pedido* p = procurar(id);
    if (!p) return false;
    p->estado = novo;
    return true;
}

bool Gestor::editar(int id, const std::optional<std::string>& descricao, const std::optional<Data>& prazo,
                    const std::optional<std::int64_t>& valor) {
    Pedido* p = procurar(id);
    if (!p) return false;
    Pedido novo = *p;                                   // altera uma cópia: só aplica se tudo for válido
    if (descricao) novo.descricao = aparar(semQuebras(*descricao));
    if (prazo) novo.prazo = *prazo;
    if (valor) novo.valor = *valor;
    if (const std::string erro = validar(novo); !erro.empty()) throw std::invalid_argument(erro);
    *p = novo;
    return true;
}

bool Gestor::remover(int id) {
    auto it = std::remove_if(pedidos_.begin(), pedidos_.end(), [id](const Pedido& p) { return p.id == id; });
    if (it == pedidos_.end()) return false;
    pedidos_.erase(it, pedidos_.end());
    return true;
}

std::vector<Pedido> Gestor::listar(std::optional<Estado> filtro) const {
    std::vector<Pedido> r;
    for (const Pedido& p : pedidos_) if (!filtro || p.estado == *filtro) r.push_back(p);
    std::sort(r.begin(), r.end(), [](const Pedido& a, const Pedido& b) {
        if (a.prazo == b.prazo) return a.id < b.id;
        return a.prazo < b.prazo;
    });
    return r;
}

std::vector<Pedido> Gestor::pesquisar(const std::string& cliente) const {
    std::vector<Pedido> r;
    const std::string termo = aparar(cliente);
    if (termo.empty()) return r;
    for (const Pedido& p : listar()) if (contem(p.cliente, termo)) r.push_back(p);
    return r;
}

Resumo Gestor::resumo(const Data& hoje) const {
    Resumo r;
    const long h = hoje.diasDesdeEpoca();
    for (const Pedido& p : pedidos_) {
        const int e = static_cast<int>(p.estado);
        ++r.total;
        ++r.porEstado[e];
        r.valorPorEstado[e] += p.valor;
        if (!p.emAberto()) continue;
        r.valorEmAberto += p.valor;
        const long d = p.prazo.diasDesdeEpoca() - h;
        if (d < 0) { ++r.emAtraso; r.valorEmAtraso += p.valor; }
        else if (d <= 7) ++r.aVencerEm7Dias;
    }
    return r;
}

}  // namespace servicos
