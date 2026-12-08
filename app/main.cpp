#define GLFW_INCLUDE_NONE
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>
#include <vector>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "scope/scope_math.h"
#include "scope/scope_grid.h"
#include "scope/trace_geometry.h"
#include "scope/trace_renderer.h"

namespace
{

    constexpr std::size_t kColumns = 1600; // uma coluna por pixel, na largura atual
    constexpr double kWindowWidthPx = 1600.0;

    void onGlfwError(int code, const char *description)
    {
        std::fprintf(stderr, "GLFW erro %d: %s\n", code, description);
    }

    // 10 ms de senoide de 2 Vp a 1 kHz, com passo de 1 µs (o cenário do protótipo)
    std::vector<double> makeSineSamples()
    {
        constexpr double kPi = 3.14159265358979323846;
        constexpr double kAmplitude = 2.0;
        constexpr double kFrequency = 1000.0;
        constexpr double kStep = 1e-6;
        constexpr std::size_t kCount = 10001;

        std::vector<double> samples;
        samples.reserve(kCount);
        for (std::size_t i = 0; i < kCount; ++i)
        {
            samples.push_back(kAmplitude * std::sin(2.0 * kPi * kFrequency * i * kStep));
        }
        return samples;
    }

    // Decimação min/max, convertida para NDC e depois para retângulos de 2 px de largura
    std::vector<float> buildTraceVertices(const std::vector<double> &samples,
                                          std::size_t columns,
                                          double voltsPerDiv)
    {
        constexpr double kVerticalDivisions = 8.0;
        const auto cols = scope::decimateMinMax(samples, columns);

        std::vector<scope::Column> ndc;
        ndc.reserve(cols.size());
        for (std::size_t i = 0; i < cols.size(); ++i)
        {
            ndc.push_back({
                -1.0 + 2.0 * (i + 0.5) / cols.size(),
                scope::divisionsToNdc(
                    scope::voltsToDivisions(cols[i].min, voltsPerDiv, 0.0), kVerticalDivisions),
                scope::divisionsToNdc(
                    scope::voltsToDivisions(cols[i].max, voltsPerDiv, 0.0), kVerticalDivisions),
            });
        }

        // A tela tem 2 unidades NDC em kWindowWidthPx pixels: 1 px = 2 / kWindowWidthPx.
        // Meia largura de 1 px deixa cada coluna com 2 px de largura.
        constexpr double kHalfWidthPx = 1.0;
        const double halfWidth = kHalfWidthPx * 2.0 / kWindowWidthPx;
        const auto pts = scope::columnTriangles(ndc, halfWidth);

        std::vector<float> xy;
        xy.reserve(pts.size() * 2);
        for (const auto &p : pts)
        {
            xy.push_back(static_cast<float>(p.x));
            xy.push_back(static_cast<float>(p.y));
        }
        return xy;
    }

    // Converte os segmentos da grade para pares (x, y) em float, formato do TraceRenderer
    std::vector<float> buildGridVertices(int divisionsX, int divisionsY)
    {
        std::vector<float> xy;
        for (const auto &s : scope::gridSegments(divisionsX, divisionsY))
        {
            xy.push_back(static_cast<float>(s.x1));
            xy.push_back(static_cast<float>(s.y1));
            xy.push_back(static_cast<float>(s.x2));
            xy.push_back(static_cast<float>(s.y2));
        }
        return xy;
    }

} // namespace

int main()
{
    glfwSetErrorCallback(onGlfwError);
    if (!glfwInit())
        return 1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_SAMPLES, 4); // antialiasing: suaviza as bordas das linhas

    GLFWwindow *window = glfwCreateWindow(1600, 900, "Bancada", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // As funções do OpenGL só existem depois que o contexto está ativo
    if (!gladLoadGL(glfwGetProcAddress))
    {
        std::fprintf(stderr, "falha ao carregar funções do OpenGL\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    std::printf("Renderizador: %s\n", reinterpret_cast<const char *>(glGetString(GL_RENDERER)));

    GLint samples = 0;
    glGetIntegerv(GL_SAMPLES, &samples);
    std::printf("MSAA amostras: %d\n", samples);

    glEnable(GL_MULTISAMPLE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    {
        // Os renderers precisam ser destruídos antes do contexto OpenGL, por isso ficam num bloco próprio
        TraceRenderer grid{Primitive::Lines};
        grid.setVertices(buildGridVertices(10, 8)); // 10 horizontais e 8 verticais, como no VSM

        TraceRenderer trace{Primitive::Triangles};
        trace.setVertices(buildTraceVertices(makeSineSamples(), kColumns, 1.0));

        while (!glfwWindowShouldClose(window))
        {
            glfwPollEvents();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin("Bancada");
            ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
            ImGui::Text("GPU: %s", reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
            ImGui::Text("Traço: %zu colunas", kColumns);
            ImGui::End();

            ImGui::Render();
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            glViewport(0, 0, width, height);
            glClearColor(0.08f, 0.09f, 0.10f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            // A cena vem antes da interface, para o painel ficar por cima.
            // A grade fica atrás do traço.
            grid.draw(0.18f, 0.22f, 0.20f);
            trace.draw(0.2f, 1.0f, 0.5f);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}