#include "estados.h"
#include "arquivos.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MARCA "RHSTATE1"
#define STATE_MAX (16u * 1024 * 1024)

// Começo do arquivo. Depois vêm a miniatura (sempre inteira) e o state, sem os zeros do fim: o do Genesis
// Plus GX tem 1 MB, quase todo vazio num jogo de Master System.
typedef struct {
    char marca[8], nucleo[16], versao[48];
    int64_t hora;
    uint64_t resumo;               // do state gravado
    uint32_t rom, tamanho, gravados;
    uint16_t mini_l, mini_a;
} Cabecalho;
_Static_assert(sizeof(Cabecalho) == 104, "o arquivo mudou de formato: troque a MARCA");

#define MINI_BYTES (MINI_L * MINI_A * sizeof(uint16_t))

bool estado_arquivo(char *arquivo, size_t tamanho, const char *pasta_emu, const char *nucleo, const char *rom,
                    int espaco)
{
    return snprintf(arquivo, tamanho, "%s/states/%s/%s.%d.st", pasta_emu, nucleo, caminho_nome(rom), espaco) <
           (int)tamanho;
}

EstadoResultado estado_gravar(const char *arquivo, const EstadoDono *dono, int64_t hora, const Miniatura *mini,
                              const void *dados, size_t tamanho)
{
    const uint8_t *p = dados;
    size_t gravados = tamanho;
    while (gravados && p[gravados - 1] == 0)
        gravados--;
    Cabecalho c = {
        .hora = hora, .resumo = resumir(dados, gravados), .rom = dono->rom, .tamanho = (uint32_t)tamanho,
        .gravados = (uint32_t)gravados, .mini_l = mini->largura, .mini_a = mini->altura,
    };
    memcpy(c.marca, MARCA, sizeof c.marca);
    snprintf(c.nucleo, sizeof c.nucleo, "%s", dono->nucleo);
    snprintf(c.versao, sizeof c.versao, "%s", dono->versao);
    const Parte partes[] = { { &c, sizeof c }, { mini->pontos, MINI_BYTES }, { dados, gravados } };
    return arquivo_gravar(arquivo, partes, 3) ? ESTADO_OK : ESTADO_NAO_GRAVOU;
}

// Abre e confere tudo, menos o resumo do state. O arquivo fica no começo da miniatura.
static EstadoResultado abrir(const char *arquivo, const EstadoDono *dono, Cabecalho *c, FILE **aberto)
{
    char tmp[ARQUIVO_MAX + 4];
    FILE *f = fopen(arquivo, "rb");
    // Faltou energia entre apagar o velho e renomear o novo: o .tmp está inteiro.
    if (!f && errno == ENOENT && arquivo_tmp(arquivo, tmp, sizeof tmp))
        f = fopen(tmp, "rb");
    if (!f)
        return errno == ENOENT ? ESTADO_VAZIO : ESTADO_ILEGIVEL;
    EstadoResultado r = ESTADO_ILEGIVEL;
    if (fread(c, sizeof *c, 1, f) == 1 && memcmp(c->marca, MARCA, sizeof c->marca) == 0 &&
        c->tamanho && c->tamanho <= STATE_MAX && c->gravados <= c->tamanho && c->mini_l <= MINI_L && c->mini_a <= MINI_A &&
        fseek(f, 0, SEEK_END) == 0 && ftell(f) == (long)(sizeof *c + MINI_BYTES + c->gravados) &&
        fseek(f, sizeof *c, SEEK_SET) == 0) {
        c->nucleo[sizeof c->nucleo - 1] = c->versao[sizeof c->versao - 1] = '\0';
        char versao[sizeof c->versao];
        snprintf(versao, sizeof versao, "%s", dono->versao);
        r = strcmp(c->nucleo, dono->nucleo) != 0 || strcmp(c->versao, versao) != 0 ? ESTADO_OUTRA_VERSAO
          : c->rom != dono->rom ? ESTADO_OUTRO_JOGO : ESTADO_OK;
    }
    if (r == ESTADO_OK)
        *aberto = f;
    else
        fclose(f);
    return r;
}

EstadoResultado estado_ver(const char *arquivo, const EstadoDono *dono, int64_t *hora, Miniatura *mini)
{
    Cabecalho c;
    FILE *f;
    EstadoResultado r = abrir(arquivo, dono, &c, &f);
    if (r != ESTADO_OK)
        return r;
    *hora = c.hora;
    if (mini) {
        mini->largura = c.mini_l;
        mini->altura = c.mini_a;
        if (fread(mini->pontos, MINI_BYTES, 1, f) != 1)
            r = ESTADO_ILEGIVEL;
    }
    fclose(f);
    return r;
}

EstadoResultado estado_ler(const char *arquivo, const EstadoDono *dono, void **dados, size_t *tamanho)
{
    Cabecalho c;
    FILE *f;
    *dados = NULL;
    EstadoResultado r = abrir(arquivo, dono, &c, &f);
    if (r != ESTADO_OK)
        return r;
    void *d = calloc(1, c.tamanho);
    bool ok = d && fseek(f, MINI_BYTES, SEEK_CUR) == 0 && fread(d, 1, c.gravados, f) == c.gravados &&
              resumir(d, c.gravados) == c.resumo;
    fclose(f);
    if (!ok) {
        free(d);
        return ESTADO_ILEGIVEL;
    }
    *dados = d;
    *tamanho = c.tamanho;
    return ESTADO_OK;
}

const char *estado_mensagem(EstadoResultado r)
{
    switch (r) {
    case ESTADO_VAZIO:        return "Este espaço está vazio.";
    case ESTADO_ILEGIVEL:     return "Este state está estragado.";
    case ESTADO_OUTRA_VERSAO: return "Este state é de outra versão do emulador.";
    case ESTADO_OUTRO_JOGO:   return "Este state é de outro jogo com o mesmo nome.";
    case ESTADO_RECUSADO:     return "O emulador não conseguiu usar o state.";
    case ESTADO_NAO_GRAVOU:   return "Não gravou. Confira o espaço no microSD.";
    default:                  return "";
    }
}
