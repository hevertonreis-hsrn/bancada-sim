#include "symbol.h"
#include <cmath>

namespace schematic
{
    namespace
    {
        constexpr double kPi = 3.14159265358979323846;

        Shape line(std::vector<Point2> pts)
        {
            return {ShapeKind::Polyline, std::move(pts), 0.0, false};
        }

        Shape polygon(std::vector<Point2> pts)
        {
            return {ShapeKind::Polygon, std::move(pts), 0.0, true};
        }

        Shape circle(Point2 center, double radius, bool filled)
        {
            return {ShapeKind::Circle, {center}, radius, filled};
        }

        // Resistor: corpo retangular preenchido com dois terminais
        Symbol resistorSymbol()
        {
            Symbol s;
            s.shapes.push_back(line({{-2.0, 0.0}, {-1.0, 0.0}}));
            s.shapes.push_back(line({{1.0, 0.0}, {2.0, 0.0}}));
            s.shapes.push_back(polygon({{-1.0, -0.5}, {1.0, -0.5}, {1.0, 0.5}, {-1.0, 0.5}}));
            s.pins = {
                {{-2.0, 0.0}, {-1.0, 0.0}},
                {{2.0, 0.0}, {1.0, 0.0}},
            };
            return s;
        }

        // Capacitor: duas placas paralelas, sem preenchimento
        Symbol capacitorSymbol()
        {
            Symbol s;
            s.shapes.push_back(line({{0.0, 3.0}, {0.0, 0.4}}));
            s.shapes.push_back(line({{0.0, -0.4}, {0.0, -3.0}}));
            s.shapes.push_back(line({{-1.0, 0.4}, {1.0, 0.4}}));
            s.shapes.push_back(line({{-1.0, -0.4}, {1.0, -0.4}}));
            s.pins = {
                {{0.0, 3.0}, {0.0, 1.0}},
                {{0.0, -3.0}, {0.0, -1.0}},
            };
            return s;
        }

        // Fonte senoidal: círculo preenchido com uma senoide de um período dentro
        Symbol sineSourceSymbol()
        {
            Symbol s;
            s.shapes.push_back(line({{0.0, 3.0}, {0.0, 2.0}}));
            s.shapes.push_back(line({{0.0, -2.0}, {0.0, -3.0}}));
            s.shapes.push_back(circle({0.0, 0.0}, 2.0, true));

            std::vector<Point2> wave;
            for (int i = 0; i <= 8; ++i)
            {
                const double x = -1.0 + 0.25 * i;
                wave.push_back({x, 0.6 * std::sin(kPi * x)});
            }
            s.shapes.push_back(line(wave));

            s.pins = {
                {{0.0, 3.0}, {0.0, 1.0}},
                {{0.0, -3.0}, {0.0, -1.0}},
            };
            return s;
        }

        // Terra: terminal no topo e três barras decrescentes para baixo
        Symbol groundSymbol()
        {
            Symbol s;
            s.shapes.push_back(line({{0.0, 0.0}, {0.0, -0.6}}));
            s.shapes.push_back(line({{-1.0, -0.6}, {1.0, -0.6}}));
            s.shapes.push_back(line({{-0.66, -0.9}, {0.66, -0.9}}));
            s.shapes.push_back(line({{-0.33, -1.2}, {0.33, -1.2}}));
            s.pins = {
                {{0.0, 0.0}, {0.0, 1.0}},
            };
            return s;
        }

        // Nó de junção: um terminal na origem e nenhum desenho próprio (o ponto é desenhado pelo canvas)
        Symbol junctionSymbol()
        {
            Symbol s;
            s.pins = {
                {{0.0, 0.0}, {0.0, 1.0}},
            };
            return s;
        }

        Point2 mirrorX(Point2 p)
        {
            return {-p.x, p.y};
        }

        Point2 rotateCcw(Point2 p)
        {
            return {-p.y, p.x};
        }

        // Espelho primeiro, depois as voltas de 90°; o mesmo vale para posições e direções
        Point2 applyOrientation(Point2 p, Orientation o, bool mirrored)
        {
            if (mirrored)
            {
                p = mirrorX(p);
            }
            const int turns = static_cast<int>(o);
            for (int i = 0; i < turns; ++i)
            {
                p = rotateCcw(p);
            }
            return p;
        }
    }

    Symbol symbolFor(PartKind kind)
    {
        switch (kind)
        {
        case PartKind::Resistor:
            return resistorSymbol();
        case PartKind::Capacitor:
            return capacitorSymbol();
        case PartKind::SineSource:
            return sineSourceSymbol();
        case PartKind::Ground:
            return groundSymbol();
        case PartKind::Junction:
            return junctionSymbol();
        }
        return {};
    }

    Symbol transformed(const Symbol &s, Orientation o, bool mirrored)
    {
        Symbol out = s;
        for (auto &shape : out.shapes)
        {
            for (auto &p : shape.points)
            {
                p = applyOrientation(p, o, mirrored);
            }
        }
        for (auto &pin : out.pins)
        {
            pin.position = applyOrientation(pin.position, o, mirrored);
            pin.direction = applyOrientation(pin.direction, o, mirrored);
        }
        return out;
    }
}