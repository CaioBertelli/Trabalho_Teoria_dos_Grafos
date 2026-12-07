#ifndef GULOSO_REATIVO_H
#define GULOSO_REATIVO_H

#include <random>
#include <vector>

#include "Grafo.h"
#include "Solucao.h"

struct ResultadoReativo {
    Solucao melhorSolucao;
    double mediaFolhas = 0.0;
    double alfaMelhor = 0.0;
    std::vector<double> probabilidades;
};

ResultadoReativo executarGulosoReativo(const Grafo& g, const std::vector<double>& alfas, int iteracoes, int bloco, std::mt19937& rng);

#endif