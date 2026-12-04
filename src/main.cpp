#include <chrono>
#include <exception>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

#include "Construtivo.h"
#include "LeitorInstancia.h"
#include "Registro.h"

namespace {

struct Parametros {
    std::string instancia;
    std::string algoritmo = "guloso";
    bool sementeInformada = false;
    unsigned long semente = 0;
    std::string arquivoCsv;  // vazio = nao registra
};

void imprimirUso(const char* prog) {
    std::cerr << "uso: " << prog << " <instancia> [--alg guloso] [--seed S] [--csv arquivo]\n"
              << "  <instancia>  arquivo no formato do benchmark (V:, E:, lista de arestas)\n"
              << "  --alg        algoritmo a executar (por enquanto: guloso)\n"
              << "  --seed S     semente de randomizacao; sem ela, e gerada pela data/hora\n"
              << "  --csv arq    acrescenta uma linha com os dados da execucao ao CSV\n";
}

// Nome da instancia sem pasta e sem extensao: "instancias/X/V0030_d10.txt" -> "V0030_d10".
std::string nomeDaInstancia(const std::string& caminho) {
    std::string nome = caminho.substr(caminho.find_last_of('/') + 1);
    const auto ponto = nome.find_last_of('.');
    return ponto == std::string::npos ? nome : nome.substr(0, ponto);
}

Parametros lerParametros(int argc, char* argv[]) {
    Parametros p;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto proximo = [&]() -> std::string {
            if (i + 1 >= argc) throw std::invalid_argument("faltou o valor de " + arg);
            return argv[++i];
        };
        if (arg == "--alg") {
            p.algoritmo = proximo();
        } else if (arg == "--seed") {
            const std::string valor = proximo();
            if (valor.empty() || valor.find_first_not_of("0123456789") != std::string::npos) {
                throw std::invalid_argument("semente deve ser um inteiro nao negativo: " + valor);
            }
            p.semente = std::stoul(valor);
            p.sementeInformada = true;
        } else if (arg == "--csv") {
            p.arquivoCsv = proximo();
        } else if (!arg.empty() && arg[0] == '-') {
            throw std::invalid_argument("opcao desconhecida: " + arg);
        } else if (p.instancia.empty()) {
            p.instancia = arg;
        } else {
            throw std::invalid_argument("argumento a mais: " + arg);
        }
    }
    if (p.instancia.empty()) throw std::invalid_argument("informe o arquivo da instancia");
    if (p.algoritmo != "guloso") throw std::invalid_argument("algoritmo desconhecido: " + p.algoritmo);
    return p;
}

}  // namespace

int main(int argc, char* argv[]) {
    Parametros p;
    try {
        p = lerParametros(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "erro: " << e.what() << "\n";
        imprimirUso(argv[0]);
        return 1;
    }

    // Semente: gerada uma unica vez em todo o programa, a partir da data/hora,
    // e impressa para que a execucao possa ser repetida com --seed.
    if (!p.sementeInformada) {
        p.semente = static_cast<unsigned long>(
            std::chrono::system_clock::now().time_since_epoch().count() & 0xffffffffUL);
    }
    std::mt19937 rng(static_cast<std::mt19937::result_type>(p.semente));

    try {
        Grafo g = lerInstancia(p.instancia);

        auto inicio = std::chrono::steady_clock::now();
        Solucao sol = construir(g, 0.0, rng);  // guloso: alfa = 0
        std::chrono::duration<double> tempo = std::chrono::steady_clock::now() - inicio;

        std::cout << "instancia: " << p.instancia << "\n"
                  << "vertices: " << g.n() << "  arestas: " << g.m() << "\n"
                  << "algoritmo: " << p.algoritmo << "\n"
                  << "semente: " << p.semente << "\n"
                  << "tempo_s: " << tempo.count() << "\n"
                  << "folhas: " << sol.folhas << "\n"
                  << "arvore (" << sol.arestas.size()
                  << " arestas; cole as linhas abaixo em https://csacademy.com/app/graph_editor/):\n";
        for (const auto& [u, v] : sol.arestas) std::cout << u + 1 << " " << v + 1 << "\n";

        if (!p.arquivoCsv.empty()) {
            RegistroExecucao r;
            r.instancia = nomeDaInstancia(p.instancia);
            r.algoritmo = p.algoritmo;
            r.semente = p.semente;
            r.tempoSegundos = tempo.count();
            r.folhas = sol.folhas;
            registrarExecucao(p.arquivoCsv, r);
        }
    } catch (const std::exception& e) {
        std::cerr << "erro: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
