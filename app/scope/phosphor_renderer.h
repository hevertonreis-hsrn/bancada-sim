#pragma once

class TraceRenderer;

// Acumulador de fósforo com brilho em volta do traço (halo).
// Recursos do OpenGL são liberados no destrutor, no padrão RAII.
class PhosphorRenderer
{
public:
    PhosphorRenderer();
    ~PhosphorRenderer();
    PhosphorRenderer(const PhosphorRenderer &) = delete;
    PhosphorRenderer &operator=(const PhosphorRenderer &) = delete;

    // Recria os alvos só quando o tamanho da janela muda
    void resize(int width, int height);

    // Apaga a fração 'fade' (0 a 1) da imagem acumulada e prepara o desenho do feixe
    void beginFrame(float fade);

    // Desenha o feixe no acumulador, somando o brilho
    void drawBeam(const TraceRenderer &trace, float r, float g, float b);

    // Desenha o acumulador e o halo na tela. 'glowGain' controla a força do brilho em volta.
    void present(int screenWidth, int screenHeight, float glowGain = 0.6f);

private:
    void createTarget(int width, int height);
    void destroyTarget();
    void drawBlur(unsigned int sourceTexture, unsigned int targetFbo, float stepX, float stepY);

    int width_ = 0;
    int height_ = 0;
    int glowWidth_ = 0;  // meia resolução, usada pelo desfoque
    int glowHeight_ = 0;

    unsigned int fbo_ = 0;
    unsigned int texture_ = 0;
    unsigned int glowFboA_ = 0;
    unsigned int glowTexA_ = 0;
    unsigned int glowFboB_ = 0;
    unsigned int glowTexB_ = 0;
    unsigned int quadVao_ = 0;
    unsigned int quadVbo_ = 0;
    unsigned int solidProgram_ = 0;
    unsigned int blurProgram_ = 0;
    unsigned int compositeProgram_ = 0;
    int solidColorLocation_ = -1;
    int blurStepLocation_ = -1;
    int blurWeightsLocation_ = -1;
    int compositeGainLocation_ = -1;
    float glowWeights_[17] = {}; // 2 * 8 + 1 posições do filtro gaussiano
};