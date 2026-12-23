#include "saves.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static uint64_t resumir(const uint8_t *dados, size_t n)
{
    uint64_t h = 14695981039346656037ull;   // FNV-1a
    while (n--)
        h = (h ^ *dados++) * 1099511628211ull;
    return h;
}

static bool nome_tmp(const Save *s, char *tmp, size_t tamanho)
{
    return snprintf(tmp, tamanho, "%s.tmp", s->arquivo) < (int)tamanho;
}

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
    nome_tmp(s, tmp, sizeof tmp);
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

SaveResultado save_gravar(Save *s)
{
    if (!s->memoria)
        return SAVE_NADA;
    uint64_t resumo = resumir(s->memoria, s->tamanho);
    if (resumo == s->resumo)
        return SAVE_NADA;

    char tmp[sizeof s->arquivo + 4], pasta[sizeof s->arquivo];
    nome_tmp(s, tmp, sizeof tmp);
    size_t n = (size_t)(caminho_nome(s->arquivo) - s->arquivo);
    memcpy(pasta, s->arquivo, n);
    pasta[n ? n - 1 : 0] = '\0';
    caminho_criar_pastas(pasta);

    FILE *f = fopen(tmp, "wb");
    if (!f)
        return SAVE_ERRO;
    bool ok = fwrite(s->memoria, 1, s->tamanho, f) == s->tamanho;
    ok = fflush(f) == 0 && fsync(fileno(f)) == 0 && ok;
    ok = fclose(f) == 0 && ok;
    if (!ok) {
        remove(tmp);
        return SAVE_ERRO;
    }
    // No microSD o rename não troca um arquivo que já existe.
    if (remove(s->arquivo) != 0 && errno != ENOENT)
        return SAVE_ERRO;
    if (rename(tmp, s->arquivo) != 0)
        return SAVE_ERRO;
    s->resumo = resumo;
    return SAVE_GRAVADO;
}
