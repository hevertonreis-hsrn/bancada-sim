#pragma once

namespace scope {

// Fração da intensidade que sobra depois de elapsedSeconds, para uma meia-vida halfLifeSeconds.
// Por quadro, o fator é retainedFraction(dt, meiaVida): ao fim de uma meia-vida sobra 0,5.
// Lança std::invalid_argument se a meia-vida não for positiva ou o tempo for negativo.
double retainedFraction(double elapsedSeconds, double halfLifeSeconds);

}  // namespace scope