# 🛠️ Gestor de Pedidos de Serviços

Aplicação de consola em **C++17** para registar os pedidos dos clientes com **prazo, estado e valor**, guardados num ficheiro CSV. Mostra o que está em atraso e um resumo do que há para receber.

## Exemplo (com `pedidos_exemplo.csv`, a 27/12/2026)
```
ID   Cliente          Serviço                  Prazo      Estado            Valor  Situação
------------------------------------------------------------------------------------------------
5    Elisa Rocha      Instalação elétrica      05/12/2026 Cancelado      600,00 €
4    Diogo Faria      Montagem de cozinha      10/12/2026 Concluído      980,00 €
1    Ana Conceição    Pintura da sala          20/12/2026 Pendente       250,50 €  ! em atraso há 7 d
6    Fábio Lopes      Limpeza de jardim        30/12/2026 Em curso       120,00 €  faltam 3 d
2    Bruno Dias       Canalização; casa de ba… 02/01/2027 Em curso        80,00 €  faltam 6 d
3    Carla Matos      Reparação do telhado     01/03/2027 Pendente     1 500,00 €  faltam 64 d

=== Resumo em 27/12/2026 ===
Total de pedidos: 6
  Pendente     2       1 750,50 €
  Em curso     2         200,00 €
  Concluído    1         980,00 €
  Cancelado    1         600,00 €
Valor em aberto (pendentes + em curso): 1 950,50 €
Em atraso: 1 (250,50 €)
A vencer nos próximos 7 dias: 2
```

## Funcionalidades
- Registar pedidos: cliente, descrição, prazo, valor e estado (Pendente, Em curso, Concluído, Cancelado)
- Listar por prazo (o mais urgente primeiro), com filtro por estado
- Indicar **atrasos** e dias que faltam (só para pedidos em aberto) e avisar ao arrancar se há atrasos
- Alterar o estado, editar descrição/prazo/valor e remover (com confirmação)
- Pesquisar por cliente, sem distinguir maiúsculas de minúsculas (funciona com acentos: «CONCEIÇÃO» encontra «Conceição»)
- Resumo: pedidos e valor por estado, valor em aberto, atrasos e pedidos a vencer em 7 dias
- Os dados ficam guardados em `pedidos.csv` depois de cada alteração

## Como o programa está feito
```
(todos os ficheiros na raiz do repositório)
  pedido.hpp/.cpp       Data (com anos bissextos), valores em cêntimos, estados, validação e texto UTF-8
  repositorio.hpp/.cpp  ler e guardar o CSV
  gestor.hpp/.cpp       regras: adicionar, editar, remover, listar, pesquisar, resumo
  main.cpp              menu de consola
  testes.cpp            72 testes, sem bibliotecas externas
  pedidos_exemplo.csv   ficheiro de exemplo com dados fictícios
```
Alguns cuidados:
- **Dinheiro em cêntimos inteiros**, nunca em `float`, para não haver erros de arredondamento. Aceita `120`, `120,5`, `1.500` (mil e quinhentos), `1.234,50` e `99.90`.
- **Datas validadas** (incluindo 29 de fevereiro) e diferenças de dias calculadas pelo calendário gregoriano.
- **Gravação segura:** escreve num ficheiro temporário e só depois substitui o original, por isso uma falha a meio não estraga os dados.
- **Ficheiro com erros:** o programa não arranca com dados corrompidos, diz em que linha está o problema e não altera o ficheiro.
- O CSV trata `;` e aspas dentro dos textos, aceita o BOM do Excel e fins de linha do Windows.
- Tabelas alinhadas com acentos (conta caracteres, não bytes).

## Como compilar e correr
Precisas de um compilador de C++17 (g++ ou clang++).

```bash
make              # compila o programa
./gestor          # usa pedidos.csv na pasta atual
./gestor pedidos_exemplo.csv    # experimentar com dados de exemplo
```
No Windows, com MinGW: `g++ -std=c++17 -O2 pedido.cpp repositorio.cpp gestor.cpp main.cpp -o gestor.exe`.

## Testes
```bash
make teste        # 72 verificações
make sanitizar    # os mesmos testes com deteção de erros de memória e comportamento indefinido
```

## Limitações
- Datas entre os anos 2000 e 2100. Valores até cerca de mil milhões de euros.
- A pesquisa ignora maiúsculas mas **não** acentos («conceicao» não encontra «Conceição»).
- O programa guarda e lê o ficheiro inteiro; é pensado para algumas centenas de pedidos, não para milhares.
- Um só utilizador de cada vez (não há bloqueio se dois programas abrirem o mesmo ficheiro).
- Se abrires o CSV no Excel e os acentos saírem trocados, importa-o como UTF-8 com separador `;`.

## Possíveis melhorias
- Pesquisa que ignore acentos e pesquisa por descrição
- Exportar relatório do mês
- Interface gráfica ou guardar numa base de dados (SQLite)
