#include "scope/glow_kernel.h"
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace scope {

std::vector<double> gaussianKernel(int radius, double sigma) {
    if (radius < 0) {
        throw std::invalid_argument("o raio nao pode ser negativo");
    }
    if (!(sigma > 0.0) || !std::isfinite(sigma)) {
        throw std::invalid_argument("sigma precisa ser positivo e finito");
    }

    const std::size_t size = 2 * static_cast<std::size_t>(radius) + 1;
    std::vector<double> weights(size);

    double sum = 0.0;
    for (std::size_t i = 0; i < size; ++i) {
        const double x = static_cast<double>(i) - radius;
        weights[i] = std::exp(-(x * x) / (2.0 * sigma * sigma));
        sum += weights[i];
    }
    // Normaliza: a soma dos pesos é 1, então o brilho total não muda com o desfoque
    for (double& w : weights) {
        w /= sum;
    }
    return weights;
}

}  // namespace scope