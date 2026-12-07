#pragma once
#include <vector>

namespace scope {

// Coluna do traço em NDC: posição x e intervalo vertical (mínimo e máximo)
struct Column {
    double x;
    double yMin;
    double yMax;
};

// Vértice em NDC
struct Point {
    double x;
    double y;
};

// Gera 6 vértices (2 triângulos) por coluna, formando um retângulo de largura 2 * halfWidth.
// A altura se estende halfWidth acima e abaixo, para colunas planas continuarem visíveis.
// Lança std::invalid_argument se halfWidth não for positivo ou se yMin > yMax em alguma coluna.
std::vector<Point> columnTriangles(const std::vector<Column>& columns, double halfWidth);

}  // namespace scope