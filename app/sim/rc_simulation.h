#pragma once
#include <vector>
#include "model/rc_netlist.h"

class NgSpiceEngine;

// Resultado de uma simulação transiente: instantes e tensão de um nó
struct SimulatedTrace
{
    std::vector<double> time;
    std::vector<double> volts;
};

// Monta o RC com a especificação, roda no engine já carregado e devolve v(n2).
// Lança std::invalid_argument para especificação inválida e std::runtime_error para falhas do ngspice.
SimulatedTrace runRcCircuit(NgSpiceEngine &engine, const SineSpec &spec);