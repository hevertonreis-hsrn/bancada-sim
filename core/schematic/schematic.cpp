#include "schematic.h"
#include <algorithm>
#include <cstddef>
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

    int Schematic::pinCount(PartKind kind)
    {
        return (kind == PartKind::Ground || kind == PartKind::Junction) ? 1 : 2;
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

    void Schematic::addPart(const std::string &name, PartKind kind, GridPoint at,
                            Orientation orientation, bool mirrored)
    {
        for (const auto &p : parts_)
        {
            if (p.name == name)
            {
                throw std::invalid_argument("peca repetida: " + name);
            }
        }
        parts_.push_back({name, kind, at, orientation, mirrored});
    }

    void Schematic::removePart(const std::string &name)
    {
        const std::size_t i = partIndex(name);
        parts_.erase(parts_.begin() + static_cast<std::ptrdiff_t>(i));
        wires_.erase(std::remove_if(wires_.begin(), wires_.end(),
                                    [&name](const WireRef &w)
                                    { return w.a.part == name || w.b.part == name; }),
                     wires_.end());
    }

    void Schematic::setPlacement(const std::string &name, GridPoint at,
                                 Orientation orientation, bool mirrored)
    {
        Part &p = parts_[partIndex(name)];
        p.at = at;
        p.orientation = orientation;
        p.mirrored = mirrored;
    }

    void Schematic::connect(const PinRef &a, const PinRef &b)
    {
        (void)slot(a); // valida peça e pino
        (void)slot(b);
        wires_.push_back({a, b});
    }

    void Schematic::removeWire(std::size_t index)
    {
        if (index >= wires_.size())
        {
            throw std::out_of_range("fio inexistente");
        }
        wires_.erase(wires_.begin() + static_cast<std::ptrdiff_t>(index));
    }

    Point2 Schematic::pinPosition(const PinRef &pin) const
    {
        (void)slot(pin); // valida peça e pino
        const Part &p = parts_[partIndex(pin.part)];
        const Symbol s = transformed(symbolFor(p.kind), p.orientation, p.mirrored);
        const PinDef &def = s.pins[static_cast<std::size_t>(pin.pin - 1)];
        return {p.at.x + def.position.x, p.at.y + def.position.y};
    }

    std::size_t Schematic::partCount() const
    {
        return parts_.size();
    }

    std::vector<Schematic::PartInfo> Schematic::parts() const
    {
        std::vector<PartInfo> out;
        out.reserve(parts_.size());
        for (const auto &p : parts_)
        {
            out.push_back({p.name, p.kind, p.at, p.orientation, p.mirrored});
        }
        return out;
    }

    std::size_t Schematic::wireCount() const
    {
        return wires_.size();
    }

    const std::vector<WireRef> &Schematic::wires() const
    {
        return wires_;
    }

    std::string Schematic::netOf(const PinRef &target) const
    {
        const std::size_t n = 2 * parts_.size();
        std::vector<std::size_t> parent(n);
        std::iota(parent.begin(), parent.end(), 0);

        // Cada fio une os dois pinos
        for (const auto &w : wires_)
        {
            const std::size_t ra = findRoot(parent, slot(w.a));
            const std::size_t rb = findRoot(parent, slot(w.b));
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

    std::vector<Point2> routeOrthogonal(Point2 from, Point2 to)
    {
        if (from.x == to.x || from.y == to.y)
        {
            return {from, to};
        }
        return {from, {to.x, from.y}, to};
    }
}