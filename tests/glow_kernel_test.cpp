#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <stdexcept>
#include <vector>
#include "scope/glow_kernel.h"

namespace {

bool near(double a, double b, double tol) {
    return std::fabs(a - b) < tol;
}

}  // namespace

TEST_CASE("raio zero gera um unico peso, igual a 1") {
    const auto w = scope::gaussianKernel(0, 2.0);
    REQUIRE(w.size() == 1);
    REQUIRE(near(w[0], 1.0, 1e-12));
}

TEST_CASE("tamanho do filtro e 2 * raio + 1") {
    for (int r : {1, 2, 5, 8}) {
        CAPTURE(r);
        REQUIRE(scope::gaussianKernel(r, 2.0).size() == static_cast<std::size_t>(2 * r + 1));
    }
}

TEST_CASE("os pesos somam 1, para o brilho total ser preservado") {
    for (int r : {1, 3, 8}) {
        for (double sigma : {0.5, 2.0, 3.0}) {
            CAPTURE(r, sigma);
            const auto w = scope::gaussianKernel(r, sigma);
            double sum = 0.0;
            for (double v : w) sum += v;
            REQUIRE(near(sum, 1.0, 1e-12));
        }
    }
}

TEST_CASE("o filtro e simetrico em torno do centro") {
    const auto w = scope::gaussianKernel(5, 2.0);
    const std::size_t n = w.size();
    for (std::size_t i = 0; i < n; ++i) {
        CAPTURE(i);
        REQUIRE(near(w[i], w[n - 1 - i], 1e-12));
    }
}

TEST_CASE("o pico esta no centro e os pesos caem em direcao as bordas") {
    const int r = 6;
    const auto w = scope::gaussianKernel(r, 2.0);
    for (std::size_t i = 0; i < w.size(); ++i) {
        CAPTURE(i);
        REQUIRE(w[i] <= w[r] + 1e-12);
    }
    for (std::size_t i = r; i + 1 < w.size(); ++i) {
        CAPTURE(i);
        REQUIRE(w[i + 1] < w[i]);
    }
}

TEST_CASE("valor numerico para raio 1 e sigma 1") {
    // Pesos brutos: e^(-1/2), 1, e^(-1/2). Normalizados pela soma 2,2130613...
    const auto w = scope::gaussianKernel(1, 1.0);
    REQUIRE(near(w[0], 0.2740686, 1e-6));
    REQUIRE(near(w[1], 0.4518628, 1e-6));
    REQUIRE(near(w[2], 0.2740686, 1e-6));
}

TEST_CASE("sigma muito pequeno concentra tudo no centro") {
    const auto w = scope::gaussianKernel(3, 0.01);
    REQUIRE(near(w[3], 1.0, 1e-9));
}

TEST_CASE("sigma muito grande espalha os pesos quase de forma uniforme") {
    const auto w = scope::gaussianKernel(2, 1000.0);
    for (double v : w) {
        REQUIRE(near(v, 0.2, 1e-3));
    }
}

TEST_CASE("raio negativo e recusado") {
    REQUIRE_THROWS_AS(scope::gaussianKernel(-1, 2.0), std::invalid_argument);
}

TEST_CASE("sigma nao positivo, NaN ou infinito e recusado") {
    REQUIRE_THROWS_AS(scope::gaussianKernel(3, 0.0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::gaussianKernel(3, -1.0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::gaussianKernel(3, NAN), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::gaussianKernel(3, INFINITY), std::invalid_argument);
}