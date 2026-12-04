#include "LeitorInstancia.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

// Os arquivos vem com quebra de linha do Windows (CRLF): tira o '\r' final.
void removerCR(std::string& linha) {
    if (!linha.empty() && linha.back() == '\r') linha.pop_back();
}

std::string erro(const std::string& caminho, long long numLinha, const std::string& msg) {
    return caminho + ":" + std::to_string(numLinha) + ": " + msg;
}

// Le uma linha do tipo "V: 30" ou "E: 44" e devolve o numero.
long long lerCabecalho(std::ifstream& in, const std::string& caminho, long long numLinha,
                       const std::string& rotulo) {
    std::string linha;
    if (!std::getline(in, linha)) throw std::runtime_error(erro(caminho, numLinha, "arquivo terminou cedo"));
    removerCR(linha);
    std::istringstream ss(linha);
    std::string r;
    long long valor;
    if (!(ss >> r >> valor) || r != rotulo) {
        throw std::runtime_error(erro(caminho, numLinha, "esperado '" + rotulo + " <numero>'"));
    }
    return valor;
}

}  // namespace

Grafo lerInstancia(const std::string& caminho) {
    std::ifstream in(caminho);
    if (!in) throw std::runtime_error("nao foi possivel abrir " + caminho);

    const long long n = lerCabecalho(in, caminho, 1, "V:");
    const long long m = lerCabecalho(in, caminho, 2, "E:");
    if (n <= 0) throw std::runtime_error(erro(caminho, 1, "numero de vertices invalido"));

    std::string linha;
    std::getline(in, linha);  // linha 3: "Edge_Id Vi Vj"

    Grafo g(static_cast<int>(n));
    long long numLinha = 3;
    for (long long i = 1; i <= m; ++i) {
        ++numLinha;
        if (!std::getline(in, linha)) {
            throw std::runtime_error(erro(caminho, numLinha, "esperadas " + std::to_string(m) +
                                                                " arestas, arquivo terminou na " +
                                                                std::to_string(i - 1)));
        }
        removerCR(linha);

        // A coluna Edge_Id tem largura fixa: a partir de e1000000 ela encosta
        // na coluna Vi (ex.: "e10000001246 1460" = aresta e1000000, 1246-1460).
        // Por isso nao separamos por espaco: removemos o prefixo "e<i>" esperado
        // e lemos os dois vertices do restante.
        const std::string prefixo = "e" + std::to_string(i);
        if (linha.compare(0, prefixo.size(), prefixo) != 0) {
            throw std::runtime_error(erro(caminho, numLinha, "esperado identificador " + prefixo));
        }
        std::istringstream ss(linha.substr(prefixo.size()));
        long long u, v;
        if (!(ss >> u >> v)) throw std::runtime_error(erro(caminho, numLinha, "aresta mal formada"));
        if (u < 1 || u > n || v < 1 || v > n) {
            throw std::runtime_error(erro(caminho, numLinha, "vertice fora do intervalo 1.." + std::to_string(n)));
        }
        g.adicionarAresta(static_cast<int>(u - 1), static_cast<int>(v - 1));
    }

    g.finalizar();
    return g;
}
