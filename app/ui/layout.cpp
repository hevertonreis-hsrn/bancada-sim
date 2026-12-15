#include "layout.h"

namespace
{
    constexpr float kToolbarH = 40.0f;
    constexpr float kLibraryW = 240.0f;
    constexpr float kInspectorW = 300.0f;
    constexpr float kScopePanelH = 360.0f;
    constexpr float kPad = 8.0f;
    constexpr float kSourceW = 340.0f;
}

AppLayout computeLayout(float windowWidth, float windowHeight)
{
    const float upperY = kToolbarH;
    const float upperH = windowHeight - kToolbarH - kScopePanelH;
    const float scopeY = windowHeight - kScopePanelH;

    const float graphicX = kPad;
    const float sourceX = graphicX + kScopeWidthPx + kPad;
    const float controlsX = sourceX + kSourceW + kPad;

    AppLayout l{};
    l.toolbar = {0.0f, 0.0f, windowWidth, kToolbarH};
    l.library = {0.0f, upperY, kLibraryW, upperH};
    l.canvas = {kLibraryW, upperY, windowWidth - kLibraryW - kInspectorW, upperH};
    l.inspector = {windowWidth - kInspectorW, upperY, kInspectorW, upperH};
    l.scopePanel = {0.0f, scopeY, windowWidth, kScopePanelH};
    l.scopeGraphic = {graphicX, scopeY + kPad,
                      static_cast<float>(kScopeWidthPx), static_cast<float>(kScopeHeightPx)};
    l.sourceControls = {sourceX, scopeY + kPad, kSourceW, kScopePanelH - 2.0f * kPad};
    l.scopeControls = {controlsX, scopeY + kPad, windowWidth - controlsX - kPad, kScopePanelH - 2.0f * kPad};
    return l;
}