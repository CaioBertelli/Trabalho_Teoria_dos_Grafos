#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "Construtivo.h"
#include "GulosoRandomizado.h"
#include "GulosoReativo.h"
#include "LeitorInstancia.h"
#include "Verificador.h"

namespace {

int verificacoes = 0;

void exigir(bool condicao, const std::string& mensagem) {
    ++verificacoes;
    if (!condicao) throw std::runtime_error(mensagem);
}

void exigirInvalido(const Grafo& g, const Solucao& sol, const std::string& erro) {
    const ResultadoVerificacao res = verificarSolucao(g, sol);
    exigir(!res.valido && res.erro == erro, "verificador: " + erro);
}

void exigirExcecao(const std::function<void()>& executar) {
    bool lancou = false;
    try {
        executar();
    } catch (const std::invalid_argument&) {
        lancou = true;
    }
    exigir(lancou, "parametro invalido foi aceito");
}

int otimoPorEnumeracao(const Grafo& g) {
    std::vector<std::pair<int, int>> arestas;
    for (int u = 0; u < g.n(); ++u) {
        for (int v : g.vizinhos(u)) {
            if (u < v) arestas.emplace_back(u, v);
        }
    }
    int melhor = -1;
    for (unsigned int mascara = 0; mascara < (1U << arestas.size()); ++mascara) {
        Solucao sol;
        for (std::size_t i = 0; i < arestas.size(); ++i) {
            if (mascara & (1U << i)) sol.arestas.push_back(arestas[i]);
        }
        if (sol.arestas.size() != static_cast<std::size_t>(g.n() - 1)) continue;
        sol.folhas = contarFolhas(g.n(), sol.arestas);
        if (verificarSolucao(g, sol).valido) melhor = std::max(melhor, sol.folhas);
    }
    return melhor;
}

void testarInstancias() {
    const std::vector<std::pair<std::string, int>> casos = {
        {"unitario", 0}, {"aresta", 2}, {"caminho5", 2}, {"estrela6", 5},
        {"ciclo6", 2}, {"completo5", 4}, {"expansao8", 5}
    };
    for (const auto& [nome, otimo] : casos) {
        const Grafo g = lerInstancia("testes/instancias/" + nome + ".txt");
        exigir(otimoPorEnumeracao(g) == otimo, "otimo: " + nome);
        for (unsigned int semente : {0U, 42U, 12345U}) {
            std::mt19937 rng(semente);
            Solucao sol = construir(g, 0.0, rng);
            exigir(verificarSolucao(g, sol).valido && sol.folhas == otimo, "guloso: " + nome);
            ResultadoRandomizado randomizado = executarGulosoRandomizado(g, 0.5, 30, rng);
            exigir(verificarSolucao(g, randomizado.melhorSolucao).valido, "randomizado: " + nome);
            exigir(randomizado.melhorSolucao.folhas == otimo, "melhor randomizado: " + nome);
            for (int bloco : {30, 40, 50}) {
                ResultadoReativo res = executarGulosoReativo(g, {0.1, 0.3, 0.5}, 301, bloco, rng);
                exigir(verificarSolucao(g, res.melhorSolucao).valido, "reativo: " + nome);
                exigir(res.melhorSolucao.folhas == otimo, "melhor reativo: " + nome);
                exigir(res.mediaFolhas >= 0.0 && res.mediaFolhas <= otimo, "media: " + nome);
                const double soma = std::accumulate(res.probabilidades.begin(), res.probabilidades.end(), 0.0);
                exigir(std::abs(soma - 1.0) < 1e-12, "normalizacao: " + nome);
                for (double p : res.probabilidades) {
                    exigir(std::isfinite(p) && p > 0.0, "probabilidade: " + nome);
                }
                if (nome == "unitario" || nome == "estrela6") {
                    for (double p : res.probabilidades) {
                        exigir(std::abs(p - 1.0 / 3.0) < 1e-12, "qualidades iguais: " + nome);
                    }
                }
            }
        }
        std::cout << "OK instancia " << nome << ": otimo " << otimo << "\n";
    }

    const Grafo g = lerInstancia("testes/instancias/expansao8.txt");
    std::mt19937 rng(42);
    const std::vector<std::pair<int, int>> esperadas = {
        {1, 0}, {1, 2}, {1, 4}, {1, 5}, {2, 6}, {2, 7}, {0, 3}
    };
    exigir(construir(g, 0.0, rng).arestas == esperadas, "guloso passo a passo");
}

void testarVerificador() {
    const Grafo g = lerInstancia("testes/instancias/completo5.txt");
    const Solucao estrela{{{0, 1}, {0, 2}, {0, 3}, {0, 4}}, 4};
    const ResultadoVerificacao res = verificarSolucao(g, estrela);
    exigir(res.valido && res.folhas == 4 && res.erro.empty(), "estrela valida");
    exigirInvalido(g, {{{0, 1}}, 2}, "solucao deve ter n-1 arestas");
    exigirInvalido(g, {{{0, 1}, {0, 2}, {0, 3}, {0, 4}, {1, 2}}, 3}, "solucao deve ter n-1 arestas");
    exigirInvalido(g, {{{-1, 1}, {0, 2}, {0, 3}, {0, 4}}, 4}, "vertice fora do intervalo 0..n-1");
    exigirInvalido(g, {{{0, 5}, {0, 2}, {0, 3}, {0, 4}}, 4}, "vertice fora do intervalo 0..n-1");
    exigirInvalido(g, {{{0, 0}, {0, 2}, {0, 3}, {0, 4}}, 4}, "solucao contem laco");
    exigirInvalido(g, {{{0, 1}, {1, 0}, {0, 3}, {0, 4}}, 4}, "solucao contem aresta repetida");
    exigirInvalido(g, {{{0, 1}, {0, 1}, {0, 3}, {0, 4}}, 4}, "solucao contem aresta repetida");
    exigirInvalido(g, {{{0, 1}, {1, 2}, {2, 0}, {3, 4}}, 2}, "solucao nao e conexa");
    Solucao incorreta = estrela;
    incorreta.folhas = 3;
    exigirInvalido(g, incorreta, "numero de folhas informado difere da recontagem");
    incorreta.folhas = -1;
    exigirInvalido(g, incorreta, "numero de folhas informado difere da recontagem");
    const Grafo caminho = lerInstancia("testes/instancias/caminho5.txt");
    exigirInvalido(caminho, estrela, "aresta da solucao nao existe no grafo");
    exigirInvalido(Grafo(), {}, "grafo sem vertices");
    const Grafo unitario(1);
    exigir(verificarSolucao(unitario, {}).valido, "unitario sem folhas");
    exigirInvalido(unitario, {{}, 1}, "numero de folhas informado difere da recontagem");
    Grafo desconexo(5);
    desconexo.adicionarAresta(0, 1);
    desconexo.adicionarAresta(1, 2);
    desconexo.adicionarAresta(2, 0);
    desconexo.adicionarAresta(3, 4);
    desconexo.finalizar();
    exigirInvalido(desconexo, {{{0, 1}, {1, 2}, {2, 0}, {3, 4}}, 2}, "solucao nao e conexa");
    std::cout << "OK verificador e solucoes adulteradas\n";
}

void testarReativo() {
    Grafo g(20);
    for (int v = 1; v < g.n(); ++v) g.adicionarAresta(v - 1, v);
    for (int u = 0; u < g.n(); ++u) {
        for (int v = u + 2; v < g.n(); ++v) {
            if ((u * 7 + v * 11) % 9 < 2) g.adicionarAresta(u, v);
        }
    }
    g.finalizar();
    const std::vector<double> alfas = {0.1, 0.5, 1.0};
    std::mt19937 rng1(42), rng2(42);
    const ResultadoReativo a = executarGulosoReativo(g, alfas, 300, 30, rng1);
    const ResultadoReativo b = executarGulosoReativo(g, alfas, 300, 30, rng2);
    exigir(a.melhorSolucao.arestas == b.melhorSolucao.arestas &&
           a.melhorSolucao.folhas == b.melhorSolucao.folhas &&
           a.mediaFolhas == b.mediaFolhas && a.alfaMelhor == b.alfaMelhor &&
           a.probabilidades == b.probabilidades && rng1 == rng2, "repetibilidade reativo");
    exigir(verificarSolucao(g, a.melhorSolucao).valido, "reativo em grafo com ciclos");
    exigir(std::find(alfas.begin(), alfas.end(), a.alfaMelhor) != alfas.end(), "alfa da melhor solucao");
    exigir(*std::max_element(a.probabilidades.begin(), a.probabilidades.end()) -
           *std::min_element(a.probabilidades.begin(), a.probabilidades.end()) > 1e-6,
           "probabilidades devem reagir a qualidades diferentes");
    exigir(a.mediaFolhas <= a.melhorSolucao.folhas && a.mediaFolhas >= 2.0, "media reativo");
    const ResultadoReativo unico = executarGulosoReativo(g, {0.5}, 300, 50, rng1);
    exigir(unico.alfaMelhor == 0.5 && unico.probabilidades == std::vector<double>{1.0}, "alfa unico");
    for (const auto& valores : std::vector<std::vector<double>>{
             {}, {0.0}, {-0.1}, {1.1}, {0.3, 0.3},
             {std::numeric_limits<double>::quiet_NaN()}, {std::numeric_limits<double>::infinity()}}) {
        exigirExcecao([&]() { executarGulosoReativo(g, valores, 300, 30, rng1); });
    }
    exigirExcecao([&]() { executarGulosoReativo(g, alfas, 299, 30, rng1); });
    for (int bloco : {-1, 0, 29, 51}) {
        exigirExcecao([&]() { executarGulosoReativo(g, alfas, 300, bloco, rng1); });
    }
    Grafo desconexo(2);
    bool lancou = false;
    try {
        executarGulosoReativo(desconexo, alfas, 300, 30, rng1);
    } catch (const std::runtime_error&) {
        lancou = true;
    }
    exigir(lancou, "reativo deve rejeitar grafo desconexo");
    std::cout << "OK reativo, probabilidades, repetibilidade e parametros\n";
}

}

int main() {
    try {
        testarVerificador();
        testarInstancias();
        testarReativo();
        std::cout << verificacoes << " verificacoes aprovadas\n";
    } catch (const std::exception& e) {
        std::cerr << "FALHOU: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
