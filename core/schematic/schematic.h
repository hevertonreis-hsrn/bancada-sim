#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "schematic/symbol.h"

namespace schematic
{
    struct PinRef
    {
        std::string part;
        int pin; // 1 ou 2; a terra tem só o pino 1
    };

    struct GridPoint
    {
        int x;
        int y;
    };

    struct WireRef
    {
        PinRef a;
        PinRef b;
    };

    class Schematic
    {
    public:
        // Dados de uma peça, para leitura pela interface
        struct PartInfo
        {
            std::string name;
            PartKind kind;
            GridPoint at;
            Orientation orientation;
            bool mirrored;
        };

        // Lança std::invalid_argument se o nome já existir
        void addPart(const std::string &name, PartKind kind, GridPoint at = {0, 0},
                     Orientation orientation = Orientation::R0, bool mirrored = false);

        // Remove a peça e todos os fios ligados a ela. Lança std::invalid_argument se não existir.
        void removePart(const std::string &name);

        // Move e reorienta a peça; os pinos acompanham. Lança std::invalid_argument se não existir.
        void setPlacement(const std::string &name, GridPoint at, Orientation orientation, bool mirrored);

        // Lança std::invalid_argument se a peça ou o pino não existirem
        void connect(const PinRef &a, const PinRef &b);

        // Lança std::out_of_range se o índice não existir
        void removeWire(std::size_t index);

        // Nome do nó do pino: "0" para a terra, "n1", "n2"... para os demais.
        // Lança std::invalid_argument se a peça ou o pino não existirem.
        std::string netOf(const PinRef &pin) const;

        // Posição do pino no plano da grade, depois de espelho e rotação.
        // Lança std::invalid_argument se a peça ou o pino não existirem.
        Point2 pinPosition(const PinRef &pin) const;

        // Todas as peças, na ordem em que foram adicionadas
        std::vector<PartInfo> parts() const;

        std::size_t partCount() const;
        std::size_t wireCount() const;
        const std::vector<WireRef> &wires() const;

    private:
        struct Part
        {
            std::string name;
            PartKind kind;
            GridPoint at;
            Orientation orientation;
            bool mirrored;
        };

        static int pinCount(PartKind kind);
        std::size_t partIndex(const std::string &name) const;
        std::size_t slot(const PinRef &pin) const;

        std::vector<Part> parts_;
        std::vector<WireRef> wires_;
    };

    // Caminho ortogonal entre dois pontos: reto se estiverem alinhados, senão com uma dobra
    // (primeiro horizontal, depois vertical). Devolve pelo menos os dois pontos.
    std::vector<Point2> routeOrthogonal(Point2 from, Point2 to);
}