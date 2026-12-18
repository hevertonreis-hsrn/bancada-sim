#include <glad/gl.h>
#include "phosphor_renderer.h"
#include "scope/glow_kernel.h"
#include "trace_renderer.h"
#include <algorithm>
#include <cstdio>

namespace
{

    // Filtro do halo: raio de 8 texels em meia resolução, sigma de 3 texels.
    // O shader do desfoque tem 2 * 8 + 1 = 17 posições: manter os dois em sincronia.
    constexpr int kGlowRadius = 8;
    constexpr double kGlowSigma = 3.0;
    constexpr int kGlowTaps = 2 * kGlowRadius + 1;

    const char *kSolidVertexSource = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

    const char *kSolidFragmentSource = R"(
#version 330 core
uniform vec4 uColor;
out vec4 fragColor;
void main() {
    fragColor = uColor;
}
)";

    // Vértice comum às passadas de tela cheia: gera a coordenada de textura a partir de aPos
    const char *kQuadVertexSource = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
out vec2 vUv;
void main() {
    vUv = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

    // Desfoque separável: uma passada horizontal e outra vertical
    const char *kBlurFragmentSource = R"(
#version 330 core
in vec2 vUv;
uniform sampler2D uSource;
uniform vec2 uStep;
uniform float uWeights[17];
out vec4 fragColor;
void main() {
    vec3 sum = vec3(0.0);
    for (int i = -8; i <= 8; ++i) {
        sum += texture(uSource, vUv + uStep * float(i)).rgb * uWeights[i + 8];
    }
    fragColor = vec4(sum, 1.0);
}
)";

    // Soma o acumulador ao halo, com o ganho do brilho em volta
    const char *kCompositeFragmentSource = R"(
#version 330 core
in vec2 vUv;
uniform sampler2D uAccum;
uniform sampler2D uGlow;
uniform float uGlowGain;
out vec4 fragColor;
void main() {
    vec3 c = texture(uAccum, vUv).rgb + uGlowGain * texture(uGlow, vUv).rgb;
    fragColor = vec4(c, 1.0);
}
)";

    // Dois triângulos cobrindo a tela inteira, em NDC
    const float kScreenQuad[] = {
        -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f};

    GLuint compileShader(GLenum type, const char *source)
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[1024];
            glGetShaderInfoLog(shader, sizeof log, nullptr, log);
            std::fprintf(stderr, "erro de shader: %s\n", log);
        }
        return shader;
    }

    GLuint linkProgram(const char *vertexSource, const char *fragmentSource)
    {
        GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSource);
        GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

        GLuint program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);

        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            char log[1024];
            glGetProgramInfoLog(program, sizeof log, nullptr, log);
            std::fprintf(stderr, "erro de link: %s\n", log);
        }

        glDeleteShader(vs);
        glDeleteShader(fs);
        return program;
    }

    // Cria uma textura RGBA16F e o framebuffer que a usa como destino de desenho
    void createColorTarget(int width, int height, GLint filter, GLuint &fbo, GLuint &texture)
    {
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            std::fprintf(stderr, "framebuffer do fosforo incompleto\n");
        }

        // Começa apagado: preto transparente
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }

} // namespace

PhosphorRenderer::PhosphorRenderer()
{
    solidProgram_ = linkProgram(kSolidVertexSource, kSolidFragmentSource);
    solidColorLocation_ = glGetUniformLocation(solidProgram_, "uColor");

    blurProgram_ = linkProgram(kQuadVertexSource, kBlurFragmentSource);
    blurStepLocation_ = glGetUniformLocation(blurProgram_, "uStep");
    blurWeightsLocation_ = glGetUniformLocation(blurProgram_, "uWeights");
    glUseProgram(blurProgram_);
    glUniform1i(glGetUniformLocation(blurProgram_, "uSource"), 0);

    compositeProgram_ = linkProgram(kQuadVertexSource, kCompositeFragmentSource);
    compositeGainLocation_ = glGetUniformLocation(compositeProgram_, "uGlowGain");
    glUseProgram(compositeProgram_);
    glUniform1i(glGetUniformLocation(compositeProgram_, "uAccum"), 0);
    glUniform1i(glGetUniformLocation(compositeProgram_, "uGlow"), 1);
    glUseProgram(0);

    // Pesos calculados uma vez, na inicialização, e enviados ao shader a cada desfoque
    const auto kernel = scope::gaussianKernel(kGlowRadius, kGlowSigma);
    for (int i = 0; i < kGlowTaps; ++i)
    {
        glowWeights_[i] = static_cast<float>(kernel[i]);
    }

    glGenVertexArrays(1, &quadVao_);
    glGenBuffers(1, &quadVbo_);
    glBindVertexArray(quadVao_);
    glBindBuffer(GL_ARRAY_BUFFER, quadVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof kScreenQuad, kScreenQuad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

PhosphorRenderer::~PhosphorRenderer()
{
    destroyTarget();
    glDeleteBuffers(1, &quadVbo_);
    glDeleteVertexArrays(1, &quadVao_);
    glDeleteProgram(compositeProgram_);
    glDeleteProgram(blurProgram_);
    glDeleteProgram(solidProgram_);
}

void PhosphorRenderer::resize(int width, int height)
{
    if (width == width_ && height == height_)
        return;
    destroyTarget();
    createTarget(width, height);
}

void PhosphorRenderer::createTarget(int width, int height)
{
    width_ = width;
    height_ = height;
    // Janela minimizada pode ter tamanho zero: nesse caso não há alvos
    if (width <= 0 || height <= 0)
        return;

    glowWidth_ = std::max(1, width / 2);
    glowHeight_ = std::max(1, height / 2);

    // Acumulador: pixel a pixel, sem filtro. Halo: filtro linear, para suavizar
    createColorTarget(width, height, GL_NEAREST, fbo_, texture_);
    createColorTarget(glowWidth_, glowHeight_, GL_LINEAR, glowFboA_, glowTexA_);
    createColorTarget(glowWidth_, glowHeight_, GL_LINEAR, glowFboB_, glowTexB_);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PhosphorRenderer::destroyTarget()
{
    if (fbo_)
        glDeleteFramebuffers(1, &fbo_);
    if (texture_)
        glDeleteTextures(1, &texture_);
    if (glowFboA_)
        glDeleteFramebuffers(1, &glowFboA_);
    if (glowTexA_)
        glDeleteTextures(1, &glowTexA_);
    if (glowFboB_)
        glDeleteFramebuffers(1, &glowFboB_);
    if (glowTexB_)
        glDeleteTextures(1, &glowTexB_);
    fbo_ = texture_ = glowFboA_ = glowTexA_ = glowFboB_ = glowTexB_ = 0;
}

void PhosphorRenderer::beginFrame(float fade)
{
    if (fbo_ == 0)
        return;

    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, width_, height_);

    // Apagamento: preto com alpha 'fade' escurece o que já existe (rgb: destino * (1 - fade))
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
    glUseProgram(solidProgram_);
    glUniform4f(solidColorLocation_, 0.0f, 0.0f, 0.0f, fade);
    glBindVertexArray(quadVao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void PhosphorRenderer::drawBeam(const TraceRenderer &trace, float r, float g, float b)
{
    if (fbo_ == 0)
        return;

    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    // Brilho aditivo: o feixe soma intensidade ao que já está no acumulador
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    trace.draw(r, g, b);
}

// Uma passada do desfoque: lê 'sourceTexture' e escreve em 'targetFbo', em meia resolução.
// 'stepX' e 'stepY' são o deslocamento entre amostras, em coordenadas de textura.
void PhosphorRenderer::drawBlur(unsigned int sourceTexture, unsigned int targetFbo,
                                float stepX, float stepY)
{
    glBindFramebuffer(GL_FRAMEBUFFER, targetFbo);
    glViewport(0, 0, glowWidth_, glowHeight_);
    glDisable(GL_BLEND); // o desfoque substitui o conteúdo do destino

    glUseProgram(blurProgram_);
    glUniform2f(blurStepLocation_, stepX, stepY);
    glUniform1fv(blurWeightsLocation_, kGlowTaps, glowWeights_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sourceTexture);
    glBindVertexArray(quadVao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void PhosphorRenderer::present(int /*screenWidth*/, int /*screenHeight*/, float glowGain)
{
    if (texture_ == 0)
        return;

    // O chamador define a área do gráfico na janela antes de chamar.
    // O desfoque troca o viewport, então guardamos o atual para restaurar depois.
    GLint view[4];
    glGetIntegerv(GL_VIEWPORT, view);

    // 1) Halo: só roda com ganho positivo. Com o halo desligado, a GPU não gasta com o desfoque
    if (glowGain > 0.0f)
    {
        glDisable(GL_BLEND);
        drawBlur(texture_, glowFboA_, 2.0f / width_, 0.0f);
        drawBlur(glowTexA_, glowFboB_, 0.0f, 1.0f / glowHeight_);
    }

    // 2) Composição na área do gráfico: acumulador + halo, somados por cima da grade
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(view[0], view[1], view[2], view[3]);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    glUseProgram(compositeProgram_);
    glUniform1f(compositeGainLocation_, glowGain);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, glowTexB_);
    glBindVertexArray(quadVao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
}