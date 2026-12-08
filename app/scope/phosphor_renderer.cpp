#include <glad/gl.h>
#include "phosphor_renderer.h"
#include "trace_renderer.h"
#include <cstdio>

namespace
{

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

    const char *kCompositeVertexSource = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
out vec2 vUv;
void main() {
    vUv = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

    const char *kCompositeFragmentSource = R"(
#version 330 core
in vec2 vUv;
uniform sampler2D uTexture;
out vec4 fragColor;
void main() {
    fragColor = vec4(texture(uTexture, vUv).rgb, 1.0);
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

} // namespace

PhosphorRenderer::PhosphorRenderer()
{
    solidProgram_ = linkProgram(kSolidVertexSource, kSolidFragmentSource);
    solidColorLocation_ = glGetUniformLocation(solidProgram_, "uColor");

    compositeProgram_ = linkProgram(kCompositeVertexSource, kCompositeFragmentSource);
    compositeTextureLocation_ = glGetUniformLocation(compositeProgram_, "uTexture");
    glUseProgram(compositeProgram_);
    glUniform1i(compositeTextureLocation_, 0); // a textura usa a unidade 0
    glUseProgram(0);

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
    // Janela minimizada pode ter tamanho zero: nesse caso não há acumulador
    if (width <= 0 || height <= 0)
        return;

    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);
    // RGBA16F: precisão suficiente para o decaimento não parar em tons escuros
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::fprintf(stderr, "framebuffer do fosforo incompleto\n");
    }

    // O acumulador começa apagado: a cor de limpeza aqui é preto transparente
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PhosphorRenderer::destroyTarget()
{
    if (fbo_)
        glDeleteFramebuffers(1, &fbo_);
    if (texture_)
        glDeleteTextures(1, &texture_);
    fbo_ = 0;
    texture_ = 0;
}

void PhosphorRenderer::beginFrame(float fade)
{
    if (fbo_ == 0)
        return;

    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, width_, height_);

    // Apagamento: a cor preta com alpha 'fade' escurece o que já existe.
    // rgb: destino * (1 - fade). A alpha do acumulador não é usada.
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

void PhosphorRenderer::present(int screenWidth, int screenHeight)
{
    if (texture_ == 0)
        return;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screenWidth, screenHeight);

    // Soma o acumulador ao que já está na tela (a grade), sem alterar a alpha
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    glUseProgram(compositeProgram_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glBindVertexArray(quadVao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}