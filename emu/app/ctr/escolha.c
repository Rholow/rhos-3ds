#include "escolha.h"
#include "lista.h"
#include "registro.h"
#include "sistemas.h"
#include "tela.h"

#include <stdio.h>
#include <string.h>

#define PASTA_ROMS "sdmc:/rhos-3ds/roms/"
#define ARQUIVO_ULTIMO PASTA_EMU "/ultimo.txt"   // último jogo aberto, para a lista voltar nele
#define SISTEMAS_MAX 16

static void lembrar(const char *rom)
{
    FILE *f = fopen(ARQUIVO_ULTIMO, "wb");
    if (!f)
        return;
    fputs(rom, f);
    fclose(f);
}

static void ler_ultimo(char *rom, size_t tamanho)
{
    rom[0] = '\0';
    FILE *f = fopen(ARQUIVO_ULTIMO, "rb");
    if (!f)
        return;
    rom[fread(rom, 1, tamanho - 1, f)] = '\0';
    fclose(f);
}

bool escolher_jogo(const char *nucleo, Pedido *p)
{
    const Sistema *sistemas[SISTEMAS_MAX];
    static Lista listas[SISTEMAS_MAX];
    static char pastas[SISTEMAS_MAX][48], linhas[SISTEMAS_MAX][48];
    const char *itens[SISTEMAS_MAX];
    int total = 0, escolhido = 0, jogo[SISTEMAS_MAX] = { 0 };

    char ultimo[CAMINHO_MAX + 1];
    ler_ultimo(ultimo, sizeof ultimo);

    for (int i = 0; i < SISTEMAS_TOTAL && total < SISTEMAS_MAX; i++) {
        const Sistema *s = &SISTEMAS[i];
        if (nucleo && !sistema_usa(s, nucleo))
            continue;
        snprintf(pastas[total], sizeof pastas[total], PASTA_ROMS "%s", s->id);
        int jogos = lista_carregar(&listas[total], pastas[total], s->extensoes);
        if (jogos < 0)
            registrar("ERRO: não consegui ler a pasta %s", pastas[total]);
        snprintf(linhas[total], sizeof linhas[total], jogos == 1 ? "%s: %d jogo" : "%s: %d jogos", s->nome,
                 jogos < 0 ? 0 : jogos);
        itens[total] = linhas[total];
        sistemas[total] = s;
        // O último jogo aberto fica marcado.
        size_t n = strlen(pastas[total]);
        if (strncmp(ultimo, pastas[total], n) == 0 && ultimo[n] == '/') {
            escolhido = total;
            for (size_t j = 0; j < listas[total].total; j++)
                if (strcmp(listas[total].nomes[j], ultimo + n + 1) == 0)
                    jogo[total] = (int)j;
        }
        total++;
    }

    bool abriu = false;
    while (!abriu) {
        if (total > 1) {
            escolhido = tela_lista("Sistema", itens, total, escolhido, NULL, false);
            if (escolhido < 0)
                break;
        }
        const Sistema *s = sistemas[escolhido];
        const Lista *l = &listas[escolhido];
        char vazio[256];
        snprintf(vazio, sizeof vazio, "Nenhum jogo encontrado.\n\nPonha os seus jogos de %s (.%.*s) em:\n%s",
                 s->nome, (int)strcspn(s->extensoes, "|"), s->extensoes, pastas[escolhido]);
        int i = tela_lista(s->nome, (const char *const *)l->nomes, (int)l->total, jogo[escolhido], vazio, total > 1);
        if (i == TELA_VOLTAR)
            continue;
        if (i < 0)
            break;
        jogo[escolhido] = i;
        memset(p, 0, sizeof *p);
        strcpy(p->sistema, s->id);
        abriu = snprintf(p->rom, sizeof p->rom, "%s/%s", pastas[escolhido], l->nomes[i]) < (int)sizeof p->rom;
        if (abriu)
            lembrar(p->rom);
        else
            registrar("ERRO: nome de arquivo longo demais: %s", l->nomes[i]);
    }
    for (int i = 0; i < total; i++)
        lista_liberar(&listas[i]);
    return abriu;
}
