#pragma once
#include <cstddef>
#include <vector>

namespace scope {

// Reamostra (times, values) em 'count' pontos uniformes de t0 a t1, inclusive,
// por interpolação linear. 'times' precisa ser estritamente crescente.
// Lança std::invalid_argument se os tamanhos não baterem, houver menos de 2 pontos,
// os tempos não crescerem, count for menor que 2, a janela for vazia ou sair dos dados.
std::vector<double> resampleLinear(const std::vector<double>& times,
                                   const std::vector<double>& values,
                                   double t0,
                                   double t1,
                                   std::size_t count);

}  // namespace scope