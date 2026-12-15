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
#include "scope/trace_geometry_xy.h"
#include "scope/trace_renderer.h"
#include "scope/trigger.h"
#include "sim/rc_simulation.h"
#include "ui/layout.h"
#include "ui/theme.h"

namespace
{

    constexpr std::size_t kColumns = kScopeWidthPx; // uma coluna por pixel do gráfico
    constexpr std::size_t kSimulationPoints = 5001;
    constexpr double kWindowWidthPx = kScopeWidthPx;
    constexpr double kWindowHeightPx = kScopeHeightPx;
    constexpr double kHalfWidthXPx = 1.0;   // 2 px por coluna: traço cheio, com leve sobreposição
    constexpr double kHalfWidthYPx = 2.0;   // extensão vertical para trechos íngremes
    constexpr double kWindowPeriods = 4.0;
    constexpr double kTriggerHysteresisVolts = 0.02;
    constexpr double kDefaultFrequencyHz = 1000.0;
    constexpr double kDefaultAmplitudeVolts = 2.0;
    constexpr double kDefaultVoltsPerDiv = 0.1;
    constexpr double kPhosphorHalfLifeSeconds = 0.2;
    constexpr float kGlowGain = 0.6f;

    // Janelas do ImGui com posição e tamanho fixos (a etapa 3 pode trocar isso)
    constexpr ImGuiWindowFlags kFixedFlags =
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;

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

        // Um pixel vale 2 / tamanho do gráfico em NDC; a meia-largura é metade disso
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

    // Abre uma janela do ImGui na área indicada; o chamador sempre chama ImGui::End
    bool beginAt(const char *name, const Rect &r, ImGuiWindowFlags extra = 0)
    {
        ImGui::SetNextWindowPos(ImVec2(r.x, r.y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(r.w, r.h), ImGuiCond_Always);
        return ImGui::Begin(name, nullptr, kFixedFlags | extra);
    }

    // Pontos de fundo do canvas, na cor do tema
    void drawCanvasDots(const ImVec4 &color)
    {
        ImDrawList *dl = ImGui::GetWindowDrawList();
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const ImVec2 avail = ImGui::GetContentRegionAvail();
        constexpr float kSpacing = 20.0f;
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(color);
        for (float y = origin.y + kSpacing; y < origin.y + avail.y; y += kSpacing)
        {
            for (float x = origin.x + kSpacing; x < origin.x + avail.x; x += kSpacing)
            {
                dl->AddCircleFilled(ImVec2(x, y), 1.5f, col);
            }
        }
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

    // Valores da fonte; "Simular" aplica os valores atuais
    double frequencyHz = kDefaultFrequencyHz;
    double amplitudeVolts = kDefaultAmplitudeVolts;
    double voltsPerDiv = kDefaultVoltsPerDiv;
    ThemeId themeId = ThemeId::Dark;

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
    applyImGuiStyle(themeId);
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    {
        // Os recursos precisam ser destruídos antes do contexto OpenGL, por isso ficam num bloco próprio
        TraceRenderer grid{Primitive::Lines};
        grid.setVertices(buildGridVertices(10, 8)); // 10 horizontais e 8 verticais, como no VSM

        TraceRenderer trace{Primitive::Triangles};
        PhosphorRenderer phosphor;
        phosphor.resize(kScopeWidthPx, kScopeHeightPx);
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

            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            const AppLayout layout = computeLayout(static_cast<float>(width), static_cast<float>(height));

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            // Barra de ferramentas: ações ainda não implementadas ficam desabilitadas
            if (beginAt("##toolbar", layout.toolbar, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar))
            {
                ImGui::BeginDisabled();
                ImGui::Button("Novo");
                ImGui::SameLine();
                ImGui::Button("Abrir");
                ImGui::SameLine();
                ImGui::Button("Salvar");
                ImGui::EndDisabled();
                ImGui::SameLine();
                if (ImGui::Button("Executar"))
                {
                    simulate();
                }
                ImGui::SameLine();
                ImGui::BeginDisabled();
                ImGui::Button("Parar");
                ImGui::EndDisabled();
                ImGui::SameLine();

                // Tema: o estilo do ImGui acompanha a troca
                ImGui::SetNextItemWidth(120.0f);
                int themeIndex = static_cast<int>(themeId);
                if (ImGui::Combo("Tema", &themeIndex, "Escuro\0Claro\0"))
                {
                    themeId = static_cast<ThemeId>(themeIndex);
                    applyImGuiStyle(themeId);
                }
                ImGui::SameLine();
                ImGui::TextDisabled("circuito de exemplo: RC");
                ImGui::SameLine(ImGui::GetWindowWidth() - 220.0f);
                ImGui::Text("%.0f FPS  %s", ImGui::GetIO().Framerate,
                            reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
            }
            ImGui::End();

            // Cores do tema escolhido neste quadro
            const Theme &theme = themeFor(themeId);

            // Biblioteca de componentes (lista estática nesta etapa)
            if (beginAt("Biblioteca", layout.library))
            {
                if (ImGui::TreeNodeEx("Passivos", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    ImGui::BulletText("Resistor");
                    ImGui::BulletText("Capacitor");
                    ImGui::BulletText("Indutor");
                    ImGui::TreePop();
                }
                if (ImGui::TreeNodeEx("Fontes", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    ImGui::BulletText("Fonte DC");
                    ImGui::BulletText("Fonte de corrente");
                    ImGui::BulletText("Senoidal");
                    ImGui::BulletText("Pulso");
                    ImGui::TreePop();
                }
                if (ImGui::TreeNodeEx("Ativos", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    ImGui::BulletText("Amp op");
                    ImGui::TreePop();
                }
                if (ImGui::TreeNodeEx("Conexões", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    ImGui::BulletText("Terra");
                    ImGui::BulletText("Nó");
                    ImGui::TreePop();
                }
            }
            ImGui::End();

            // Canvas do esquema (fundo com grade; edição chega na etapa 3.2)
            if (beginAt("Esquema", layout.canvas))
            {
                drawCanvasDots(theme.canvasDot);
                ImGui::TextDisabled("Esquema editável na etapa 3.2");
            }
            ImGui::End();

            // Inspetor (sem seleção nesta etapa)
            if (beginAt("Inspetor", layout.inspector))
            {
                ImGui::TextDisabled("Nenhum item selecionado");
            }
            ImGui::End();

            // Fonte senoidal: controles que já funcionam
            if (beginAt("Fonte senoidal", layout.sourceControls))
            {
                ImGui::InputDouble("Frequencia (Hz)", &frequencyHz, 100.0, 1000.0, "%.0f");
                ImGui::InputDouble("Amplitude (V)", &amplitudeVolts, 0.1, 1.0, "%.2f");
                if (ImGui::Button("Simular"))
                {
                    simulate();
                }
                ImGui::TextWrapped("%s", message.c_str());
            }
            ImGui::End();

            // Controles do osciloscópio: canal, base de tempo e gatilho (estáticos nesta etapa)
            if (beginAt("Osciloscopio", layout.scopeControls))
            {
                ImGui::Checkbox("Halo do brilho", &halo);
                ImGui::Separator();
                ImGui::Text("Canal Y: v(n2), %.2f V/div", voltsPerDiv);
                ImGui::InputDouble("V/div", &voltsPerDiv, 0.01, 0.1, "%.2f");
                ImGui::Text("Janela: %.0f periodos (%.2f ms)", kWindowPeriods,
                            frequencyHz > 0.0 ? kWindowPeriods * 1000.0 / frequencyHz : 0.0);
                ImGui::Text("Fósforo: meia-vida de %.0f ms", kPhosphorHalfLifeSeconds * 1000.0);
                ImGui::Separator();
                ImGui::TextDisabled("Base de tempo, gatilho, cursores: etapa 5");
            }
            ImGui::End();

            ImGui::Render();

            // Fundo da janela inteira, na cor do tema
            glViewport(0, 0, width, height);
            glClearColor(theme.clearColor.x, theme.clearColor.y, theme.clearColor.z, theme.clearColor.w);
            glClear(GL_COLOR_BUFFER_BIT);

            // Área do gráfico: origem no canto inferior esquerdo
            const int gx = static_cast<int>(layout.scopeGraphic.x);
            const int gy = height - static_cast<int>(layout.scopeGraphic.y + layout.scopeGraphic.h);

            // O osciloscópio tem fundo escuro nos dois temas: limpa só essa área com a cor dele
            glEnable(GL_SCISSOR_TEST);
            glScissor(gx, gy, kScopeWidthPx, kScopeHeightPx);
            glClearColor(theme.scopeBackground.x, theme.scopeBackground.y,
                         theme.scopeBackground.z, theme.scopeBackground.w);
            glClear(GL_COLOR_BUFFER_BIT);
            glDisable(GL_SCISSOR_TEST);

            // Traço: viewport restrito à área do gráfico
            glViewport(gx, gy, kScopeWidthPx, kScopeHeightPx);

            // Fração renovada por quadro: a mesma no apagamento e no brilho do feixe.
            const double retained = scope::retainedFraction(dt, kPhosphorHalfLifeSeconds);
            const float step = static_cast<float>(1.0 - retained);

            grid.draw(theme.scopeGrid.x, theme.scopeGrid.y, theme.scopeGrid.z);
            phosphor.beginFrame(step);
            phosphor.drawBeam(trace, step * 0.2f, step * 1.0f, step * 0.5f);

            const float glowGain = halo ? kGlowGain : 0.0f;
            phosphor.present(kScopeWidthPx, kScopeHeightPx, glowGain);

            // Interface por cima do traço: volta a usar a janela inteira
            glViewport(0, 0, width, height);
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