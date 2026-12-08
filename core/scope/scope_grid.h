#pragma once
#include <vector>

namespace scope {

// Segmento em coordenadas NDC (-1 a 1)
struct GridSegment {
    double x1;
    double y1;
    double x2;
    double y2;
};

// Grade com dx+1 linhas verticais e dy+1 horizontais, cobrindo a tela inteira.
// Lanca std::invalid_argument se alguma contagem de divisoes for menor que 1.
std::vector<GridSegment> gridSegments(int divisionsX, int divisionsY);

}  // namespace scope