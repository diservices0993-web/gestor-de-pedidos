// Testes sem bibliotecas externas. Correr com: make teste   (ou make sanitizar)
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

#include "gestor.hpp"
#include "pedido.hpp"
#include "repositorio.hpp"

using namespace servicos;

static int total = 0, falhas = 0;
static void verificar(int linha, bool ok, const char* nome) {
    ++total;
    if (ok) std::printf("OK    %s\n", nome);
    else { ++falhas; std::printf("FALHA %s  (linha %d)\n", nome, linha); }
}
#define VERIFICAR(...) verificar(__LINE__, __VA_ARGS__)

template <class F>
static bool lancaInvalid(F f) { try { f(); } catch (const std::invalid_argument&) { return true; } return false; }
template <class F>
static std::string mensagemErro(F f) { try { f(); } catch (const std::exception& e) { return e.what(); } return ""; }

static std::filesystem::path tmp(const std::string& nome) {
    return std::filesystem::temp_directory_path() / ("gestor_pedidos_teste_" + nome);
}

int main() {
    const Data hoje{2026, 12, 27};

    // ---------- Datas ----------
    VERIFICAR(Data::ler("15/03/2027").has_value() && Data::ler("15/03/2027")->dia == 15, "ler data dd/mm/aaaa");
    VERIFICAR(Data::ler("2027-03-15").has_value() && Data::ler("2027-03-15")->mes == 3, "ler data aaaa-mm-dd");
    VERIFICAR(Data::ler("29/02/2028").has_value(), "29 de fevereiro de ano bissexto é válido");
    VERIFICAR(!Data::ler("29/02/2027"), "29 de fevereiro de ano não bissexto é inválido");
    VERIFICAR(!Data::ler("31/04/2027") && !Data::ler("00/01/2027") && !Data::ler("10/13/2027"), "dias e meses impossíveis são recusados");
    VERIFICAR(!Data::ler("") && !Data::ler("abc") && !Data::ler("1/2") && !Data::ler("1/2/27") && !Data::ler("15/03/2027/1"), "formatos errados são recusados");
    VERIFICAR(Data::ler("  5/3/2027 ")->paraTexto() == "05/03/2027", "espaços e zeros à esquerda");
    VERIFICAR(Data{2027, 1, 1}.diasDesdeEpoca() - Data{2026, 12, 31}.diasDesdeEpoca() == 1, "diferença de dias na viragem de ano");
    VERIFICAR(Data{2028, 3, 1}.diasDesdeEpoca() - Data{2028, 2, 1}.diasDesdeEpoca() == 29, "diferença de dias em fevereiro bissexto");
    VERIFICAR(Data{1970, 1, 1}.diasDesdeEpoca() == 0, "época em 01/01/1970");
    VERIFICAR(Data{2026, 12, 26} < hoje && !(hoje < hoje) && hoje == Data{2026, 12, 27}, "comparação de datas");
    VERIFICAR(Data::hoje().valida(), "data de hoje é válida");

    // ---------- Valores ----------
    VERIFICAR(lerValor("120") == 12000 && lerValor("120,5") == 12050 && lerValor("120.50") == 12050, "ler valores simples");
    VERIFICAR(lerValor("1.234,50") == 123450 && lerValor("  99,99 €") == 9999 && lerValor("0,01") == 1, "ler valores com milhares, € e cêntimos");
    VERIFICAR(lerValor("1.500") == 150000 && lerValor("1.234.567") == 123456700 && lerValor("12.345") == 1234500, "ponto como separador de milhares (1.500 = mil e quinhentos)");
    VERIFICAR(lerValor("99.90") == 9990 && lerValor("1.5") == 150 && lerValor("0.5") == 50, "ponto como separador decimal (99.90)");
    VERIFICAR(!lerValor(".500") && !lerValor("1.50.0") && !lerValor("1234.567") && !lerValor("1.2345"), "pontos ambíguos ou mal colocados são recusados");
    VERIFICAR(!lerValor("") && !lerValor("abc") && !lerValor("12,345") && !lerValor("-5") && !lerValor("1,2,3") && !lerValor(","), "valores inválidos são recusados");
    VERIFICAR(!lerValor("99999999999999999999"), "valor demasiado grande é recusado (sem overflow)");
    VERIFICAR(formatarValor(123450) == "1 234,50 €" && formatarValor(5) == "0,05 €" && formatarValor(100000000) == "1 000 000,00 €", "formatar valores");

    // ---------- Estados e texto ----------
    VERIFICAR(estadoDeCodigo("em_curso") == Estado::EmCurso && !estadoDeCodigo("nada"), "códigos de estado");
    VERIFICAR(nomeEstado(Estado::Concluido) == "Concluído", "nome do estado com acento");
    VERIFICAR(contem("João Álvaro", "joão") && contem("João Álvaro", "ÁLVARO") && contem("Maria", "ari") && !contem("Maria", "x"), "pesquisa sem distinguir maiúsculas (inclui acentos)");
    VERIFICAR(larguraUtf8("Conceição") == 9, "largura conta caracteres, não bytes");
    VERIFICAR(ajustar("ação", 6) == "ação  " && ajustar("12", 5, true) == "   12", "alinhar texto com acentos");
    VERIFICAR(ajustar("Instalação elétrica completa", 10) == "Instalaçã…" && larguraUtf8(ajustar("Instalação elétrica", 10)) == 10, "cortar texto longo por caracteres");
    VERIFICAR(aparar("  olá \t") == "olá" && semQuebras("a\nb\r\nc") == "a b  c", "aparar e remover quebras de linha");

    // ---------- Pedido e prazos ----------
    Pedido p;
    p.id = 1; p.cliente = "Ana"; p.descricao = "Pintura"; p.prazo = {2026, 12, 20}; p.valor = 5000;
    VERIFICAR(validar(p).empty(), "pedido válido");
    VERIFICAR(p.emAtraso(hoje) && descreverPrazo(p, hoje) == "em atraso há 7 d", "pedido pendente com prazo passado está em atraso");
    p.prazo = {2026, 12, 27};
    VERIFICAR(!p.emAtraso(hoje) && descreverPrazo(p, hoje) == "termina hoje", "prazo hoje não é atraso");
    p.prazo = {2027, 1, 1};
    VERIFICAR(descreverPrazo(p, hoje) == "faltam 5 d", "dias que faltam");
    p.prazo = {2026, 12, 1}; p.estado = Estado::Concluido;
    VERIFICAR(!p.emAtraso(hoje) && descreverPrazo(p, hoje).empty(), "pedido concluído nunca está em atraso");
    p.estado = Estado::Cancelado;
    VERIFICAR(!p.emAtraso(hoje), "pedido cancelado nunca está em atraso");
    Pedido mau = p; mau.valor = 0;
    VERIFICAR(!validar(mau).empty(), "valor zero é inválido");
    mau = p; mau.cliente = "   ";
    VERIFICAR(!validar(mau).empty(), "cliente vazio é inválido");
    mau = p; mau.descricao = std::string(201, 'x');
    VERIFICAR(!validar(mau).empty(), "descrição demasiado longa é inválida");
    mau = p; mau.prazo = {2027, 2, 30};
    VERIFICAR(!validar(mau).empty(), "prazo impossível é inválido");

    // ---------- Gestor ----------
    Gestor g;
    const int a = g.adicionar("  Ana Silva ", "Pintura\nda sala", {2026, 12, 20}, 25000);          // em atraso
    const int b = g.adicionar("Bruno", "Canalização", {2027, 1, 2}, 8000, Estado::EmCurso);        // a vencer (6 dias)
    const int c = g.adicionar("Carla", "Telhado", {2027, 3, 1}, 150000);                           // longe
    const int d = g.adicionar("ana costa", "Jardim", {2026, 12, 10}, 4000, Estado::Concluido);     // fechado
    const int e = g.adicionar("Eduardo", "Eletricidade", {2026, 12, 5}, 6000, Estado::Cancelado);  // fechado
    VERIFICAR(a == 1 && b == 2 && c == 3 && d == 4 && e == 5, "identificadores sequenciais");
    VERIFICAR(g.obter(a)->cliente == "Ana Silva" && g.obter(a)->descricao == "Pintura da sala", "cliente e descrição são limpos");
    VERIFICAR(lancaInvalid([&] { g.adicionar("", "x", {2027, 1, 1}, 100); }), "adicionar com cliente vazio é recusado");
    VERIFICAR(lancaInvalid([&] { g.adicionar("X", "y", {2027, 1, 1}, 0); }), "adicionar com valor zero é recusado");
    VERIFICAR(g.todos().size() == 5, "pedidos inválidos não são guardados");

    const auto lista = g.listar();
    VERIFICAR(lista.front().id == e && lista.back().id == c, "listar por prazo (mais próximo primeiro)");
    VERIFICAR(g.listar(Estado::Pendente).size() == 2 && g.listar(Estado::Concluido).size() == 1, "filtrar por estado");
    VERIFICAR(g.pesquisar("ana").size() == 2 && g.pesquisar("COSTA").size() == 1 && g.pesquisar("zzz").empty() && g.pesquisar("  ").empty(), "pesquisar por cliente");

    const Resumo r = g.resumo(hoje);
    VERIFICAR(r.total == 5 && r.porEstado[0] == 2 && r.porEstado[1] == 1 && r.porEstado[2] == 1 && r.porEstado[3] == 1, "resumo: pedidos por estado");
    VERIFICAR(r.valorEmAberto == 25000 + 8000 + 150000, "resumo: valor em aberto");
    VERIFICAR(r.emAtraso == 1 && r.valorEmAtraso == 25000, "resumo: em atraso (só pedidos em aberto)");
    VERIFICAR(r.aVencerEm7Dias == 1, "resumo: a vencer em 7 dias");
    VERIFICAR(r.valorPorEstado[3] == 6000, "resumo: valor por estado");

    VERIFICAR(g.alterarEstado(a, Estado::Concluido) && g.obter(a)->estado == Estado::Concluido, "alterar estado");
    VERIFICAR(!g.alterarEstado(99, Estado::Concluido), "alterar estado de pedido inexistente");
    VERIFICAR(g.resumo(hoje).emAtraso == 0, "concluir um pedido tira-o dos atrasos");
    VERIFICAR(g.editar(c, std::string("Telhado novo"), std::nullopt, 160000) && g.obter(c)->valor == 160000 && g.obter(c)->descricao == "Telhado novo", "editar pedido");
    VERIFICAR(lancaInvalid([&] { g.editar(c, std::nullopt, std::nullopt, -5); }) && g.obter(c)->valor == 160000, "edição inválida não altera o pedido");
    VERIFICAR(!g.editar(99, std::nullopt, std::nullopt, 100), "editar pedido inexistente");
    VERIFICAR(g.remover(b) && g.obter(b) == nullptr && g.todos().size() == 4 && !g.remover(b), "remover pedido");
    const int f = g.adicionar("Filipa", "Pintura", {2027, 5, 5}, 100);
    VERIFICAR(f == 6, "identificador de pedido removido não é reutilizado na mesma sessão");

    // ---------- Ficheiro ----------
    const auto ficheiro = tmp("a.csv");
    std::filesystem::remove(ficheiro);
    Repositorio repo(ficheiro);
    VERIFICAR(repo.carregar().empty(), "ficheiro inexistente dá lista vazia");

    std::vector<Pedido> originais = {
        {1, "Maria; \"A Loja\"", "Montagem de \"estante\"; 2 portas", {2027, 2, 28}, Estado::EmCurso, 123456},
        {7, "João Conceição", "Reparação elétrica", {2026, 12, 31}, Estado::Pendente, 9900},
        {9, " Espaços ", "Pintura", {2028, 2, 29}, Estado::Cancelado, 1},
    };
    repo.guardar(originais);
    const auto lidos = repo.carregar();
    bool iguais = lidos.size() == originais.size();
    for (std::size_t i = 0; iguais && i < lidos.size(); ++i)
        iguais = lidos[i].id == originais[i].id && lidos[i].cliente == originais[i].cliente && lidos[i].descricao == originais[i].descricao &&
                 lidos[i].prazo == originais[i].prazo && lidos[i].estado == originais[i].estado && lidos[i].valor == originais[i].valor;
    VERIFICAR(iguais, "guardar e carregar mantém tudo (aspas, ';', acentos, espaços)");
    VERIFICAR(!std::filesystem::exists(std::filesystem::path(ficheiro).concat(".tmp")), "não fica ficheiro temporário");
    repo.guardar({});
    VERIFICAR(repo.carregar().empty(), "guardar lista vazia");

    auto escrever = [&](const std::string& nome, const std::string& conteudo) {
        const auto f = tmp(nome);
        std::ofstream(f, std::ios::binary) << conteudo;
        return Repositorio(f);
    };
    const std::string cab = "id;cliente;descricao;prazo;estado;valor_centimos\n";
    VERIFICAR(escrever("bom.csv", "\xEF\xBB\xBF" + cab + "1;Ana;Pintura;2027-01-10;pendente;5000\r\n2;Rui;Obra;2027-02-01;concluido;100\r\n").carregar().size() == 2,
              "aceita BOM e fim de linha do Windows");
    VERIFICAR(escrever("sem_cab.csv", "1;Ana;Pintura;2027-01-10;pendente;5000\n").carregar().size() == 1, "aceita ficheiro sem cabeçalho");
    VERIFICAR(mensagemErro([&] { escrever("e1.csv", cab + "1;Ana;Pintura;2027-01-10;pendente\n").carregar(); }).find("Linha 2") != std::string::npos, "erro indica a linha (campos a menos)");
    VERIFICAR(!mensagemErro([&] { escrever("e2.csv", cab + "1;Ana;Pintura;31/02/2027;pendente;5000\n").carregar(); }).empty(), "prazo inválido no ficheiro");
    VERIFICAR(!mensagemErro([&] { escrever("e3.csv", cab + "1;Ana;Pintura;2027-01-10;feito;5000\n").carregar(); }).empty(), "estado desconhecido no ficheiro");
    VERIFICAR(!mensagemErro([&] { escrever("e4.csv", cab + "1;Ana;Pintura;2027-01-10;pendente;abc\n").carregar(); }).empty(), "valor inválido no ficheiro");
    VERIFICAR(!mensagemErro([&] { escrever("e5.csv", cab + "1;Ana;P;2027-01-10;pendente;5\n1;Rui;Q;2027-01-10;pendente;5\n").carregar(); }).empty(), "identificador repetido no ficheiro");
    VERIFICAR(!mensagemErro([&] { escrever("e6.csv", cab + "1;\"Ana;P;2027-01-10;pendente;5\n").carregar(); }).empty(), "aspas por fechar no ficheiro");
    VERIFICAR(!mensagemErro([&] { escrever("e7.csv", cab + "x;Ana;P;2027-01-10;pendente;5\n").carregar(); }).empty(), "identificador não numérico");
    VERIFICAR(!mensagemErro([&] { escrever("e8.csv", cab + "1;Ana;P;2027-01-10;pendente;-5\n").carregar(); }).empty(), "valor negativo no ficheiro");

    for (const char* n : {"a.csv", "bom.csv", "sem_cab.csv", "e1.csv", "e2.csv", "e3.csv", "e4.csv", "e5.csv", "e6.csv", "e7.csv", "e8.csv"})
        std::filesystem::remove(tmp(n));

    std::printf("\n%d verificações, %d falhas\n", total, falhas);
    return falhas == 0 ? 0 : 1;
}
