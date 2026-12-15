#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace schematic
{
    enum class PartKind
    {
        Resistor,
        Capacitor,
        SineSource,
        Ground
    };

    struct PinRef
    {
        std::string part;
        int pin; // 1 ou 2; a terra tem só o pino 1
    };

    class Schematic
    {
    public:
        // Lança std::invalid_argument se o nome já existir
        void addPart(const std::string &name, PartKind kind);

        // Lança std::invalid_argument se a peça não existir ou o pino não existir
        void connect(const PinRef &a, const PinRef &b);

        // Nome do nó do pino: "0" para a terra, "n1", "n2"... para os demais,
        // na ordem em que os pinos aparecem. Lança std::invalid_argument se a peça ou o pino não existir.
        std::string netOf(const PinRef &pin) const;

        std::size_t partCount() const;

    private:
        struct Part
        {
            std::string name;
            PartKind kind;
        };

        struct Wire
        {
            std::size_t a;
            std::size_t b;
        };

        static int pinCount(PartKind kind);
        std::size_t partIndex(const std::string &name) const;
        std::size_t slot(const PinRef &pin) const;

        std::vector<Part> parts_;
        std::vector<Wire> wires_;
    };
}