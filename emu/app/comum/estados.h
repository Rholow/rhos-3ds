// Save states no microSD, com miniatura (emu/docs/microsd.md).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ESPACOS 4
#define MINI_L 96
#define MINI_A 72

typedef struct { uint16_t largura, altura, pontos[MINI_L * MINI_A]; } Miniatura;   // RGB565, sem sobra nas linhas

// De quem é o state: um núcleo não lê o de outro, nem o de outra versão dele.
typedef struct { const char *nucleo, *versao; uint32_t rom; } EstadoDono;   // rom: tamanho do arquivo

typedef enum {
    ESTADO_OK,
    ESTADO_VAZIO,                  // o espaço não tem state
    ESTADO_ILEGIVEL,               // incompleto, estragado ou microSD com erro
    ESTADO_OUTRA_VERSAO,
    ESTADO_OUTRO_JOGO,
    ESTADO_RECUSADO,               // o núcleo não quis salvar ou carregar
    ESTADO_NAO_GRAVOU,
} EstadoResultado;

// "<pasta_emu>/states/<núcleo>/<rom>.<espaço>.st", espaço de 1 a ESPACOS.
bool estado_arquivo(char *arquivo, size_t tamanho, const char *pasta_emu, const char *nucleo, const char *rom,
                    int espaco);
EstadoResultado estado_gravar(const char *arquivo, const EstadoDono *dono, int64_t hora, const Miniatura *mini,
                              const void *dados, size_t tamanho);
// Só a data e a miniatura.
EstadoResultado estado_ver(const char *arquivo, const EstadoDono *dono, int64_t *hora, Miniatura *mini);
// Quem chama solta `*dados` com free().
EstadoResultado estado_ler(const char *arquivo, const EstadoDono *dono, void **dados, size_t *tamanho);
const char *estado_mensagem(EstadoResultado r);  // para a tela
