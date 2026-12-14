#define GLFW_INCLUDE_NONE
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "engine/ngspice_engine.h"
#include "model/rc_netlist.h"
#include "scope/phosphor.h"
#include "scope/phosphor_renderer.h"
#include "scope/resample.h"
#include "scope/scope_grid.h"
#include "scope/scope_math.h"
#include "scope/trace_geometry.h"
#include "scope/trace_geometry_xy.h"
#include "scope/trace_renderer.h"
#include "scope/trigger.h"
#include "sim/rc_simulation.h"

namespace
{

    constexpr std::size_t kColumns = 1600;          // colunas de decimação, uma por pixel
    constexpr std::size_t kSimulationPoints = 5001; // pontos da curva reamostrada na janela
    constexpr double kWindowWidthPx = 1600.0;
    constexpr double kWindowHeightPx = 900.0;
    constexpr double kHalfWidthXPx = 1.0;           // 2 px por coluna: traço cheio, com leve sobreposição
    constexpr double kHalfWidthYPx = 2.0;           // extensão vertical para trechos íngremes
    constexpr double kWindowPeriods = 4.0;          // quatro períodos na tela
    constexpr double kTriggerHysteresisVolts = 0.02;
    constexpr double kDefaultFrequencyHz = 1000.0;
    constexpr double kDefaultAmplitudeVolts = 2.0;
    constexpr double kDefaultVoltsPerDiv = 0.1;
    constexpr double kPhosphorHalfLifeSeconds = 0.2;
    constexpr float kGlowGain = 0.6f;

    void onGlfwError(int code, const char *description)
    {
        std::fprintf(stderr, "GLFW erro %d: %s\n", code, description);
    }

    // Simula, dispara na subida na metade final da simulação e reamostra a janela
    std::vector<double> acquire(NgSpiceEngine &engine, const SineSpec &spec)
    {
        const SimulatedTrace sim = runRcCircuit(engine, spec);
        const double period = 1.0 / spec.frequencyHz;

        // A metade final já passou do transitório de partida (5 τ)
        const double searchFrom = sim.time.back() / 2.0;
        const auto firstIdx = static_cast<std::size_t>(
            std::lower_bound(sim.time.begin(), sim.time.end(), searchFrom) - sim.time.begin());

        const auto trig = scope::findRisingTrigger(sim.volts, 0.0, kTriggerHysteresisVolts, firstIdx);
        if (!trig)
        {
            throw std::runtime_error("gatilho nao encontrado: amplitude pequena demais ou sem cruzamento");
        }

        const double t0 = sim.time[*trig];
        return scope::resampleLinear(sim.time, sim.volts, t0, t0 + kWindowPeriods * period,
                                     kSimulationPoints);
    }

    // Decimação min/max, convertida para NDC e depois para retângulos de espessura fixa em pixels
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

        // Um pixel vale 2 / tamanho da janela em NDC; a meia-largura é metade disso
        const double halfWidthX = kHalfWidthXPx * 2.0 / kWindowWidthPx;
        const double halfWidthY = kHalfWidthYPx * 2.0 / kWindowHeightPx;
        const auto pts = scope::columnTrianglesXY(ndc, halfWidthX, halfWidthY);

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
    // O engine carrega uma vez e fica vivo durante todo o programa
    NgSpiceEngine engine;
    std::string error;
    if (!engine.load(kNgspiceLibrary, error))
    {
        std::fprintf(stderr, "ngspice: %s\n", error.c_str());
        return 1;
    }

    // Valores da interface; "Simular" aplica os valores atuais
    double frequencyHz = kDefaultFrequencyHz;
    double amplitudeVolts = kDefaultAmplitudeVolts;
    double voltsPerDiv = kDefaultVoltsPerDiv;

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
        PhosphorRenderer phosphor;
        bool halo = true;
        std::string message = "Pressione Simular";

        // Simula com os valores atuais da interface e atualiza o traço; erros vão para a mensagem
        auto simulate = [&]()
        {
            try
            {
                const SineSpec spec{frequencyHz, amplitudeVolts, 0.0};
                trace.setVertices(buildTraceVertices(acquire(engine, spec), kColumns, voltsPerDiv));
                message = "Simulacao atualizada";
            }
            catch (const std::exception &e)
            {
                message = e.what();
            }
        };
        simulate();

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
            ImGui::Separator();
            ImGui::InputDouble("Frequencia (Hz)", &frequencyHz, 100.0, 1000.0, "%.0f");
            ImGui::InputDouble("Amplitude (V)", &amplitudeVolts, 0.1, 1.0, "%.2f");
            ImGui::InputDouble("V/div", &voltsPerDiv, 0.01, 0.1, "%.2f");
            if (ImGui::Button("Simular"))
            {
                simulate();
            }
            ImGui::TextWrapped("%s", message.c_str());
            ImGui::Separator();
            ImGui::Text("Fonte: senoide pelo ngspice, v(n2)");
            ImGui::Text("Janela: %.0f periodos (%.2f ms)", kWindowPeriods,
                        frequencyHz > 0.0 ? kWindowPeriods * 1000.0 / frequencyHz : 0.0);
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