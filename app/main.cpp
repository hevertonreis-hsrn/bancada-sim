#define GLFW_INCLUDE_NONE
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "gpu/gpu_timer.h"
#include "perf/statistics.h"
#include "scope/phosphor.h"
#include "scope/phosphor_renderer.h"
#include "scope/scope_grid.h"
#include "scope/scope_math.h"
#include "scope/subframe.h"
#include "scope/trace_geometry.h"
#include "scope/trace_renderer.h"

namespace
{

    constexpr double kPi = 3.14159265358979323846;
    constexpr std::size_t kColumns = 1600; // uma coluna por pixel, na largura atual
    constexpr double kWindowWidthPx = 1600.0;
    constexpr double kPhosphorHalfLifeSeconds = 0.2; // tempo até metade da intensidade cair
    constexpr int kSubframes = 4;                    // fases intermediárias por quadro
    constexpr float kGlowGain = 0.6f;                // força do halo quando ligado
    constexpr std::size_t kReportEvery = 120;        // quadros entre dois relatórios de desempenho

    using Clock = std::chrono::steady_clock;

    double msBetween(Clock::time_point from, Clock::time_point to)
    {
        return std::chrono::duration<double, std::milli>(to - from).count();
    }

    // Tempos de cada etapa, em milissegundos, coletados entre dois relatórios
    struct FrameStats
    {
        std::vector<double> frame; // intervalo entre quadros
        std::vector<double> sine;  // gerar a senoide
        std::vector<double> build; // decimar e montar os triângulos
        std::vector<double> draw;  // enviar à GPU e desenhar o feixe
        std::vector<double> gpu;   // tempo de GPU do present, com o halo ligado ou não

        void clear()
        {
            frame.clear();
            sine.clear();
            build.clear();
            draw.clear();
            gpu.clear();
        }
    };

    void onGlfwError(int code, const char *description)
    {
        std::fprintf(stderr, "GLFW erro %d: %s\n", code, description);
    }

    // 10 ms de senoide de 2 Vp a 1 kHz, com passo de 1 µs; 'phase' desloca a onda no tempo
    std::vector<double> makeSineSamples(double phase)
    {
        constexpr double kAmplitude = 2.0;
        constexpr double kFrequency = 1000.0;
        constexpr double kStep = 1e-6;
        constexpr std::size_t kCount = 10001;

        std::vector<double> samples;
        samples.reserve(kCount);
        for (std::size_t i = 0; i < kCount; ++i)
        {
            samples.push_back(kAmplitude * std::sin(2.0 * kPi * kFrequency * i * kStep + phase));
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
        // Os recursos precisam ser destruídos antes do contexto OpenGL, por isso ficam num bloco próprio
        TraceRenderer grid{Primitive::Lines};
        grid.setVertices(buildGridVertices(10, 8)); // 10 horizontais e 8 verticais, como no VSM

        TraceRenderer trace{Primitive::Triangles};
        trace.setVertices(buildTraceVertices(makeSineSamples(0.0), kColumns, 1.0));

        PhosphorRenderer phosphor;
        GpuTimer gpuPresent;

        bool animate = false;
        bool wasAnimating = false;
        bool halo = true;
        double builtPhase = 0.0;    // fase usada no último envio de vértices do traço
        double previousPhase = 0.0; // fase do quadro anterior, para gerar os subquadros
        double lastTime = glfwGetTime();
        FrameStats stats;

        while (!glfwWindowShouldClose(window))
        {
            glfwPollEvents();

            const double now = glfwGetTime();
            const double dt = now - lastTime;
            lastTime = now;
            stats.frame.push_back(dt * 1000.0);

            // Com animação, a fase avança no tempo: 2 voltas por segundo, ajuste aqui
            const double phase = 2.0 * kPi * 2.0 * now;

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin("Bancada");
            ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
            ImGui::Text("GPU: %s", reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
            ImGui::Text("Traço: %zu colunas", kColumns);
            ImGui::Text("Fósforo: meia-vida de %.0f ms", kPhosphorHalfLifeSeconds * 1000.0);
            ImGui::Text("Subquadros por quadro: %d", kSubframes);
            ImGui::Checkbox("Animar fase (teste do rastro)", &animate);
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
            if (animate)
            {
                // Ao ligar a animação, começa na fase atual para não haver salto
                if (!wasAnimating)
                    previousPhase = phase;

                // Subquadros: fases intermediárias entre o quadro anterior e este,
                // cada uma com uma parte igual da intensidade do quadro
                const auto phases = scope::subframePhases(previousPhase, phase, kSubframes);
                const float subStep = static_cast<float>(scope::subframeIntensity(step, kSubframes));
                for (double p : phases)
                {
                    const auto t0 = Clock::now();
                    const auto samplesOfPhase = makeSineSamples(p);
                    const auto t1 = Clock::now();
                    const auto xy = buildTraceVertices(samplesOfPhase, kColumns, 1.0);
                    const auto t2 = Clock::now();
                    trace.setVertices(xy);
                    phosphor.drawBeam(trace, subStep * 0.2f, subStep * 1.0f, subStep * 0.5f);
                    const auto t3 = Clock::now();

                    stats.sine.push_back(msBetween(t0, t1));
                    stats.build.push_back(msBetween(t1, t2));
                    stats.draw.push_back(msBetween(t2, t3));
                }

                previousPhase = phase;
                builtPhase = phase;
            }
            else
            {
                // Sem animação, o traço fica na fase 0: reenvia os vértices só uma vez, ao parar
                if (builtPhase != 0.0)
                {
                    trace.setVertices(buildTraceVertices(makeSineSamples(0.0), kColumns, 1.0));
                    builtPhase = 0.0;
                }
                phosphor.drawBeam(trace, step * 0.2f, step * 1.0f, step * 0.5f);
            }
            wasAnimating = animate;

            // Halo ligado: ganho positivo; desligado: ganho zero, e o desfoque é pulado
            const float glowGain = halo ? kGlowGain : 0.0f;

            gpuPresent.begin();
            phosphor.present(width, height, glowGain);
            gpuPresent.end();

            // A medição mais antiga pode ainda não estar pronta: nesse caso ela sai no quadro seguinte
            double gpuMs = 0.0;
            if (gpuPresent.readOldest(gpuMs))
                stats.gpu.push_back(gpuMs);

            // A interface vem por último, para ficar por cima
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);

            // Relatório: medianas, para não deixar um pico isolado distorcer o resultado
            if (stats.frame.size() >= kReportEvery)
            {
                std::printf("[perf] quadro %.2f ms", perf::median(stats.frame));
                if (!stats.sine.empty())
                {
                    std::printf(" | senoide %.3f ms | vertices %.3f ms | envio+desenho %.3f ms",
                                perf::median(stats.sine),
                                perf::median(stats.build),
                                perf::median(stats.draw));
                }
                std::printf(" (medianas de %zu quadros)\n", stats.frame.size());

                if (!stats.gpu.empty())
                {
                    std::printf("[gpu] present (halo %s): mediana %.3f ms (%zu amostras)\n",
                                halo ? "ligado" : "desligado",
                                perf::median(stats.gpu),
                                stats.gpu.size());
                }
                stats.clear();
            }
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}