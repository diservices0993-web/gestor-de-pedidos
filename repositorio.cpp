#include "repositorio.hpp"

#include <fstream>
#include <set>
#include <stdexcept>

namespace servicos {

namespace {
const char* const CABECALHO = "id;cliente;descricao;prazo;estado;valor_centimos";

std::string escapar(const std::string& campo) {
    const std::string c = semQuebras(campo);
    const bool precisa = c.find_first_of(";\"") != std::string::npos || (!c.empty() && (c.front() == ' ' || c.back() == ' '));
    if (!precisa) return c;
    std::string r = "\"";
    for (char ch : c) { if (ch == '"') r += '"'; r += ch; }
    return r + "\"";
}

// Divide uma linha em campos, respeitando aspas ("" = aspa literal). Devolve false se as aspas ficarem abertas.
bool partirLinha(const std::string& linha, std::vector<std::string>& campos) {
    campos.assign(1, "");
    bool aspas = false;
    for (std::size_t i = 0; i < linha.size(); ++i) {
        const char c = linha[i];
        if (aspas) {
            if (c == '"') {
                if (i + 1 < linha.size() && linha[i + 1] == '"') { campos.back() += '"'; ++i; }
                else aspas = false;
            } else campos.back() += c;
        } else if (c == '"') aspas = true;
        else if (c == ';') campos.emplace_back();
        else campos.back() += c;
    }
    return !aspas;
}

[[noreturn]] void erroLinha(std::size_t n, const std::string& motivo) {
    throw std::runtime_error("Linha " + std::to_string(n) + " do ficheiro de dados inválida: " + motivo);
}
}  // namespace

std::vector<Pedido> Repositorio::carregar() const {
    std::vector<Pedido> pedidos;
    if (!std::filesystem::exists(ficheiro_)) return pedidos;
    std::ifstream in(ficheiro_, std::ios::binary);
    if (!in) throw std::runtime_error("Não foi possível abrir " + ficheiro_.string());

    std::string linha;
    std::set<int> ids;
    for (std::size_t n = 1; std::getline(in, linha); ++n) {
        if (n == 1 && linha.compare(0, 3, "\xEF\xBB\xBF") == 0) linha.erase(0, 3);       // BOM do Excel/Bloco de Notas
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();                  // fim de linha do Windows
        if (aparar(linha).empty()) continue;
        if (n == 1 && linha == CABECALHO) continue;

        std::vector<std::string> c;
        if (!partirLinha(linha, c)) erroLinha(n, "aspas por fechar");
        if (c.size() != 6) erroLinha(n, "esperava 6 campos e encontrei " + std::to_string(c.size()));

        Pedido p;
        try {
            std::size_t usados = 0;
            p.id = std::stoi(c[0], &usados);
            if (usados != c[0].size() || p.id <= 0) throw std::invalid_argument("id");
        } catch (const std::exception&) { erroLinha(n, "identificador inválido"); }
        if (!ids.insert(p.id).second) erroLinha(n, "identificador repetido (" + std::to_string(p.id) + ")");

        p.cliente = c[1];
        p.descricao = c[2];
        const auto prazo = Data::ler(c[3]);
        if (!prazo) erroLinha(n, "prazo inválido");
        p.prazo = *prazo;
        const auto estado = estadoDeCodigo(c[4]);
        if (!estado) erroLinha(n, "estado desconhecido «" + c[4] + "»");
        p.estado = *estado;
        try {
            std::size_t usados = 0;
            p.valor = std::stoll(c[5], &usados);
            if (usados != c[5].size()) throw std::invalid_argument("valor");
        } catch (const std::exception&) { erroLinha(n, "valor inválido"); }
        if (const std::string e = validar(p); !e.empty()) erroLinha(n, e);
        pedidos.push_back(std::move(p));
    }
    return pedidos;
}

void Repositorio::guardar(const std::vector<Pedido>& pedidos) const {
    namespace fs = std::filesystem;
    const fs::path tmp = fs::path(ficheiro_).concat(".tmp");
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("Não foi possível criar " + tmp.string());
        out << CABECALHO << '\n';
        for (const Pedido& p : pedidos)
            out << p.id << ';' << escapar(p.cliente) << ';' << escapar(p.descricao) << ';' << p.prazo.paraIso() << ';'
                << codigoEstado(p.estado) << ';' << p.valor << '\n';
        out.flush();
        if (!out) throw std::runtime_error("Falha ao escrever em " + tmp.string() + " (disco cheio?)");
    }
    std::error_code ec;
    fs::rename(tmp, ficheiro_, ec);
    if (ec) {                                    // alguns sistemas não substituem o destino: tenta apagar e voltar a mudar o nome
        fs::remove(ficheiro_, ec);
        fs::rename(tmp, ficheiro_, ec);
        if (ec) throw std::runtime_error("Não foi possível guardar o ficheiro: " + ec.message());
    }
}

}  // namespace servicos
