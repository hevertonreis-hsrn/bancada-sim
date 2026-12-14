#pragma once
#include <vector>
#include "scope/trace_geometry.h"

namespace scope
{
    // Triângulos de cada coluna, com meia-largura independente em x (espessura horizontal)
    // e em y (extensão vertical). Seis vértices por coluna.
    // Lança std::invalid_argument se alguma meia-largura não for positiva (NaN incluído)
    // ou se yMin > yMax em alguma coluna.
    std::vector<Point> columnTrianglesXY(const std::vector<Column> &columns,
                                         double halfWidthX,
                                         double halfWidthY);
}