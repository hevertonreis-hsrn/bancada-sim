#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <stdexcept>
#include "scope/trigger.h"

using scope::findRisingTrigger;

TEST_CASE("cruzamento de subida eh encontrado no indice certo")
{
    const std::vector<double> s{0.0, 0.2, 0.6, 1.2, 1.5};
    const auto idx = findRisingTrigger(s, 1.0, 0.0);
    REQUIRE(idx.has_value());
    CHECK(*idx == 3);
}

TEST_CASE("amostra exatamente no nivel dispara")
{
    const std::vector<double> s{0.0, 0.5, 1.0, 2.0};
    const auto idx = findRisingTrigger(s, 1.0, 0.0);
    REQUIRE(idx.has_value());
    CHECK(*idx == 2);
}

TEST_CASE("sem cruzamento devolve nullopt")
{
    const std::vector<double> s{0.0, 0.2, 0.4, 0.6};
    CHECK_FALSE(findRisingTrigger(s, 1.0, 0.0).has_value());
}

TEST_CASE("cruzamento de descida eh ignorado")
{
    const std::vector<double> s{2.0, 1.5, 0.5, 0.0};
    CHECK_FALSE(findRisingTrigger(s, 1.0, 0.0).has_value());
}

TEST_CASE("comecar acima do nivel nao conta como cruzamento")
{
    // Sem ter estado abaixo de nível - histerese, o primeiro cruzamento não vale
    const std::vector<double> s{1.5, 1.6, 0.9, 1.2};
    const auto idx = findRisingTrigger(s, 1.0, 0.0);
    REQUIRE(idx.has_value());
    CHECK(*idx == 3);
}

TEST_CASE("start pula cruzamentos anteriores")
{
    const std::vector<double> s{0.0, 1.5, 0.0, 1.5};
    const auto idx = findRisingTrigger(s, 1.0, 0.0, 2);
    REQUIRE(idx.has_value());
    CHECK(*idx == 3);
}

TEST_CASE("start no fim ou alem do fim devolve nullopt")
{
    const std::vector<double> s{0.0, 2.0};
    CHECK_FALSE(findRisingTrigger(s, 1.0, 0.0, 2).has_value());
    CHECK_FALSE(findRisingTrigger(s, 1.0, 0.0, 10).has_value());
}

TEST_CASE("vetor vazio devolve nullopt")
{
    const std::vector<double> s;
    CHECK_FALSE(findRisingTrigger(s, 1.0, 0.0).has_value());
}

TEST_CASE("ruido em torno do nivel sem cair abaixo de nivel - histerese nao dispara")
{
    // Nível 1,0 e histerese 0,5: o sinal só oscila entre 0,6 e 1,4
    const std::vector<double> s{0.6, 1.4, 0.8, 1.3, 0.7, 1.2};
    CHECK_FALSE(findRisingTrigger(s, 1.0, 0.5).has_value());
}

TEST_CASE("apos cair abaixo de nivel - histerese, o cruzamento dispara")
{
    const std::vector<double> s{1.4, 0.4, 0.8, 1.2};
    const auto idx = findRisingTrigger(s, 1.0, 0.5);
    REQUIRE(idx.has_value());
    CHECK(*idx == 3);
}

TEST_CASE("histerese zero equivale ao cruzamento simples")
{
    const std::vector<double> s{0.0, 0.9, 1.0, 1.1};
    const auto idx = findRisingTrigger(s, 1.0, 0.0);
    REQUIRE(idx.has_value());
    CHECK(*idx == 2);
}

TEST_CASE("nivel NaN lanca excecao")
{
    const std::vector<double> s{0.0, 2.0};
    CHECK_THROWS_AS(findRisingTrigger(s, std::numeric_limits<double>::quiet_NaN(), 0.0),
                    std::invalid_argument);
}

TEST_CASE("histerese negativa ou NaN lanca excecao")
{
    const std::vector<double> s{0.0, 2.0};
    CHECK_THROWS_AS(findRisingTrigger(s, 1.0, -0.1), std::invalid_argument);
    CHECK_THROWS_AS(findRisingTrigger(s, 1.0, std::numeric_limits<double>::quiet_NaN()),
                    std::invalid_argument);
}