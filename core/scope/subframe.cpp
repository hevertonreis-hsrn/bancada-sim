#include "scope/subframe.h"
#include <cmath>
#include <stdexcept>

namespace scope {

std::vector<double> subframePhases(double fromPhase, double toPhase, int subframes) {
    if (subframes < 1) {
        throw std::invalid_argument("o numero de subquadros precisa ser pelo menos 1");
    }
    if (!std::isfinite(fromPhase) || !std::isfinite(toPhase)) {
        throw std::invalid_argument("as fases precisam ser finitas");
    }

    std::vector<double> phases;
    phases.reserve(static_cast<std::size_t>(subframes));

    const double span = toPhase - fromPhase;
    for (int k = 1; k <= subframes; ++k) {
        phases.push_back(fromPhase + span * k / subframes);
    }
    // Evita erro de arredondamento no último passo: ele tem que cair exatamente em toPhase
    phases.back() = toPhase;
    return phases;
}

double subframeIntensity(double frameIntensity, int subframes) {
    if (subframes < 1) {
        throw std::invalid_argument("o numero de subquadros precisa ser pelo menos 1");
    }
    if (!std::isfinite(frameIntensity) || !(frameIntensity >= 0.0)) {
        throw std::invalid_argument("a intensidade precisa ser finita e nao negativa");
    }
    return frameIntensity / subframes;
}

}  // namespace scope