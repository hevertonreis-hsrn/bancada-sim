#include "schematic.h"
#include <map>
#include <numeric>
#include <stdexcept>

namespace schematic
{
    namespace
    {
        std::size_t findRoot(std::vector<std::size_t> &parent, std::size_t x)
        {
            while (parent[x] != x)
            {
                parent[x] = parent[parent[x]]; // compressão de caminho
                x = parent[x];
            }
            return x;
        }
    }

    void Schematic::addPart(const std::string &name, PartKind kind)
    {
        for (const auto &p : parts_)
        {
            if (p.name == name)
            {
                throw std::invalid_argument("peca repetida: " + name);
            }
        }
        parts_.push_back({name, kind});
    }

    void Schematic::connect(const PinRef &a, const PinRef &b)
    {
        wires_.push_back({slot(a), slot(b)});
    }

    std::size_t Schematic::partCount() const
    {
        return parts_.size();
    }

    int Schematic::pinCount(PartKind kind)
    {
        return kind == PartKind::Ground ? 1 : 2;
    }

    std::size_t Schematic::partIndex(const std::string &name) const
    {
        for (std::size_t i = 0; i < parts_.size(); ++i)
        {
            if (parts_[i].name == name)
            {
                return i;
            }
        }
        throw std::invalid_argument("peca desconhecida: " + name);
    }

    // Cada peça tem dois slots no vetor de união-busca, mesmo a terra (o segundo fica sem uso)
    std::size_t Schematic::slot(const PinRef &pin) const
    {
        const std::size_t i = partIndex(pin.part);
        if (pin.pin < 1 || pin.pin > pinCount(parts_[i].kind))
        {
            throw std::invalid_argument("pino invalido em " + pin.part);
        }
        return 2 * i + static_cast<std::size_t>(pin.pin - 1);
    }

    std::string Schematic::netOf(const PinRef &target) const
    {
        const std::size_t n = 2 * parts_.size();
        std::vector<std::size_t> parent(n);
        std::iota(parent.begin(), parent.end(), 0);

        // Cada fio une os dois pinos
        for (const auto &w : wires_)
        {
            const std::size_t ra = findRoot(parent, w.a);
            const std::size_t rb = findRoot(parent, w.b);
            if (ra != rb)
            {
                parent[rb] = ra;
            }
        }

        // Um grupo é terra se contém algum pino de terra
        std::vector<bool> grounded(n, false);
        for (std::size_t i = 0; i < parts_.size(); ++i)
        {
            if (parts_[i].kind == PartKind::Ground)
            {
                grounded[findRoot(parent, 2 * i)] = true;
            }
        }

        // Numera os grupos na ordem dos pinos
        std::map<std::size_t, std::string> names;
        int next = 1;
        for (std::size_t i = 0; i < parts_.size(); ++i)
        {
            for (int k = 0; k < pinCount(parts_[i].kind); ++k)
            {
                const std::size_t root = findRoot(parent, 2 * i + static_cast<std::size_t>(k));
                if (names.count(root) == 0)
                {
                    names[root] = grounded[root] ? "0" : "n" + std::to_string(next++);
                }
            }
        }

        return names.at(findRoot(parent, slot(target)));
    }
}