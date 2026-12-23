// Pedido de abertura: emu/docs/contrato-abertura.md, versão 1.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "caminhos.h"

#define PEDIDO_TAMANHO_MAX 2048
#define PEDIDO_VALIDADE_MS 60000

typedef struct {
    char sistema[16];              // vazio quando veio por argumento sem --sistema
    char rom[CAMINHO_MAX + 1];
    char origem[16];
    uint64_t criado;
} Pedido;

typedef enum {
    PEDIDO_OK,
    PEDIDO_AUSENTE,
    PEDIDO_ILEGIVEL,
    PEDIDO_GRANDE,
    PEDIDO_VERSAO,
    PEDIDO_INCOMPLETO,
    PEDIDO_ROM_INVALIDA,
    PEDIDO_VENCIDO,
    PEDIDO_FUTURO,
} PedidoResultado;

// `agora` é o osGetTime(): milissegundos desde 1900.
PedidoResultado pedido_interpretar(const char *texto, size_t tamanho, uint64_t agora, Pedido *p);
// Lê o arquivo inteiro e o apaga antes de devolver, dando certo ou não.
PedidoResultado pedido_ler(const char *arquivo, uint64_t agora, Pedido *p);
// Grava em .tmp e troca o nome, para ninguém ler um pedido pela metade. false: não gravou.
bool pedido_gravar(const char *arquivo, const Pedido *p);
// argv[1] é a ROM; os seguintes podem ser --sistema=<nome> e --origem=<nome>. PEDIDO_AUSENTE se
// não há ROM.
PedidoResultado pedido_dos_argumentos(int argc, char *const *argv, Pedido *p);
const char *pedido_motivo(PedidoResultado r);
