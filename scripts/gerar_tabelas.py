#!/usr/bin/env python3
"""Gera as tabelas de desvio e de tempo a partir das execucoes registradas.

Entradas:
  - CSV de execucoes gravado pelo mlst (--csv), com as colunas
    data_hora,instancia,algoritmo,alfa,iteracoes,bloco,semente,tempo_s,folhas
  - CSV com o valor de referencia de cada instancia (coluna Max das Tabelas
    S1/S2 do artigo): instancia,max  (max vazio = ainda nao preenchido)

Configuracoes: guloso; randomizado com cada alfa; reativo (com a lista de alfas).
Para cada instancia e configuracao:
  melhor = maior numero de folhas entre as execucoes (sementes)
  media  = media das folhas entre as execucoes
  desvio = (Max - folhas) / Max * 100   (0 = igual ao artigo; negativo = melhor que o artigo)
  tempo  = media de tempo_s (so o algoritmo, sem leitura da instancia)

Saidas (na pasta --saida):
  tabela_desvio.csv  instancia, max e, por configuracao: melhor, media, desvio_melhor, desvio_media
  tabela_tempo.csv   instancia e, por configuracao, o tempo medio em segundos
  resumo.csv         por configuracao: execucoes, desvio medio, tempo medio, instancias em que empata ou supera o Max

Uso (na raiz do repositorio):
  python scripts/gerar_tabelas.py
  python scripts/gerar_tabelas.py --exp resultados/experimentos.csv --max resultados/max_artigo.csv --saida resultados/tabelas
  python scripts/gerar_tabelas.py --excel-br     (separador ';' e virgula decimal, para Excel em portugues)
So biblioteca padrao.
"""

import argparse
import csv
import os
import sys
from collections import defaultdict


def ler_max(caminho):
    """Devolve {instancia: max (float) ou None se vazio}."""
    refs = {}
    with open(caminho, newline="", encoding="utf-8") as f:
        for linha in csv.DictReader(f):
            nome = linha["instancia"].strip()
            valor = (linha.get("max") or "").strip().replace(",", ".")
            refs[nome] = float(valor) if valor else None
    return refs


def chave_config(linha):
    """Identifica a configuracao de uma execucao: (algoritmo, alfa)."""
    alg = linha["algoritmo"].strip()
    alfa = linha["alfa"].strip()
    if alg == "guloso":
        return ("guloso", "")
    return (alg, alfa)


def nome_config(cfg):
    alg, alfa = cfg
    if alg == "guloso":
        return "guloso"
    if alg == "randomizado":
        return "rand_a" + alfa
    return "reativo"  # a lista de alfas do reativo aparece no resumo


def ordem_config(cfg):
    alg, alfa = cfg
    pos = {"guloso": 0, "randomizado": 1, "reativo": 2}.get(alg, 3)
    try:
        num = float(alfa.split(";")[0]) if alfa else 0.0
    except ValueError:
        num = 0.0
    return (pos, num, alfa)


def ler_execucoes(caminho):
    """Devolve {(instancia, config): {"folhas": [...], "tempo": [...]}}."""
    dados = defaultdict(lambda: {"folhas": [], "tempo": []})
    with open(caminho, newline="", encoding="utf-8") as f:
        for linha in csv.DictReader(f):
            cfg = chave_config(linha)
            item = dados[(linha["instancia"].strip(), cfg)]
            item["folhas"].append(int(linha["folhas"]))
            item["tempo"].append(float(linha["tempo_s"]))
    return dados


def desvio(ref, folhas):
    if ref is None or ref == 0:
        return None
    return (ref - folhas) / ref * 100.0


def media(valores):
    return sum(valores) / len(valores) if valores else None


def gravar(caminho, cabecalho, linhas, excel_br):
    sep = ";" if excel_br else ","

    def fmt(v):
        if v is None:
            return ""
        if isinstance(v, float):
            s = "%.6f" % v  # 6 casas: o tempo do guloso chega a 0.000003 s
            return s.replace(".", ",") if excel_br else s
        return str(v)

    with open(caminho, "w", newline="", encoding="utf-8-sig" if excel_br else "utf-8") as f:
        w = csv.writer(f, delimiter=sep)
        w.writerow(cabecalho)
        for linha in linhas:
            w.writerow([fmt(v) for v in linha])


def main():
    p = argparse.ArgumentParser(description="Gera tabelas de desvio e tempo dos experimentos.")
    p.add_argument("--exp", default="resultados/experimentos.csv", help="CSV de execucoes do mlst")
    p.add_argument("--max", default="resultados/max_artigo.csv", help="CSV instancia,max (coluna Max do artigo)")
    p.add_argument("--saida", default="resultados/tabelas", help="pasta das tabelas geradas")
    p.add_argument("--excel-br", action="store_true", help="usa ';' e virgula decimal (Excel em portugues)")
    args = p.parse_args()

    try:
        refs = ler_max(args.max)
        dados = ler_execucoes(args.exp)
    except (OSError, KeyError, ValueError) as e:
        print("erro: %s" % e, file=sys.stderr)
        return 1
    if not dados:
        print("erro: nenhuma execucao em %s" % args.exp, file=sys.stderr)
        return 1

    instancias = sorted({inst for inst, _ in dados} | set(refs))
    configs = sorted({cfg for _, cfg in dados}, key=ordem_config)
    os.makedirs(args.saida, exist_ok=True)

    sem_max = [i for i in instancias if refs.get(i) is None and any((i, c) in dados for c in configs)]
    sem_exec = [i for i in instancias if not any((i, c) in dados for c in configs)]

    # Tabela de desvio
    cab = ["instancia", "max"]
    for c in configs:
        n = nome_config(c)
        cab += [n + "_melhor", n + "_media", n + "_desvio_melhor_%", n + "_desvio_media_%"]
    linhas_desvio = []
    linhas_tempo = []
    for inst in instancias:
        if inst in sem_exec:
            continue
        ref = refs.get(inst)
        ld = [inst, int(ref) if ref is not None and ref == int(ref) else ref]
        lt = [inst]
        for c in configs:
            item = dados.get((inst, c))
            if not item:
                ld += [None, None, None, None]
                lt += [None]
                continue
            melhor = max(item["folhas"])
            med = media(item["folhas"])
            ld += [melhor, med, desvio(ref, melhor), desvio(ref, med)]
            lt += [media(item["tempo"])]
        linhas_desvio.append(ld)
        linhas_tempo.append(lt)
    gravar(os.path.join(args.saida, "tabela_desvio.csv"), cab, linhas_desvio, args.excel_br)
    gravar(os.path.join(args.saida, "tabela_tempo.csv"),
           ["instancia"] + [nome_config(c) + "_tempo_s" for c in configs], linhas_tempo, args.excel_br)

    # Resumo por configuracao
    linhas_resumo = []
    for c in configs:
        execs = 0
        desvios = []
        tempos = []
        empata_ou_supera = 0
        com_ref = 0
        for inst in instancias:
            item = dados.get((inst, c))
            if not item:
                continue
            execs += len(item["folhas"])
            tempos.append(media(item["tempo"]))
            d = desvio(refs.get(inst), max(item["folhas"]))
            if d is not None:
                com_ref += 1
                desvios.append(d)
                if d <= 0:
                    empata_ou_supera += 1
        linhas_resumo.append([nome_config(c), c[1], execs, media(desvios), media(tempos),
                              "%d de %d" % (empata_ou_supera, com_ref)])
    gravar(os.path.join(args.saida, "resumo.csv"),
           ["config", "alfa", "execucoes", "desvio_medio_melhor_%", "tempo_medio_s", "empata_ou_supera_max"],
           linhas_resumo, args.excel_br)

    print("tabelas gravadas em %s: tabela_desvio.csv, tabela_tempo.csv, resumo.csv" % args.saida)
    print("%d instancias, %d configuracoes: %s" % (len(linhas_desvio), len(configs),
                                                   ", ".join(nome_config(c) for c in configs)))
    if sem_max:
        print("aviso: %d instancias sem Max preenchido (desvio em branco), ex.: %s"
              % (len(sem_max), ", ".join(sem_max[:3])))
    if sem_exec:
        print("aviso: %d instancias do arquivo de Max sem nenhuma execucao, ex.: %s"
              % (len(sem_exec), ", ".join(sem_exec[:3])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
