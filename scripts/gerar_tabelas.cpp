// Gera as tabelas de desvio e de tempo dos experimentos a partir do CSV
// gravado pelo mlst (--csv).
//
// Programa separado, com main proprio: fica em scripts/ e nao em src/, porque o
// Makefile compila src/*.cpp em um unico executavel (haveria dois main).
// Usa so a biblioteca padrao do C++17.
//
// Compilar (na raiz do repositorio, depois do make, que cria a pasta obj/):
//   g++ -std=c++17 -O2 -Wall -Wextra scripts/gerar_tabelas.cpp -o obj/gerar_tabelas
// Usar:
//   ./obj/gerar_tabelas
//   ./obj/gerar_tabelas --exp resultados/experimentos.csv --max resultados/max_artigo.csv --saida resultados/tabelas
//   ./obj/gerar_tabelas --excel-br     (separador ';' e virgula decimal, para Excel em portugues)
//
// Entradas:
//   --exp  CSV de execucoes: data_hora,instancia,algoritmo,alfa,iteracoes,bloco,semente,tempo_s,folhas
//   --max  CSV instancia,max com a coluna Max das Tabelas S1/S2 do artigo (max vazio = nao preenchido).
//          Aceita ',' ou ';' como separador e virgula decimal (arquivo salvo pelo Excel).
//
// Configuracoes: guloso; randomizado com cada alfa; reativo (com a lista de alfas).
// Para cada instancia e configuracao:
//   melhor = maior numero de folhas entre as execucoes (sementes)
//   media  = media das folhas entre as execucoes
//   desvio = (Max - folhas) / Max * 100   (0 = igual ao Max; negativo = melhor que o Max)
//   tempo  = media de tempo_s (so o algoritmo, sem a leitura da instancia)
//
// Saidas (na pasta --saida):
//   tabela_desvio.csv  por instancia: max e, por configuracao, melhor, media, desvio_melhor, desvio_media
//   tabela_tempo.csv   por instancia: tempo medio de cada configuracao
//   por_n.csv          media dos desvios e do tempo sobre as instancias de mesmo n (formato do relatorio)
//   resumo.csv         por configuracao: execucoes, desvio medio, tempo medio, instancias que empatam ou superam o Max

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {

// ---------------------------------------------------------------- utilidades

std::string aparar(const std::string& s) {
    std::size_t ini = 0;
    std::size_t fim = s.size();
    while (ini < fim && std::isspace(static_cast<unsigned char>(s[ini]))) ++ini;
    while (fim > ini && std::isspace(static_cast<unsigned char>(s[fim - 1]))) --fim;
    return s.substr(ini, fim - ini);
}

std::vector<std::string> dividir(const std::string& linha, char sep) {
    std::vector<std::string> campos;
    std::string atual;
    for (char c : linha) {
        if (c == sep) {
            campos.push_back(aparar(atual));
            atual.clear();
        } else {
            atual += c;
        }
    }
    campos.push_back(aparar(atual));
    return campos;
}

// Le um numero real; aceita virgula decimal. Lanca se o texto nao for um numero.
double lerReal(std::string texto, const std::string& contexto) {
    std::replace(texto.begin(), texto.end(), ',', '.');
    std::size_t pos = 0;
    double valor = 0.0;
    try {
        valor = std::stod(texto, &pos);
    } catch (const std::exception&) {
        throw std::runtime_error("numero invalido em " + contexto + ": '" + texto + "'");
    }
    if (pos != texto.size()) throw std::runtime_error("numero invalido em " + contexto + ": '" + texto + "'");
    return valor;
}

int lerInteiro(const std::string& texto, const std::string& contexto) {
    std::size_t pos = 0;
    int valor = 0;
    try {
        valor = std::stoi(texto, &pos);
    } catch (const std::exception&) {
        throw std::runtime_error("inteiro invalido em " + contexto + ": '" + texto + "'");
    }
    if (pos != texto.size()) throw std::runtime_error("inteiro invalido em " + contexto + ": '" + texto + "'");
    return valor;
}

// CSV simples (sem aspas): o mlst nao grava virgula dentro de campos.
struct ArquivoCsv {
    std::vector<std::string> cabecalho;
    std::vector<std::vector<std::string>> linhas;
    std::vector<long> numeroLinha;  // linha no arquivo, para mensagens de erro

    std::size_t coluna(const std::string& nome, const std::string& caminho) const {
        for (std::size_t i = 0; i < cabecalho.size(); ++i) {
            if (cabecalho[i] == nome) return i;
        }
        throw std::runtime_error("coluna '" + nome + "' ausente em " + caminho);
    }
};

ArquivoCsv lerCsv(const std::string& caminho) {
    std::ifstream in(caminho, std::ios::binary);
    if (!in) throw std::runtime_error("nao foi possivel abrir " + caminho);

    ArquivoCsv csv;
    std::string linha;
    long num = 0;
    char sep = ',';
    while (std::getline(in, linha)) {
        ++num;
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();
        if (num == 1 && linha.size() >= 3 && linha.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            linha.erase(0, 3);  // BOM do UTF-8 (arquivo salvo pelo Excel)
        }
        if (aparar(linha).empty()) continue;
        if (csv.cabecalho.empty()) {
            // Excel em portugues salva com ';'
            if (linha.find(';') != std::string::npos && linha.find(',') == std::string::npos) sep = ';';
            csv.cabecalho = dividir(linha, sep);
            continue;
        }
        csv.linhas.push_back(dividir(linha, sep));
        csv.numeroLinha.push_back(num);
    }
    if (csv.cabecalho.empty()) throw std::runtime_error(caminho + " esta vazio");
    return csv;
}

// ------------------------------------------------------------- configuracoes

struct Config {
    std::string algoritmo;
    std::string alfa;  // vazio no guloso; "0.1;0.3;0.5" no reativo
};

int posicaoAlgoritmo(const std::string& alg) {
    if (alg == "guloso") return 0;
    if (alg == "randomizado") return 1;
    if (alg == "reativo") return 2;
    return 3;
}

double primeiroAlfa(const std::string& alfa) {
    if (alfa.empty()) return 0.0;
    try {
        return std::stod(alfa.substr(0, alfa.find(';')));
    } catch (const std::exception&) {
        return 0.0;
    }
}

// Ordem das colunas: guloso, randomizado por alfa crescente, reativo.
bool operator<(const Config& a, const Config& b) {
    return std::make_tuple(posicaoAlgoritmo(a.algoritmo), primeiroAlfa(a.alfa), a.alfa, a.algoritmo) <
           std::make_tuple(posicaoAlgoritmo(b.algoritmo), primeiroAlfa(b.alfa), b.alfa, b.algoritmo);
}

std::string nomeConfig(const Config& c) {
    if (c.algoritmo == "guloso") return "guloso";
    if (c.algoritmo == "randomizado") return "rand_a" + c.alfa;
    if (c.algoritmo == "reativo") return "reativo";
    return c.algoritmo + "_" + c.alfa;
}

struct Item {
    std::vector<int> folhas;
    std::vector<double> tempos;
};

using Dados = std::map<std::string, std::map<Config, Item>>;  // instancia -> config -> execucoes
using Referencias = std::map<std::string, std::optional<double>>;

Referencias lerMax(const std::string& caminho) {
    const ArquivoCsv csv = lerCsv(caminho);
    const std::size_t cInst = csv.coluna("instancia", caminho);
    const std::size_t cMax = csv.coluna("max", caminho);
    Referencias refs;
    for (std::size_t i = 0; i < csv.linhas.size(); ++i) {
        const auto& l = csv.linhas[i];
        if (l.size() <= cInst || l[cInst].empty()) continue;
        const std::string valor = l.size() > cMax ? l[cMax] : "";
        refs[l[cInst]] = valor.empty() ? std::nullopt
                                       : std::optional<double>(lerReal(
                                             valor, caminho + ":" + std::to_string(csv.numeroLinha[i])));
    }
    return refs;
}

Dados lerExecucoes(const std::string& caminho) {
    const ArquivoCsv csv = lerCsv(caminho);
    const std::size_t cInst = csv.coluna("instancia", caminho);
    const std::size_t cAlg = csv.coluna("algoritmo", caminho);
    const std::size_t cAlfa = csv.coluna("alfa", caminho);
    const std::size_t cTempo = csv.coluna("tempo_s", caminho);
    const std::size_t cFolhas = csv.coluna("folhas", caminho);
    const std::size_t minimo = std::max({cInst, cAlg, cAlfa, cTempo, cFolhas}) + 1;

    Dados dados;
    for (std::size_t i = 0; i < csv.linhas.size(); ++i) {
        const auto& l = csv.linhas[i];
        const std::string onde = caminho + ":" + std::to_string(csv.numeroLinha[i]);
        if (l.size() < minimo) throw std::runtime_error("linha com colunas a menos em " + onde);
        Config cfg{l[cAlg], l[cAlg] == "guloso" ? "" : l[cAlfa]};
        Item& item = dados[l[cInst]][cfg];
        item.folhas.push_back(lerInteiro(l[cFolhas], onde));
        item.tempos.push_back(lerReal(l[cTempo], onde));
    }
    return dados;
}

// ------------------------------------------------------------------ calculos

std::optional<double> desvio(const std::optional<double>& ref, double folhas) {
    if (!ref || *ref == 0.0) return std::nullopt;
    return (*ref - folhas) / *ref * 100.0;
}

template <typename T>
std::optional<double> media(const std::vector<T>& valores) {
    if (valores.empty()) return std::nullopt;
    double soma = 0.0;
    for (const T& v : valores) soma += static_cast<double>(v);
    return soma / static_cast<double>(valores.size());
}

std::optional<double> mediaOpcionais(const std::vector<std::optional<double>>& valores) {
    std::vector<double> presentes;
    for (const auto& v : valores) {
        if (v) presentes.push_back(*v);
    }
    return media(presentes);
}

int melhor(const Item& item) { return *std::max_element(item.folhas.begin(), item.folhas.end()); }

// Grupo de uma instancia para a tabela por n: "V0030_d10" -> n = 30.
// Instancias fora desse padrao (ex.: Arasbaran_Real_Case) formam um grupo proprio.
std::tuple<int, long, std::string> grupoDaInstancia(const std::string& nome) {
    std::size_t i = 1;
    while (i < nome.size() && std::isdigit(static_cast<unsigned char>(nome[i]))) ++i;
    if (nome.size() > 2 && nome[0] == 'V' && i > 1 && i < nome.size() && nome[i] == '_') {
        const long n = std::stol(nome.substr(1, i - 1));
        return {0, n, std::to_string(n)};
    }
    return {1, 0, nome};
}

// ------------------------------------------------------------------- escrita

struct Formato {
    bool excelBr = false;
    char separador() const { return excelBr ? ';' : ','; }
};

std::string numero(double v, const Formato& f) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", v);  // 6 casas: o tempo do guloso chega a 0.000003 s
    std::string s(buf);
    if (f.excelBr) std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

std::string numero(const std::optional<double>& v, const Formato& f) { return v ? numero(*v, f) : ""; }

std::string valorMax(const std::optional<double>& v, const Formato& f) {
    if (!v) return "";
    if (*v == static_cast<double>(static_cast<long long>(*v))) return std::to_string(static_cast<long long>(*v));
    return numero(*v, f);
}

void gravar(const std::filesystem::path& caminho, const std::vector<std::string>& cabecalho,
            const std::vector<std::vector<std::string>>& linhas, const Formato& f) {
    std::ofstream out(caminho, std::ios::binary);
    if (!out) throw std::runtime_error("nao foi possivel gravar " + caminho.string());
    if (f.excelBr) out << "\xEF\xBB\xBF";  // BOM: o Excel reconhece o UTF-8
    const char sep = f.separador();
    auto escrever = [&](const std::vector<std::string>& campos) {
        for (std::size_t i = 0; i < campos.size(); ++i) {
            if (i > 0) out << sep;
            const std::string& c = campos[i];
            if (c.find(sep) != std::string::npos || c.find('"') != std::string::npos) {
                std::string escapado;
                for (char ch : c) {
                    if (ch == '"') escapado += '"';
                    escapado += ch;
                }
                out << '"' << escapado << '"';
            } else {
                out << c;
            }
        }
        out << '\n';
    };
    escrever(cabecalho);
    for (const auto& l : linhas) escrever(l);
    if (!out) throw std::runtime_error("erro ao gravar " + caminho.string());
}

std::string listar(const std::vector<std::string>& nomes, std::size_t limite) {
    std::string s;
    for (std::size_t i = 0; i < nomes.size() && i < limite; ++i) {
        if (i > 0) s += ", ";
        s += nomes[i];
    }
    return s;
}

// --------------------------------------------------------------- parametros

struct Parametros {
    std::string exp = "resultados/experimentos.csv";
    std::string max = "resultados/max_artigo.csv";
    std::string saida = "resultados/tabelas";
    Formato formato;
};

void imprimirUso(const char* prog) {
    std::cerr << "uso: " << prog << " [--exp arquivo.csv] [--max arquivo.csv] [--saida pasta] [--excel-br]\n"
              << "  --exp       CSV de execucoes do mlst (padrao: resultados/experimentos.csv)\n"
              << "  --max       CSV instancia,max com a coluna Max do artigo (padrao: resultados/max_artigo.csv)\n"
              << "  --saida     pasta das tabelas (padrao: resultados/tabelas)\n"
              << "  --excel-br  usa ';' e virgula decimal (Excel em portugues)\n";
}

Parametros lerParametros(int argc, char* argv[]) {
    Parametros p;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto proximo = [&]() -> std::string {
            if (i + 1 >= argc) throw std::invalid_argument("faltou o valor de " + arg);
            return argv[++i];
        };
        if (arg == "--exp") {
            p.exp = proximo();
        } else if (arg == "--max") {
            p.max = proximo();
        } else if (arg == "--saida") {
            p.saida = proximo();
        } else if (arg == "--excel-br") {
            p.formato.excelBr = true;
        } else {
            throw std::invalid_argument("opcao desconhecida: " + arg);
        }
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

    try {
        const Referencias refs = lerMax(p.max);
        const Dados dados = lerExecucoes(p.exp);
        if (dados.empty()) throw std::runtime_error("nenhuma execucao em " + p.exp);
        const Formato& f = p.formato;

        std::set<Config> conjuntoConfigs;
        for (const auto& [inst, porConfig] : dados) {
            for (const auto& [cfg, item] : porConfig) conjuntoConfigs.insert(cfg);
        }
        const std::vector<Config> configs(conjuntoConfigs.begin(), conjuntoConfigs.end());

        std::set<std::string> todas;
        for (const auto& [inst, porConfig] : dados) todas.insert(inst);
        for (const auto& [inst, ref] : refs) todas.insert(inst);

        auto refDe = [&](const std::string& inst) -> std::optional<double> {
            const auto it = refs.find(inst);
            return it == refs.end() ? std::nullopt : it->second;
        };
        auto itemDe = [&](const std::string& inst, const Config& cfg) -> const Item* {
            const auto i = dados.find(inst);
            if (i == dados.end()) return nullptr;
            const auto j = i->second.find(cfg);
            return j == i->second.end() ? nullptr : &j->second;
        };

        std::vector<std::string> instancias;  // so as que tem alguma execucao
        std::vector<std::string> semMax;
        std::vector<std::string> semExecucao;
        for (const std::string& inst : todas) {
            if (dados.count(inst) == 0) {
                semExecucao.push_back(inst);
                continue;
            }
            instancias.push_back(inst);
            if (!refDe(inst)) semMax.push_back(inst);
        }

        std::filesystem::create_directories(p.saida);
        const std::filesystem::path pasta(p.saida);

        // Tabelas por instancia: desvio e tempo
        std::vector<std::string> cabDesvio = {"instancia", "max"};
        std::vector<std::string> cabTempo = {"instancia"};
        for (const Config& c : configs) {
            const std::string n = nomeConfig(c);
            cabDesvio.insert(cabDesvio.end(),
                             {n + "_melhor", n + "_media", n + "_desvio_melhor_%", n + "_desvio_media_%"});
            cabTempo.push_back(n + "_tempo_s");
        }
        std::vector<std::vector<std::string>> linhasDesvio;
        std::vector<std::vector<std::string>> linhasTempo;
        for (const std::string& inst : instancias) {
            const std::optional<double> ref = refDe(inst);
            std::vector<std::string> ld = {inst, valorMax(ref, f)};
            std::vector<std::string> lt = {inst};
            for (const Config& c : configs) {
                const Item* item = itemDe(inst, c);
                if (item == nullptr) {
                    ld.insert(ld.end(), {"", "", "", ""});
                    lt.push_back("");
                    continue;
                }
                const int mel = melhor(*item);
                const std::optional<double> med = media(item->folhas);
                ld.push_back(std::to_string(mel));
                ld.push_back(numero(med, f));
                ld.push_back(numero(desvio(ref, mel), f));
                ld.push_back(med ? numero(desvio(ref, *med), f) : "");
                lt.push_back(numero(media(item->tempos), f));
            }
            linhasDesvio.push_back(ld);
            linhasTempo.push_back(lt);
        }
        gravar(pasta / "tabela_desvio.csv", cabDesvio, linhasDesvio, f);
        gravar(pasta / "tabela_tempo.csv", cabTempo, linhasTempo, f);

        // Tabela por n (media sobre as instancias de mesmo numero de vertices)
        std::map<std::tuple<int, long, std::string>, std::vector<std::string>> grupos;
        for (const std::string& inst : instancias) grupos[grupoDaInstancia(inst)].push_back(inst);
        std::vector<std::string> cabPorN = {"grupo", "instancias"};
        for (const Config& c : configs) {
            const std::string n = nomeConfig(c);
            cabPorN.insert(cabPorN.end(), {n + "_desvio_melhor_%", n + "_desvio_media_%", n + "_tempo_s"});
        }
        std::vector<std::vector<std::string>> linhasPorN;
        for (const auto& [chave, membros] : grupos) {
            std::vector<std::string> l = {std::get<2>(chave), std::to_string(membros.size())};
            for (const Config& c : configs) {
                std::vector<std::optional<double>> dMelhor;
                std::vector<std::optional<double>> dMedia;
                std::vector<std::optional<double>> tempos;
                for (const std::string& inst : membros) {
                    const Item* item = itemDe(inst, c);
                    if (item == nullptr) continue;
                    const std::optional<double> ref = refDe(inst);
                    const std::optional<double> med = media(item->folhas);
                    dMelhor.push_back(desvio(ref, melhor(*item)));
                    dMedia.push_back(med ? desvio(ref, *med) : std::nullopt);
                    tempos.push_back(media(item->tempos));
                }
                l.push_back(numero(mediaOpcionais(dMelhor), f));
                l.push_back(numero(mediaOpcionais(dMedia), f));
                l.push_back(numero(mediaOpcionais(tempos), f));
            }
            linhasPorN.push_back(l);
        }
        gravar(pasta / "por_n.csv", cabPorN, linhasPorN, f);

        // Resumo por configuracao
        std::vector<std::vector<std::string>> linhasResumo;
        for (const Config& c : configs) {
            std::size_t execucoes = 0;
            std::vector<double> desvios;
            std::vector<double> tempos;
            int empataOuSupera = 0;
            int comRef = 0;
            for (const std::string& inst : instancias) {
                const Item* item = itemDe(inst, c);
                if (item == nullptr) continue;
                execucoes += item->folhas.size();
                if (const auto t = media(item->tempos)) tempos.push_back(*t);
                if (const auto d = desvio(refDe(inst), melhor(*item))) {
                    ++comRef;
                    desvios.push_back(*d);
                    if (*d <= 0.0) ++empataOuSupera;
                }
            }
            linhasResumo.push_back({nomeConfig(c), c.alfa, std::to_string(execucoes), numero(media(desvios), f),
                                    numero(media(tempos), f),
                                    std::to_string(empataOuSupera) + " de " + std::to_string(comRef)});
        }
        gravar(pasta / "resumo.csv",
               {"config", "alfa", "execucoes", "desvio_medio_melhor_%", "tempo_medio_s", "empata_ou_supera_max"},
               linhasResumo, f);

        std::vector<std::string> nomes;
        for (const Config& c : configs) nomes.push_back(nomeConfig(c));
        std::cout << "tabelas gravadas em " << p.saida
                  << ": tabela_desvio.csv, tabela_tempo.csv, por_n.csv, resumo.csv\n"
                  << instancias.size() << " instancias, " << configs.size()
                  << " configuracoes: " << listar(nomes, nomes.size()) << "\n";
        if (!semMax.empty()) {
            std::cout << "aviso: " << semMax.size()
                      << " instancias sem Max preenchido (desvio em branco), ex.: " << listar(semMax, 3) << "\n";
        }
        if (!semExecucao.empty()) {
            std::cout << "aviso: " << semExecucao.size()
                      << " instancias do arquivo de Max sem nenhuma execucao, ex.: " << listar(semExecucao, 3)
                      << "\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "erro: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
