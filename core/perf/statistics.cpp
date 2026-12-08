#include "perf/statistics.h"
#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace perf {

double median(const std::vector<double>& values) {
    if (values.empty()) {
        throw std::invalid_argument("a mediana precisa de pelo menos um valor");
    }

    // Copia para ordenar sem alterar a amostra original
    std::vector<double> sorted(values);
    std::sort(sorted.begin(), sorted.end());

    const std::size_t n = sorted.size();
    const std::size_t mid = n / 2;
    if (n % 2 == 1) {
        return sorted[mid];
    }
    return 0.5 * (sorted[mid - 1] + sorted[mid]);
}

}  // namespace perf