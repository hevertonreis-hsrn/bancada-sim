#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>
#include "scope/trace_geometry.h"

namespace {

constexpr double kTol = 1e-9;

bool near(double a, double b) {
    return std::fabs(a - b) < kTol;
}

// Área de um triângulo pela fórmula do determinante (shoelace)
double triangleArea(const scope::Point& a, const scope::Point& b, const scope::Point& c) {
    return std::fabs((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)) / 2.0;
}

std::vector<scope::Column> sampleColumns() {
    return {
        {-0.5, -0.2, 0.4},   // coluna comum
        {-0.4, 0.1, 0.3},    // coluna comum, subindo
        {-0.3, 0.0, 0.0},    // coluna plana: minimo igual ao maximo
    };
}

}  // namespace

TEST_CASE("cada coluna vira dois triangulos, ou seja, 6 vertices") {
    const auto cols = sampleColumns();
    const auto pts = scope::columnTriangles(cols, 0.01);
    REQUIRE(pts.size() == cols.size() * 6);
}

TEST_CASE("entrada vazia gera saida vazia") {
    REQUIRE(scope::columnTriangles({}, 0.01).empty());
}

TEST_CASE("a largura de cada coluna e exatamente 2 * meia largura") {
    const double h = 0.01;
    const auto cols = sampleColumns();
    const auto pts = scope::columnTriangles(cols, h);

    for (std::size_t c = 0; c < cols.size(); ++c) {
        CAPTURE(c);
        double minX = 1e9, maxX = -1e9;
        for (std::size_t k = 0; k < 6; ++k) {
            minX = std::min(minX, pts[c * 6 + k].x);
            maxX = std::max(maxX, pts[c * 6 + k].x);
        }
        REQUIRE(near(minX, cols[c].x - h));
        REQUIRE(near(maxX, cols[c].x + h));
    }
}

TEST_CASE("a altura da coluna se estende meia largura acima e abaixo") {
    const double h = 0.01;
    const auto cols = sampleColumns();
    const auto pts = scope::columnTriangles(cols, h);

    for (std::size_t c = 0; c < cols.size(); ++c) {
        CAPTURE(c);
        double minY = 1e9, maxY = -1e9;
        for (std::size_t k = 0; k < 6; ++k) {
            minY = std::min(minY, pts[c * 6 + k].y);
            maxY = std::max(maxY, pts[c * 6 + k].y);
        }
        REQUIRE(near(minY, cols[c].yMin - h));
        REQUIRE(near(maxY, cols[c].yMax + h));
    }
}

TEST_CASE("coluna plana (min igual a max) mantem altura, sem buraco no traco") {
    const double h = 0.01;
    const auto pts = scope::columnTriangles({{0.0, 0.25, 0.25}}, h);

    double minY = 1e9, maxY = -1e9;
    for (const auto& p : pts) {
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }
    REQUIRE(near(maxY - minY, 2.0 * h));
}

TEST_CASE("a area dos dois triangulos soma o retangulo esperado") {
    const double h = 0.01;
    const auto cols = sampleColumns();
    const auto pts = scope::columnTriangles(cols, h);

    for (std::size_t c = 0; c < cols.size(); ++c) {
        CAPTURE(c);
        const std::size_t b = c * 6;
        const double area =
            triangleArea(pts[b], pts[b + 1], pts[b + 2]) +
            triangleArea(pts[b + 3], pts[b + 4], pts[b + 5]);
        const double expected = (2.0 * h) * (cols[c].yMax - cols[c].yMin + 2.0 * h);
        REQUIRE(near(area, expected));
    }
}

TEST_CASE("meia largura zero ou negativa e recusada") {
    const auto cols = sampleColumns();
    REQUIRE_THROWS_AS(scope::columnTriangles(cols, 0.0), std::invalid_argument);
    REQUIRE_THROWS_AS(scope::columnTriangles(cols, -0.01), std::invalid_argument);
}

TEST_CASE("coluna com yMin maior que yMax e recusada") {
    REQUIRE_THROWS_AS(scope::columnTriangles({{0.0, 0.5, -0.5}}, 0.01), std::invalid_argument);
}

TEST_CASE("1600 colunas geram 9600 vertices, todos finitos") {
    std::vector<scope::Column> cols;
    cols.reserve(1600);
    for (int i = 0; i < 1600; ++i) {
        cols.push_back({-1.0 + 2.0 * i / 1600.0, -0.5, 0.5});
    }
    const auto pts = scope::columnTriangles(cols, 0.002);
    REQUIRE(pts.size() == 9600);
    for (const auto& p : pts) {
        REQUIRE(std::isfinite(p.x));
        REQUIRE(std::isfinite(p.y));
    }
}