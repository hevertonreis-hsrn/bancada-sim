#pragma once

// Mede o tempo de GPU de um trecho de desenho com consultas GL_TIME_ELAPSED.
// A leitura não bloqueia: entrega uma medição antiga, só quando ela já está pronta.
class GpuTimer
{
public:
    GpuTimer();
    ~GpuTimer();
    GpuTimer(const GpuTimer &) = delete;
    GpuTimer &operator=(const GpuTimer &) = delete;

    void begin();
    void end();

    // Entrega a medição mais antiga ainda não lida, se já estiver pronta. Em milissegundos.
    bool readOldest(double &ms);

private:
    static constexpr int kSlots = 3;
    unsigned int queries_[kSlots] = {};
    int nextWrite_ = 0; // slot onde a próxima medição é gravada
    int pending_ = 0;   // medições gravadas e ainda não lidas
};