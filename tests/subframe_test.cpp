#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <stdexcept>
#include <vector>
#include "scope/subframe.h"

namespace {

constexpr double kTol = 1e-12;

bool near(double a, double b, double tol = kTol) {
    return std::fabs(a - b) < tol;
}

}  // namespace

TEST_CASE("um subquadro devolve apenas a fase final") {
    const auto phases = scope::subframePhases(0.0, 0.5, 1);
    REQUIRE(phases.size() == 1);
    REQUIRE(near(phases[0], 0.5));
}

TEST_CASE("quatro subquadros dividem o avanco em passos iguais") {
    const auto phases = scope::subframePhases(0.0, 1.0, 4);
    REQUIRE(phases.size() == 4);
    REQUIRE(near(phases[0], 0.25));
    REQUIRE(near(phases[1], 0.50));
    REQUIRE(near(phases[2], 0.75));
    REQUIRE(near(phases[3], 1.00));
}

TEST_CASE("o ultimo subquadro cai exatamente na fase final, para qualquer N") {
    for (int n = 1; n <= 64; ++n) {
        CAPTURE(n);
        const auto phases = scope::subframePhases(0.1, 0.7, n);
        REQUIRE(phases.back() == 0.7);
    }
}

TEST_CASE("os passos sao uniformes para diferentes numeros de subquadros") {
    const double from = 0.1;
    const double to = 0.7;
    for (int n : {1, 2, 3, 8, 16}) {
        CAPTURE(n);
        const auto phases = scope::subframePhases(from, to, n);
        double prev = from;
        for (double p : phases) {
            REQUIRE(near(p - prev, (to - from) / n));
            prev = p;
        }
    }
}

TEST_CASE("movimento no sentido contrario gera passos decrescentes") {
    const auto phases = scope::subframePhases(1.0, 0.0, 4);
    REQUIRE(near(phases[0], 0.75));
    REQUIRE(near(phases[1], 0.50));
    REQUIRE(near(phases[2], 0.25));
    REQUIRE(near(phases[3], 0.00));
}

TEST_CASE("sem movimento, todos os subquadros ficam na mesma fase") {
    const auto phases = scope::subframePhases(0.3, 0.3, 5);
    REQUIRE(phases.size() == 5);
    for (double p : phases) {
        REQUIRE(near(p, 0.3));
    }
}

TEST_CASE("numero de subquadros nao positivo e recusado") {
    REQUIRE_THROWS_AS(scope::subframePhases(0.0, 1.0, 0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::subframePhases(0.0, 1.0, -2), std::invalid_argument);
}

TEST_CASE("fases nao finitas sao recusadas") {
    REQUIRE_THROWS_AS(scope::subframePhases(NAN, 1.0, 4), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::subframePhases(0.0, INFINITY, 4), std::invalid_argument);
}

TEST_CASE("a intensidade se divide igualmente entre os subquadros") {
    REQUIRE(near(scope::subframeIntensity(0.8, 4), 0.2));
    REQUIRE(near(scope::subframeIntensity(0.8, 1), 0.8));
}

TEST_CASE("a soma das intensidades dos subquadros e a intensidade do quadro") {
    const double frameIntensity = 0.37;
    for (int n = 1; n <= 16; ++n) {
        CAPTURE(n);
        double sum = 0.0;
        for (int k = 0; k < n; ++k) {
            sum += scope::subframeIntensity(frameIntensity, n);
        }
        REQUIRE(near(sum, frameIntensity));
    }
}

TEST_CASE("numero de subquadros nao positivo e recusado na intensidade") {
    REQUIRE_THROWS_AS(scope::subframeIntensity(0.5, 0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::subframeIntensity(0.5, -1), std::invalid_argument);
}

TEST_CASE("intensidade negativa, NaN ou infinita e recusada") {
    REQUIRE_THROWS_AS(scope::subframeIntensity(-0.1, 4), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::subframeIntensity(NAN, 4), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::subframeIntensity(INFINITY, 4), std::invalid_argument);
}