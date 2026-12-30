#include "pedido.hpp"

#include <cctype>
#include <cstdio>
#include <ctime>
#include <vector>

namespace servicos {

// ---------- Data ----------
namespace {
bool bissexto(int a) { return (a % 4 == 0 && a % 100 != 0) || a % 400 == 0; }

int diasNoMes(int a, int m) {
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && bissexto(a)) ? 29 : d[m - 1];
}

std::optional<int> numero(const std::string& s, std::size_t maxDigitos) {
    if (s.empty() || s.size() > maxDigitos) return std::nullopt;
    int v = 0;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
        v = v * 10 + (c - '0');
    }
    return v;
}

std::vector<std::string> partir(const std::string& s, char sep) {
    std::vector<std::string> partes(1);
    for (char c : s) {
        if (c == sep) partes.emplace_back();
        else partes.back() += c;
    }
    return partes;
}
}  // namespace

bool Data::valida() const {
    return ano >= 2000 && ano <= 2100 && mes >= 1 && mes <= 12 && dia >= 1 && dia <= diasNoMes(ano, mes);
}

std::string Data::paraTexto() const {
    char b[16];
    std::snprintf(b, sizeof b, "%02d/%02d/%04d", dia, mes, ano);
    return b;
}

std::string Data::paraIso() const {
    char b[16];
    std::snprintf(b, sizeof b, "%04d-%02d-%02d", ano, mes, dia);
    return b;
}

long Data::diasDesdeEpoca() const {       // algoritmo "days from civil" (calendário gregoriano)
    const int y = ano - (mes <= 2 ? 1 : 0);
    const long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153u * static_cast<unsigned>(mes + (mes > 2 ? -3 : 9)) + 2u) / 5u + static_cast<unsigned>(dia) - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097L + static_cast<long>(doe) - 719468L;
}

std::optional<Data> Data::ler(const std::string& texto) {
    const std::string t = aparar(texto);
    Data d;
    if (t.find('/') != std::string::npos) {                       // dd/mm/aaaa
        auto p = partir(t, '/');
        if (p.size() != 3) return std::nullopt;
        auto dia = numero(p[0], 2), mes = numero(p[1], 2), ano = numero(p[2], 4);
        if (!dia || !mes || !ano || p[2].size() != 4) return std::nullopt;
        d = {*ano, *mes, *dia};
    } else if (t.find('-') != std::string::npos) {                // aaaa-mm-dd
        auto p = partir(t, '-');
        if (p.size() != 3) return std::nullopt;
        auto ano = numero(p[0], 4), mes = numero(p[1], 2), dia = numero(p[2], 2);
        if (!dia || !mes || !ano || p[0].size() != 4) return std::nullopt;
        d = {*ano, *mes, *dia};
    } else {
        return std::nullopt;
    }
    if (!d.valida()) return std::nullopt;
    return d;
}

Data Data::hoje() {
    std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    return {lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday};
}

bool operator==(const Data& a, const Data& b) { return a.ano == b.ano && a.mes == b.mes && a.dia == b.dia; }
bool operator<(const Data& a, const Data& b) {
    if (a.ano != b.ano) return a.ano < b.ano;
    if (a.mes != b.mes) return a.mes < b.mes;
    return a.dia < b.dia;
}

// ---------- Valores ----------
std::optional<std::int64_t> lerValor(const std::string& texto) {
    std::string s;
    for (std::size_t i = 0; i < texto.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(texto[i]);
        if (c == ' ') continue;
        if (c == 0xE2 && i + 2 < texto.size() && static_cast<unsigned char>(texto[i + 1]) == 0x82 &&
            static_cast<unsigned char>(texto[i + 2]) == 0xAC) { i += 2; continue; }     // símbolo €
        s += static_cast<char>(c);
    }
    if (s.empty()) return std::nullopt;

    // Com vírgula, o ponto é separador de milhares ("1.234,50").
    // Sem vírgula, "1.500" e "1.234.567" são milhares (grupos de 3 dígitos); "99.90" ou "1.5" são decimais.
    std::string limpo;
    if (s.find(',') != std::string::npos) {
        for (char c : s) { if (c != '.') limpo += (c == ',' ? '.' : c); }
    } else {
        const auto partes = partir(s, '.');
        bool milhares = partes.size() > 1 && partes[0].size() >= 1 && partes[0].size() <= 3;
        for (std::size_t i = 1; i < partes.size(); ++i) if (partes[i].size() != 3) milhares = false;
        if (milhares) { for (char c : s) if (c != '.') limpo += c; }
        else limpo = s;
    }
    const auto ponto = limpo.find('.');
    const std::string inteira = limpo.substr(0, ponto);
    std::string decimais = ponto == std::string::npos ? "" : limpo.substr(ponto + 1);
    if (inteira.empty() || inteira.size() > 9 || decimais.size() > 2) return std::nullopt;   // máx. ~1000 M€
    if (decimais.find('.') != std::string::npos) return std::nullopt;
    std::int64_t euros = 0;
    for (char c : inteira) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
        euros = euros * 10 + (c - '0');
    }
    while (decimais.size() < 2) decimais += '0';
    for (char c : decimais) if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
    return euros * 100 + (decimais[0] - '0') * 10 + (decimais[1] - '0');
}

std::string formatarValor(std::int64_t centimos) {
    const bool neg = centimos < 0;
    if (neg) centimos = -centimos;
    std::string euros = std::to_string(centimos / 100), agrupado;
    for (std::size_t i = 0; i < euros.size(); ++i) {
        if (i > 0 && (euros.size() - i) % 3 == 0) agrupado += ' ';
        agrupado += euros[i];
    }
    char cent[4];
    std::snprintf(cent, sizeof cent, "%02d", static_cast<int>(centimos % 100));
    return (neg ? "-" : "") + agrupado + "," + cent + " €";
}

// ---------- Estado ----------
std::string nomeEstado(Estado e) {
    switch (e) {
        case Estado::Pendente: return "Pendente";
        case Estado::EmCurso: return "Em curso";
        case Estado::Concluido: return "Concluído";
        case Estado::Cancelado: return "Cancelado";
    }
    return "?";
}

std::string codigoEstado(Estado e) {
    switch (e) {
        case Estado::Pendente: return "pendente";
        case Estado::EmCurso: return "em_curso";
        case Estado::Concluido: return "concluido";
        case Estado::Cancelado: return "cancelado";
    }
    return "?";
}

std::optional<Estado> estadoDeCodigo(const std::string& codigo) {
    for (int i = 0; i < NUM_ESTADOS; ++i)
        if (codigoEstado(static_cast<Estado>(i)) == codigo) return static_cast<Estado>(i);
    return std::nullopt;
}

// ---------- Pedido ----------
std::string validar(const Pedido& p) {
    if (aparar(p.cliente).empty()) return "O nome do cliente não pode estar vazio.";
    if (p.cliente.size() > 80) return "O nome do cliente é demasiado longo.";
    if (aparar(p.descricao).empty()) return "A descrição não pode estar vazia.";
    if (p.descricao.size() > 200) return "A descrição é demasiado longa (máximo 200 caracteres).";
    if (!p.prazo.valida()) return "O prazo não é uma data válida.";
    if (p.valor <= 0) return "O valor tem de ser maior que zero.";
    return "";
}

std::string descreverPrazo(const Pedido& p, const Data& hoje) {
    if (!p.emAberto()) return "";
    const long d = p.prazo.diasDesdeEpoca() - hoje.diasDesdeEpoca();
    if (d < 0) return "em atraso há " + std::to_string(-d) + " d";
    if (d == 0) return "termina hoje";
    return "faltam " + std::to_string(d) + " d";
}

// ---------- Texto ----------
std::string aparar(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string semQuebras(const std::string& s) {
    std::string r = s;
    for (char& c : r) if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    return r;
}

std::string minusculas(const std::string& s) {
    std::string r = s;
    for (std::size_t i = 0; i < r.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(r[i]);
        if (c < 0x80) r[i] = static_cast<char>(std::tolower(c));
        else if (c == 0xC3 && i + 1 < r.size()) {                    // À-Þ (menos ×) -> à-þ
            const unsigned char d = static_cast<unsigned char>(r[i + 1]);
            if (d >= 0x80 && d <= 0x9E && d != 0x97) r[i + 1] = static_cast<char>(d + 0x20);
            ++i;
        }
    }
    return r;
}

bool contem(const std::string& texto, const std::string& parte) {
    return minusculas(texto).find(minusculas(parte)) != std::string::npos;
}

std::size_t larguraUtf8(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++n;            // ignora bytes de continuação
    return n;
}

std::string ajustar(const std::string& s, std::size_t largura, bool alinharDireita) {
    std::string r = s;
    if (larguraUtf8(r) > largura) {                                   // corta por caracteres e acrescenta «…»
        std::string cortada;
        std::size_t n = 0;
        for (std::size_t i = 0; i < r.size();) {
            std::size_t len = 1;
            const unsigned char c = static_cast<unsigned char>(r[i]);
            if (c >= 0xF0) len = 4; else if (c >= 0xE0) len = 3; else if (c >= 0xC0) len = 2;
            if (n + 1 > (largura > 0 ? largura - 1 : 0)) break;
            cortada += r.substr(i, len); i += len; ++n;
        }
        r = largura > 0 ? cortada + "…" : "";
    }
    const std::size_t w = larguraUtf8(r);
    const std::string espacos(w < largura ? largura - w : 0, ' ');
    return alinharDireita ? espacos + r : r + espacos;
}

}  // namespace servicos
