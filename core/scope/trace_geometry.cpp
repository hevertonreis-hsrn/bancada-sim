#include "scope/trace_geometry.h"
#include <cstddef>
#include <stdexcept>

namespace scope {

std::vector<Point> columnTriangles(const std::vector<Column>& columns, double halfWidth) {
    // !(x > 0) também recusa NaN, que um simples x <= 0 deixaria passar
    if (!(halfWidth > 0.0)) {
        throw std::invalid_argument("a meia largura precisa ser positiva");
    }

    std::vector<Point> pts;
    pts.reserve(columns.size() * 6);

    for (const auto& c : columns) {
        if (c.yMin > c.yMax) {
            throw std::invalid_argument("yMin nao pode ser maior que yMax");
        }

        const double left = c.x - halfWidth;
        const double right = c.x + halfWidth;
        const double bottom = c.yMin - halfWidth;
        const double top = c.yMax + halfWidth;

        // Primeiro triângulo
        pts.push_back({left, bottom});
        pts.push_back({right, bottom});
        pts.push_back({right, top});

        // Segundo triângulo
        pts.push_back({left, bottom});
        pts.push_back({right, top});
        pts.push_back({left, top});
    }
    return pts;
}

}  // namespace scope