#include "caminho.h"
#include "texto.h"

#include <string.h>
#include <strings.h>

static bool proibido(char c)
{
    return (unsigned char)c < 0x20 || c == 0x7F || strchr("\\/:*?\"<>|", c) != NULL;
}

bool caminho_nome(const char *bruto, char saida[CAMINHO_NOME])
{
    // Navegadores antigos mandam o caminho inteiro do arquivo no computador.
    for (const char *p = bruto; *p; p++)
        if (*p == '/' || *p == '\\')
            bruto = p + 1;
    while (*bruto == ' ')
        bruto++;

    // A extensão só é preservada se tiver um tamanho normal.
    const char *extensao = strrchr(bruto, '.');
    size_t reserva = extensao ? strlen(extensao) : 0;
    if (reserva > 16 || strlen(bruto) < CAMINHO_NOME)
        extensao = NULL;
    size_t limite = CAMINHO_NOME - 1 - (extensao ? reserva : 0);

    size_t n = 0;
    for (const char *p = bruto; *p;) {
        int letra = utf8_letra(p);
        size_t bytes = letra ? letra : 1;
        if (n + bytes > limite) {
            if (!extensao)
                break;
            p = extensao;
            extensao = NULL;
            limite = CAMINHO_NOME - 1;
            continue;
        }
        if (letra == 0 || proibido(*p))
            saida[n] = '_';
        else
            memcpy(saida + n, p, bytes);
        n += bytes;
        p += bytes;
    }
    // O FAT32 ignora pontos e espaços no fim: o nome gravado ficaria diferente do pedido.
    while (n > 0 && (saida[n - 1] == '.' || saida[n - 1] == ' '))
        n--;
    saida[n] = '\0';
    return n > 0;
}

bool caminho_pasta(const char *bruto, char saida[CAMINHO_PASTA])
{
    while (*bruto == ' ')
        bruto++;
    if (strncasecmp(bruto, "sdmc:", 5) == 0)
        bruto += 5;

    size_t n = 0;
    saida[0] = '\0';
    while (*bruto) {
        while (*bruto == '/' || *bruto == '\\')
            bruto++;
        size_t t = strcspn(bruto, "/\\");
        const char *parte = bruto;
        bruto += t;
        if (!*bruto) // espaço esquecido no fim do que foi digitado
            while (t > 0 && parte[t - 1] == ' ')
                t--;
        if (t == 0)
            continue;
        // Com ponto ou espaço no fim, o FAT32 usaria outro nome. Pega também "." e "..".
        if (parte[t - 1] == '.' || parte[t - 1] == ' ' || n + t + 2 > CAMINHO_PASTA)
            goto invalida;
        for (size_t i = 0; i < t;) {
            int letra = utf8_letra(parte + i);
            if (letra == 0 || proibido(parte[i]))
                goto invalida;
            i += letra;
        }
        memcpy(saida + n, parte, t);
        n += t;
        saida[n++] = '/';
        saida[n] = '\0';
    }
    return true;

invalida:
    saida[0] = '\0';
    return false;
}
