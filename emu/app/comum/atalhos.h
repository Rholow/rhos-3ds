// Atalhos do emulador nos botões do console: leitura dos ajustes e o que está apertado agora.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Os mesmos bits de KEY_* da libctru (conferido em ctr/atalhos_tela.c).
enum {
    BT_A = 1u << 0, BT_B = 1u << 1, BT_SELECT = 1u << 2, BT_START = 1u << 3,
    BT_DIREITA = 1u << 4, BT_ESQUERDA = 1u << 5, BT_CIMA = 1u << 6, BT_BAIXO = 1u << 7,
    BT_R = 1u << 8, BT_L = 1u << 9, BT_X = 1u << 10, BT_Y = 1u << 11, BT_ZL = 1u << 14, BT_ZR = 1u << 15,
    BT_C_DIREITA = 1u << 24, BT_C_ESQUERDA = 1u << 25, BT_C_CIMA = 1u << 26, BT_C_BAIXO = 1u << 27,
};
#define BT_SO_NEW (BT_ZL | BT_ZR | BT_C_DIREITA | BT_C_ESQUERDA | BT_C_CIMA | BT_C_BAIXO)
#define BT_TODOS (0xFFFu | BT_SO_NEW)

typedef enum { ATALHO_AVANCAR, ATALHO_LENTA, ATALHO_SALVAR, ATALHO_CARREGAR, ATALHO_STATES, ATALHO_FECHAR, ATALHOS } Atalho;

typedef struct {
    uint32_t botoes[ATALHOS];      // apertados juntos; 0: sem atalho
    uint32_t ativos;               // ações com o atalho apertado (um bit para cada)
    uint32_t presos;               // botões que o jogo só volta a ver depois de soltos
} Atalhos;

// `do_jogo`: botões que o sistema aberto usa (os do direcional sempre contam). `novo`: New 3DS.
// Vale "atalho_<ação>_<sistema>" no arquivo geral, depois "atalho_<ação>" e, por fim, o padrão, que nunca
// usa sozinho um botão do jogo. No Old, um atalho com botão que só o New tem é ignorado.
void atalhos_ler(Atalhos *a, const char *geral, const char *sistema, bool novo, uint32_t do_jogo);
uint32_t atalho_padrao(Atalho acao, bool novo, uint32_t do_jogo);
// Uma vez por quadro. Devolve o que o jogo pode ver de `teclas`. `apertou`: ações que começaram agora.
uint32_t atalhos_quadro(Atalhos *a, uint32_t teclas, uint32_t *apertou);
// O jogo perde um botão com este atalho? (um botão só, e que ele usa)
bool atalho_conflita(uint32_t botoes, uint32_t do_jogo);

const char *atalho_chave(Atalho acao);           // nos ajustes: "atalho_avancar"
const char *atalho_nome(Atalho acao);            // na tela: "Avançar"
bool atalho_interpretar(const char *texto, uint32_t *botoes);   // "L+R+START" ou "nenhum"
void atalho_escrever(char *texto, size_t tamanho, uint32_t botoes, const char *entre);
