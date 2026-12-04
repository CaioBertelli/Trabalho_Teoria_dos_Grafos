#include "Solucao.h"

int contarFolhas(int n, const std::vector<std::pair<int, int>>& arestas) {
    std::vector<int> grau(n, 0);
    for (const auto& [u, v] : arestas) {
        ++grau[u];
        ++grau[v];
    }
    int folhas = 0;
    for (int g : grau) {
        if (g == 1) ++folhas;
    }
    return folhas;
}
