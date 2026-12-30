// Tipos básicos: datas, valores em euros, estados e o pedido de serviço.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace servicos {

// ---------- Data ----------
struct Data {
    int ano = 0, mes = 0, dia = 0;

    bool valida() const;                       // ano 2000..2100, mês e dia coerentes (anos bissextos incluídos)
    std::string paraTexto() const;             // dd/mm/aaaa
    std::string paraIso() const;               // aaaa-mm-dd
    long diasDesdeEpoca() const;               // para calcular diferenças de dias

    static std::optional<Data> ler(const std::string& texto);   // "dd/mm/aaaa" ou "aaaa-mm-dd"
    static Data hoje();
};

bool operator==(const Data& a, const Data& b);
bool operator<(const Data& a, const Data& b);

// ---------- Valores monetários (guardados em cêntimos, nunca em float) ----------
std::optional<std::int64_t> lerValor(const std::string& texto);   // "120", "120,5", "1.234,50", "99.90 €"
std::string formatarValor(std::int64_t centimos);                 // "1 234,50 €"

// ---------- Estado ----------
enum class Estado { Pendente = 0, EmCurso = 1, Concluido = 2, Cancelado = 3 };
constexpr int NUM_ESTADOS = 4;

std::string nomeEstado(Estado e);                                 // "Em curso"
std::string codigoEstado(Estado e);                               // "em_curso" (usado no ficheiro)
std::optional<Estado> estadoDeCodigo(const std::string& codigo);

// ---------- Pedido ----------
struct Pedido {
    int id = 0;
    std::string cliente;
    std::string descricao;
    Data prazo;
    Estado estado = Estado::Pendente;
    std::int64_t valor = 0;                    // cêntimos

    bool emAberto() const { return estado == Estado::Pendente || estado == Estado::EmCurso; }
    bool emAtraso(const Data& hoje) const { return emAberto() && prazo < hoje; }
};

// Devolve uma mensagem de erro, ou texto vazio se o pedido é válido.
std::string validar(const Pedido& p);
// "em atraso há 3 d", "termina hoje", "faltam 5 d"; vazio se o pedido já está fechado.
std::string descreverPrazo(const Pedido& p, const Data& hoje);

// ---------- Texto ----------
std::string aparar(const std::string& s);                         // remove espaços nas pontas
std::string semQuebras(const std::string& s);                     // troca \n e \r por espaços
std::string minusculas(const std::string& s);                     // ASCII e letras acentuadas do português
bool contem(const std::string& texto, const std::string& parte);  // sem distinguir maiúsculas/minúsculas
std::size_t larguraUtf8(const std::string& s);                    // nº de caracteres (não de bytes)
std::string ajustar(const std::string& s, std::size_t largura, bool alinharDireita = false);

}  // namespace servicos
