// Save do jogo (SRAM, e o relógio de alguns cartuchos de Game Boy) no microSD: emu/docs/microsd.md.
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
    uint8_t *copia;                // para gravar com o jogo rodando
    uint64_t resumo_copia;
} Save;

// Aponta para a SRAM e carrega o arquivo, se existir. SAVE_ERRO: o arquivo existe e não deu
// para ler, então o jogo não deve abrir (salvar por cima perderia o progresso).
// `tipo` é o fim do nome: "srm" ou "rtc".
SaveResultado save_abrir(Save *s, const char *pasta, const char *rom, const char *tipo, void *memoria,
                         size_t tamanho);
// Grava em .tmp e troca o nome. Não faz nada se o save não mudou.
SaveResultado save_gravar(Save *s);

// O mesmo em duas partes, para não parar o jogo: save_copiar() na linha de execução dele (true: mudou,
// e a cópia está pronta) e save_gravar_copia() em outra. Enquanto ela não acaba, nada mais usa `s`.
bool save_copiar(Save *s);
SaveResultado save_gravar_copia(Save *s);
void save_fechar(Save *s);         // solta a cópia; não grava
