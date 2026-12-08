#pragma once
#include <vector>

namespace perf {

// Mediana da amostra. É robusta a valores extremos, ao contrário da média.
// Lança std::invalid_argument se a amostra estiver vazia.
double median(const std::vector<double>& values);

}  // namespace perf