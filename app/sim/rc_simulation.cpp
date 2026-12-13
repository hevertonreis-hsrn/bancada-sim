#include "rc_simulation.h"
#include <stdexcept>
#include <string>
#include "engine/ngspice_engine.h"
#include "model/circuit.h"

SimulatedTrace runRcCircuit()
{
    Circuit circuit("RC passa-baixas");
    circuit.add(VoltageSource{"V1", "n1", "0", 5.0});
    circuit.add(Resistor{"R1", "n1", "n2", 1000.0});
    circuit.add(Capacitor{"C1", "n2", "0", 1e-6});
    circuit.setTransient(1e-6, 5e-3); // passo de 1 µs até 5 ms (5 constantes de tempo)

    const auto problems = circuit.validate();
    if (!problems.empty())
    {
        throw std::runtime_error("circuito invalido: " + problems.front());
    }

    // Uma instância por processo: o ngspice mantém estado global
    NgSpiceEngine engine;
    std::string error;
    if (!engine.load(kNgspiceLibrary, error))
    {
        throw std::runtime_error("ngspice: " + error);
    }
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