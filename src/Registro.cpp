#include "Registro.h"

#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

const char* const CABECALHO_CSV = "data_hora,instancia,algoritmo,alfa,iteracoes,bloco,semente,tempo_s,folhas";

namespace {

std::string dataHoraAtual() {
    std::time_t agora = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &agora);
#else
    localtime_r(&agora, &local);
#endif
    std::ostringstream ss;
    ss << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

bool arquivoVazioOuInexistente(const std::string& caminho) {
    std::ifstream in(caminho, std::ios::binary | std::ios::ate);
    return !in || in.tellg() == 0;
}

}  // namespace

void registrarExecucao(const std::string& arquivoCsv, const RegistroExecucao& r) {
    const bool escreverCabecalho = arquivoVazioOuInexistente(arquivoCsv);

    std::ofstream out(arquivoCsv, std::ios::app);
    if (!out) throw std::runtime_error("nao foi possivel gravar em " + arquivoCsv);

    if (escreverCabecalho) out << CABECALHO_CSV << "\n";
    out << dataHoraAtual() << ',' << r.instancia << ',' << r.algoritmo << ',' << r.alfa << ','
        << r.iteracoes << ',' << r.bloco << ',' << r.semente << ',' << std::fixed
        << std::setprecision(6) << r.tempoSegundos << ',' << r.folhas << "\n";
    if (!out) throw std::runtime_error("erro ao gravar em " + arquivoCsv);
}
