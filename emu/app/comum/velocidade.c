#include "velocidade.h"
#include "ajustes.h"

#include <string.h>

#define MAXIMO_CADA 4              // no Máximo, mostra no máximo um quadro em cada tantos

typedef struct { const char *ajuste, *texto; } Valor;
static const Valor AVANCO[AVANCOS + 1] = { { "2x", "2x" }, { "3x", "3x" }, { "maximo", "Máximo" } };
static const Valor MODO[MODOS + 1] = { { "segurar", "Segurar" }, { "alternar", "Alternar" } };

typedef struct { const Valor *valores; int *valor; } Escolha;

static bool aceitar(const char *texto, void *dado)
{
    Escolha *e = dado;
    for (int i = 0; e->valores[i].ajuste; i++)
        if (strcmp(texto, e->valores[i].ajuste) == 0) {
            *e->valor = i;
            return true;
        }
    return false;
}

void velocidade_ler(Velocidade *v, const char *do_jogo, const char *geral, const char *sistema)
{
    *v = (Velocidade){ .avanco = AVANCO_2X };
    ajuste_em_camadas(do_jogo, geral, CHAVE_AVANCO, sistema, aceitar, &(Escolha){ AVANCO, &v->avanco });
    ajuste_em_camadas(do_jogo, geral, CHAVE_AVANCO_MODO, sistema, aceitar, &(Escolha){ MODO, &v->modo });
}

void velocidade_botao(Velocidade *v, bool segurando, bool apertou)
{
    if (v->modo == MODO_SEGURAR)
        v->avancando = segurando;
    else if (apertou)
        v->avancando = !v->avancando;
}

float velocidade_vezes(const Velocidade *v)
{
    static const float VEZES[AVANCOS] = { 2.0f, 3.0f, 0.0f }, LENTAS_VEZES[LENTAS] = { 1.0f, 0.75f, 0.5f };
    return v->avancando ? VEZES[v->avanco] : LENTAS_VEZES[v->lenta];
}

bool velocidade_mostrar(const Velocidade *v, unsigned seguidos, bool tela_nova)
{
    if (!v->avancando)
        return true;
    switch (v->avanco) {
    case AVANCO_2X: return seguidos >= 1;
    case AVANCO_3X: return seguidos >= 2;
    default:        return tela_nova && seguidos >= MAXIMO_CADA - 1;
    }
}

const char *avanco_valor(int avanco) { return AVANCO[avanco].ajuste; }
const char *avanco_texto(int avanco) { return AVANCO[avanco].texto; }
const char *avanco_modo_valor(int modo) { return MODO[modo].ajuste; }
const char *avanco_modo_texto(int modo) { return MODO[modo].texto; }

const char *lenta_texto(int lenta)
{
    static const char *const TEXTOS[LENTAS] = { "Desligada", "75%", "50%" };
    return TEXTOS[lenta];
}
