#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "Construtivo.h"
#include "GulosoRandomizado.h"
#include "LeitorInstancia.h"
#include "Registro.h"

namespace {

struct Parametros {
    std::string instancia;
    std::string algoritmo = "guloso";
    bool alfaInformado = false;
    double alfa = 0.0;
    bool iterInformado = false;
    int iteracoes = 30;
    bool sementeInformada = false;
    unsigned long semente = 0;
    std::string arquivoCsv;  // vazio = nao registra
};

void imprimirUso(const char* prog) {
    std::cerr << "uso: " << prog
              << " <instancia> [--alg guloso|randomizado] [--alfa A] [--iter N] [--seed S] [--csv arquivo]\n"
              << "  <instancia>  arquivo no formato do benchmark (V:, E:, lista de arestas)\n"
              << "  --alg        algoritmo a executar: guloso (padrao) ou randomizado\n"
              << "  --alfa A     parametro da LRC em (0, 1] (obrigatorio para randomizado)\n"
              << "  --iter N     numero de iteracoes >= 30 (opcional para randomizado; padrao: 30)\n"
              << "  --seed S     semente de randomizacao; sem ela, e gerada pela data/hora\n"
              << "  --csv arq    acrescenta uma linha com os dados da execucao ao CSV\n";
}

// Nome da instancia sem pasta e sem extensao: "instancias/X/V0030_d10.txt" -> "V0030_d10".
std::string nomeDaInstancia(const std::string& caminho) {
    const auto barra = caminho.find_last_of("/\\");
    std::string nome = barra == std::string::npos ? caminho : caminho.substr(barra + 1);
    const auto ponto = nome.find_last_of('.');
    return ponto == std::string::npos ? nome : nome.substr(0, ponto);
}

template <typename Parser>
auto lerNumero(const std::string& valor, const std::string& opcao, Parser parser) {
    if (valor.empty() || std::isspace(static_cast<unsigned char>(valor.front()))) {
        throw std::invalid_argument("valor invalido para " + opcao + ": " + valor);
    }
    std::size_t pos = 0;
    try {
        auto num = parser(valor, &pos);
        if (pos != valor.size()) {
            throw std::invalid_argument("valor invalido para " + opcao + ": " + valor);
        }
        return num;
    } catch (const std::exception&) {
        throw std::invalid_argument("valor invalido para " + opcao + ": " + valor);
    }
}

double lerDouble(const std::string& valor, const std::string& opcao) {
    const double num = lerNumero(valor, opcao, [](const std::string& s, std::size_t* pos) {
        return std::stod(s, pos);
    });
    if (!std::isfinite(num)) {
        throw std::invalid_argument("valor invalido para " + opcao + ": " + valor);
    }
    return num;
}

int lerInteiro(const std::string& valor, const std::string& opcao) {
    return lerNumero(valor, opcao, [](const std::string& s, std::size_t* pos) {
        return std::stoi(s, pos);
    });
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
        } else if (arg == "--alfa") {
            p.alfa = lerDouble(proximo(), "--alfa");
            p.alfaInformado = true;
        } else if (arg == "--iter") {
            p.iteracoes = lerInteiro(proximo(), "--iter");
            p.iterInformado = true;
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

    if (p.algoritmo == "guloso") {
        if (p.alfaInformado) throw std::invalid_argument("opcao --alfa nao se aplica ao algoritmo guloso");
        if (p.iterInformado) throw std::invalid_argument("opcao --iter nao se aplica ao algoritmo guloso");
    } else if (p.algoritmo == "randomizado") {
        if (!p.alfaInformado) throw std::invalid_argument("algoritmo randomizado exige --alfa A no intervalo (0, 1]");
        if (!(p.alfa > 0.0 && p.alfa <= 1.0)) throw std::invalid_argument("alfa deve estar no intervalo (0, 1]");
        if (p.iteracoes < 30) throw std::invalid_argument("iteracoes deve ser um inteiro >= 30");
    } else {
        throw std::invalid_argument("algoritmo desconhecido: " + p.algoritmo);
    }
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
        Solucao sol;
        double mediaFolhas = 0.0;
        if (p.algoritmo == "guloso") {
            sol = construir(g, 0.0, rng);  // guloso: alfa = 0
        } else {
            ResultadoRandomizado res = executarGulosoRandomizado(g, p.alfa, p.iteracoes, rng);
            sol = std::move(res.melhorSolucao);
            mediaFolhas = res.mediaFolhas;
        }
        std::chrono::duration<double> tempo = std::chrono::steady_clock::now() - inicio;

        std::cout << "instancia: " << p.instancia << "\n"
                  << "vertices: " << g.n() << "  arestas: " << g.m() << "\n"
                  << "algoritmo: " << p.algoritmo << "\n";
        if (p.algoritmo == "randomizado") {
            std::cout << "alfa: " << p.alfa << "\n"
                      << "iteracoes: " << p.iteracoes << "\n";
        }
        std::cout << "semente: " << p.semente << "\n"
                  << "tempo_s: " << tempo.count() << "\n"
                  << "folhas: " << sol.folhas << "\n";
        if (p.algoritmo == "randomizado") {
            std::cout << "media_folhas: " << mediaFolhas << "\n";
        }
        std::cout << "arvore (" << sol.arestas.size()
                  << " arestas; cole as linhas abaixo em https://csacademy.com/app/graph_editor/):\n";
        for (const auto& [u, v] : sol.arestas) std::cout << u + 1 << " " << v + 1 << "\n";

        if (!p.arquivoCsv.empty()) {
            RegistroExecucao r;
            r.instancia = nomeDaInstancia(p.instancia);
            r.algoritmo = p.algoritmo;
            if (p.algoritmo == "randomizado") {
                std::ostringstream ssAlfa;
                ssAlfa << p.alfa;
                r.alfa = ssAlfa.str();
                r.iteracoes = std::to_string(p.iteracoes);
            }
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
