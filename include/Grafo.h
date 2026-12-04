#ifndef GRAFO_H
#define GRAFO_H

#include <vector>

// Grafo simples, nao direcionado e nao ponderado (formato do Tema A).
// Representacao: lista de adjacencia.
// Vertices sao indexados internamente de 0 a n-1; nos arquivos de instancia
// eles vao de 1 a n, entao quem le/imprime converte (+1 / -1).
class Grafo {
public:
    explicit Grafo(int n = 0);

    // Adiciona a aresta {u, v}. Lacos (u == v) sao ignorados.
    // Arestas repetidas sao removidas em finalizar().
    void adicionarAresta(int u, int v);

    // Ordena as listas de adjacencia e remove arestas repetidas.
    // Deve ser chamada uma vez, depois de inserir todas as arestas.
    void finalizar();

    int n() const { return static_cast<int>(adj_.size()); }
    long long m() const { return m_; }
    int grau(int v) const { return static_cast<int>(adj_[v].size()); }
    const std::vector<int>& vizinhos(int v) const { return adj_[v]; }

    // true se todos os vertices sao alcancaveis a partir do vertice 0 (BFS).
    bool ehConexo() const;

private:
    std::vector<std::vector<int>> adj_;
    long long m_ = 0;
};

#endif
