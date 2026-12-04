#!/usr/bin/env bash
# Roda o ./mlst em todas as instancias de uma pasta e registra cada execucao
# em resultados/execucoes.csv (data/hora, instancia, algoritmo, parametros,
# semente, tempo e folhas).
#
# Uso (a partir da raiz do repositorio):
#   scripts/rodar_instancias.sh [pasta] [semente] [opcoes extras do mlst...]
#
#   pasta    pasta com as instancias, buscadas tambem nas subpastas
#            (padrao: instancias)
#   semente  semente fixa para todas as execucoes; use "-" ou omita para
#            deixar o programa gerar uma por data/hora (fica registrada no CSV)
#   extras   repassadas ao ./mlst, ex.: --alg guloso
#
# Exemplos:
#   scripts/rodar_instancias.sh
#   scripts/rodar_instancias.sh instancias/Existing_Instances 42
#   scripts/rodar_instancias.sh instancias/Existing_Instances - --alg guloso
#
# Variavel opcional: CSV=outro.csv para gravar em outro arquivo.

set -euo pipefail

cd "$(dirname "$0")/.."

PASTA="${1:-instancias}"
SEMENTE="${2:--}"
shift $(( $# > 2 ? 2 : $# ))
CSV="${CSV:-resultados/execucoes.csv}"

if [[ ! -d "$PASTA" ]]; then
    echo "pasta nao encontrada: $PASTA" >&2
    exit 1
fi

make --quiet
mkdir -p "$(dirname "$CSV")"

ARGS=(--csv "$CSV" "$@")
if [[ "$SEMENTE" != "-" ]]; then
    ARGS+=(--seed "$SEMENTE")
fi

# Metadata.txt (descricao do formato) nao e instancia.
mapfile -t ARQUIVOS < <(find "$PASTA" -type f -name '*.txt' ! -name 'Metadata.txt' | sort)
if [[ ${#ARQUIVOS[@]} -eq 0 ]]; then
    echo "nenhuma instancia .txt em $PASTA" >&2
    exit 1
fi

echo "rodando ${#ARQUIVOS[@]} instancias; registro em $CSV"
falhas=0
for arq in "${ARQUIVOS[@]}"; do
    if saida=$(./mlst "$arq" "${ARGS[@]}"); then
        folhas=$(grep '^folhas:' <<< "$saida" | cut -d' ' -f2)
        tempo=$(grep '^tempo_s:' <<< "$saida" | cut -d' ' -f2)
        printf '%-45s folhas=%-6s tempo_s=%s\n' "$arq" "$folhas" "$tempo"
    else
        echo "FALHOU: $arq" >&2
        falhas=$((falhas + 1))
    fi
done

echo "concluido: $(( ${#ARQUIVOS[@]} - falhas )) ok, $falhas falhas"
[[ $falhas -eq 0 ]]
