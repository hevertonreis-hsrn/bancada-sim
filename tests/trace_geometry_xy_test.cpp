#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>
#include "scope/trace_geometry_xy.h"

namespace
{
    const double kNaN = std::numeric_limits<double>::quiet_NaN();

    double minX(const std::vector<scope::Point> &p)
    {
        double m = p.front().x;
        for (const auto &q : p)
            m = q.x < m ? q.x : m;
        return m;
    }

    double maxX(const std::vector<scope::Point> &p)
    {
        double m = p.front().x;
        for (const auto &q : p)
            m = q.x > m ? q.x : m;
        return m;
    }

    double minY(const std::vector<scope::Point> &p)
    {
        double m = p.front().y;
        for (const auto &q : p)
            m = q.y < m ? q.y : m;
        return m;
    }

    double maxY(const std::vector<scope::Point> &p)
    {
        double m = p.front().y;
        for (const auto &q : p)
            m = q.y > m ? q.y : m;
        return m;
    }
}

TEST_CASE("espessura horizontal usa a meia-largura em x")
{
    const auto p = scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, 0.1, 0.2);
    REQUIRE(p.size() == 6);
    CHECK(std::fabs(minX(p) + 0.1) < 1e-12);
    CHECK(std::fabs(maxX(p) - 0.1) < 1e-12);
}

TEST_CASE("extensao vertical usa a meia-altura em y")
{
    const auto p = scope::columnTrianglesXY({{0.0, 0.5, 0.5}}, 0.01, 0.2);
    REQUIRE(p.size() == 6);
    CHECK(std::fabs(minY(p) - 0.3) < 1e-12);
    CHECK(std::fabs(maxY(p) - 0.7) < 1e-12);
}

TEST_CASE("x e y sao independentes")
{
    const auto p = scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, 0.01, 0.3);
    REQUIRE(p.size() == 6);
    CHECK(std::fabs(minX(p) + 0.01) < 1e-12);
    CHECK(std::fabs(maxX(p) - 0.01) < 1e-12);
    CHECK(std::fabs(minY(p) + 0.3) < 1e-12);
    CHECK(std::fabs(maxY(p) - 0.3) < 1e-12);
}

TEST_CASE("seis vertices por coluna")
{
    const auto p = scope::columnTrianglesXY({{0.0, 0.0, 0.1}, {0.5, 0.2, 0.3}, {1.0, -0.1, 0.0}},
                                            0.01, 0.01);
    CHECK(p.size() == 18);
}

TEST_CASE("colunas vazias devolvem lista vazia")
{
    CHECK(scope::columnTrianglesXY({}, 0.1, 0.1).empty());
}

TEST_CASE("cada coluna fica na sua posicao em x")
{
    const auto p = scope::columnTrianglesXY({{-0.5, 0.0, 0.0}, {0.5, 0.0, 0.0}}, 0.01, 0.01);
    REQUIRE(p.size() == 12);
    const std::vector<scope::Point> first(p.begin(), p.begin() + 6);
    const std::vector<scope::Point> second(p.begin() + 6, p.end());
    CHECK(std::fabs(minX(first) + 0.51) < 1e-12);
    CHECK(std::fabs(minX(second) - 0.49) < 1e-12);
}

TEST_CASE("coluna com yMin igual a yMax e valida")
{
    const auto p = scope::columnTrianglesXY({{0.0, 0.4, 0.4}}, 0.01, 0.1);
    REQUIRE(p.size() == 6);
    CHECK(std::fabs(maxY(p) - minY(p) - 0.2) < 1e-12);
}

TEST_CASE("meia-largura em x nao positiva ou NaN lanca excecao")
{
    CHECK_THROWS_AS(scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, 0.0, 0.1), std::invalid_argument);
    CHECK_THROWS_AS(scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, -0.1, 0.1), std::invalid_argument);
    CHECK_THROWS_AS(scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, kNaN, 0.1), std::invalid_argument);
}

TEST_CASE("meia-largura em y nao positiva ou NaN lanca excecao")
{
    CHECK_THROWS_AS(scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, 0.1, 0.0), std::invalid_argument);
    CHECK_THROWS_AS(scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, 0.1, -0.1), std::invalid_argument);
    CHECK_THROWS_AS(scope::columnTrianglesXY({{0.0, 0.0, 0.0}}, 0.1, kNaN), std::invalid_argument);
}

TEST_CASE("yMin maior que yMax lanca excecao")
{
    CHECK_THROWS_AS(scope::columnTrianglesXY({{0.0, 1.0, 0.0}}, 0.1, 0.1), std::invalid_argument);
}