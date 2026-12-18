#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include "schematic/symbol.h"

using namespace schematic;

namespace
{
    bool near(Point2 a, Point2 b)
    {
        return std::fabs(a.x - b.x) < 1e-12 && std::fabs(a.y - b.y) < 1e-12;
    }

    int countFilled(const Symbol &s)
    {
        int n = 0;
        for (const auto &shape : s.shapes)
        {
            if (shape.filled)
            {
                ++n;
            }
        }
        return n;
    }
}

TEST_CASE("resistor tem dois pinos nas extremidades, com direcao para fora")
{
    const Symbol s = symbolFor(PartKind::Resistor);
    REQUIRE(s.pins.size() == 2);
    CHECK(near(s.pins[0].position, {-2.0, 0.0}));
    CHECK(near(s.pins[0].direction, {-1.0, 0.0}));
    CHECK(near(s.pins[1].position, {2.0, 0.0}));
    CHECK(near(s.pins[1].direction, {1.0, 0.0}));
}

TEST_CASE("cada tipo de peca tem o numero de pinos do modelo de esquema")
{
    CHECK(symbolFor(PartKind::Resistor).pins.size() == 2);
    CHECK(symbolFor(PartKind::Capacitor).pins.size() == 2);
    CHECK(symbolFor(PartKind::SineSource).pins.size() == 2);
    CHECK(symbolFor(PartKind::Ground).pins.size() == 1);
}

TEST_CASE("soh poligonos fechados e circulos sao preenchidos")
{
    CHECK(countFilled(symbolFor(PartKind::Resistor)) == 1);
    CHECK(countFilled(symbolFor(PartKind::SineSource)) == 1);
    CHECK(countFilled(symbolFor(PartKind::Capacitor)) == 0);
    CHECK(countFilled(symbolFor(PartKind::Ground)) == 0);

    for (const auto &shape : symbolFor(PartKind::Capacitor).shapes)
    {
        CHECK(shape.kind == ShapeKind::Polyline);
        CHECK_FALSE(shape.filled);
    }
}

TEST_CASE("orientacao R0 mantem o simbolo")
{
    const Symbol base = symbolFor(PartKind::Resistor);
    const Symbol t = transformed(base, Orientation::R0, false);
    REQUIRE(t.pins.size() == base.pins.size());
    CHECK(near(t.pins[1].position, base.pins[1].position));
    CHECK(near(t.pins[1].direction, base.pins[1].direction));
}

TEST_CASE("rotacao de 90 graus leva o pino da direita para cima")
{
    const Symbol t = transformed(symbolFor(PartKind::Resistor), Orientation::R90, false);
    CHECK(near(t.pins[1].position, {0.0, 2.0}));
    CHECK(near(t.pins[1].direction, {0.0, 1.0}));
}

TEST_CASE("rotacao de 180 graus e 270 graus levam o pino da direita para a esquerda e para baixo")
{
    const Symbol base = symbolFor(PartKind::Resistor);
    const Symbol r180 = transformed(base, Orientation::R180, false);
    const Symbol r270 = transformed(base, Orientation::R270, false);
    CHECK(near(r180.pins[1].position, {-2.0, 0.0}));
    CHECK(near(r270.pins[1].position, {0.0, -2.0}));
}

TEST_CASE("quatro rotacoes de 90 graus voltam aa posicao inicial")
{
    const Symbol base = symbolFor(PartKind::SineSource);
    Symbol t = base;
    for (int i = 0; i < 4; ++i)
    {
        t = transformed(t, Orientation::R90, false);
    }
    for (std::size_t i = 0; i < base.pins.size(); ++i)
    {
        CHECK(near(t.pins[i].position, base.pins[i].position));
        CHECK(near(t.pins[i].direction, base.pins[i].direction));
    }
}

TEST_CASE("espelho inverte x e mantem y")
{
    const Symbol t = transformed(symbolFor(PartKind::Resistor), Orientation::R0, true);
    CHECK(near(t.pins[1].position, {-2.0, 0.0}));
    CHECK(near(t.pins[1].direction, {-1.0, 0.0}));
    CHECK(near(t.pins[0].position, {2.0, 0.0}));
}

TEST_CASE("espelhar duas vezes volta ao original")
{
    const Symbol base = symbolFor(PartKind::Capacitor);
    const Symbol t = transformed(transformed(base, Orientation::R0, true), Orientation::R0, true);
    for (std::size_t i = 0; i < base.pins.size(); ++i)
    {
        CHECK(near(t.pins[i].position, base.pins[i].position));
    }
}

TEST_CASE("espelho e rotacao combinados seguem a ordem: espelho antes da rotacao")
{
    // Pino da direita do resistor: espelho leva para (-2, 0); rotação de 90° leva para (0, -2)
    const Symbol t = transformed(symbolFor(PartKind::Resistor), Orientation::R90, true);
    CHECK(near(t.pins[1].position, {0.0, -2.0}));
}

TEST_CASE("direcoes continuam unitarias em todas as orientacoes")
{
    const Orientation all[] = {Orientation::R0, Orientation::R90, Orientation::R180, Orientation::R270};
    for (auto o : all)
    {
        for (bool m : {false, true})
        {
            const Symbol t = transformed(symbolFor(PartKind::SineSource), o, m);
            for (const auto &pin : t.pins)
            {
                const double len = std::hypot(pin.direction.x, pin.direction.y);
                CHECK(std::fabs(len - 1.0) < 1e-12);
            }
        }
    }
}

TEST_CASE("circulo mantem raio e preenchimento ao girar")
{
    const Symbol t = transformed(symbolFor(PartKind::SineSource), Orientation::R90, true);
    const Shape &c = t.shapes[2];
    CHECK(c.kind == ShapeKind::Circle);
    CHECK(c.radius == 2.0);
    CHECK(c.filled);
    CHECK(near(c.points[0], {0.0, 0.0}));
}

TEST_CASE("transformar nao altera o simbolo original")
{
    const Symbol base = symbolFor(PartKind::Capacitor);
    const Symbol copy = base;
    (void)transformed(base, Orientation::R270, true);
    CHECK(near(base.pins[0].position, copy.pins[0].position));
    CHECK(base.shapes.size() == copy.shapes.size());
}

TEST_CASE("terra gira o terminal e as barras mantem a quantidade")
{
    const Symbol base = symbolFor(PartKind::Ground);
    const Symbol t = transformed(base, Orientation::R180, false);
    CHECK(t.shapes.size() == base.shapes.size());
    CHECK(near(t.pins[0].direction, {0.0, -1.0}));
}

TEST_CASE("juncao tem um terminal na origem e nenhum desenho proprio")
{
    const auto s = symbolFor(PartKind::Junction);
    REQUIRE(s.pins.size() == 1);
    CHECK(s.pins[0].position.x == 0.0);
    CHECK(s.pins[0].position.y == 0.0);
    CHECK(s.shapes.empty());
}