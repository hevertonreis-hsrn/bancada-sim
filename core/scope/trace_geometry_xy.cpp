#include "trace_geometry_xy.h"
#include <stdexcept>

namespace scope
{
    std::vector<Point> columnTrianglesXY(const std::vector<Column> &columns,
                                         double halfWidthX,
                                         double halfWidthY)
    {
        // !(x > 0) também pega NaN
        if (!(halfWidthX > 0.0))
        {
            throw std::invalid_argument("meia-largura em x deve ser positiva");
        }
        if (!(halfWidthY > 0.0))
        {
            throw std::invalid_argument("meia-largura em y deve ser positiva");
        }

        std::vector<Point> pts;
        pts.reserve(columns.size() * 6);

        for (const auto &c : columns)
        {
            // !(yMin <= yMax) também pega NaN
            if (!(c.yMin <= c.yMax))
            {
                throw std::invalid_argument("coluna com yMin maior que yMax");
            }

            const double x0 = c.x - halfWidthX;
            const double x1 = c.x + halfWidthX;
            const double y0 = c.yMin - halfWidthY;
            const double y1 = c.yMax + halfWidthY;

            // Dois triângulos por coluna, formando um retângulo
            pts.push_back({x0, y0});
            pts.push_back({x1, y0});
            pts.push_back({x1, y1});
            pts.push_back({x0, y0});
            pts.push_back({x1, y1});
            pts.push_back({x0, y1});
        }
        return pts;
    }
}