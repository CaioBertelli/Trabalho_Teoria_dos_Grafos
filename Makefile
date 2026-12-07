# Trabalho 2 - DCC059 Teoria dos Grafos - Tema A: arvore geradora com maximo de folhas
#
# Uso:
#   make         compila e gera o executavel ./mlst
#   make clean   apaga objetos e executavel

CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Iinclude -MMD -MP

SRC_DIR  := src
OBJ_DIR  := obj
ALVO     := mlst

FONTES   := $(wildcard $(SRC_DIR)/*.cpp)
OBJETOS  := $(FONTES:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
TESTE    := $(OBJ_DIR)/testes
OBJ_TESTE := $(filter-out $(OBJ_DIR)/main.o,$(OBJETOS)) $(OBJ_DIR)/testes.o

.PHONY: all clean test

all: $(ALVO)

test: $(TESTE)
	./$(TESTE)

$(TESTE): $(OBJ_TESTE)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(OBJ_DIR)/testes.o: testes/testes.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ALVO): $(OBJETOS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(ALVO)

# Dependencias de cabecalhos geradas pelo -MMD
-include $(OBJETOS:.o=.d)
-include $(OBJ_DIR)/testes.d