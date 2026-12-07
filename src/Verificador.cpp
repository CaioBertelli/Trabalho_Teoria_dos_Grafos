#include "Verificador.h"

#include <algorithm>
#include <queue>
#include <set>
#include <vector>

ResultadoVerificacao verificarSolucao(const Grafo& g, const Solucao& sol) {
    ResultadoVerificacao resultado;
    const int n = g.n();
    if (n == 0) {
        resultado.erro = "grafo sem vertices";
        return resultado;
    }
    if (sol.arestas.size() != static_cast<std::size_t>(n - 1)) {
        resultado.erro = "solucao deve ter n-1 arestas";
        return resultado;
    }

    std::vector<std::vector<int>> adj(n);
    std::set<std::pair<int, int>> vistas;
    for (const auto& [u, v] : sol.arestas) {
        if (u < 0 || u >= n || v < 0 || v >= n) {
            resultado.erro = "vertice fora do intervalo 0..n-1";
            return resultado;
        }
        if (u == v) {
            resultado.erro = "solucao contem laco";
            return resultado;
        }
        if (!vistas.emplace(std::min(u, v), std::max(u, v)).second) {
            resultado.erro = "solucao contem aresta repetida";
            return resultado;
        }
        const auto& vizinhos = g.vizinhos(u);
        if (!std::binary_search(vizinhos.begin(), vizinhos.end(), v)) {
            resultado.erro = "aresta da solucao nao existe no grafo";
            return resultado;
        }
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    std::vector<bool> visitado(n, false);
    std::queue<int> fila;
    visitado[0] = true;
    fila.push(0);
    int alcancados = 1;
    while (!fila.empty()) {
        const int u = fila.front();
        fila.pop();
        for (int v : adj[u]) {
            if (!visitado[v]) {
                visitado[v] = true;
                ++alcancados;
                fila.push(v);
            }
        }
    }
    if (alcancados != n) {
        resultado.erro = "solucao nao e conexa";
        return resultado;
    }
    for (const auto& lista : adj) {
        if (lista.size() == 1) ++resultado.folhas;
    }
    if (resultado.folhas != sol.folhas) {
        resultado.erro = "numero de folhas informado difere da recontagem";
        return resultado;
    }
    resultado.valido = true;
    return resultado;
}
