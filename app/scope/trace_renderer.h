#pragma once
#include <cstddef>
#include <vector>

// Desenha um conjunto de segmentos em coordenadas NDC (-1 a 1).
// Recursos do OpenGL são liberados no destrutor, no padrão RAII.
class TraceRenderer {
public:
    TraceRenderer();
    ~TraceRenderer();
    TraceRenderer(const TraceRenderer&) = delete;
    TraceRenderer& operator=(const TraceRenderer&) = delete;

    // Pares (x, y) em NDC. Envia à GPU só quando é chamado, e não a cada quadro.
    void setVertices(const std::vector<float>& xy);
    void draw(float r, float g, float b) const;

private:
    unsigned int program_ = 0;
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    int colorLocation_ = -1;     // cacheado, para não consultar a cada quadro
    std::size_t vertexCount_ = 0;
};