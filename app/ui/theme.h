#pragma once
#include "imgui.h"

enum class ThemeId
{
    Dark,
    Light
};

struct Theme
{
    ImVec4 clearColor;     // fundo da janela, atrás das áreas
    ImVec4 canvasDot;      // pontos do canvas do esquema
    ImVec4 symbolOutline;  // contorno dos símbolos (usado a partir da etapa 3.1)
    ImVec4 symbolFill;     // preenchimento dos polígonos fechados (etapa 3.1)
    ImVec4 wire;           // fios (etapa 3.2)
    ImVec4 selection;      // peça selecionada (etapa 3.2)
    // Osciloscópio: iguais nos dois temas, como um instrumento real
    ImVec4 scopeBackground;
    ImVec4 scopeGrid;
};

const Theme &themeFor(ThemeId id);

// Aplica o estilo do ImGui correspondente ao tema (janelas, botões, textos)
void applyImGuiStyle(ThemeId id);