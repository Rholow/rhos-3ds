#include "atalhos.h"
#include "ajustes.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static const struct { uint32_t bit; const char *nome; } BOTOES[] = {
    { BT_SELECT, "SELECT" }, { BT_L, "L" }, { BT_R, "R" }, { BT_ZL, "ZL" }, { BT_ZR, "ZR" },
    { BT_START, "START" },
    { BT_A, "A" }, { BT_B, "B" }, { BT_X, "X" }, { BT_Y, "Y" },
    { BT_CIMA, "CIMA" }, { BT_BAIXO, "BAIXO" }, { BT_ESQUERDA, "ESQUERDA" }, { BT_DIREITA, "DIREITA" },
    { BT_C_CIMA, "C_CIMA" }, { BT_C_BAIXO, "C_BAIXO" }, { BT_C_ESQUERDA, "C_ESQUERDA" }, { BT_C_DIREITA, "C_DIREITA" },
};
#define BOTOES_TOTAL ((int)(sizeof BOTOES / sizeof *BOTOES))

static const struct { const char *chave, *nome; } ACOES[ATALHOS] = {
    [ATALHO_AVANCAR]  = { "atalho_avancar", "Avançar" },
    [ATALHO_LENTA]    = { "atalho_lenta", "Câmera lenta" },
    [ATALHO_SALVAR]   = { "atalho_salvar", "Salvar state" },
    [ATALHO_CARREGAR] = { "atalho_carregar", "Carregar state" },
    [ATALHO_STATES]   = { "atalho_states", "Tela de states" },
    [ATALHO_FECHAR]   = { "atalho_fechar", "Fechar o jogo" },
};

const char *atalho_chave(Atalho acao) { return ACOES[acao].chave; }
const char *atalho_nome(Atalho acao) { return ACOES[acao].nome; }

uint32_t atalho_padrao(Atalho acao, bool novo, uint32_t do_jogo)
{
    switch (acao) {
    case ATALHO_AVANCAR: return novo ? BT_ZR : do_jogo & BT_R ? 0 : BT_R;
    case ATALHO_LENTA:   return novo ? BT_ZL : 0;
    case ATALHO_FECHAR:  return BT_L | BT_R | BT_START;
    default:             return 0;
    }
}

bool atalho_interpretar(const char *texto, uint32_t *botoes)
{
    uint32_t total = 0;
    if (strcasecmp(texto, "nenhum") != 0)
        for (const char *p = texto;; p++) {
            p += strspn(p, " ");
            size_t n = strcspn(p, "+"), nome = n;
            while (nome && p[nome - 1] == ' ')
                nome--;
            int i = 0;
            while (i < BOTOES_TOTAL && (strlen(BOTOES[i].nome) != nome || strncasecmp(p, BOTOES[i].nome, nome) != 0))
                i++;
            if (i == BOTOES_TOTAL)
                return false;
            total |= BOTOES[i].bit;
            p += n;
            if (!*p)
                break;
        }
    *botoes = total;
    return true;
}

void atalho_escrever(char *texto, size_t tamanho, uint32_t botoes, const char *entre)
{
    snprintf(texto, tamanho, "%s", botoes & BT_TODOS ? "" : "nenhum");
    for (int i = 0; i < BOTOES_TOTAL; i++)
        if (botoes & BOTOES[i].bit) {
            size_t n = strlen(texto);
            snprintf(texto + n, tamanho - n, "%s%s", n ? entre : "", BOTOES[i].nome);
        }
}

typedef struct { uint32_t *botoes; bool novo; } Escolha;

static bool aceitar(const char *texto, void *dado)
{
    Escolha *e = dado;
    uint32_t b;
    if (!atalho_interpretar(texto, &b) || (!e->novo && (b & BT_SO_NEW)))
        return false;
    *e->botoes = b;
    return true;
}

void atalhos_ler(Atalhos *a, const char *geral, const char *sistema, bool novo, uint32_t do_jogo)
{
    memset(a, 0, sizeof *a);
    for (Atalho i = 0; i < ATALHOS; i++) {
        a->botoes[i] = atalho_padrao(i, novo, do_jogo);
        ajuste_em_camadas(NULL, geral, ACOES[i].chave, sistema, aceitar, &(Escolha){ &a->botoes[i], novo });
    }
}

uint32_t atalhos_quadro(Atalhos *a, uint32_t teclas, uint32_t *apertou)
{
    uint32_t antes = a->ativos;
    a->ativos = 0;
    a->presos &= teclas;
    for (int i = 0; i < ATALHOS; i++)
        if (a->botoes[i] && (teclas & a->botoes[i]) == a->botoes[i]) {
            a->ativos |= 1u << i;
            a->presos |= a->botoes[i];
        }
    *apertou = a->ativos & ~antes;
    return teclas & ~a->presos;
}

bool atalho_conflita(uint32_t botoes, uint32_t do_jogo)
{
    return botoes && (botoes & (botoes - 1)) == 0 && (botoes & do_jogo);
}
