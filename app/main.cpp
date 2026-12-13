#define GLFW_INCLUDE_NONE
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <vector>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "scope/phosphor.h"
#include "scope/phosphor_renderer.h"
#include "scope/resample.h"
#include "scope/scope_grid.h"
#include "scope/scope_math.h"
#include "scope/trace_geometry.h"
#include "scope/trace_renderer.h"
#include "scope/trigger.h"
#include "sim/rc_simulation.h"

namespace
{

    constexpr std::size_t kColumns = 1600;          // colunas de decimação, uma por pixel
    constexpr std::size_t kSimulationPoints = 5001; // pontos da curva reamostrada na janela
    constexpr double kWindowWidthPx = 1600.0;
    constexpr double kWindowSeconds = 5e-3;         // 5 períodos de 1 kHz na tela
    constexpr double kVoltsPerDiv = 0.1;            // pico de 0,31 V ≈ 3,1 divisões
    constexpr double kSearchFromSeconds = 5e-3;     // ignora o transitório de partida
    constexpr double kTriggerLevelVolts = 0.0;
    constexpr double kTriggerHysteresisVolts = 0.02;
    constexpr double kPhosphorHalfLifeSeconds = 0.2;
    constexpr float kGlowGain = 0.6f;

    void onGlfwError(int code, const char *description)
    {
        std::fprintf(stderr, "GLFW erro %d: %s\n", code, description);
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

        // Provisório: espessura igual em x e y. Ver backlog: "separar halfWidth x/y".
        constexpr double kHalfWidthPx = 2.0;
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
    // Simula uma vez, dispara na subida e reamostra a janela de 5 ms a partir do disparo
    std::vector<double> samples;
    try
    {
        const SimulatedTrace sim = runRcCircuit();

        const auto firstIdx = static_cast<std::size_t>(
            std::lower_bound(sim.time.begin(), sim.time.end(), kSearchFromSeconds) - sim.time.begin());

        const auto trig = scope::findRisingTrigger(sim.volts, kTriggerLevelVolts,
                                                   kTriggerHysteresisVolts, firstIdx);
        if (!trig)
        {
            throw std::runtime_error("gatilho nao encontrado no sinal simulado");
        }

        const double t0 = sim.time[*trig];
        samples = scope::resampleLinear(sim.time, sim.volts, t0, t0 + kWindowSeconds,
                                        kSimulationPoints);
    }
    catch (const std::exception &e)
    {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }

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

    glEnable(GL_MULTISAMPLE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    {
        // Os recursos precisam ser destruídos antes do contexto OpenGL, por isso ficam num bloco próprio
        TraceRenderer grid{Primitive::Lines};
        grid.setVertices(buildGridVertices(10, 8)); // 10 horizontais e 8 verticais, como no VSM

        TraceRenderer trace{Primitive::Triangles};
        trace.setVertices(buildTraceVertices(samples, kColumns, kVoltsPerDiv));

        PhosphorRenderer phosphor;

        bool halo = true;
        double lastTime = glfwGetTime();

        while (!glfwWindowShouldClose(window))
        {
            glfwPollEvents();

            const double now = glfwGetTime();
            const double dt = now - lastTime;
            lastTime = now;

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin("Bancada");
            ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
            ImGui::Text("GPU: %s", reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
            ImGui::Text("Fonte: senoide 1 kHz pelo ngspice, v(n2)");
            ImGui::Text("Janela: %.1f ms, %.1f V/div", kWindowSeconds * 1000.0, kVoltsPerDiv);
            ImGui::Text("Disparo: subida em %.1f V", kTriggerLevelVolts);
            ImGui::Text("Fósforo: meia-vida de %.0f ms", kPhosphorHalfLifeSeconds * 1000.0);
            ImGui::Checkbox("Halo do brilho", &halo);
            ImGui::End();

            ImGui::Render();

            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            phosphor.resize(width, height);

            // Fração renovada por quadro: a mesma no apagamento e no brilho do feixe.
            const double retained = scope::retainedFraction(dt, kPhosphorHalfLifeSeconds);
            const float step = static_cast<float>(1.0 - retained);

            glViewport(0, 0, width, height);
            glClearColor(0.08f, 0.09f, 0.10f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            // A grade vai direto para a tela; o traço passa pelo acumulador de fósforo
            grid.draw(0.18f, 0.22f, 0.20f);

            phosphor.beginFrame(step);
            phosphor.drawBeam(trace, step * 0.2f, step * 1.0f, step * 0.5f);

            // Halo ligado: ganho positivo; desligado: ganho zero, e o desfoque é pulado
            const float glowGain = halo ? kGlowGain : 0.0f;
            phosphor.present(width, height, glowGain);

            // A interface vem por último, para ficar por cima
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