#pragma once
#include <vector>

namespace scope {

// Pesos de um filtro gaussiano 1D com 2 * radius + 1 posições, somando 1.
// O índice 0 corresponde a -radius, e o centro fica no índice 'radius'.
// Lança std::invalid_argument se radius for negativo ou sigma não for positivo e finito.
std::vector<double> gaussianKernel(int radius, double sigma);

}  // namespace scope