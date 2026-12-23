#include "imagem.h"
#include "ajustes.h"

#include <stdio.h>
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

static bool ler(const char *arquivo, const char *chave, ImagemOpcao o, int *valor)
{
    char texto[16];
    if (!ajuste_ler(arquivo, chave, texto, sizeof texto))
        return false;
    for (int v = 0; TABELA[o].valores[v].ajuste; v++)
        if (strcmp(texto, TABELA[o].valores[v].ajuste) == 0) {
            *valor = v;
            return true;
        }
    return false;
}

void imagem_ler(Imagem *i, const char *do_jogo, const char *geral, const char *sistema, Filtro filtro)
{
    *i = (Imagem){ .valor = { [OPCAO_FILTRO] = filtro } };
    for (ImagemOpcao o = 0; o < OPCOES; o++) {
        char do_sistema[32];
        snprintf(do_sistema, sizeof do_sistema, "%s_%s", TABELA[o].chave, sistema);
        if (!ler(do_jogo, TABELA[o].chave, o, &i->valor[o]) && !ler(geral, do_sistema, o, &i->valor[o]))
            ler(geral, TABELA[o].chave, o, &i->valor[o]);
    }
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
