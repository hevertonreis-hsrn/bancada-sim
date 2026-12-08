#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <stdexcept>
#include <vector>
#include "perf/statistics.h"

namespace {

constexpr double kTol = 1e-12;

bool near(double a, double b) {
    return std::fabs(a - b) < kTol;
}

}  // namespace

TEST_CASE("um unico valor e a propria mediana") {
    REQUIRE(near(perf::median({7.5}), 7.5));
}

TEST_CASE("quantidade impar: o valor do meio") {
    REQUIRE(near(perf::median({5.0, 1.0, 3.0}), 3.0));
}

TEST_CASE("quantidade par: media dos dois valores do meio") {
    REQUIRE(near(perf::median({4.0, 1.0, 3.0, 2.0}), 2.5));
}

TEST_CASE("a ordem da entrada nao muda o resultado") {
    REQUIRE(near(perf::median({3.0, 1.0, 2.0}), perf::median({2.0, 3.0, 1.0})));
}

TEST_CASE("valor extremo nao desloca a mediana, mas desloca a media") {
    const std::vector<double> sample = {1.0, 1.0, 1.0, 1.0, 1000.0};
    REQUIRE(near(perf::median(sample), 1.0));

    double sum = 0.0;
    for (double v : sample) sum += v;
    const double mean = sum / sample.size();
    REQUIRE(std::fabs(mean - perf::median(sample)) > 100.0);
}

TEST_CASE("valores iguais e negativos sao tratados corretamente") {
    REQUIRE(near(perf::median({2.0, 2.0, 2.0}), 2.0));
    REQUIRE(near(perf::median({-3.0, -1.0, -2.0}), -2.0));
}

TEST_CASE("a amostra de entrada nao e modificada") {
    const std::vector<double> sample = {3.0, 1.0, 2.0};
    const auto copy = sample;
    (void)perf::median(sample);
    REQUIRE(sample == copy);
}

TEST_CASE("amostra vazia e recusada") {
    REQUIRE_THROWS_AS(perf::median({}), std::invalid_argument);
}