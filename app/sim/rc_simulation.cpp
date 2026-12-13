#include "rc_simulation.h"
#include <stdexcept>
#include <string>
#include "engine/ngspice_engine.h"
#include "model/circuit.h"

SimulatedTrace runRcCircuit()
{
    Circuit circuit("RC passa-baixas, senoide 1 kHz");
    // Senoide: offset 0 V, amplitude 2 V (pico), frequência 1 kHz
    circuit.add(SineSource{"V1", "n1", "0", 0.0, 2.0, 1000.0});
    circuit.add(Resistor{"R1", "n1", "n2", 1000.0});
    circuit.add(Capacitor{"C1", "n2", "0", 1e-6});
    circuit.setTransient(1e-6, 12e-3); // 12 períodos de 1 ms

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