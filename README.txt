DCC059 - Teoria dos Grafos - UFJF - Trabalho 2
Tema A: Árvore geradora com máximo de folhas

Dado um grafo G = (V, E) conexo e não ponderado, encontrar uma árvore geradora
T de G com o maior número possível de folhas (vértices de grau 1 em T).


1. REQUISITOS
-------------
Linux com g++ (C++17) e make. O script de execução usa bash.


2. COMPILAÇÃO
-------------
Na raiz do repositório:

    make            gera o executável ./mlst
    make clean      apaga objetos (obj/) e o executável


3. EXECUÇÃO
-----------
    ./mlst <instancia> [--alg guloso|randomizado] [--alfa A] [--iter N] [--seed S] [--csv arquivo]

    <instancia>   arquivo da instância (formato descrito na seção 5)
    --alg ALG     algoritmo a executar: guloso (padrão) ou randomizado
    --alfa A      parâmetro da LRC em (0, 1] (obrigatório para randomizado;
                  não permitido para guloso)
    --iter N      número de iterações >= 30 (opcional para randomizado; padrão: 30;
                  não permitido para guloso)
    --seed S      semente de randomização (inteiro >= 0). Se omitida, é gerada
                  a partir da data/hora. A semente usada é sempre impressa, para
                  que a execução possa ser repetida com --seed.
    --csv ARQ     acrescenta uma linha com os dados da execução ao arquivo CSV
                  (cria o arquivo com cabeçalho se ele não existir)

Exemplos:

    ./mlst instancias/Existing_Instances/V0030_d10.txt
    ./mlst instancias/Existing_Instances/V0030_d10.txt --seed 42 --csv resultados/execucoes.csv
    ./mlst instancias/Existing_Instances/V0030_d10.txt --alg randomizado --alfa 0.3
    ./mlst instancias/Existing_Instances/V0030_d10.txt --alg randomizado --alfa 0.3 --iter 50 --seed 42 --csv resultados/execucoes.csv

Saída na tela: instância, número de vértices e arestas, algoritmo (com alfa e
iterações no randomizado), semente, tempo (s), número de folhas (com media_folhas
no randomizado) e as arestas da árvore, uma por linha ("u v", vértices numerados
de 1 a n como no arquivo). Essas linhas podem ser coladas diretamente em
https://csacademy.com/app/graph_editor/ para visualizar a árvore.


4. RODAR VÁRIAS INSTÂNCIAS E REGISTRAR OS RESULTADOS
----------------------------------------------------
    scripts/rodar_instancias.sh [pasta] [semente] [opções extras do mlst]

    pasta     pasta com as instâncias, incluindo subpastas (padrão: instancias)
    semente   semente fixa para todas as execuções; "-" ou omitida = uma
              semente por data/hora em cada execução (fica registrada no CSV)
    extras    repassadas ao ./mlst (ex.: --alg guloso ou --alg randomizado --alfa 0.3 --iter 30)

Exemplos:

    scripts/rodar_instancias.sh
    scripts/rodar_instancias.sh instancias/Existing_Instances 42
    scripts/rodar_instancias.sh instancias/Existing_Instances - --alg guloso
    scripts/rodar_instancias.sh instancias/Existing_Instances - --alg randomizado --alfa 0.3 --iter 30
    CSV=resultados/teste.csv scripts/rodar_instancias.sh

O script compila, executa cada instância e acrescenta uma linha por execução em
resultados/execucoes.csv (ou no arquivo da variável CSV). Colunas:

    data_hora,instancia,algoritmo,alfa,iteracoes,bloco,semente,tempo_s,folhas

Colunas que não se aplicam ao algoritmo (ex.: alfa no guloso) ficam vazias.
Para repetir uma execução, use a mesma instância, algoritmo, parâmetros e semente.


5. INSTÂNCIAS
-------------
Benchmark de A. M. Hosseinmardi e H. Farvaresh, "Maximum Leaf Spanning Tree
Problem Benchmarks", Mendeley Data, v1, 2021. DOI: 10.17632/w98s4tvfn8.1
https://data.mendeley.com/datasets/w98s4tvfn8/1

Baixe pelo botão "Download All" e extraia na pasta instancias/:

    instancias/Existing_Instances/        41 instâncias (30 a 200 vértices)
    instancias/New_Large_Scale_Instances/ 54 instâncias (300 a 2000 vértices)
    instancias/Arasbaran_Real_Case/       1 instância real (999 vértices)

Formato (vértices numerados de 1 a V; arquivos com quebra de linha CRLF):

    V: <número de vértices>
    E: <número de arestas>
    Edge_Id Vi Vj
    e1      1  2
    e2      2  3
    ...

Observação: a coluna Edge_Id tem largura fixa. Em V2000_d70.txt, a partir da
aresta e1000000 o identificador encosta no primeiro vértice (ex.:
"e10000001246 1460" é a aresta e1000000 entre 1246 e 1460). Por isso o leitor
remove o prefixo "e<i>" esperado de cada linha em vez de separar por espaços.

Resultados de referência (melhor solução conhecida): coluna Max das Tabelas S1
e S2 do material suplementar de A. M. Hosseinmardi, H. Farvaresh e
I. N. Kamalabadi, "A new formulation and algorithm for the maximum leaf
spanning tree problem with an application in forest fire detection",
Engineering Optimization, 2022. DOI: 10.1080/0305215X.2022.2067151


6. ALGORITMOS GULOSO E GULOSO RANDOMIZADO
-----------------------------------------
Heurística construtiva de expansão de folhas (src/Construtivo.cpp):

  1. A raiz é o vértice de maior grau; todos os seus vizinhos entram na árvore
     como folhas.
  2. Enquanto houver vértice fora da árvore, escolhe a folha com maior ganho
     (número de vizinhos ainda fora da árvore) e a expande: ela vira vértice
     interno e esses vizinhos entram como folhas dela.
  3. Empates são resolvidos pelo menor índice, então o guloso é determinístico.

O ganho de cada vértice é atualizado de forma incremental (quando um vértice
entra na árvore, cada vizinho dele perde 1), com custo O(m) por construção
mais a escolha da folha a cada passo.

A função construir(grafo, alfa, rng) recebe o alfa da lista restrita de
candidatos (LRC): com alfa = 0 é o guloso acima; com alfa > 0 a raiz e a folha
a expandir são sorteadas entre os candidatos com valor >= max - alfa*(max - min),
para uso pelos algoritmos randomizado e reativo.

No algoritmo guloso randomizado (src/GulosoRandomizado.cpp), a função
construir(grafo, alfa, rng) é chamada por N iterações (alfa em (0, 1] e
N >= 30), mantendo a melhor árvore encontrada e calculando a média de folhas
entre todas as iterações.

Fonte: implementação própria do grupo (não copiada de repositório), baseada na
ideia de expansão de vértices das heurísticas clássicas para o problema:
  - H.-I. Lu e R. Ravi, "Approximating maximum leaf spanning trees in almost
    linear time", Journal of Algorithms, 29(1):132-141, 1998.
  - R. Solis-Oba, "2-approximation algorithm for finding a spanning tree with
    maximum number of leaves", ESA 1998, LNCS 1461, pp. 441-452.


7. ESTRUTURA DO CÓDIGO
----------------------
    include/Grafo.h, src/Grafo.cpp                          TAD Grafo (lista de adjacência)
    include/LeitorInstancia.h, src/LeitorInstancia.cpp      leitura das instâncias
    include/Solucao.h, src/Solucao.cpp                      solução (arestas) e contagem de folhas
    include/Construtivo.h, src/Construtivo.cpp              heurística construtiva (guloso / LRC)
    include/GulosoRandomizado.h, src/GulosoRandomizado.cpp  algoritmo guloso randomizado
    include/Registro.h, src/Registro.cpp                    registro das execuções em CSV
    src/main.cpp                                            linha de comando, semente e saída
    scripts/rodar_instancias.sh                             execução em lote
    resultados/                                             CSVs das execuções
