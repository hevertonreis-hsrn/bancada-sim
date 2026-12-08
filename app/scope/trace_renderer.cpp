#include <glad/gl.h>
#include "trace_renderer.h"
#include <cstdio>

namespace
{

    const char *kVertexSource = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

    const char *kFragmentSource = R"(
#version 330 core
uniform vec4 uColor;
out vec4 fragColor;
void main() {
    fragColor = uColor;
}
)";

    GLuint compile(GLenum type, const char *source)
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

    GLenum toGlMode(Primitive primitive)
    {
        return primitive == Primitive::Lines ? GL_LINES : GL_TRIANGLES;
    }

} // namespace

TraceRenderer::TraceRenderer(Primitive primitive)
    : primitive_(primitive)
{
    GLuint vs = compile(GL_VERTEX_SHADER, kVertexSource);
    GLuint fs = compile(GL_FRAGMENT_SHADER, kFragmentSource);

    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);

    // Depois de linkado, o programa já tem o código: os shaders individuais podem sair
    glDeleteShader(vs);
    glDeleteShader(fs);

    colorLocation_ = glGetUniformLocation(program_, "uColor");

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    // O VAO guarda a configuração de como ler o buffer; é ligado uma vez, não a cada quadro
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

TraceRenderer::~TraceRenderer()
{
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
    glDeleteProgram(program_);
}

void TraceRenderer::setVertices(const std::vector<float> &xy)
{
    vertexCount_ = xy.size() / 2;
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(xy.size() * sizeof(float)),
                 xy.data(), GL_DYNAMIC_DRAW);
}

void TraceRenderer::draw(float r, float g, float b) const
{
    glUseProgram(program_);
    glUniform4f(colorLocation_, r, g, b, 1.0f);
    glBindVertexArray(vao_);
    glDrawArrays(toGlMode(primitive_), 0, static_cast<GLsizei>(vertexCount_));
    glBindVertexArray(0);
}