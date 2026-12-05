#include "GulosoRandomizado.h"

#include <stdexcept>
#include <utility>

#include "Construtivo.h"

ResultadoRandomizado executarGulosoRandomizado(const Grafo& g, double alfa, int iteracoes,
                                               std::mt19937& rng) {
    if (!(alfa > 0.0 && alfa <= 1.0)) {
        throw std::invalid_argument("alfa deve estar no intervalo (0, 1]");
    }
    if (iteracoes < 30) {
        throw std::invalid_argument("numero de iteracoes deve ser >= 30");
    }

    ResultadoRandomizado resultado;
    long long somaFolhas = 0;

    for (int i = 0; i < iteracoes; ++i) {
        Solucao atual = construir(g, alfa, rng);
        somaFolhas += atual.folhas;
        if (i == 0 || atual.folhas > resultado.melhorSolucao.folhas) {
            resultado.melhorSolucao = std::move(atual);
        }
    }

    resultado.mediaFolhas = static_cast<double>(somaFolhas) / iteracoes;
    return resultado;
}
