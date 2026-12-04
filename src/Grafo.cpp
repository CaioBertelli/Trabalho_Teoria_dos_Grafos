#include "Grafo.h"

#include <algorithm>
#include <queue>

Grafo::Grafo(int n) : adj_(n) {}

void Grafo::adicionarAresta(int u, int v) {
    if (u == v) return;  // laco nao faz parte de arvore geradora
    adj_[u].push_back(v);
    adj_[v].push_back(u);
}

void Grafo::finalizar() {
    long long somaGraus = 0;
    for (auto& lista : adj_) {
        std::sort(lista.begin(), lista.end());
        lista.erase(std::unique(lista.begin(), lista.end()), lista.end());
        somaGraus += static_cast<long long>(lista.size());
    }
    m_ = somaGraus / 2;
}

bool Grafo::ehConexo() const {
    if (n() == 0) return true;
    std::vector<bool> visitado(n(), false);
    std::queue<int> fila;
    fila.push(0);
    visitado[0] = true;
    int alcancados = 1;
    while (!fila.empty()) {
        int u = fila.front();
        fila.pop();
        for (int w : adj_[u]) {
            if (!visitado[w]) {
                visitado[w] = true;
                ++alcancados;
                fila.push(w);
            }
        }
    }
    return alcancados == n();
}
