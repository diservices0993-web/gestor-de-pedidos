// Guardar e carregar os pedidos num ficheiro CSV (separador ';', UTF-8).
#pragma once

#include <filesystem>
#include <vector>

#include "pedido.hpp"

namespace servicos {

class Repositorio {
public:
    explicit Repositorio(std::filesystem::path ficheiro) : ficheiro_(std::move(ficheiro)) {}

    // Ficheiro inexistente = lista vazia. Dados inválidos lançam std::runtime_error com o nº da linha.
    std::vector<Pedido> carregar() const;

    // Escreve num ficheiro temporário e só depois substitui o original, para nunca o deixar a meio.
    void guardar(const std::vector<Pedido>& pedidos) const;

    const std::filesystem::path& caminho() const { return ficheiro_; }

private:
    std::filesystem::path ficheiro_;
};

}  // namespace servicos
