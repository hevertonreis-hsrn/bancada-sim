#include "scope/scope_grid.h"
#include <cstddef>
#include <stdexcept>

namespace scope {

std::vector<GridSegment> gridSegments(int divisionsX, int divisionsY) {
    if (divisionsX < 1 || divisionsY < 1) {
        throw std::invalid_argument("a grade precisa de pelo menos 1 divisao por eixo");
    }

    std::vector<GridSegment> segs;
    segs.reserve(static_cast<std::size_t>(divisionsX + divisionsY + 2));

    // Linhas verticais: x = -1 + 2i/dx, indo de cima a baixo
    for (int i = 0; i <= divisionsX; ++i) {
        const double x = -1.0 + 2.0 * i / divisionsX;
        segs.push_back({x, -1.0, x, 1.0});
    }

    // Linhas horizontais: y = -1 + 2j/dy, indo da esquerda para a direita
    for (int j = 0; j <= divisionsY; ++j) {
        const double y = -1.0 + 2.0 * j / divisionsY;
        segs.push_back({-1.0, y, 1.0, y});
    }

    return segs;
}

}  // namespace scope