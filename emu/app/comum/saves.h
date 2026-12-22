// Save do jogo (SRAM) no microSD: emu/docs/microsd.md.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "caminhos.h"

typedef enum { SAVE_NADA, SAVE_CARREGADO, SAVE_GRAVADO, SAVE_ERRO } SaveResultado;

typedef struct {
    char arquivo[CAMINHO_MAX + 160];
    uint8_t *memoria;              // SRAM dentro do núcleo; NULL se o jogo não salva
    size_t tamanho;
    uint64_t resumo;               // do que está no microSD: só grava se mudou
} Save;

// Aponta para a SRAM e carrega o arquivo, se existir. SAVE_ERRO: o arquivo existe e não deu
// para ler, então o jogo não deve abrir (salvar por cima perderia o progresso).
SaveResultado save_abrir(Save *s, const char *pasta, const char *rom, void *memoria, size_t tamanho);
// Grava em .tmp e troca o nome. Não faz nada se o save não mudou.
SaveResultado save_gravar(Save *s);
