#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>
#include "scope/resample.h"

namespace {

constexpr double kTol = 1e-12;

bool near(double a, double b, double tol = kTol) {
    return std::fabs(a - b) < tol;
}

}  // namespace

TEST_CASE("reta amostrada na mesma grade volta com os mesmos valores") {
    const std::vector<double> t = {0.0, 1.0, 2.0, 3.0, 4.0};
    const auto out = scope::resampleLinear(t, t, 0.0, 4.0, 5);
    REQUIRE(out.size() == 5);
    for (std::size_t i = 0; i < t.size(); ++i) {
        CAPTURE(i);
        REQUIRE(near(out[i], t[i]));
    }
}

TEST_CASE("ponto no meio de dois valores e a media linear") {
    const auto out = scope::resampleLinear({0.0, 1.0}, {0.0, 10.0}, 0.0, 1.0, 3);
    REQUIRE(out.size() == 3);
    REQUIRE(near(out[0], 0.0));
    REQUIRE(near(out[1], 5.0));
    REQUIRE(near(out[2], 10.0));
}

TEST_CASE("grade irregular: reta continua exata entre pontos irregulares") {
    // v(t) = t, com instantes 0, 1 e 3
    const auto out = scope::resampleLinear({0.0, 1.0, 3.0}, {0.0, 1.0, 3.0}, 0.0, 3.0, 4);
    REQUIRE(out.size() == 4);
    for (std::size_t k = 0; k < 4; ++k) {
        CAPTURE(k);
        REQUIRE(near(out[k], static_cast<double>(k)));
    }
}

TEST_CASE("extremos da janela coincidem exatamente com os dados") {
    const std::vector<double> t = {0.0, 0.5, 1.7, 2.0};
    const std::vector<double> v = {1.0, -2.0, 3.5, 0.25};
    const auto out = scope::resampleLinear(t, v, 0.0, 2.0, 7);
    REQUIRE(out.front() == v.front());
    REQUIRE(out.back() == v.back());
}

TEST_CASE("senoide de 1 kHz amostrada a cada 1 us reamostra com erro pequeno") {
    constexpr double kPi = 3.14159265358979323846;
    std::vector<double> t;
    std::vector<double> v;
    for (int k = 0; k <= 10000; ++k) {
        const double tk = k * 1e-6;
        t.push_back(tk);
        v.push_back(std::sin(2.0 * kPi * 1000.0 * tk));
    }

    const std::size_t count = 101;
    const auto out = scope::resampleLinear(t, v, 0.001, 0.002, count);
    for (std::size_t i = 0; i < count; ++i) {
        const double ti = 0.001 + 0.001 * static_cast<double>(i) / (count - 1);
        CAPTURE(i);
        REQUIRE(std::fabs(out[i] - std::sin(2.0 * kPi * 1000.0 * ti)) < 1e-4);
    }
}

TEST_CASE("duas amostras devolvem apenas os extremos") {
    const auto out = scope::resampleLinear({0.0, 1.0, 2.0}, {5.0, 6.0, 9.0}, 0.5, 1.5, 2);
    REQUIRE(out.size() == 2);
    REQUIRE(near(out[0], 5.5));
    REQUIRE(near(out[1], 7.5));
}

TEST_CASE("tamanhos diferentes ou menos de dois pontos sao recusados") {
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 1.0}, {0.0}, 0.0, 1.0, 2), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0}, {0.0}, 0.0, 0.0, 2), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::resampleLinear({}, {}, 0.0, 1.0, 2), std::invalid_argument);
}

TEST_CASE("tempos que nao crescem estritamente sao recusados") {
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 0.0, 1.0}, {0.0, 0.0, 1.0}, 0.0, 1.0, 2), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 2.0, 1.0}, {0.0, 2.0, 1.0}, 0.0, 1.0, 2), std::invalid_argument);
}

TEST_CASE("contagem menor que 2 e janela invalida sao recusadas") {
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 1.0}, {0.0, 1.0}, 0.0, 1.0, 1), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 1.0}, {0.0, 1.0}, 1.0, 1.0, 2), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 1.0}, {0.0, 1.0}, 1.0, 0.0, 2), std::invalid_argument);
}

TEST_CASE("janela fora dos dados e recusada, sem extrapolar") {
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 1.0}, {0.0, 1.0}, -0.1, 0.5, 2), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::resampleLinear({0.0, 1.0}, {0.0, 1.0}, 0.5, 1.1, 2), std::invalid_argument);
}