#include "scope/scope_math.h"
#include <algorithm>
#include <stdexcept>

namespace scope {

double voltsToDivisions(double volts, double voltsPerDiv, double offsetVolts) {
    if (voltsPerDiv <= 0.0) {
        throw std::invalid_argument("escala vertical deve ser positiva");
    }
    return (volts + offsetVolts) / voltsPerDiv;
}

double secondsToDivisions(double seconds, double secondsPerDiv) {
    if (secondsPerDiv <= 0.0) {
        throw std::invalid_argument("base de tempo deve ser positiva");
    }
    return seconds / secondsPerDiv;
}

double divisionsToNdc(double divisions, double totalDivisions) {
    if (totalDivisions <= 0.0) {
        throw std::invalid_argument("numero de divisoes deve ser positivo");
    }
    // Metade da tela, em divisões, corresponde a 1 em coordenada normalizada
    return divisions / (totalDivisions / 2.0);
}

std::optional<std::size_t> findRisingEdge(const std::vector<double>& samples,
                                          double level,
                                          std::size_t from) {
    for (std::size_t i = from + 1; i < samples.size(); ++i) {
        // Cruzamento: estava abaixo do nível na amostra anterior e está em cima agora
        if (samples[i - 1] < level && samples[i] >= level) {
            return i;
        }
    }
    return std::nullopt;
}

std::vector<MinMax> decimateMinMax(const std::vector<double>& samples, std::size_t columns) {
    if (columns == 0) {
        throw std::invalid_argument("numero de colunas deve ser positivo");
    }
    const std::size_t n = samples.size();
    const std::size_t outCount = std::min(columns, n);

    std::vector<MinMax> out;
    out.reserve(outCount);  // alocação única, em vez de crescer aos poucos

    for (std::size_t c = 0; c < outCount; ++c) {
        // Divisão proporcional: cada coluna cobre uma faixa contígua de amostras
        const std::size_t begin = c * n / outCount;
        const std::size_t end = (c + 1) * n / outCount;

        MinMax mm{samples[begin], samples[begin]};
        for (std::size_t i = begin + 1; i < end; ++i) {
            mm.min = std::min(mm.min, samples[i]);
            mm.max = std::max(mm.max, samples[i]);
        }
        out.push_back(mm);
    }
    return out;
}

}  // namespace scope