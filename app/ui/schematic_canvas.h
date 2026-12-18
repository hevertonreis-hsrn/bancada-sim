#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include "imgui.h"
#include "schematic/schematic.h"
#include "theme.h"

// Canvas do esquema: desenha peças e fios, recebe mouse e teclas e edita o modelo.
class SchematicCanvas
{
public:
    SchematicCanvas();

    // A partir daqui, cliques no canvas colocam peças deste tipo, até Esc ou clique direito
    void beginPlacement(schematic::PartKind kind);

    // Desenha e trata a interação dentro da janela atual do ImGui
    void draw(const Theme &theme);

    const schematic::Schematic &model() const { return model_; }

private:
    enum class Mode
    {
        Idle,     // nada em curso; clique seleciona, clique no terminal começa um fio
        Placing,  // colocando uma peça nova
        Dragging, // movendo uma peça
        Wiring    // fio em curso, a partir de wireFrom_
    };

    void handleKeys();
    void handlePointer();
    void handleWiring(ImVec2 mouse, bool leftClicked);
    void finishWireAt(ImVec2 mouse);
    void addCorner(ImVec2 mouse);
    void cancelWiring();
    void openContextMenu(ImVec2 mouse);
    void handleContextMenu();

    void drawGrid(const Theme &theme) const;
    void drawWires(const Theme &theme) const;
    void drawParts(const Theme &theme) const;
    void drawPinHover(const Theme &theme) const;
    void drawGhost(const Theme &theme) const;
    void drawWirePreview(const Theme &theme) const;
    void drawSelection(const Theme &theme) const;

    ImVec2 toScreen(schematic::Point2 p) const;
    ImVec2 toWorld(ImVec2 screen) const;
    schematic::GridPoint snapToGrid(ImVec2 screen) const;
    std::optional<std::string> partAt(ImVec2 screen) const;
    std::optional<schematic::PinRef> pinAt(ImVec2 screen) const;
    std::optional<std::size_t> wireAt(ImVec2 screen) const;
    schematic::Schematic::PartInfo findPart(const std::string &name) const;
    std::string nextName(schematic::PartKind kind);
    schematic::PinRef addJunction(schematic::GridPoint at);
    void pruneJunctions();
    void snapPartToJunctions(const std::string &name);
    bool isConnected(const schematic::PinRef &a, const schematic::PinRef &b) const;

    void rotatePart(const std::string &name);
    void mirrorPart(const std::string &name);
    void deletePart(const std::string &name);

    schematic::Schematic model_;
    Mode mode_ = Mode::Idle;
    schematic::PartKind placingKind_ = schematic::PartKind::Resistor;
    schematic::Orientation placingOrientation_ = schematic::Orientation::R0;
    bool placingMirrored_ = false;

    std::optional<std::string> selectedPart_;
    std::optional<std::size_t> selectedWire_;

    // Alvo do menu de contexto aberto pelo botão direito
    std::optional<std::string> menuPart_;
    std::optional<std::size_t> menuWire_;

    std::string dragging_;
    ImVec2 dragOffset_{0.0f, 0.0f}; // deslocamento, em células, do mouse até a origem da peça

    // Fio em curso
    schematic::PinRef wireFrom_{};  // terminal (ou junção) de origem do fio
    bool wireHeld_ = false;         // botão pressionado desde o início do fio
    bool wireDragged_ = false;      // o gesto saiu da zona de clique
    ImVec2 wirePressPos_{0.0f, 0.0f};

    ImVec2 origin_{0.0f, 0.0f};     // canto superior esquerdo da área do canvas
    ImVec2 size_{0.0f, 0.0f};
    ImVec2 center_{0.0f, 0.0f};     // origem do plano da grade, no centro da área
    bool hovered_ = false;
    int nextIndex_[5] = {2, 2, 2, 2, 2}; // próximo número por tipo; o exemplo já usa o 1
};