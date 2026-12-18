#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <stdexcept>
#include <string>
#include "schematic/schematic.h"

using namespace schematic;

namespace
{
    PinRef pin(const char *part, int n)
    {
        return PinRef{part, n};
    }

    bool near(Point2 a, Point2 b)
    {
        return std::fabs(a.x - b.x) < 1e-12 && std::fabs(a.y - b.y) < 1e-12;
    }
}

TEST_CASE("pino acompanha a posicao da peca")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor, {3, 4});
    CHECK(near(s.pinPosition(pin("R1", 1)), {1.0, 4.0}));
    CHECK(near(s.pinPosition(pin("R1", 2)), {5.0, 4.0}));
}

TEST_CASE("rotacao de 90 graus leva o pino da direita para cima da peca")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor, {3, 4}, Orientation::R90);
    CHECK(near(s.pinPosition(pin("R1", 2)), {3.0, 6.0}));
}

TEST_CASE("espelho inverte o pino da direita para a esquerda")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor, {3, 4}, Orientation::R0, true);
    CHECK(near(s.pinPosition(pin("R1", 2)), {1.0, 4.0}));
}

TEST_CASE("pinPosition valida peca e pino")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    CHECK_THROWS_AS(s.pinPosition(pin("X9", 1)), std::invalid_argument);
    CHECK_THROWS_AS(s.pinPosition(pin("R1", 3)), std::invalid_argument);
}

TEST_CASE("setPlacement move a peca e os pinos acompanham")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor, {0, 0});
    s.setPlacement("R1", {10, 0}, Orientation::R0, false);
    CHECK(near(s.pinPosition(pin("R1", 1)), {8.0, 0.0}));
}

TEST_CASE("removePart remove os fios ligados aa peca")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("R2", PartKind::Resistor);
    s.addPart("R3", PartKind::Resistor);
    s.connect(pin("R1", 2), pin("R2", 1));
    s.connect(pin("R2", 2), pin("R3", 1));
    s.removePart("R2");
    CHECK(s.partCount() == 2);
    CHECK(s.wireCount() == 0);
}

TEST_CASE("removePart mantem fios que nao tocam a peca removida")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("R2", PartKind::Resistor);
    s.addPart("R3", PartKind::Resistor);
    s.connect(pin("R1", 2), pin("R2", 1));
    s.connect(pin("R1", 1), pin("R3", 1));
    s.removePart("R2");
    REQUIRE(s.wireCount() == 1);
    CHECK(s.wires()[0].a.part == "R1");
    CHECK(s.wires()[0].b.part == "R3");
}

TEST_CASE("removePart de peca inexistente lanca excecao")
{
    Schematic s;
    CHECK_THROWS_AS(s.removePart("X9"), std::invalid_argument);
}

TEST_CASE("removeWire remove soh o fio indicado")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("R2", PartKind::Resistor);
    s.connect(pin("R1", 1), pin("R2", 1));
    s.connect(pin("R1", 2), pin("R2", 2));
    s.removeWire(0);
    REQUIRE(s.wireCount() == 1);
    CHECK(s.wires()[0].a.pin == 2);
    CHECK(s.wires()[0].b.pin == 2);
}

TEST_CASE("removeWire fora do intervalo lanca std::out_of_range")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    CHECK_THROWS_AS(s.removeWire(5), std::out_of_range);
}

TEST_CASE("rede se separa quando o fio que a unia eh removido")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("R2", PartKind::Resistor);
    s.connect(pin("R1", 2), pin("R2", 1));
    CHECK(s.netOf(pin("R1", 2)) == s.netOf(pin("R2", 1)));
    s.removeWire(0);
    CHECK(s.netOf(pin("R1", 2)) != s.netOf(pin("R2", 1)));
}

TEST_CASE("fios guardam os pinos na ordem em que foram conectados")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("C1", PartKind::Capacitor);
    s.connect(pin("R1", 2), pin("C1", 1));
    REQUIRE(s.wireCount() == 1);
    CHECK(s.wires()[0].a.part == "R1");
    CHECK(s.wires()[0].b.part == "C1");
}

TEST_CASE("addPart com posicao repetida ainda lanca por nome repetido")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor, {0, 0});
    CHECK_THROWS_AS(s.addPart("R1", PartKind::Resistor, {5, 5}), std::invalid_argument);
}

TEST_CASE("rota reta quando os pontos estao alinhados")
{
    const auto r = routeOrthogonal({0.0, 0.0}, {5.0, 0.0});
    REQUIRE(r.size() == 2);
    CHECK(near(r[0], {0.0, 0.0}));
    CHECK(near(r[1], {5.0, 0.0}));
}

TEST_CASE("rota com uma dobra quando os pontos nao estao alinhados")
{
    const auto r = routeOrthogonal({0.0, 0.0}, {3.0, 4.0});
    REQUIRE(r.size() == 3);
    CHECK(near(r[1], {3.0, 0.0}));
    CHECK(near(r[2], {3.0, 4.0}));
}

TEST_CASE("todos os segmentos da rota sao horizontais ou verticais")
{
    const auto r = routeOrthogonal({-2.0, 5.0}, {7.0, -1.0});
    for (std::size_t i = 1; i < r.size(); ++i)
    {
        CHECK((r[i - 1].x == r[i].x || r[i - 1].y == r[i].y));
    }
}

TEST_CASE("rota entre o mesmo ponto devolve dois pontos iguais")
{
    const auto r = routeOrthogonal({2.0, 2.0}, {2.0, 2.0});
    REQUIRE(r.size() == 2);
    CHECK(near(r[0], r[1]));
}

TEST_CASE("parts devolve as pecas na ordem de insercao com seus dados")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor, {1, 2}, Orientation::R90, true);
    s.addPart("G1", PartKind::Ground);
    const auto p = s.parts();
    REQUIRE(p.size() == 2);
    CHECK(p[0].name == "R1");
    CHECK(p[0].at.x == 1);
    CHECK(p[0].at.y == 2);
    CHECK(p[0].orientation == Orientation::R90);
    CHECK(p[0].mirrored);
    CHECK(p[1].kind == PartKind::Ground);
}

TEST_CASE("juncao com dois fios une os pinos nas duas pontas")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("J1", PartKind::Junction, {3, 0});
    s.addPart("R2", PartKind::Resistor, {5, 0});
    s.connect({"R1", 2}, {"J1", 1});
    s.connect({"J1", 1}, {"R2", 1});
    CHECK(s.netOf({"R1", 2}) == s.netOf({"R2", 1}));
    CHECK(s.netOf({"R2", 2}) != s.netOf({"R1", 2}));
}

TEST_CASE("juncao tem um unico pino: o pino 2 eh invalido")
{
    Schematic s;
    s.addPart("J1", PartKind::Junction);
    s.addPart("R1", PartKind::Resistor);
    CHECK_THROWS_AS(s.connect({"J1", 2}, {"R1", 1}), std::invalid_argument);
}

TEST_CASE("juncao ligada aa terra poe a rede em 0")
{
    Schematic s;
    s.addPart("J1", PartKind::Junction);
    s.addPart("R1", PartKind::Resistor);
    s.addPart("G1", PartKind::Ground);
    s.connect({"R1", 1}, {"J1", 1});
    s.connect({"J1", 1}, {"G1", 1});
    CHECK(s.netOf({"R1", 1}) == "0");
}