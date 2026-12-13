#include "scope/phosphor.h"
#include <cmath>
#include <stdexcept>

namespace scope {

double retainedFraction(double elapsedSeconds, double halfLifeSeconds) {
    // !(x > 0) e !(x >= 0) também recusam NaN
    if (!(halfLifeSeconds > 0.0)) {
        throw std::invalid_argument("a meia-vida precisa ser positiva");
    }
    if (!(elapsedSeconds >= 0.0)) {
        throw std::invalid_argument("o tempo decorrido nao pode ser negativo");
    }
    return std::pow(0.5, elapsedSeconds / halfLifeSeconds);
}

}  // namespace scope