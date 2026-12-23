#include "ajustes.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

bool ajuste_arquivo_do_jogo(char *arquivo, size_t tamanho, const char *pasta_emu, const char *sistema,
                            const char *rom)
{
    return snprintf(arquivo, tamanho, "%s/jogos/%s/%s.ini", pasta_emu, sistema, caminho_nome(rom)) < (int)tamanho;
}

// Tamanho lido; -1 se o arquivo existe e não serve (ilegível ou grande demais). Sem arquivo: 0.
static int ler_tudo(const char *arquivo, char *texto, size_t tamanho)
{
    texto[0] = '\0';
    FILE *f = fopen(arquivo, "rb");
    if (!f)
        return errno == ENOENT ? 0 : -1;
    size_t n = fread(texto, 1, tamanho, f);
    bool erro = ferror(f) || n == tamanho;
    fclose(f);
    texto[erro ? 0 : n] = '\0';
    return erro ? -1 : (int)n;
}

// Se a linha for "chave=...", devolve o começo do valor.
static const char *valor_na_linha(const char *linha, const char *chave)
{
    size_t n = strlen(chave);
    return strncmp(linha, chave, n) == 0 && linha[n] == '=' ? linha + n + 1 : NULL;
}

bool ajuste_ler(const char *arquivo, const char *chave, char *valor, size_t tamanho)
{
    char texto[AJUSTES_TAMANHO_MAX];
    if (ler_tudo(arquivo, texto, sizeof texto) <= 0)
        return false;
    bool achou = false;
    for (const char *p = texto; *p;) {
        size_t n = strcspn(p, "\r\n");
        const char *v = valor_na_linha(p, chave);
        if (v)
            achou = snprintf(valor, tamanho, "%.*s", (int)(n - (size_t)(v - p)), v) < (int)tamanho;
        p += n;
        p += strspn(p, "\r\n");
    }
    return achou;
}

bool ajuste_em_camadas(const char *do_jogo, const char *geral, const char *chave, const char *sistema,
                       AjusteAceitar *aceitar, void *dado)
{
    char valor[AJUSTE_VALOR_MAX], do_sistema[48];
    snprintf(do_sistema, sizeof do_sistema, "%s_%s", chave, sistema);
    return (do_jogo && ajuste_ler(do_jogo, chave, valor, sizeof valor) && aceitar(valor, dado)) ||
           (ajuste_ler(geral, do_sistema, valor, sizeof valor) && aceitar(valor, dado)) ||
           (ajuste_ler(geral, chave, valor, sizeof valor) && aceitar(valor, dado));
}

bool ajuste_gravar(const char *arquivo, const char *chave, const char *valor)
{
    char texto[AJUSTES_TAMANHO_MAX], tmp[AJUSTE_ARQUIVO_MAX + 4], pasta[AJUSTE_ARQUIVO_MAX];
    // Um arquivo que não dá para ler não é trocado: perderia os outros ajustes.
    if (ler_tudo(arquivo, texto, sizeof texto) < 0)
        return false;
    size_t n = (size_t)(caminho_nome(arquivo) - arquivo);
    if (n == 0 || n >= sizeof pasta || snprintf(tmp, sizeof tmp, "%s.tmp", arquivo) >= (int)sizeof tmp)
        return false;
    memcpy(pasta, arquivo, n);
    pasta[n - 1] = '\0';
    caminho_criar_pastas(pasta);

    FILE *f = fopen(tmp, "wb");
    if (!f)
        return false;
    for (const char *p = texto; *p;) {
        size_t l = strcspn(p, "\r\n");
        if (!valor_na_linha(p, chave))
            fprintf(f, "%.*s\n", (int)l, p);
        p += l;
        p += strspn(p, "\r\n");
    }
    fprintf(f, "%s=%s\n", chave, valor);
    bool ok = !ferror(f);
    ok = fclose(f) == 0 && ok;
    // No microSD o rename não troca um arquivo que já existe.
    if (ok)
        ok = remove(arquivo) == 0 || errno == ENOENT;
    ok = ok && rename(tmp, arquivo) == 0;
    if (!ok)
        remove(tmp);
    return ok;
}
