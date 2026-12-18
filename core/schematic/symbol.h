#pragma once
#include <vector>

namespace schematic
{
    enum class PartKind
    {
        Resistor,
        Capacitor,
        SineSource,
        Ground,
        Junction
    };

    // Rotações de 90° no sentido anti-horário
    enum class Orientation
    {
        R0 = 0,
        R90 = 1,
        R180 = 2,
        R270 = 3
    };

    // Coordenadas em células da grade, com y crescendo para cima
    struct Point2
    {
        double x;
        double y;
    };

    enum class ShapeKind
    {
        Polyline, // linha aberta, nunca preenchida
        Polygon,  // polígono fechado, pode ser preenchido
        Circle    // points[0] é o centro; radius é o raio
    };

    struct Shape
    {
        ShapeKind kind;
        std::vector<Point2> points;
        double radius;
        bool filled;
    };

    // Pino: posição na ponta do símbolo e direção de saída do fio (vetor unitário)
    struct PinDef
    {
        Point2 position;
        Point2 direction;
    };

    struct Symbol
    {
        std::vector<Shape> shapes;
        std::vector<PinDef> pins; // pino k da peça é pins[k - 1]
    };

    // Símbolo na orientação base (R0, sem espelho)
    Symbol symbolFor(PartKind kind);

    // Aplica espelho horizontal (x -> -x) e depois a rotação. Não altera o símbolo original.
    Symbol transformed(const Symbol &s, Orientation o, bool mirrored);
}