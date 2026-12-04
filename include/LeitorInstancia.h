#ifndef LEITOR_INSTANCIA_H
#define LEITOR_INSTANCIA_H

#include <string>

#include "Grafo.h"

// Le uma instancia no formato do benchmark de Hosseinmardi & Farvaresh
// (Mendeley Data, DOI 10.17632/w98s4tvfn8.1):
//
//   V: <numero de vertices>
//   E: <numero de arestas>
//   Edge_Id Vi Vj
//   e1      1  2
//   e2      2  3
//   ...
//
// Vertices de 1 a V no arquivo; no Grafo ficam de 0 a V-1.
// Lanca std::runtime_error se o arquivo estiver fora do formato.
Grafo lerInstancia(const std::string& caminho);

#endif
