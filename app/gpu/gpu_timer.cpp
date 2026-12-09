#include <glad/gl.h>
#include "gpu_timer.h"

GpuTimer::GpuTimer()
{
    glGenQueries(kSlots, queries_);
}

GpuTimer::~GpuTimer()
{
    glDeleteQueries(kSlots, queries_);
}

void GpuTimer::begin()
{
    // Se os três slots estão cheios, descarta a medição mais antiga, ainda não lida.
    // Nesse caso o slot a ser gravado é justamente o dela.
    if (pending_ == kSlots)
        pending_--;
    glBeginQuery(GL_TIME_ELAPSED, queries_[nextWrite_]);
}

void GpuTimer::end()
{
    glEndQuery(GL_TIME_ELAPSED);
    nextWrite_ = (nextWrite_ + 1) % kSlots;
    pending_++;
}

bool GpuTimer::readOldest(double &ms)
{
    if (pending_ == 0)
        return false;

    const int oldest = (nextWrite_ - pending_ + kSlots) % kSlots;
    GLint available = 0;
    glGetQueryObjectiv(queries_[oldest], GL_QUERY_RESULT_AVAILABLE, &available);
    if (!available)
        return false;

    GLuint64 nanoseconds = 0;
    glGetQueryObjectui64v(queries_[oldest], GL_QUERY_RESULT, &nanoseconds);
    pending_--;
    ms = static_cast<double>(nanoseconds) / 1.0e6;
    return true;
}