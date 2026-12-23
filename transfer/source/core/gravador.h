#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "caminho.h"

// Grava um arquivo em blocos, sem nunca guardar o arquivo inteiro na memória.
// Enquanto chega, ele tem um nome provisório: só ganha o nome certo se chegar inteiro.

#define GRAVADOR_BLOCO      (128 * 1024) // ver transfer/docs/decisoes.md
#define GRAVADOR_LIMITE     0xFFFFFFFFULL // maior arquivo do FAT32: 4 GB menos 1 byte
#define GRAVADOR_PROVISORIO "3ds-transfer.parte" // com um número antes do ponto, se houver mais de um gravador

typedef enum {
    NADA_AQUI,
    ARQUIVO_AQUI,
    PASTA_AQUI,
} OQueHa;

// O que existe nesse caminho.
OQueHa gravador_o_que_ha(const char *raiz, const char *pasta, const char *nome);

typedef struct {
    // O sistema lê direto deste bloco. Alinhado à página, ele não precisa de cópia nas pontas.
    _Alignas(4096) uint8_t bloco[GRAVADOR_BLOCO];
    size_t usado;
    int fd; // -1: nenhum arquivo aberto
    int numero;
    uint64_t gravados;
    uint64_t (*relogio_ms)(void);
    uint32_t escrita_ms;       // tempo total gasto no microSD
    uint32_t maior_escrita_ms; // o bloco mais demorado
    char provisorio[CAMINHO_PASTA + CAMINHO_NOME + 16];
    char final[CAMINHO_PASTA + CAMINHO_NOME + 16];
} Gravador;

// numero: um para cada gravador que possa funcionar ao mesmo tempo, a partir de 0.
void gravador_iniciar(Gravador *g, uint64_t (*relogio_ms)(void), int numero);

// Verdadeiro para os nomes provisórios, que nenhum arquivo enviado pode ter.
bool gravador_reservado(const char *nome);

// Todas devolvem falso, com errno, se o microSD recusar. Depois disso, só gravador_cancelar().

// Cria as pastas que faltarem e abre o arquivo. raiz: "sdmc:/" no 3DS.
bool gravador_abrir(Gravador *g, const char *raiz, const char *pasta, const char *nome);
bool gravador_dados(Gravador *g, const uint8_t *dados, size_t n);
// Grava o que falta e troca o nome provisório pelo certo. Se já houver um arquivo com esse nome,
// só fica no lugar dele com substituir; sem isso, falha com EEXIST.
bool gravador_concluir(Gravador *g, bool substituir);

// Apaga o que foi gravado do arquivo aberto. Sem arquivo aberto, não faz nada.
void gravador_cancelar(Gravador *g);
