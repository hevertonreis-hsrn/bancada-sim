#include "rc_simulation.h"
#include <stdexcept>
#include <string>
#include "engine/ngspice_engine.h"
#include "model/circuit.h"

SimulatedTrace runRcCircuit(NgSpiceEngine &engine, const SineSpec &spec)
{
    Circuit circuit = buildRcSineCircuit(spec);

    const auto problems = circuit.validate();
    if (!problems.empty())
    {
        throw std::runtime_error("circuito invalido: " + problems.front());
    }

    std::string error;
    if (!engine.runNetlist(circuit.toNetlist(), error))
    {
        throw std::runtime_error("simulacao: " + error);
    }

    SimulatedTrace trace;
    trace.time = engine.vector("time");
    trace.volts = engine.vector("v(n2)");
    if (trace.time.empty() || trace.time.size() != trace.volts.size())
    {
        throw std::runtime_error("resultado vazio ou inconsistente");
    }
    return trace;
}