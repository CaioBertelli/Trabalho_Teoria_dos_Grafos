#ifndef SOLUCAO_H
#define SOLUCAO_H

#include <utility>
#include <vector>

// Arvore geradora representada pela lista de arestas (vertices 0..n-1)
// e pelo valor da funcao objetivo: numero de folhas (vertices de grau 1).
struct Solucao {
    std::vector<std::pair<int, int>> arestas;
    int folhas = 0;
};

// Conta os vertices de grau 1 na arvore formada pelas arestas dadas.
int contarFolhas(int n, const std::vector<std::pair<int, int>>& arestas);

#endif
