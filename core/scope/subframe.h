#pragma once
#include <vector>

namespace scope {

// Fases intermediárias entre fromPhase e toPhase, em 'subframes' passos iguais.
// O último elemento é exatamente toPhase.
// Lança std::invalid_argument se subframes < 1 ou alguma fase não for finita.
std::vector<double> subframePhases(double fromPhase, double toPhase, int subframes);

// Parte da intensidade do quadro que cabe a cada subquadro (divisão igual).
// Lança std::invalid_argument se subframes < 1 ou a intensidade não for finita e não negativa.
double subframeIntensity(double frameIntensity, int subframes);

}  // namespace scope