// Save do jogo (SRAM e relógio do cartucho): carrega ao abrir e grava sozinho.
#pragma once
#include <stdbool.h>

#include "sistemas.h"

bool salvador_abrir(const char *rom, const Sistema *s);   // false: o save existe e não deu para ler
bool salvador_gravar(const char *quando);  // agora, se mudou. Só volta depois de gravado
void salvador_quadro(void);        // a cada quadro: de 60 em 60 s grava o que mudou, sem parar o jogo
bool salvador_falhou(void);        // a última gravação falhou
void salvador_fechar(void);        // esquece o jogo; não grava
