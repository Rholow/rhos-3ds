#include "imagem.h"
#include "ajustes.h"

#include <string.h>

#define VALORES_MAX 5

static const struct {
    const char *chave, *nome;
    struct { const char *ajuste, *texto; } valores[VALORES_MAX + 1];   // termina em NULL
} TABELA[OPCOES] = {
    [OPCAO_FILTRO] = { "filtro", "Filtro", {
        [FILTRO_NITIDO] = { "nitido", "Nítido" }, [FILTRO_SUAVE] = { "suave", "Suave" },
        [FILTRO_CRT_FRACA] = { "crt_fraca", "CRT: Fraca" }, [FILTRO_CRT_MEDIA] = { "crt_media", "CRT: Média" },
        [FILTRO_CRT_FORTE] = { "crt_forte", "CRT: Forte" } } },
    [OPCAO_PROPORCAO] = { "proporcao", "Proporção", {
        [PROPORCAO_ORIGINAL] = { "original", "Original" }, [PROPORCAO_ESTICADA] = { "esticada", "Esticada" } } },
    [OPCAO_BORDA] = { "borda", "Borda", {
        [BORDA_PRETA] = { "preta", "Preta" }, [BORDA_JOGO] = { "jogo", "Cor do jogo" } } },
};

typedef struct { ImagemOpcao opcao; int *valor; } Escolha;

static bool aceitar(const char *texto, void *dado)
{
    Escolha *e = dado;
    for (int v = 0; TABELA[e->opcao].valores[v].ajuste; v++)
        if (strcmp(texto, TABELA[e->opcao].valores[v].ajuste) == 0) {
            *e->valor = v;
            return true;
        }
    return false;
}

void imagem_ler(Imagem *i, const char *do_jogo, const char *geral, const char *sistema, Filtro filtro)
{
    *i = (Imagem){ .valor = { [OPCAO_FILTRO] = filtro } };
    for (ImagemOpcao o = 0; o < OPCOES; o++)
        ajuste_em_camadas(do_jogo, geral, TABELA[o].chave, sistema, aceitar, &(Escolha){ o, &i->valor[o] });
}

void imagem_proximo(Imagem *i, ImagemOpcao o)
{
    if (!TABELA[o].valores[++i->valor[o]].ajuste)
        i->valor[o] = 0;
}

const char *imagem_chave(ImagemOpcao o) { return TABELA[o].chave; }
const char *imagem_valor(const Imagem *i, ImagemOpcao o) { return TABELA[o].valores[i->valor[o]].ajuste; }
const char *imagem_nome(ImagemOpcao o) { return TABELA[o].nome; }
const char *imagem_texto(const Imagem *i, ImagemOpcao o) { return TABELA[o].valores[i->valor[o]].texto; }
