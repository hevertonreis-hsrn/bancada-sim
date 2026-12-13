#pragma once
#include <cstddef>
#include <vector>

// Como interpretar os pares (x, y): segmentos (pares de vértices) ou triângulos (trios)
enum class Primitive
{
    Lines,
    Triangles
};

// Desenha um conjunto de vértices em NDC (-1 a 1).
// Recursos do OpenGL são liberados no destrutor, no padrão RAII.
class TraceRenderer
{
public:
    explicit TraceRenderer(Primitive primitive);
    ~TraceRenderer();
    TraceRenderer(const TraceRenderer &) = delete;
    TraceRenderer &operator=(const TraceRenderer &) = delete;

    // Pares (x, y) em NDC. Envia à GPU só quando é chamado, e não a cada quadro.
    void setVertices(const std::vector<float> &xy);
    void draw(float r, float g, float b) const;

private:
    Primitive primitive_;
    unsigned int program_ = 0;
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    int colorLocation_ = -1; // cacheado, para não consultar a cada quadro
    std::size_t vertexCount_ = 0;
};