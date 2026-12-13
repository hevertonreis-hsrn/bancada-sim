#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>
#include "scope/scope_grid.h"

namespace {

constexpr double kTol = 1e-9;

bool near(double a, double b) {
    return std::fabs(a - b) < kTol;
}

bool isVertical(const scope::GridSegment& s) {
    return near(s.x1, s.x2);
}

bool isHorizontal(const scope::GridSegment& s) {
    return near(s.y1, s.y2);
}

// Posições x das linhas verticais, em ordem crescente
std::vector<double> verticalPositions(const std::vector<scope::GridSegment>& segs) {
    std::vector<double> xs;
    for (const auto& s : segs) {
        if (isVertical(s)) xs.push_back(s.x1);
    }
    std::sort(xs.begin(), xs.end());
    return xs;
}

// Posições y das linhas horizontais, em ordem crescente
std::vector<double> horizontalPositions(const std::vector<scope::GridSegment>& segs) {
    std::vector<double> ys;
    for (const auto& s : segs) {
        if (isHorizontal(s)) ys.push_back(s.y1);
    }
    std::sort(ys.begin(), ys.end());
    return ys;
}

// Tamanhos pares, ímpares, pequenos e grandes
const int kSizes[] = {1, 2, 3, 4, 5, 7, 10, 16, 64};

bool containsZero(const std::vector<double>& values) {
    return std::any_of(values.begin(), values.end(),
                       [](double v) { return near(v, 0.0); });
}

}  // namespace

TEST_CASE("contagem: dx+1 verticais e dy+1 horizontais, em varios tamanhos") {
    for (int dx : kSizes) {
        for (int dy : kSizes) {
            CAPTURE(dx, dy);
            const auto segs = scope::gridSegments(dx, dy);
            REQUIRE(segs.size() == static_cast<std::size_t>(dx + dy + 2));
            REQUIRE(verticalPositions(segs).size() == static_cast<std::size_t>(dx + 1));
            REQUIRE(horizontalPositions(segs).size() == static_cast<std::size_t>(dy + 1));
        }
    }
}

TEST_CASE("menor grade possivel (1x1) tem quatro segmentos nas bordas") {
    const auto segs = scope::gridSegments(1, 1);
    REQUIRE(segs.size() == 4);

    const auto xs = verticalPositions(segs);
    const auto ys = horizontalPositions(segs);
    REQUIRE(xs.size() == 2);
    REQUIRE(ys.size() == 2);
    REQUIRE(near(xs[0], -1.0));
    REQUIRE(near(xs[1], 1.0));
    REQUIRE(near(ys[0], -1.0));
    REQUIRE(near(ys[1], 1.0));
}

TEST_CASE("posicoes verticais seguem x = -1 + 2i/dx, sem duplicatas") {
    for (int dx : kSizes) {
        CAPTURE(dx);
        const auto xs = verticalPositions(scope::gridSegments(dx, 4));
        REQUIRE(xs.size() == static_cast<std::size_t>(dx + 1));
        for (int i = 0; i <= dx; ++i) {
            INFO("i = " << i);
            REQUIRE(near(xs[i], -1.0 + 2.0 * i / dx));
        }
    }
}

TEST_CASE("posicoes horizontais seguem y = -1 + 2j/dy, sem duplicatas") {
    for (int dy : kSizes) {
        CAPTURE(dy);
        const auto ys = horizontalPositions(scope::gridSegments(4, dy));
        REQUIRE(ys.size() == static_cast<std::size_t>(dy + 1));
        for (int j = 0; j <= dy; ++j) {
            INFO("j = " << j);
            REQUIRE(near(ys[j], -1.0 + 2.0 * j / dy));
        }
    }
}

TEST_CASE("linhas verticais cobrem a altura toda e horizontais a largura toda") {
    const auto segs = scope::gridSegments(10, 8);
    for (const auto& s : segs) {
        if (isVertical(s)) {
            REQUIRE(near(std::min(s.y1, s.y2), -1.0));
            REQUIRE(near(std::max(s.y1, s.y2), 1.0));
        } else {
            REQUIRE(near(std::min(s.x1, s.x2), -1.0));
            REQUIRE(near(std::max(s.x1, s.x2), 1.0));
        }
    }
}

TEST_CASE("todos os pontos ficam dentro da tela, entre -1 e 1") {
    for (int dx : kSizes) {
        for (int dy : kSizes) {
            CAPTURE(dx, dy);
            for (const auto& s : scope::gridSegments(dx, dy)) {
                REQUIRE(s.x1 >= -1.0 - kTol);
                REQUIRE(s.x1 <= 1.0 + kTol);
                REQUIRE(s.x2 >= -1.0 - kTol);
                REQUIRE(s.x2 <= 1.0 + kTol);
                REQUIRE(s.y1 >= -1.0 - kTol);
                REQUIRE(s.y1 <= 1.0 + kTol);
                REQUIRE(s.y2 >= -1.0 - kTol);
                REQUIRE(s.y2 <= 1.0 + kTol);
            }
        }
    }
}

TEST_CASE("nenhum segmento e degenerado (sem tamanho zero)") {
    for (int dx : kSizes) {
        for (int dy : kSizes) {
            CAPTURE(dx, dy);
            for (const auto& s : scope::gridSegments(dx, dy)) {
                REQUIRE(!(near(s.x1, s.x2) && near(s.y1, s.y2)));
            }
        }
    }
}

TEST_CASE("divisao central (zero) existe so com numero par de divisoes") {
    for (int d : {2, 4, 10, 64}) {
        CAPTURE(d);
        const auto segs = scope::gridSegments(d, d);
        REQUIRE(containsZero(verticalPositions(segs)));
        REQUIRE(containsZero(horizontalPositions(segs)));
    }

    for (int d : {1, 3, 5, 7}) {
        CAPTURE(d);
        const auto segs = scope::gridSegments(d, d);
        REQUIRE(!containsZero(verticalPositions(segs)));
        REQUIRE(!containsZero(horizontalPositions(segs)));
    }
}

TEST_CASE("paridade independente em cada eixo: 10 colunas e 5 linhas") {
    const auto segs = scope::gridSegments(10, 5);
    REQUIRE(containsZero(verticalPositions(segs)));
    REQUIRE(!containsZero(horizontalPositions(segs)));
}

TEST_CASE("grade grande (100x80) mantem contagem e bordas") {
    const auto segs = scope::gridSegments(100, 80);
    REQUIRE(segs.size() == 182);
    REQUIRE(verticalPositions(segs).size() == 101);
    REQUIRE(horizontalPositions(segs).size() == 81);

    const auto xs = verticalPositions(segs);
    const auto ys = horizontalPositions(segs);
    REQUIRE(near(xs.front(), -1.0));
    REQUIRE(near(xs.back(), 1.0));
    REQUIRE(near(ys.front(), -1.0));
    REQUIRE(near(ys.back(), 1.0));
}

TEST_CASE("divisoes invalidas sao recusadas com invalid_argument") {
    REQUIRE_THROWS_AS(scope::gridSegments(0, 8), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::gridSegments(10, 0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::gridSegments(0, 0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::gridSegments(-1, 8), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::gridSegments(10, -3), std::invalid_argument);
}