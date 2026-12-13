#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <stdexcept>
#include "scope/phosphor.h"

namespace {

constexpr double kTol = 1e-9;

bool near(double a, double b, double tol = kTol) {
    return std::fabs(a - b) < tol;
}

}  // namespace

TEST_CASE("ao fim de uma meia-vida sobra metade da intensidade") {
    REQUIRE(near(scope::retainedFraction(0.2, 0.2), 0.5));
    REQUIRE(near(scope::retainedFraction(1.0, 1.0), 0.5));
}

TEST_CASE("sem tempo decorrido, nada decai") {
    REQUIRE(near(scope::retainedFraction(0.0, 0.2), 1.0));
}

TEST_CASE("duas meias-vidas deixam um quarto da intensidade") {
    REQUIRE(near(scope::retainedFraction(0.4, 0.2), 0.25));
    REQUIRE(near(scope::retainedFraction(0.6, 0.2), 0.125));
}

TEST_CASE("valor numerico para 60 quadros por segundo e meia-vida de 0,2 s") {
    // alpha = 0,5^(1/12) = 0,9438743...
    REQUIRE(near(scope::retainedFraction(1.0 / 60.0, 0.2), 0.9438743, 1e-6));
}

TEST_CASE("aplicar o fator de cada quadro n vezes equivale a decair o tempo total") {
    const double halfLife = 0.2;
    const double dt = 1.0 / 60.0;
    const double alpha = scope::retainedFraction(dt, halfLife);

    for (int n = 1; n <= 120; ++n) {
        CAPTURE(n);
        REQUIRE(near(std::pow(alpha, n), scope::retainedFraction(n * dt, halfLife), 1e-12));
    }
}

TEST_CASE("a intensidade cai de forma estritamente monotonica com o tempo") {
    const double halfLife = 0.2;
    double previous = scope::retainedFraction(0.0, halfLife);
    for (int step = 1; step <= 50; ++step) {
        const double current = scope::retainedFraction(step * 0.01, halfLife);
        CAPTURE(step);
        REQUIRE(current < previous);
        REQUIRE(current > 0.0);
        previous = current;
    }
}

TEST_CASE("meia-vida maior deixa a intensidade cair mais devagar") {
    const double elapsed = 0.1;
    REQUIRE(scope::retainedFraction(elapsed, 0.1) < scope::retainedFraction(elapsed, 0.5));
    REQUIRE(scope::retainedFraction(elapsed, 0.5) < scope::retainedFraction(elapsed, 5.0));
}

TEST_CASE("meia-vida nao positiva e recusada") {
    REQUIRE_THROWS_AS(scope::retainedFraction(0.1, 0.0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::retainedFraction(0.1, -0.2), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::retainedFraction(0.1, NAN), std::invalid_argument);
}

TEST_CASE("tempo negativo ou NaN e recusado") {
    REQUIRE_THROWS_AS(scope::retainedFraction(-0.1, 0.2), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::retainedFraction(NAN, 0.2), std::invalid_argument);
}