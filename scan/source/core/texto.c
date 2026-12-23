#include "texto.h"

#include <stdbool.h>
#include <string.h>

size_t texto_linha_log(char *saida, size_t tamanho, const struct tm *quando, const char *texto)
{
    size_t n = strftime(saida, tamanho, "%Y-%m-%d %H:%M:%S ", quando);
    if (n == 0 || n + 2 > tamanho) {
        if (tamanho)
            saida[0] = '\0';
        return 0;
    }
    for (; *texto && n + 2 < tamanho; texto++)
        saida[n++] = (unsigned char)*texto < 0x20 || *texto == 0x7F ? ' ' : *texto;
    saida[n++] = '\n';
    saida[n] = '\0';
    return n;
}

static bool continua(char c) { return ((unsigned char)c & 0xC0) == 0x80; } // meio de uma letra UTF-8

static const char *avancar(const char *s, size_t letras)
{
    while (*s && letras--)
        do
            s++;
        while (continua(*s));
    return s;
}

void texto_encurtar(char *saida, size_t tamanho, const char *texto, size_t max)
{
    size_t letras = 0;
    for (const char *p = texto; *p; p++)
        letras += !continua(*p);

    const char *corte = texto + strlen(texto), *resto = corte;
    if (letras > max && max > 3) {
        size_t inicio = (max - 3) / 2;
        corte = avancar(texto, inicio);
        resto = avancar(texto, letras - (max - 3 - inicio));
    }
    size_t a = (size_t)(corte - texto), b = strlen(resto), pontos = *resto ? 3 : 0;
    if (a + pontos + b >= tamanho) {
        if (tamanho)
            saida[0] = '\0';
        return;
    }
    memcpy(saida, texto, a);
    memcpy(saida + a, "...", pontos);
    memcpy(saida + a + pontos, resto, b + 1);
}
