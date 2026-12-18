#include "schematic_canvas.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>
#include "schematic/symbol.h"

namespace
{
    using schematic::GridPoint;
    using schematic::Orientation;
    using schematic::Point2;

    constexpr float kCell = 20.0f;             // pixels por célula da grade
    constexpr double kHitMarginCells = 0.4;    // margem de acerto em torno da peça
    constexpr float kOutlineWidth = 4.0f;      // contorno dos símbolos
    constexpr float kWireWidth = 4.0f;         // fios comuns
    constexpr float kWireSelectedWidth = 6.0f; // fio selecionado
    constexpr float kPinHitPx = 10.0f;         // raio de acerto do terminal
    constexpr float kWireHitPx = 5.0f;         // distância máxima do clique até o fio
    constexpr float kDragThresholdPx = 4.0f;   // além disso, o gesto vira arrasto
    constexpr float kPinDotRadius = 3.0f;

    ImU32 toU32(const ImVec4 &c)
    {
        return ImGui::ColorConvertFloat4ToU32(c);
    }

    bool samePin(const schematic::PinRef &a, const schematic::PinRef &b)
    {
        return a.part == b.part && a.pin == b.pin;
    }

    bool atGrid(Point2 p, GridPoint g)
    {
        return p.x == static_cast<double>(g.x) && p.y == static_cast<double>(g.y);
    }

    const char *prefixOf(schematic::PartKind kind)
    {
        switch (kind)
        {
        case schematic::PartKind::Resistor:
            return "R";
        case schematic::PartKind::Capacitor:
            return "C";
        case schematic::PartKind::SineSource:
            return "V";
        case schematic::PartKind::Ground:
            return "G";
        case schematic::PartKind::Junction:
            return "J";
        }
        return "X";
    }

    Orientation nextOrientation(Orientation o)
    {
        return static_cast<Orientation>((static_cast<int>(o) + 1) % 4);
    }

    struct Bounds
    {
        double minX;
        double minY;
        double maxX;
        double maxY;
    };

    // Ponto do símbolo somado à posição da peça
    Point2 worldOf(const schematic::Schematic::PartInfo &info, Point2 p)
    {
        return {info.at.x + p.x, info.at.y + p.y};
    }

    // Retângulo que envolve a peça, em células; inclui o raio dos círculos e os terminais
    Bounds boundsOf(const schematic::Schematic::PartInfo &info)
    {
        const auto s = schematic::transformed(schematic::symbolFor(info.kind), info.orientation, info.mirrored);
        Bounds b{1e9, 1e9, -1e9, -1e9};
        auto grow = [&b](Point2 p)
        {
            b.minX = std::min(b.minX, p.x);
            b.minY = std::min(b.minY, p.y);
            b.maxX = std::max(b.maxX, p.x);
            b.maxY = std::max(b.maxY, p.y);
        };
        for (const auto &shape : s.shapes)
        {
            for (const auto &p : shape.points)
            {
                const Point2 w = worldOf(info, p);
                if (shape.kind == schematic::ShapeKind::Circle)
                {
                    grow({w.x - shape.radius, w.y - shape.radius});
                    grow({w.x + shape.radius, w.y + shape.radius});
                }
                else
                {
                    grow(w);
                }
            }
        }
        for (const auto &pin : s.pins)
        {
            grow(worldOf(info, pin.position));
        }
        return b;
    }

    // Distância, em pixels, do ponto p ao segmento ab
    float distToSegment(ImVec2 p, ImVec2 a, ImVec2 b)
    {
        const float vx = b.x - a.x;
        const float vy = b.y - a.y;
        const float len2 = vx * vx + vy * vy;
        float t = len2 > 0.0f ? ((p.x - a.x) * vx + (p.y - a.y) * vy) / len2 : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        const float cx = a.x + t * vx - p.x;
        const float cy = a.y + t * vy - p.y;
        return std::sqrt(cx * cx + cy * cy);
    }

    // Desenha um símbolo com a posição dele no plano da grade
    void drawSymbol(ImDrawList *dl, const schematic::Symbol &s, Point2 at,
                    ImVec2 center, ImU32 outline, ImU32 fill)
    {
        auto screen = [&](Point2 p)
        {
            const double wx = at.x + p.x;
            const double wy = at.y + p.y;
            return ImVec2(center.x + static_cast<float>(wx) * kCell,
                          center.y - static_cast<float>(wy) * kCell);
        };

        for (const auto &shape : s.shapes)
        {
            if (shape.kind == schematic::ShapeKind::Circle)
            {
                const ImVec2 c = screen(shape.points[0]);
                const float r = static_cast<float>(shape.radius) * kCell;
                if (shape.filled)
                {
                    dl->AddCircleFilled(c, r, fill, 32);
                }
                dl->AddCircle(c, r, outline, 32, kOutlineWidth);
                continue;
            }

            std::vector<ImVec2> pts;
            pts.reserve(shape.points.size());
            for (const auto &p : shape.points)
            {
                pts.push_back(screen(p));
            }
            const int n = static_cast<int>(pts.size());

            if (shape.kind == schematic::ShapeKind::Polygon)
            {
                // Os polígonos do símbolo são convexos; polígonos côncavos exigiriam outra rotina
                if (shape.filled)
                {
                    dl->AddConvexPolyFilled(pts.data(), n, fill);
                }
                dl->AddPolyline(pts.data(), n, outline, ImDrawFlags_Closed, kOutlineWidth);
            }
            else
            {
                dl->AddPolyline(pts.data(), n, outline, ImDrawFlags_None, kOutlineWidth);
            }
        }

        for (const auto &pin : s.pins)
        {
            dl->AddCircleFilled(screen(pin.position), kPinDotRadius, outline);
        }
    }
}

SchematicCanvas::SchematicCanvas()
{
    // Circuito RC do exemplo, com fios ortogonais
    model_.addPart("V1", schematic::PartKind::SineSource, {-6, 0});
    model_.addPart("R1", schematic::PartKind::Resistor, {0, 3});
    model_.addPart("C1", schematic::PartKind::Capacitor, {4, 0});
    model_.addPart("G1", schematic::PartKind::Ground, {4, -3});
    model_.connect({"V1", 1}, {"R1", 1});
    model_.connect({"R1", 2}, {"C1", 1});
    model_.connect({"V1", 2}, {"G1", 1});
    model_.connect({"C1", 2}, {"G1", 1});
}

void SchematicCanvas::beginPlacement(schematic::PartKind kind)
{
    cancelWiring();
    placingKind_ = kind;
    placingOrientation_ = Orientation::R0;
    placingMirrored_ = false;
    mode_ = Mode::Placing;
    selectedPart_.reset();
    selectedWire_.reset();
}

void SchematicCanvas::draw(const Theme &theme)
{
    origin_ = ImGui::GetCursorScreenPos();
    size_ = ImGui::GetContentRegionAvail();
    center_ = ImVec2(origin_.x + size_.x * 0.5f, origin_.y + size_.y * 0.5f);

    // Botão invisível captura o mouse sobre toda a área do canvas
    ImGui::InvisibleButton("##canvas", size_);
    hovered_ = ImGui::IsItemHovered();

    handleKeys();
    handlePointer();

    drawGrid(theme);
    drawWires(theme);
    drawParts(theme);
    drawPinHover(theme);
    drawGhost(theme);
    drawWirePreview(theme);
    drawSelection(theme);

    handleContextMenu();
}

ImVec2 SchematicCanvas::toScreen(Point2 p) const
{
    return ImVec2(center_.x + static_cast<float>(p.x) * kCell,
                  center_.y - static_cast<float>(p.y) * kCell);
}

ImVec2 SchematicCanvas::toWorld(ImVec2 screen) const
{
    return ImVec2((screen.x - center_.x) / kCell, -(screen.y - center_.y) / kCell);
}

GridPoint SchematicCanvas::snapToGrid(ImVec2 screen) const
{
    const ImVec2 w = toWorld(screen);
    return {static_cast<int>(std::lround(w.x)), static_cast<int>(std::lround(w.y))};
}

std::optional<std::string> SchematicCanvas::partAt(ImVec2 screen) const
{
    const ImVec2 w = toWorld(screen);
    for (const auto &info : model_.parts())
    {
        const Bounds b = boundsOf(info);
        if (w.x >= b.minX - kHitMarginCells && w.x <= b.maxX + kHitMarginCells &&
            w.y >= b.minY - kHitMarginCells && w.y <= b.maxY + kHitMarginCells)
        {
            return info.name;
        }
    }
    return std::nullopt;
}

// Pino i da lista do símbolo corresponde ao pino i+1 no modelo
std::optional<schematic::PinRef> SchematicCanvas::pinAt(ImVec2 screen) const
{
    for (const auto &info : model_.parts())
    {
        const auto s = schematic::transformed(schematic::symbolFor(info.kind), info.orientation, info.mirrored);
        for (std::size_t i = 0; i < s.pins.size(); ++i)
        {
            const schematic::PinRef ref{info.name, static_cast<int>(i) + 1};
            const ImVec2 p = toScreen(model_.pinPosition(ref));
            const float dx = p.x - screen.x;
            const float dy = p.y - screen.y;
            if (dx * dx + dy * dy <= kPinHitPx * kPinHitPx)
            {
                return ref;
            }
        }
    }
    return std::nullopt;
}

std::optional<std::size_t> SchematicCanvas::wireAt(ImVec2 screen) const
{
    const auto &wires = model_.wires();
    for (std::size_t i = 0; i < wires.size(); ++i)
    {
        const auto route = schematic::routeOrthogonal(model_.pinPosition(wires[i].a),
                                                      model_.pinPosition(wires[i].b));
        for (std::size_t k = 0; k + 1 < route.size(); ++k)
        {
            if (distToSegment(screen, toScreen(route[k]), toScreen(route[k + 1])) <= kWireHitPx)
            {
                return i;
            }
        }
    }
    return std::nullopt;
}

schematic::Schematic::PartInfo SchematicCanvas::findPart(const std::string &name) const
{
    for (const auto &info : model_.parts())
    {
        if (info.name == name)
        {
            return info;
        }
    }
    throw std::logic_error("peca ausente no canvas: " + name);
}

std::string SchematicCanvas::nextName(schematic::PartKind kind)
{
    return std::string(prefixOf(kind)) + std::to_string(nextIndex_[static_cast<int>(kind)]++);
}

// Nó livre: um ponto da grade onde fios se encontram ou terminam
schematic::PinRef SchematicCanvas::addJunction(GridPoint at)
{
    const std::string name = nextName(schematic::PartKind::Junction);
    model_.addPart(name, schematic::PartKind::Junction, at);
    return {name, 1};
}

// Remove junções que ficaram sem nenhum fio ligado a elas
void SchematicCanvas::pruneJunctions()
{
    const auto parts = model_.parts(); // cópia: removePart altera a lista original
    for (const auto &info : parts)
    {
        if (info.kind != schematic::PartKind::Junction)
        {
            continue;
        }
        const auto &wires = model_.wires();
        const bool used = std::any_of(wires.begin(), wires.end(),
                                      [&info](const schematic::WireRef &w)
                                      { return w.a.part == info.name || w.b.part == info.name; });
        if (!used)
        {
            model_.removePart(info.name);
            if (selectedPart_ && *selectedPart_ == info.name)
            {
                selectedPart_.reset();
            }
        }
    }
}

// Liga os terminais da peça aos nós livres que estão exatamente sobre eles
void SchematicCanvas::snapPartToJunctions(const std::string &name)
{
    const auto info = findPart(name);
    const auto s = schematic::transformed(schematic::symbolFor(info.kind), info.orientation, info.mirrored);
    const auto parts = model_.parts(); // cópia: não depende da lista durante o laço
    for (std::size_t i = 0; i < s.pins.size(); ++i)
    {
        const schematic::PinRef pin{name, static_cast<int>(i) + 1};
        const Point2 at = model_.pinPosition(pin);
        for (const auto &other : parts)
        {
            if (other.kind != schematic::PartKind::Junction || other.name == name)
            {
                continue;
            }
            const schematic::PinRef node{other.name, 1};
            if (atGrid(at, other.at) && !isConnected(pin, node))
            {
                model_.connect(pin, node);
            }
        }
    }
}

bool SchematicCanvas::isConnected(const schematic::PinRef &a, const schematic::PinRef &b) const
{
    for (const auto &w : model_.wires())
    {
        if ((samePin(w.a, a) && samePin(w.b, b)) || (samePin(w.a, b) && samePin(w.b, a)))
        {
            return true;
        }
    }
    return false;
}

void SchematicCanvas::rotatePart(const std::string &name)
{
    const auto info = findPart(name);
    model_.setPlacement(name, info.at, nextOrientation(info.orientation), info.mirrored);
}

void SchematicCanvas::mirrorPart(const std::string &name)
{
    const auto info = findPart(name);
    model_.setPlacement(name, info.at, info.orientation, !info.mirrored);
}

void SchematicCanvas::deletePart(const std::string &name)
{
    model_.removePart(name);
    if (selectedPart_ && *selectedPart_ == name)
    {
        selectedPart_.reset();
    }
    if (mode_ == Mode::Dragging && dragging_ == name)
    {
        mode_ = Mode::Idle;
    }
    pruneJunctions();
}

void SchematicCanvas::cancelWiring()
{
    mode_ = Mode::Idle;
    wireHeld_ = false;
    wireDragged_ = false;
}

void SchematicCanvas::handleKeys()
{
    // Esc cancela qualquer modo em curso e limpa a seleção
    if (ImGui::IsKeyPressed(ImGuiKey_Escape))
    {
        cancelWiring();
        selectedPart_.reset();
        selectedWire_.reset();
        return;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_R))
    {
        if (mode_ == Mode::Placing)
        {
            placingOrientation_ = nextOrientation(placingOrientation_);
        }
        else if (selectedPart_)
        {
            rotatePart(*selectedPart_);
        }
    }

    if (ImGui::IsKeyPressed(ImGuiKey_M))
    {
        if (mode_ == Mode::Placing)
        {
            placingMirrored_ = !placingMirrored_;
        }
        else if (selectedPart_)
        {
            mirrorPart(*selectedPart_);
        }
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Delete))
    {
        if (selectedPart_)
        {
            deletePart(*selectedPart_);
        }
        else if (selectedWire_)
        {
            model_.removeWire(*selectedWire_);
            selectedWire_.reset();
            pruneJunctions();
        }
    }
}

void SchematicCanvas::handlePointer()
{
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const bool leftClicked = hovered_ && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    const bool rightClicked = hovered_ && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

    // Botão direito: cancela colocação ou fio, ou abre o menu da peça/fio sob o mouse
    if (rightClicked)
    {
        if (mode_ == Mode::Placing)
        {
            mode_ = Mode::Idle;
        }
        else if (mode_ == Mode::Wiring)
        {
            cancelWiring();
        }
        else if (mode_ == Mode::Idle)
        {
            openContextMenu(mouse);
        }
        return;
    }

    switch (mode_)
    {
    case Mode::Placing:
        if (leftClicked)
        {
            const std::string name = nextName(placingKind_);
            model_.addPart(name, placingKind_, snapToGrid(mouse), placingOrientation_, placingMirrored_);
            selectedPart_ = name;
            snapPartToJunctions(name);
            selectedWire_.reset();
        }
        break;

    case Mode::Idle:
        if (leftClicked)
        {
            // Prioridade: terminal ou junção (inicia fio), depois peça (arrasta), depois fio (seleciona)
            if (auto pin = pinAt(mouse))
            {
                wireFrom_ = *pin;
                wireHeld_ = true;
                wireDragged_ = false;
                wirePressPos_ = mouse;
                selectedPart_.reset();
                selectedWire_.reset();
                mode_ = Mode::Wiring;
            }
            else if (auto name = partAt(mouse))
            {
                const auto info = findPart(*name);
                const ImVec2 w = toWorld(mouse);
                selectedPart_ = *name;
                selectedWire_.reset();
                dragging_ = *name;
                dragOffset_ = ImVec2(static_cast<float>(info.at.x) - w.x,
                                     static_cast<float>(info.at.y) - w.y);
                mode_ = Mode::Dragging;
            }
            else if (auto w = wireAt(mouse))
            {
                selectedWire_ = *w;
                selectedPart_.reset();
            }
            else
            {
                selectedPart_.reset();
                selectedWire_.reset();
            }
        }
        break;

    case Mode::Dragging:
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            const ImVec2 w = toWorld(mouse);
            const auto info = findPart(dragging_);
            const GridPoint target{
                static_cast<int>(std::lround(w.x + dragOffset_.x)),
                static_cast<int>(std::lround(w.y + dragOffset_.y))};
            model_.setPlacement(dragging_, target, info.orientation, info.mirrored);
            snapPartToJunctions(dragging_);
        }
        else
        {
            mode_ = Mode::Idle;
        }
        break;

    case Mode::Wiring:
        handleWiring(mouse, leftClicked);
        break;
    }
}

// Duas formas de fazer um fio:
// - arrastar: segure no terminal, passe sobre outros terminais (conecta e continua) e solte.
//   Soltar em área vazia cria um nó livre ali;
// - clicar: um clique no terminal faz o fio seguir o mouse. Cliques em área vazia criam
//   cantos (nós livres) e o fio continua; um clique num terminal encerra.
void SchematicCanvas::handleWiring(ImVec2 mouse, bool leftClicked)
{
    if (wireHeld_)
    {
        const float dx = mouse.x - wirePressPos_.x;
        const float dy = mouse.y - wirePressPos_.y;
        if (dx * dx + dy * dy > kDragThresholdPx * kDragThresholdPx)
        {
            wireDragged_ = true;
        }

        // Com o botão pressionado, passar sobre outro terminal conecta e continua o fio a partir dele
        if (auto pin = pinAt(mouse))
        {
            if (!samePin(*pin, wireFrom_))
            {
                model_.connect(wireFrom_, *pin);
                wireFrom_ = *pin;
            }
        }

        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
        {
            wireHeld_ = false;
            if (wireDragged_)
            {
                finishWireAt(mouse);
            }
            // Sem arrasto (foi só um clique): o fio continua seguindo o mouse
        }
        return;
    }

    // Modo clique
    if (leftClicked)
    {
        if (auto pin = pinAt(mouse))
        {
            if (!samePin(*pin, wireFrom_))
            {
                model_.connect(wireFrom_, *pin);
            }
            cancelWiring();
        }
        else
        {
            addCorner(mouse);
        }
    }
}

// Encerra o fio ao soltar: num terminal conecta; em área vazia cria um nó livre ali
void SchematicCanvas::finishWireAt(ImVec2 mouse)
{
    if (auto pin = pinAt(mouse))
    {
        if (!samePin(*pin, wireFrom_))
        {
            model_.connect(wireFrom_, *pin);
        }
    }
    else
    {
        const GridPoint g = snapToGrid(mouse);
        if (!atGrid(model_.pinPosition(wireFrom_), g))
        {
            model_.connect(wireFrom_, addJunction(g));
        }
    }
    cancelWiring();
}

// Clique em área vazia no modo clique: cria um canto (nó livre) e o fio continua dali
void SchematicCanvas::addCorner(ImVec2 mouse)
{
    const GridPoint g = snapToGrid(mouse);
    if (atGrid(model_.pinPosition(wireFrom_), g))
    {
        return;
    }
    const schematic::PinRef corner = addJunction(g);
    model_.connect(wireFrom_, corner);
    wireFrom_ = corner;
}

void SchematicCanvas::openContextMenu(ImVec2 mouse)
{
    menuPart_.reset();
    menuWire_.reset();

    if (auto name = partAt(mouse))
    {
        menuPart_ = *name;
        selectedPart_ = *name;
        selectedWire_.reset();
    }
    else if (auto w = wireAt(mouse))
    {
        menuWire_ = *w;
        selectedWire_ = *w;
        selectedPart_.reset();
    }
    else
    {
        return;
    }
    ImGui::OpenPopup("##ctx");
}

void SchematicCanvas::handleContextMenu()
{
    if (!ImGui::BeginPopup("##ctx"))
    {
        return;
    }

    if (menuPart_)
    {
        const std::string name = *menuPart_;
        if (findPart(name).kind == schematic::PartKind::Junction)
        {
            if (ImGui::MenuItem("Apagar nó", "Del"))
            {
                deletePart(name);
            }
        }
        else
        {
            if (ImGui::MenuItem("Girar", "R"))
            {
                rotatePart(name);
            }
            if (ImGui::MenuItem("Espelhar", "M"))
            {
                mirrorPart(name);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Apagar", "Del"))
            {
                deletePart(name);
            }
        }
    }
    else if (menuWire_)
    {
        if (ImGui::MenuItem("Apagar fio", "Del"))
        {
            model_.removeWire(*menuWire_);
            selectedWire_.reset();
            pruneJunctions();
        }
    }

    ImGui::EndPopup();
}

void SchematicCanvas::drawGrid(const Theme &theme) const
{
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const ImU32 color = toU32(theme.canvasDot);
    const float startX = origin_.x + std::fmod(center_.x - origin_.x, kCell);
    const float startY = origin_.y + std::fmod(center_.y - origin_.y, kCell);
    for (float y = startY; y < origin_.y + size_.y; y += kCell)
    {
        for (float x = startX; x < origin_.x + size_.x; x += kCell)
        {
            dl->AddCircleFilled(ImVec2(x, y), 1.5f, color);
        }
    }
}

// Os fios usam a cor do contorno dos componentes; o selecionado usa a cor de seleção
void SchematicCanvas::drawWires(const Theme &theme) const
{
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const ImU32 color = toU32(theme.symbolOutline);
    const ImU32 selectedColor = toU32(theme.selection);
    const auto &wires = model_.wires();

    for (std::size_t i = 0; i < wires.size(); ++i)
    {
        const auto route = schematic::routeOrthogonal(model_.pinPosition(wires[i].a),
                                                      model_.pinPosition(wires[i].b));
        std::vector<ImVec2> pts;
        pts.reserve(route.size());
        for (const auto &p : route)
        {
            pts.push_back(toScreen(p));
        }

        const bool selected = selectedWire_ && *selectedWire_ == i;
        dl->AddPolyline(pts.data(), static_cast<int>(pts.size()),
                        selected ? selectedColor : color, ImDrawFlags_None,
                        selected ? kWireSelectedWidth : kWireWidth);
    }
}

void SchematicCanvas::drawParts(const Theme &theme) const
{
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const ImU32 outline = toU32(theme.symbolOutline);
    const ImU32 fill = toU32(theme.symbolFill);
    for (const auto &info : model_.parts())
    {
        const auto s = schematic::transformed(schematic::symbolFor(info.kind), info.orientation, info.mirrored);
        const Point2 at{static_cast<double>(info.at.x), static_cast<double>(info.at.y)};
        drawSymbol(dl, s, at, center_, outline, fill);
    }
}

// Anel em torno do terminal ou nó sob o mouse, para indicar que ele aceita fio
void SchematicCanvas::drawPinHover(const Theme &theme) const
{
    if (!hovered_ || (mode_ != Mode::Idle && mode_ != Mode::Wiring))
    {
        return;
    }
    const auto pin = pinAt(ImGui::GetIO().MousePos);
    if (!pin)
    {
        return;
    }
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddCircle(toScreen(model_.pinPosition(*pin)), 6.0f, toU32(theme.selection), 0, 2.0f);
}

void SchematicCanvas::drawGhost(const Theme &theme) const
{
    if (mode_ != Mode::Placing || !hovered_)
    {
        return;
    }
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const auto g = snapToGrid(ImGui::GetIO().MousePos);
    const auto s = schematic::transformed(schematic::symbolFor(placingKind_), placingOrientation_, placingMirrored_);
    const Point2 at{static_cast<double>(g.x), static_cast<double>(g.y)};
    drawSymbol(dl, s, at, center_, toU32(theme.selection), 0);
}

// Fio em curso: vai do terminal de origem até o terminal sob o mouse ou até a célula da grade
void SchematicCanvas::drawWirePreview(const Theme &theme) const
{
    if (mode_ != Mode::Wiring)
    {
        return;
    }
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    Point2 to{0.0, 0.0};
    if (auto pin = pinAt(mouse))
    {
        to = model_.pinPosition(*pin);
    }
    else
    {
        const auto g = snapToGrid(mouse);
        to = {static_cast<double>(g.x), static_cast<double>(g.y)};
    }

    const auto route = schematic::routeOrthogonal(model_.pinPosition(wireFrom_), to);
    std::vector<ImVec2> pts;
    pts.reserve(route.size());
    for (const auto &p : route)
    {
        pts.push_back(toScreen(p));
    }
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddPolyline(pts.data(), static_cast<int>(pts.size()), toU32(theme.selection),
                    ImDrawFlags_None, kWireWidth);
}

void SchematicCanvas::drawSelection(const Theme &theme) const
{
    if (!selectedPart_)
    {
        return;
    }
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const Bounds b = boundsOf(findPart(*selectedPart_));
    const float x0 = center_.x + static_cast<float>(b.minX) * kCell - 6.0f;
    const float x1 = center_.x + static_cast<float>(b.maxX) * kCell + 6.0f;
    const float y0 = center_.y - static_cast<float>(b.maxY) * kCell - 6.0f;
    const float y1 = center_.y - static_cast<float>(b.minY) * kCell + 6.0f;
    dl->AddRect(ImVec2(x0, y0), ImVec2(x1, y1), toU32(theme.selection), 0.0f, 0, 1.5f);
}