#ifndef GULOSO_RANDOMIZADO_H
#define GULOSO_RANDOMIZADO_H

#include <random>

#include "Grafo.h"
#include "Solucao.h"

// Resultado do algoritmo guloso randomizado ao longo de varias iteracoes.
struct ResultadoRandomizado {
    Solucao melhorSolucao;
    double mediaFolhas = 0.0;
};

// Executa o algoritmo construtivo com LRC por `iteracoes` vezes usando `alfa`,
// retornando a melhor solucao encontrada e a media de folhas das iteracoes.
// Lanca std::invalid_argument se alfa nao estiver em (0, 1] ou iteracoes < 30.
ResultadoRandomizado executarGulosoRandomizado(const Grafo& g, double alfa, int iteracoes,
                                               std::mt19937& rng);

#endif
