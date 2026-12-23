#include "saves.h"
#include "arquivos.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

SaveResultado save_abrir(Save *s, const char *pasta, const char *rom, const char *tipo, void *memoria,
                         size_t tamanho)
{
    memset(s, 0, sizeof *s);
    if (!memoria || tamanho == 0)
        return SAVE_NADA;
    if (snprintf(s->arquivo, sizeof s->arquivo, "%s/%s.%s", pasta, caminho_nome(rom), tipo) >= (int)sizeof s->arquivo)
        return SAVE_ERRO;
    s->memoria = memoria;
    s->tamanho = tamanho;

    char tmp[sizeof s->arquivo + 4];
    arquivo_tmp(s->arquivo, tmp, sizeof tmp);
    FILE *f = fopen(s->arquivo, "rb");
    if (!f && errno == ENOENT) {
        // Faltou energia entre apagar o save velho e renomear o novo: o .tmp está inteiro.
        f = fopen(tmp, "rb");
        if (f && (fseek(f, 0, SEEK_END) != 0 || ftell(f) != (long)tamanho)) {
            fclose(f);
            f = NULL;
        }
        if (!f) {
            s->resumo = resumir(s->memoria, tamanho);
            return SAVE_NADA;
        }
        rewind(f);
    }
    if (!f) {
        s->memoria = NULL;
        return SAVE_ERRO;
    }
    // Um save de outro emulador pode ter tamanho diferente: aproveita o que couber.
    size_t lido = fread(memoria, 1, tamanho, f);
    bool erro = ferror(f) || lido == 0;
    fclose(f);
    if (erro) {
        s->memoria = NULL;
        return SAVE_ERRO;
    }
    s->resumo = resumir(s->memoria, tamanho);
    return SAVE_CARREGADO;
}

static SaveResultado gravar(Save *s, const uint8_t *dados, uint64_t resumo)
{
    if (!arquivo_gravar(s->arquivo, &(Parte){ dados, s->tamanho }, 1))
        return SAVE_ERRO;
    s->resumo = resumo;
    return SAVE_GRAVADO;
}

SaveResultado save_gravar(Save *s)
{
    if (!s->memoria)
        return SAVE_NADA;
    uint64_t resumo = resumir(s->memoria, s->tamanho);
    return resumo == s->resumo ? SAVE_NADA : gravar(s, s->memoria, resumo);
}

bool save_copiar(Save *s)
{
    if (!s->memoria)
        return false;
    uint64_t resumo = resumir(s->memoria, s->tamanho);
    if (resumo == s->resumo || (!s->copia && !(s->copia = malloc(s->tamanho))))
        return false;              // sem memória para a cópia: o save sai no próximo save_gravar()
    memcpy(s->copia, s->memoria, s->tamanho);
    s->resumo_copia = resumo;
    return true;
}

SaveResultado save_gravar_copia(Save *s) { return gravar(s, s->copia, s->resumo_copia); }

void save_fechar(Save *s)
{
    free(s->copia);
    memset(s, 0, sizeof *s);
}
