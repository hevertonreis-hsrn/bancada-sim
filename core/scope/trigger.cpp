#include "scope/trigger.h"
#include <cmath>
#include <stdexcept>

namespace scope
{
    std::optional<std::size_t> findRisingTrigger(const std::vector<double> &samples,
                                                 double level,
                                                 double hysteresis,
                                                 std::size_t start)
    {
        if (std::isnan(level))
        {
            throw std::invalid_argument("nivel NaN");
        }
        // !(x >= 0) também pega NaN
        if (!(hysteresis >= 0.0))
        {
            throw std::invalid_argument("histerese negativa ou NaN");
        }

        // O gatilho só é "armado" depois que o sinal fica em nível - histerese ou abaixo.
        // Depois de armado, a primeira amostra em nível ou acima dispara.
        const double rearm = level - hysteresis;
        bool armed = false;

        for (std::size_t i = start; i < samples.size(); ++i)
        {
            const double s = samples[i];

            // Testa o disparo antes do rearme: com histerese zero, a amostra
            // que arma e a que dispara não podem ser a mesma.
            if (armed && s >= level)
            {
                return i;
            }
            if (s <= rearm)
            {
                armed = true;
            }
        }
        return std::nullopt;
    }
}