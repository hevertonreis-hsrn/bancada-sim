#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>
#include "schematic/schematic.h"

using schematic::PartKind;
using schematic::PinRef;
using schematic::Schematic;

namespace
{
    // Função auxiliar: vírgulas dentro de parênteses não quebram as macros do Catch2
    PinRef pin(const char *part, int n)
    {
        return PinRef{part, n};
    }
}

TEST_CASE("pino sem fio recebe um no proprio")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    CHECK(s.netOf(pin("R1", 1)) == "n1");
    CHECK(s.netOf(pin("R1", 2)) == "n2");
}

TEST_CASE("fio une dois pinos no mesmo no")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("R2", PartKind::Resistor);
    s.connect(pin("R1", 2), pin("R2", 1));
    CHECK(s.netOf(pin("R1", 2)) == s.netOf(pin("R2", 1)));
    CHECK(s.netOf(pin("R1", 1)) != s.netOf(pin("R1", 2)));
}

TEST_CASE("terra gera o no 0")
{
    Schematic s;
    s.addPart("G", PartKind::Ground);
    s.addPart("R1", PartKind::Resistor);
    s.connect(pin("R1", 2), pin("G", 1));
    CHECK(s.netOf(pin("G", 1)) == "0");
    CHECK(s.netOf(pin("R1", 2)) == "0");
    CHECK(s.netOf(pin("R1", 1)) != "0");
}

TEST_CASE("fios em cadeia formam um unico no")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("R2", PartKind::Resistor);
    s.addPart("R3", PartKind::Resistor);
    s.connect(pin("R1", 2), pin("R2", 1));
    s.connect(pin("R2", 1), pin("R3", 1));
    const std::string net = s.netOf(pin("R1", 2));
    CHECK(s.netOf(pin("R2", 1)) == net);
    CHECK(s.netOf(pin("R3", 1)) == net);
    CHECK(s.netOf(pin("R2", 2)) != net);
}

TEST_CASE("nos sem terra recebem nomes distintos e em ordem")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("C1", PartKind::Capacitor);
    s.connect(pin("R1", 2), pin("C1", 1));
    CHECK(s.netOf(pin("R1", 1)) == "n1");
    CHECK(s.netOf(pin("R1", 2)) == "n2");
    CHECK(s.netOf(pin("C1", 1)) == "n2");
}

TEST_CASE("circuito RC do exemplo gera os mesmos nos do netlist")
{
    // V1.1 - R1.1, R1.2 - C1.1, C1.2 - terra, V1.2 - terra
    Schematic s;
    s.addPart("V1", PartKind::SineSource);
    s.addPart("R1", PartKind::Resistor);
    s.addPart("C1", PartKind::Capacitor);
    s.addPart("G", PartKind::Ground);
    s.connect(pin("V1", 1), pin("R1", 1));
    s.connect(pin("R1", 2), pin("C1", 1));
    s.connect(pin("C1", 2), pin("G", 1));
    s.connect(pin("V1", 2), pin("G", 1));

    CHECK(s.netOf(pin("V1", 1)) == "n1");
    CHECK(s.netOf(pin("R1", 1)) == "n1");
    CHECK(s.netOf(pin("R1", 2)) == "n2");
    CHECK(s.netOf(pin("C1", 1)) == "n2");
    CHECK(s.netOf(pin("C1", 2)) == "0");
    CHECK(s.netOf(pin("V1", 2)) == "0");
}

TEST_CASE("pino ligado a si mesmo nao muda o circuito")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.connect(pin("R1", 1), pin("R1", 1));
    CHECK(s.netOf(pin("R1", 1)) == "n1");
    CHECK(s.netOf(pin("R1", 2)) == "n2");
}

TEST_CASE("ciclo de fios nao quebra a numeracao")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    s.addPart("R2", PartKind::Resistor);
    s.connect(pin("R1", 1), pin("R2", 1));
    s.connect(pin("R1", 2), pin("R2", 2));
    s.connect(pin("R1", 1), pin("R2", 1)); // fio repetido
    CHECK(s.netOf(pin("R1", 1)) == s.netOf(pin("R2", 1)));
    CHECK(s.netOf(pin("R1", 2)) == s.netOf(pin("R2", 2)));
    CHECK(s.netOf(pin("R1", 1)) != s.netOf(pin("R1", 2)));
}

TEST_CASE("dois terras ligados entre si continuam no no 0")
{
    Schematic s;
    s.addPart("G1", PartKind::Ground);
    s.addPart("G2", PartKind::Ground);
    s.connect(pin("G1", 1), pin("G2", 1));
    CHECK(s.netOf(pin("G1", 1)) == "0");
    CHECK(s.netOf(pin("G2", 1)) == "0");
}

TEST_CASE("peca com nome repetido lanca excecao")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    CHECK_THROWS_AS(s.addPart("R1", PartKind::Capacitor), std::invalid_argument);
}

TEST_CASE("peca desconhecida lanca excecao")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    CHECK_THROWS_AS(s.netOf(pin("X9", 1)), std::invalid_argument);
    CHECK_THROWS_AS(s.connect(pin("X9", 1), pin("R1", 1)), std::invalid_argument);
}

TEST_CASE("pino fora do intervalo lanca excecao")
{
    Schematic s;
    s.addPart("R1", PartKind::Resistor);
    CHECK_THROWS_AS(s.netOf(pin("R1", 0)), std::invalid_argument);
    CHECK_THROWS_AS(s.netOf(pin("R1", 3)), std::invalid_argument);
    CHECK_THROWS_AS(s.connect(pin("R1", 3), pin("R1", 1)), std::invalid_argument);
}

TEST_CASE("terra tem apenas o pino 1")
{
    Schematic s;
    s.addPart("G", PartKind::Ground);
    CHECK_THROWS_AS(s.netOf(pin("G", 2)), std::invalid_argument);
}

TEST_CASE("contagem de pecas")
{
    Schematic s;
    CHECK(s.partCount() == 0);
    s.addPart("R1", PartKind::Resistor);
    s.addPart("C1", PartKind::Capacitor);
    s.addPart("G", PartKind::Ground);
    CHECK(s.partCount() == 3);
}