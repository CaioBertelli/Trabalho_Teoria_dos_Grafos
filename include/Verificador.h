#ifndef VERIFICADOR_H
#define VERIFICADOR_H

#include <string>

#include "Grafo.h"
#include "Solucao.h"

struct ResultadoVerificacao {
    bool valido = false;
    int folhas = 0;
    std::string erro;
};

ResultadoVerificacao verificarSolucao(const Grafo& g, const Solucao& sol);

#endif