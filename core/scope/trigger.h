#pragma once
#include <cstddef>
#include <optional>
#include <vector>

namespace scope
{
    // Índice da primeira amostra, a partir de 'start', em que o sinal cruza 'level' de baixo para cima.
    // Histerese: o sinal precisa ter ficado em nível - histerese ou abaixo antes do cruzamento.
    // Devolve std::nullopt se não houver cruzamento.
    // Lança std::invalid_argument se level for NaN ou se histerese for negativa ou NaN.
    std::optional<std::size_t> findRisingTrigger(const std::vector<double> &samples,
                                                 double level,
                                                 double hysteresis,
                                                 std::size_t start = 0);
}