#include "linha_log.h"

size_t linha_log_montar(char *saida, size_t tamanho, const struct tm *quando, const char *texto)
{
    if (tamanho == 0)
        return 0;

    size_t n = strftime(saida, tamanho, "%Y-%m-%d %H:%M:%S ", quando);
    if (n == 0 || n + 2 > tamanho) {
        saida[0] = '\0';
        return 0;
    }

    // Sobram sempre 2 bytes para o "\n" e o '\0'.
    for (; *texto && n + 2 < tamanho; texto++) {
        unsigned char c = (unsigned char)*texto;
        saida[n++] = (c < 0x20 || c == 0x7F) ? ' ' : (char)c;
    }
    saida[n++] = '\n';
    saida[n] = '\0';
    return n;
}
