#include "model/rc_netlist.h"
#include <cmath>
#include <stdexcept>

Circuit buildRcSineCircuit(const SineSpec &spec)
{
    if (!std::isfinite(spec.frequencyHz) || !(spec.frequencyHz > 0.0))
    {
        throw std::invalid_argument("frequencia deve ser finita e positiva");
    }
    // !(x >= 0) também pega NaN
    if (!std::isfinite(spec.amplitudeVolts) || !(spec.amplitudeVolts >= 0.0))
    {
        throw std::invalid_argument("amplitude deve ser finita e nao negativa");
    }
    if (!std::isfinite(spec.offsetVolts))
    {
        throw std::invalid_argument("offset deve ser finito");
    }

    constexpr double kResistanceOhms = 1000.0;
    constexpr double kCapacitanceFarads = 1e-6;
    constexpr int kPeriods = 12;
    constexpr int kStepsPerPeriod = 1000;

    const double period = 1.0 / spec.frequencyHz;

    Circuit circuit("RC passa-baixas, senoide");
    circuit.add(SineSource{"V1", "n1", "0", spec.offsetVolts, spec.amplitudeVolts, spec.frequencyHz});
    circuit.add(Resistor{"R1", "n1", "n2", kResistanceOhms});
    circuit.add(Capacitor{"C1", "n2", "0", kCapacitanceFarads});
    circuit.setTransient(period / kStepsPerPeriod, kPeriods * period);
    return circuit;
}