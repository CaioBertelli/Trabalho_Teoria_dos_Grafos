#ifndef CONSTRUTIVO_H
#define CONSTRUTIVO_H

#include <random>

#include "Grafo.h"
#include "Solucao.h"

// Heuristica construtiva de expansao de folhas para a arvore geradora com
// maximo de folhas (grafo conexo).
//
//  1. Escolhe a raiz pelo grau e liga todos os vizinhos dela como folhas.
//  2. Enquanto houver vertice fora da arvore, escolhe uma folha f pelo ganho
//     (ganho(f) = vizinhos de f ainda fora da arvore) e a expande: f vira
//     vertice interno e esses vizinhos entram na arvore como folhas de f.
//
// alfa controla a lista restrita de candidatos (LRC), tanto da raiz quanto
// das folhas a expandir: entram os candidatos com valor >= max - alfa*(max - min).
//  - alfa = 0: guloso puro. Pega o melhor candidato; empate -> menor indice.
//    Deterministico, nao usa o rng.
//  - alfa > 0: sorteia uniformemente na LRC (usado pelo randomizado/reativo).
//
// Lanca std::runtime_error se o grafo for desconexo.
Solucao construir(const Grafo& g, double alfa, std::mt19937& rng);

#endif
