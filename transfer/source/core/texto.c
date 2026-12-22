#include "texto.h"

#include <stdio.h>
#include <string.h>

int utf8_letra(const char *s)
{
    const unsigned char *b = (const unsigned char *)s;
    if (b[0] == 0)
        return 0;
    if (b[0] < 0x80)
        return 1;

    int n = b[0] >= 0xF0 ? 4 : b[0] >= 0xE0 ? 3 : 2;
    if (b[0] < 0xC2 || b[0] > 0xF4)
        return 0;
    for (int i = 1; i < n; i++)
        if ((b[i] & 0xC0) != 0x80)
            return 0;
    // Formas longas demais, metades de par UTF-16 e acima do último código.
    if ((b[0] == 0xE0 && b[1] < 0xA0) || (b[0] == 0xED && b[1] > 0x9F) ||
        (b[0] == 0xF0 && b[1] < 0x90) || (b[0] == 0xF4 && b[1] > 0x8F))
        return 0;
    return n;
}

bool texto_copiar(char *saida, size_t tamanho, const char *texto)
{
    size_t n = strlen(texto);
    bool coube = n < tamanho;
    if (!coube) {
        if (tamanho == 0)
            return false;
        n = tamanho - 1;
        while (n > 0 && ((unsigned char)texto[n] & 0xC0) == 0x80)
            n--;
    }
    memcpy(saida, texto, n);
    saida[n] = '\0';
    return coube;
}

static bool inicio_de_letra(char c)
{
    return ((unsigned char)c & 0xC0) != 0x80;
}

void texto_encurtar(char *saida, size_t tamanho, const char *texto, int letras)
{
    int total = 0;
    for (const char *p = texto; *p; p++)
        total += inicio_de_letra(*p);
    if (total <= letras || letras < 5) {
        texto_copiar(saida, tamanho, texto);
        return;
    }

    int fim = (letras - 3) / 2, comeco = letras - 3 - fim, n = 0;
    const char *corte = texto, *resto = texto;
    for (const char *p = texto; *p; p++) {
        if (!inicio_de_letra(*p))
            continue;
        if (n == comeco)
            corte = p;
        if (n == total - fim)
            resto = p;
        n++;
    }
    char junto[1024];
    snprintf(junto, sizeof junto, "%.*s...%s", (int)(corte - texto), texto, resto);
    texto_copiar(saida, tamanho, junto);
}

void texto_json(char *saida, size_t tamanho, const char *texto)
{
    size_t n = 0;
    if (tamanho == 0)
        return;
    while (*texto) {
        int letra = utf8_letra(texto);
        char trocada[8];
        const char *copiar = texto;
        int bytes = letra;
        if (letra == 0) {
            copiar = "?";
            bytes = letra = 1;
        } else if (*texto == '"' || *texto == '\\') {
            snprintf(trocada, sizeof trocada, "\\%c", *texto);
            copiar = trocada;
            bytes = 2;
        } else if ((unsigned char)*texto < 0x20) {
            bytes = snprintf(trocada, sizeof trocada, "\\u%04x", *texto);
            copiar = trocada;
        }
        if (n + bytes >= tamanho)
            break;
        memcpy(saida + n, copiar, bytes);
        n += bytes;
        texto += letra;
    }
    saida[n] = '\0';
}

void texto_mb(char *saida, size_t tamanho, uint64_t bytes)
{
    uint64_t centesimos = (bytes * 100 + 524288) / 1048576;
    snprintf(saida, tamanho, "%lu,%02lu MB", (unsigned long)(centesimos / 100),
             (unsigned long)(centesimos % 100));
}
