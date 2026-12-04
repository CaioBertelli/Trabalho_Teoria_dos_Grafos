#include "Construtivo.h"

#include <stdexcept>
#include <vector>

namespace {

// Escolhe um candidato pela regra da LRC.
//   valor[c]: criterio guloso do candidato c (maior e melhor)
//   alfa = 0: o de maior valor; empate -> menor indice (deterministico)
//   alfa > 0: sorteio uniforme entre os c com valor[c] >= max - alfa*(max - min)
int escolherNaLRC(const std::vector<int>& candidatos, const std::vector<int>& valor, double alfa,
                  std::mt19937& rng) {
    int vMax = valor[candidatos[0]], vMin = valor[candidatos[0]];
    int melhor = candidatos[0];
    for (int c : candidatos) {
        if (valor[c] > vMax || (valor[c] == vMax && c < melhor)) {
            vMax = valor[c];
            melhor = c;
        }
        if (valor[c] < vMin) vMin = valor[c];
    }
    if (alfa <= 0.0) return melhor;

    const double limite = vMax - alfa * (vMax - vMin);
    std::vector<int> lrc;
    for (int c : candidatos) {
        if (valor[c] >= limite) lrc.push_back(c);
    }
    std::uniform_int_distribution<int> sorteio(0, static_cast<int>(lrc.size()) - 1);
    return lrc[sorteio(rng)];
}

}  // namespace

Solucao construir(const Grafo& g, double alfa, std::mt19937& rng) {
    const int n = g.n();
    Solucao sol;
    if (n <= 1) return sol;

    std::vector<bool> naArvore(n, false);
    // ganho[v] = numero de vizinhos de v que ainda estao fora da arvore.
    // Atualizado de forma incremental: quando w entra na arvore, cada vizinho
    // de w perde 1 de ganho. Custo total O(m) por construcao.
    std::vector<int> ganho(n);
    for (int v = 0; v < n; ++v) ganho[v] = g.grau(v);

    int tamanho = 0;
    auto inserirNaArvore = [&](int w) {
        naArvore[w] = true;
        ++tamanho;
        for (int x : g.vizinhos(w)) --ganho[x];
    };

    // Folhas da arvore que ainda podem ser expandidas (ganho > 0).
    std::vector<int> folhasAbertas;

    // Expande o vertice u: liga a ele todos os vizinhos que estao fora da arvore.
    auto expandir = [&](int u) {
        for (int x : g.vizinhos(u)) {
            if (!naArvore[x]) {
                inserirNaArvore(x);
                sol.arestas.emplace_back(u, x);
                folhasAbertas.push_back(x);
            }
        }
    };

    // 1. Raiz: escolhida pelo grau (no guloso, o vertice de maior grau).
    std::vector<int> todos(n);
    for (int v = 0; v < n; ++v) todos[v] = v;
    const int raiz = escolherNaLRC(todos, ganho, alfa, rng);
    inserirNaArvore(raiz);
    expandir(raiz);

    // 2. Expande folhas ate a arvore cobrir todos os vertices.
    while (tamanho < n) {
        // Tira da lista as folhas sem ganho: elas ficam folhas para sempre.
        std::vector<int> candidatos;
        candidatos.reserve(folhasAbertas.size());
        for (int f : folhasAbertas) {
            if (ganho[f] > 0) candidatos.push_back(f);
        }
        folhasAbertas.swap(candidatos);

        // Num grafo conexo sempre existe folha com ganho > 0 aqui: os vertices
        // internos ja tiveram todos os vizinhos incluidos na arvore.
        if (folhasAbertas.empty()) throw std::runtime_error("grafo desconexo: nao existe arvore geradora");

        const int escolhida = escolherNaLRC(folhasAbertas, ganho, alfa, rng);
        expandir(escolhida);  // depois disso ganho[escolhida] = 0 e ela sai da lista
    }

    sol.folhas = contarFolhas(n, sol.arestas);
    return sol;
}
