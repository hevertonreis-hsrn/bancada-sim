#pragma once
#include <vector>

// Resultado de uma simulação transiente: instantes e tensão de um nó
struct SimulatedTrace
{
    std::vector<double> time;
    std::vector<double> volts;
};

// Roda o RC (V1 = 5 V, R1 = 1 kΩ, C1 = 1 µF) no ngspice e devolve v(n2).
// Lança std::runtime_error se a biblioteca não carregar, o circuito for inválido ou a simulação falhar.
SimulatedTrace runRcCircuit();