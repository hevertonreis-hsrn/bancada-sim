#include "scope/resample.h"
#include <stdexcept>

namespace scope {

std::vector<double> resampleLinear(const std::vector<double>& times,
                                   const std::vector<double>& values,
                                   double t0,
                                   double t1,
                                   std::size_t count) {
    if (times.size() != values.size()) {
        throw std::invalid_argument("tempos e valores precisam ter o mesmo tamanho");
    }
    if (times.size() < 2) {
        throw std::invalid_argument("sao necessarios pelo menos 2 pontos");
    }
    for (std::size_t i = 1; i < times.size(); ++i) {
        if (!(times[i] > times[i - 1])) {
            throw std::invalid_argument("os tempos precisam ser estritamente crescentes");
        }
    }
    if (count < 2) {
        throw std::invalid_argument("sao necessarias pelo menos 2 amostras");
    }
    if (!(t1 > t0)) {
        throw std::invalid_argument("a janela precisa ter t1 maior que t0");
    }
    if (t0 < times.front() || t1 > times.back()) {
        throw std::invalid_argument("a janela esta fora dos dados");
    }

    std::vector<double> out;
    out.reserve(count);

    // 'seg' indica o intervalo [times[seg], times[seg+1]] que contém o instante atual.
    // Como os instantes da janela crescem, o índice só avança: não precisa de busca binária.
    std::size_t seg = 0;
    for (std::size_t k = 0; k < count; ++k) {
        const double t = (k == count - 1) ? t1 : t0 + (t1 - t0) * static_cast<double>(k) / (count - 1);
        while (seg + 2 < times.size() && t > times[seg + 1]) {
            ++seg;
        }

        const double ta = times[seg];
        const double tb = times[seg + 1];
        const double w = (t - ta) / (tb - ta);
        // Forma (1 - w) * a + w * b: em w = 1 devolve b exatamente, sem erro de arredondamento
        out.push_back((1.0 - w) * values[seg] + w * values[seg + 1]);
    }
    return out;
}

}  // namespace scope