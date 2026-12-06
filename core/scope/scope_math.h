#pragma once
#include <cstddef>
#include <optional>
#include <vector>

namespace scope {

// Tensão em divisões verticais. O deslocamento soma antes da escala.
double voltsToDivisions(double volts, double voltsPerDiv, double offsetVolts);

// Tempo em divisões horizontais.
double secondsToDivisions(double seconds, double secondsPerDiv);

// Divisões para coordenada normalizada (-1 a 1), o formato do OpenGL.
double divisionsToNdc(double divisions, double totalDivisions);

// Índice da primeira amostra em que o sinal cruza o nível de baixo para cima,
// a partir de 'from'. Devolve vazio se não houver cruzamento.
std::optional<std::size_t> findRisingEdge(const std::vector<double>& samples,
                                          double level,
                                          std::size_t from = 0);

struct MinMax {
    double min;
    double max;
};

// Reduz as amostras a no máximo 'columns' faixas, cada uma com mínimo e máximo.
std::vector<MinMax> decimateMinMax(const std::vector<double>& samples, std::size_t columns);

}  // namespace scope