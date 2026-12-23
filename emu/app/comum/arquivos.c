#include "arquivos.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

uint64_t resumir(const void *dados, size_t tamanho)
{
    const uint8_t *p = dados;
    uint64_t h = 14695981039346656037ull;
    while (tamanho--)
        h = (h ^ *p++) * 1099511628211ull;
    return h;
}

bool arquivo_tmp(const char *arquivo, char *tmp, size_t tamanho)
{
    return snprintf(tmp, tamanho, "%s.tmp", arquivo) < (int)tamanho;
}

bool arquivo_gravar(const char *arquivo, const Parte *partes, int total)
{
    char tmp[ARQUIVO_MAX + 4], pasta[ARQUIVO_MAX];
    size_t n = (size_t)(caminho_nome(arquivo) - arquivo);
    if (n == 0 || n >= sizeof pasta || !arquivo_tmp(arquivo, tmp, sizeof tmp))
        return false;
    memcpy(pasta, arquivo, n);
    pasta[n - 1] = '\0';
    caminho_criar_pastas(pasta);

    FILE *f = fopen(tmp, "wb");
    if (!f)
        return false;
    bool ok = true;
    for (int i = 0; i < total && ok; i++)
        ok = fwrite(partes[i].dados, 1, partes[i].tamanho, f) == partes[i].tamanho;
    ok = fflush(f) == 0 && fsync(fileno(f)) == 0 && ok;
    ok = fclose(f) == 0 && ok;
    if (!ok) {
        remove(tmp);
        return false;
    }
    // No microSD o rename não troca um arquivo que já existe.
    return (remove(arquivo) == 0 || errno == ENOENT) && rename(tmp, arquivo) == 0;
}
