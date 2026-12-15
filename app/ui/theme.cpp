#include "theme.h"

namespace
{
    const Theme kDark{
        ImVec4(0.08f, 0.09f, 0.10f, 1.0f), // clearColor
        ImVec4(0.27f, 0.30f, 0.33f, 1.0f), // canvasDot
        ImVec4(0.80f, 0.84f, 0.88f, 1.0f), // symbolOutline
        ImVec4(0.16f, 0.20f, 0.24f, 1.0f), // symbolFill
        ImVec4(0.45f, 0.80f, 0.65f, 1.0f), // wire
        ImVec4(0.30f, 0.85f, 0.55f, 1.0f), // selection
        ImVec4(0.08f, 0.09f, 0.10f, 1.0f), // scopeBackground
        ImVec4(0.18f, 0.22f, 0.20f, 1.0f), // scopeGrid
    };

    const Theme kLight{
        ImVec4(0.93f, 0.94f, 0.95f, 1.0f), // clearColor
        ImVec4(0.45f, 0.48f, 0.52f, 1.0f), // canvasDot
        ImVec4(0.20f, 0.22f, 0.25f, 1.0f), // symbolOutline
        ImVec4(0.86f, 0.88f, 0.80f, 1.0f), // symbolFill, tom de papel como no Proteus
        ImVec4(0.10f, 0.55f, 0.40f, 1.0f), // wire
        ImVec4(0.00f, 0.60f, 0.90f, 1.0f), // selection
        ImVec4(0.08f, 0.09f, 0.10f, 1.0f), // scopeBackground
        ImVec4(0.18f, 0.22f, 0.20f, 1.0f), // scopeGrid
    };
}

const Theme &themeFor(ThemeId id)
{
    return id == ThemeId::Light ? kLight : kDark;
}

void applyImGuiStyle(ThemeId id)
{
    if (id == ThemeId::Light)
    {
        ImGui::StyleColorsLight();
    }
    else
    {
        ImGui::StyleColorsDark();
    }
}