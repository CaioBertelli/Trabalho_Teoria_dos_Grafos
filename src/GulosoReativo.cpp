#include "GulosoReativo.h"

#include <stdexcept>
#include <utility>

#include "Construtivo.h"

ResultadoReativo executarGulosoReativo(const Grafo& g, const std::vector<double>& alfas,
                                      int iteracoes, int bloco, std::mt19937& rng) {
    if (alfas.empty()) throw std::invalid_argument("informe pelo menos um alfa");
    for (std::size_t j = 0; j < alfas.size(); ++j) {
        if (!(alfas[j] > 0.0 && alfas[j] <= 1.0)) {
            throw std::invalid_argument("alfas devem estar no intervalo (0, 1]");
        }
        for (std::size_t k = 0; k < j; ++k) {
            if (alfas[j] == alfas[k]) throw std::invalid_argument("alfas nao podem se repetir");
        }
    }
    if (iteracoes < 300) throw std::invalid_argument("numero de iteracoes deve ser >= 300");
    if (bloco < 30 || bloco > 50) throw std::invalid_argument("bloco deve estar entre 30 e 50");

    ResultadoReativo resultado;
    resultado.probabilidades.assign(alfas.size(), 1.0 / alfas.size());
    std::vector<long long> somaPorAlfa(alfas.size(), 0);
    std::vector<int> usos(alfas.size(), 0);
    long long somaFolhas = 0;

    for (int i = 0; i < iteracoes; ++i) {
        std::discrete_distribution<std::size_t> sorteio(resultado.probabilidades.begin(),
                                                       resultado.probabilidades.end());
        const std::size_t j = sorteio(rng);
        Solucao atual = construir(g, alfas[j], rng);
        somaFolhas += atual.folhas;
        somaPorAlfa[j] += atual.folhas;
        ++usos[j];
        if (i == 0 || atual.folhas > resultado.melhorSolucao.folhas) {
            resultado.melhorSolucao = std::move(atual);
            resultado.alfaMelhor = alfas[j];
        }

        if ((i + 1) % bloco == 0) {
            double somaQualidades = 0.0;
            for (std::size_t k = 0; k < alfas.size(); ++k) {
                double qualidade = 1.0;
                if (usos[k] > 0 && resultado.melhorSolucao.folhas > 0) {
                    const double media = static_cast<double>(somaPorAlfa[k]) / usos[k];
                    const double razao = media / resultado.melhorSolucao.folhas;
                    qualidade = razao * razao;
                }
                resultado.probabilidades[k] = qualidade;
                somaQualidades += qualidade;
            }
            for (double& p : resultado.probabilidades) p /= somaQualidades;
        }
    }

    resultado.mediaFolhas = static_cast<double>(somaFolhas) / iteracoes;
    return resultado;
}
