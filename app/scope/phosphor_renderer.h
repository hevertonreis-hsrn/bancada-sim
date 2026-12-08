#pragma once

class TraceRenderer;

// Acumulador de fósforo: guarda a imagem entre quadros e a compõe na tela.
// Recursos do OpenGL são liberados no destrutor, no padrão RAII.
class PhosphorRenderer
{
public:
    PhosphorRenderer();
    ~PhosphorRenderer();
    PhosphorRenderer(const PhosphorRenderer &) = delete;
    PhosphorRenderer &operator=(const PhosphorRenderer &) = delete;

    // Recria o acumulador só quando o tamanho da janela muda
    void resize(int width, int height);

    // Apaga a fração 'fade' (0 a 1) da imagem acumulada e prepara o desenho do feixe
    void beginFrame(float fade);

    // Desenha o feixe no acumulador, somando o brilho
    void drawBeam(const TraceRenderer &trace, float r, float g, float b);

    // Desenha o acumulador no framebuffer padrão, por cima do que já está na tela
    void present(int screenWidth, int screenHeight);

private:
    void createTarget(int width, int height);
    void destroyTarget();

    int width_ = 0;
    int height_ = 0;
    unsigned int fbo_ = 0;
    unsigned int texture_ = 0;
    unsigned int quadVao_ = 0;
    unsigned int quadVbo_ = 0;
    unsigned int solidProgram_ = 0;
    unsigned int compositeProgram_ = 0;
    int solidColorLocation_ = -1;
    int compositeTextureLocation_ = -1;
};