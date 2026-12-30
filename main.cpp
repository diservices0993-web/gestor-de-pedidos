// Gestor de pedidos de serviços: interface de consola.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "gestor.hpp"
#include "repositorio.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

using namespace servicos;

namespace {

std::unique_ptr<Repositorio> repo;
std::unique_ptr<Gestor> gestor;

// ---------- Leitura de dados ----------
std::string lerLinha(const std::string& pergunta) {
    std::cout << pergunta << std::flush;
    std::string linha;
    if (!std::getline(std::cin, linha)) { std::cout << "\n"; std::exit(0); }      // fim da entrada
    if (!linha.empty() && linha.back() == '\r') linha.pop_back();
    return linha;
}

std::string lerObrigatorio(const std::string& pergunta) {
    while (true) {
        const std::string t = aparar(semQuebras(lerLinha(pergunta)));
        if (!t.empty()) return t;
        std::cout << "Este campo é obrigatório.\n";
    }
}

Data lerPrazo(const std::string& pergunta) {
    while (true) {
        if (auto d = Data::ler(lerLinha(pergunta))) return *d;
        std::cout << "Data inválida. Usa dd/mm/aaaa (por exemplo 15/03/2027).\n";
    }
}

std::int64_t lerPreco(const std::string& pergunta) {
    while (true) {
        const auto v = lerValor(lerLinha(pergunta));
        if (v && *v > 0) return *v;
        std::cout << "Valor inválido. Escreve um número maior que zero, por exemplo 120,50.\n";
    }
}

void mostrarEstados() {
    for (int i = 0; i < NUM_ESTADOS; ++i) std::cout << "  " << i + 1 << ") " << nomeEstado(static_cast<Estado>(i)) << "\n";
}

std::optional<Estado> lerEstado(const std::string& pergunta, bool permitirVazio) {
    while (true) {
        const std::string t = aparar(lerLinha(pergunta));
        if (t.empty() && permitirVazio) return std::nullopt;
        if (t.size() == 1 && t[0] >= '1' && t[0] < '1' + NUM_ESTADOS) return static_cast<Estado>(t[0] - '1');
        std::cout << "Escolhe um número de 1 a " << NUM_ESTADOS << ".\n";
    }
}

std::optional<int> lerId(const std::string& pergunta) {
    const std::string t = aparar(lerLinha(pergunta));
    if (t.empty() || t.size() > 9 || t.find_first_not_of("0123456789") != std::string::npos) {
        std::cout << "Identificador inválido.\n";
        return std::nullopt;
    }
    return std::stoi(t);
}

void guardar() {
    try { repo->guardar(gestor->todos()); }
    catch (const std::exception& e) { std::cout << "Atenção: " << e.what() << "\n"; }
}

// ---------- Apresentação ----------
void mostrarTabela(const std::vector<Pedido>& lista, const Data& hoje) {
    if (lista.empty()) { std::cout << "Sem pedidos.\n"; return; }
    std::cout << ajustar("ID", 4) << ' ' << ajustar("Cliente", 16) << ' ' << ajustar("Serviço", 24) << ' ' << ajustar("Prazo", 10)
              << ' ' << ajustar("Estado", 9) << ' ' << ajustar("Valor", 13, true) << "  Situação\n";
    std::cout << std::string(96, '-') << "\n";
    for (const Pedido& p : lista)
        std::cout << ajustar(std::to_string(p.id), 4) << ' ' << ajustar(p.cliente, 16) << ' ' << ajustar(p.descricao, 24) << ' '
                  << ajustar(p.prazo.paraTexto(), 10) << ' ' << ajustar(nomeEstado(p.estado), 9) << ' '
                  << ajustar(formatarValor(p.valor), 13, true) << "  " << (p.emAtraso(hoje) ? "! " : "") << descreverPrazo(p, hoje) << "\n";
}

// ---------- Ações ----------
void novoPedido() {
    const std::string cliente = lerObrigatorio("Cliente: ");
    const std::string descricao = lerObrigatorio("Descrição do serviço: ");
    const Data prazo = lerPrazo("Prazo (dd/mm/aaaa): ");
    const std::int64_t valor = lerPreco("Valor (€): ");
    std::cout << "Estado inicial (Enter = Pendente):\n";
    mostrarEstados();
    const Estado estado = lerEstado("Estado: ", true).value_or(Estado::Pendente);
    try {
        const int id = gestor->adicionar(cliente, descricao, prazo, valor, estado);
        guardar();
        std::cout << "Pedido #" << id << " registado.\n";
    } catch (const std::invalid_argument& e) {
        std::cout << "Não foi possível registar: " << e.what() << "\n";
    }
}

void listar() {
    std::cout << "Filtrar por estado (Enter = todos):\n";
    mostrarEstados();
    const auto filtro = lerEstado("Estado: ", true);
    std::cout << "\n";
    mostrarTabela(gestor->listar(filtro), Data::hoje());
}

void alterarEstado() {
    const auto id = lerId("Número do pedido: ");
    if (!id) return;
    const Pedido* p = gestor->obter(*id);
    if (!p) { std::cout << "Não existe nenhum pedido com o número " << *id << ".\n"; return; }
    std::cout << "Pedido #" << p->id << " (" << p->cliente << "), estado atual: " << nomeEstado(p->estado) << "\nNovo estado:\n";
    mostrarEstados();
    const Estado novo = *lerEstado("Novo estado: ", false);
    gestor->alterarEstado(*id, novo);
    guardar();
    std::cout << "Estado atualizado para " << nomeEstado(novo) << ".\n";
}

void editar() {
    const auto id = lerId("Número do pedido: ");
    if (!id) return;
    const Pedido* p = gestor->obter(*id);
    if (!p) { std::cout << "Não existe nenhum pedido com o número " << *id << ".\n"; return; }
    std::cout << "Enter mantém o valor atual.\n";
    std::optional<std::string> descricao;
    std::optional<Data> prazo;
    std::optional<std::int64_t> valor;
    if (const std::string t = aparar(lerLinha("Descrição [" + p->descricao + "]: ")); !t.empty()) descricao = t;
    while (true) {
        const std::string t = aparar(lerLinha("Prazo [" + p->prazo.paraTexto() + "]: "));
        if (t.empty()) break;
        if ((prazo = Data::ler(t))) break;
        std::cout << "Data inválida. Usa dd/mm/aaaa.\n";
    }
    while (true) {
        const std::string t = aparar(lerLinha("Valor [" + formatarValor(p->valor) + "]: "));
        if (t.empty()) break;
        if ((valor = lerValor(t)) && *valor > 0) break;
        valor.reset();
        std::cout << "Valor inválido.\n";
    }
    try {
        gestor->editar(*id, descricao, prazo, valor);
        guardar();
        std::cout << "Pedido atualizado.\n";
    } catch (const std::invalid_argument& e) {
        std::cout << "Não foi possível atualizar: " << e.what() << "\n";
    }
}

void remover() {
    const auto id = lerId("Número do pedido: ");
    if (!id) return;
    const Pedido* p = gestor->obter(*id);
    if (!p) { std::cout << "Não existe nenhum pedido com o número " << *id << ".\n"; return; }
    const std::string r = aparar(lerLinha("Remover o pedido #" + std::to_string(p->id) + " de " + p->cliente + "? (s/N): "));
    if (r == "s" || r == "S") { gestor->remover(*id); guardar(); std::cout << "Pedido removido.\n"; }
    else std::cout << "Cancelado.\n";
}

void pesquisar() {
    const std::string termo = aparar(lerLinha("Nome do cliente (ou parte): "));
    if (termo.empty()) return;
    std::cout << "\n";
    mostrarTabela(gestor->pesquisar(termo), Data::hoje());
}

void mostrarResumo() {
    const Data hoje = Data::hoje();
    const Resumo r = gestor->resumo(hoje);
    std::cout << "\n=== Resumo em " << hoje.paraTexto() << " ===\nTotal de pedidos: " << r.total << "\n";
    for (int i = 0; i < NUM_ESTADOS; ++i)
        std::cout << "  " << ajustar(nomeEstado(static_cast<Estado>(i)), 10) << ajustar(std::to_string(r.porEstado[i]), 4, true) << "   "
                  << ajustar(formatarValor(r.valorPorEstado[i]), 14, true) << "\n";
    std::cout << "Valor em aberto (pendentes + em curso): " << formatarValor(r.valorEmAberto) << "\n";
    std::cout << "Em atraso: " << r.emAtraso << " (" << formatarValor(r.valorEmAtraso) << ")\n";
    std::cout << "A vencer nos próximos 7 dias: " << r.aVencerEm7Dias << "\n";
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    repo = std::make_unique<Repositorio>(argc > 1 ? argv[1] : "pedidos.csv");
    try {
        gestor = std::make_unique<Gestor>(repo->carregar());
    } catch (const std::exception& e) {
        std::cerr << "Não foi possível ler os dados: " << e.what() << "\n";
        return 1;
    }
    std::cout << "=== Gestor de Pedidos de Serviços ===\n";
    if (const int n = gestor->resumo(Data::hoje()).emAtraso; n > 0)
        std::cout << "Atenção: tens " << n << (n == 1 ? " pedido em atraso." : " pedidos em atraso.") << "\n";

    while (true) {
        std::cout << "\n1) Novo pedido\n2) Listar pedidos\n3) Alterar estado\n4) Editar pedido\n5) Remover pedido\n"
                     "6) Pesquisar por cliente\n7) Resumo\n0) Sair\n";
        const std::string op = aparar(lerLinha("Opção: "));
        if (op == "1") novoPedido();
        else if (op == "2") listar();
        else if (op == "3") alterarEstado();
        else if (op == "4") editar();
        else if (op == "5") remover();
        else if (op == "6") pesquisar();
        else if (op == "7") mostrarResumo();
        else if (op == "0") { std::cout << "Até à próxima!\n"; return 0; }
        else std::cout << "Opção inválida.\n";
    }
}
