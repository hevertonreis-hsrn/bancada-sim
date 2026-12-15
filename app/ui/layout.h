#pragma once

struct Rect
{
    float x;
    float y;
    float w;
    float h;
};

// Traço do osciloscópio: tamanho fixo em pixels, também usado como resolução de colunas
inline constexpr int kScopeWidthPx = 624;
inline constexpr int kScopeHeightPx = 344;

struct AppLayout
{
    Rect toolbar;
    Rect library;
    Rect canvas;
    Rect inspector;
    Rect scopePanel;
    Rect scopeGraphic;   // área onde o OpenGL desenha o traço
    Rect sourceControls; // fonte senoidal
    Rect scopeControls;  // canais, base de tempo, gatilho (placeholder)
};

// Origem no canto superior esquerdo, em pixels. Biblioteca e inspetor têm largura fixa; o canvas ocupa o resto.
AppLayout computeLayout(float windowWidth, float windowHeight);