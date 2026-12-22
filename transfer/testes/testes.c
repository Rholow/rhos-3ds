// Testes do source/core/, com gcc comum.
#include "linha_log.h"

#include <stdio.h>
#include <string.h>

static int falhas;

#define CONFERIR(cond)                                                  \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            falhas++;                                                   \
        }                                                               \
    } while (0)

static void testar_linha_log(void)
{
    struct tm quando = {.tm_year = 126, .tm_mon = 11, .tm_mday = 5,
                        .tm_hour = 9, .tm_min = 7, .tm_sec = 3};
    char s[64];

    size_t n = linha_log_montar(s, sizeof s, &quando, "aberto, modelo: Old 3DS");
    CONFERIR(strcmp(s, "2026-12-05 09:07:03 aberto, modelo: Old 3DS\n") == 0);
    CONFERIR(n == strlen(s));

    linha_log_montar(s, sizeof s, &quando, "a\r\nb\tc\x7F");
    CONFERIR(strcmp(s, "2026-12-05 09:07:03 a  b c \n") == 0);

    linha_log_montar(s, sizeof s, &quando, "conexão");
    CONFERIR(strcmp(s, "2026-12-05 09:07:03 conexão\n") == 0);

    // Em qualquer tamanho: nunca passa do limite e sempre termina com "\n" e '\0'.
    for (size_t tam = 0; tam <= sizeof s; tam++) {
        memset(s, 'X', sizeof s);
        n = linha_log_montar(s, tam, &quando, "um texto comprido o bastante para ser cortado no fim");
        CONFERIR(tam < 22 ? n == 0 : n == tam - 1 || n == strlen(s));
        if (tam > 0)
            CONFERIR(n < tam && s[n] == '\0');
        if (n > 0)
            CONFERIR(s[n - 1] == '\n');
        if (tam < sizeof s)
            CONFERIR(s[tam] == 'X');
    }
}

int main(void)
{
    testar_linha_log();
    if (falhas) {
        fprintf(stderr, "%d falha(s)\n", falhas);
        return 1;
    }
    puts("core: todos os testes passaram");
    return 0;
}
