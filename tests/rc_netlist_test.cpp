#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <stdexcept>
#include <string>
#include <variant>
#include "model/rc_netlist.h"

namespace
{
    const double kInf = std::numeric_limits<double>::infinity();
    const double kNaN = std::numeric_limits<double>::quiet_NaN();
}

TEST_CASE("circuito tem senoide, resistor e capacitor nesta ordem")
{
    const auto c = buildRcSineCircuit({1000.0, 2.0});
    const auto &comps = c.components();
    REQUIRE(comps.size() == 3);
    CHECK(std::holds_alternative<SineSource>(comps[0]));
    CHECK(std::holds_alternative<Resistor>(comps[1]));
    CHECK(std::holds_alternative<Capacitor>(comps[2]));
}

TEST_CASE("senoide recebe frequencia, amplitude e offset da especificacao")
{
    const auto c = buildRcSineCircuit({1000.0, 2.0, 0.5});
    const auto &src = std::get<SineSource>(c.components()[0]);
    CHECK(src.frequency == 1000.0);
    CHECK(src.amplitude == 2.0);
    CHECK(src.offset == 0.5);
}

TEST_CASE("offset padrao e zero")
{
    const auto c = buildRcSineCircuit({1000.0, 2.0});
    const auto &src = std::get<SineSource>(c.components()[0]);
    CHECK(src.offset == 0.0);
}

TEST_CASE("netlist tem analise transiente")
{
    const std::string net = buildRcSineCircuit({1000.0, 2.0}).toNetlist();
    CHECK(net.find(".tran") != std::string::npos);
}

TEST_CASE("especificacao valida gera circuito sem problemas")
{
    CHECK(buildRcSineCircuit({1000.0, 2.0}).validate().empty());
}

TEST_CASE("amplitude zero e aceita")
{
    CHECK_NOTHROW(buildRcSineCircuit({1000.0, 0.0}));
}

TEST_CASE("offset negativo e aceito")
{
    CHECK_NOTHROW(buildRcSineCircuit({1000.0, 2.0, -1.0}));
}

TEST_CASE("frequencias nos extremos baixo e alto sao aceitas")
{
    CHECK_NOTHROW(buildRcSineCircuit({1.0, 2.0}));
    CHECK_NOTHROW(buildRcSineCircuit({1e6, 2.0}));
}

TEST_CASE("frequencia zero, negativa, NaN ou infinita lanca excecao")
{
    CHECK_THROWS_AS(buildRcSineCircuit({0.0, 2.0}), std::invalid_argument);
    CHECK_THROWS_AS(buildRcSineCircuit({-1.0, 2.0}), std::invalid_argument);
    CHECK_THROWS_AS(buildRcSineCircuit({kNaN, 2.0}), std::invalid_argument);
    CHECK_THROWS_AS(buildRcSineCircuit({kInf, 2.0}), std::invalid_argument);
}

TEST_CASE("amplitude negativa, NaN ou infinita lanca excecao")
{
    CHECK_THROWS_AS(buildRcSineCircuit({1000.0, -1.0}), std::invalid_argument);
    CHECK_THROWS_AS(buildRcSineCircuit({1000.0, kNaN}), std::invalid_argument);
    CHECK_THROWS_AS(buildRcSineCircuit({1000.0, kInf}), std::invalid_argument);
}

TEST_CASE("offset NaN ou infinito lanca excecao")
{
    CHECK_THROWS_AS(buildRcSineCircuit({1000.0, 2.0, kNaN}), std::invalid_argument);
    CHECK_THROWS_AS(buildRcSineCircuit({1000.0, 2.0, kInf}), std::invalid_argument);
}