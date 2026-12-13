#pragma once
#include "model/circuit.h"

struct SineSpec
{
    double frequencyHz;
    double amplitudeVolts;
    double offsetVolts = 0.0;
};

// Circuito RC: senoide V1 -> R1 (1 kΩ) -> C1 (1 µF) -> terra.
// Simulação de 12 períodos, com passo de 1/1000 do período.
// Lança std::invalid_argument se a frequência não for finita e positiva,
// se a amplitude for negativa ou não finita, ou se o offset não for finito.
Circuit buildRcSineCircuit(const SineSpec &spec);