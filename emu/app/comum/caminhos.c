#include "caminhos.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

const char *caminho_nome(const char *caminho)
{
    const char *barra = strrchr(caminho, '/');
    return barra ? barra + 1 : caminho;
}

bool caminho_tem_extensao(const char *caminho, const char *lista)
{
    const char *ponto = strrchr(caminho_nome(caminho), '.');
    if (!ponto || !ponto[1])
        return false;
    size_t n = strlen(ponto + 1);
    for (const char *p = lista; *p;) {
        size_t m = strcspn(p, "|");
        if (m == n && strncasecmp(p, ponto + 1, n) == 0)
            return true;
        p += m + (p[m] == '|');
    }
    return false;
}

bool caminho_criar_pastas(const char *pasta)
{
    char parte[CAMINHO_MAX + 64];
    size_t n = strlen(pasta);
    if (n == 0 || n >= sizeof parte)
        return false;
    memcpy(parte, pasta, n + 1);
    // Começa depois de "sdmc:/" ou da barra inicial. Pasta que já existe não é erro.
    const char *raiz = strchr(parte, '/');
    if (!raiz)
        return false;
    for (char *p = parte + (raiz - parte) + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(parte, 0777);
            *p = '/';
        }
    }
    mkdir(parte, 0777);
    struct stat info;
    return stat(parte, &info) == 0 && S_ISDIR(info.st_mode);
}

static bool continuacao(char c) { return ((unsigned char)c & 0xC0) == 0x80; }

// Bytes ocupados pelos primeiros `n` caracteres.
static size_t bytes_de(const char *texto, size_t n)
{
    size_t i = 0;
    while (texto[i] && n > 0) {
        i++;
        while (continuacao(texto[i])) i++;
        n--;
    }
    return i;
}

void caminho_encurtar(char *destino, size_t tamanho, const char *texto, size_t max)
{
    size_t total = 0;
    for (const char *p = texto; *p; p++)
        total += !continuacao(*p);
    if (total <= max || max < 5) {
        snprintf(destino, tamanho, "%s", texto);
        return;
    }
    size_t fim = (max - 3) / 2, inicio = max - 3 - fim;
    snprintf(destino, tamanho, "%.*s...%s", (int)bytes_de(texto, inicio), texto,
             texto + bytes_de(texto, total - fim));
}
