#ifndef REGISTRO_H
#define REGISTRO_H

#include <string>

// Dados de uma execucao, gravados como uma linha do CSV de resultados.
// Campos que nao se aplicam ao algoritmo (ex.: alfa no guloso) ficam vazios.
struct RegistroExecucao {
    std::string instancia;
    std::string algoritmo;
    std::string alfa;
    std::string iteracoes;
    std::string bloco;
    unsigned long semente = 0;
    double tempoSegundos = 0.0;
    int folhas = 0;
};

// Cabecalho do CSV (mesma ordem das colunas gravadas).
extern const char* const CABECALHO_CSV;

// Acrescenta uma linha ao CSV. Se o arquivo nao existir ou estiver vazio,
// escreve o cabecalho antes. A coluna data_hora e preenchida aqui.
// Lanca std::runtime_error se nao conseguir gravar.
void registrarExecucao(const std::string& arquivoCsv, const RegistroExecucao& r);

#endif
