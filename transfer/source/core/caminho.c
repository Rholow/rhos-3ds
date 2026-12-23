#include "caminho.h"
#include "texto.h"

#include <string.h>
#include <strings.h>

static bool proibido(char c)
{
    return (unsigned char)c < 0x20 || c == 0x7F || strchr("\\/:*?\"<>|", c) != NULL;
}

static const char *aparar(const char *bruto)
{
    while (*bruto == ' ')
        bruto++;
    return bruto;
}

const char *caminho_motivo(const char *bruto)
{
    bruto = aparar(bruto);
    if (strstr(bruto, ".."))
        return "O nome tem \"..\", que não é aceito";
    bool sobra = false; // o FAT32 ignora pontos e espaços no fim
    for (const char *p = bruto; *p;) {
        int letra = utf8_letra(p);
        if (letra == 0 || proibido(*p))
            return "O nome tem um caractere que o microSD não aceita, como \\ / : * ? \" < > |";
        sobra |= *p != '.' && *p != ' ';
        p += letra;
    }
    return sobra ? NULL : "O arquivo está sem nome";
}

bool caminho_nome(const char *bruto, char saida[CAMINHO_NOME])
{
    saida[0] = '\0';
    if (caminho_motivo(bruto))
        return false;
    bruto = aparar(bruto);

    // Comprido demais: corta o meio. A extensão só é preservada se tiver um tamanho normal.
    size_t n = strlen(bruto);
    const char *extensao = strrchr(bruto, '.');
    size_t reserva = extensao ? strlen(extensao) : 0;
    if (n < CAMINHO_NOME) {
        memcpy(saida, bruto, n + 1);
    } else if (reserva == 0 || reserva > 16) {
        texto_copiar(saida, CAMINHO_NOME, bruto);
    } else {
        texto_copiar(saida, CAMINHO_NOME - reserva, bruto);
        strcat(saida, extensao);
    }
    // O FAT32 ignora pontos e espaços no fim: o nome gravado ficaria diferente do pedido.
    for (n = strlen(saida); n > 0 && (saida[n - 1] == '.' || saida[n - 1] == ' ');)
        saida[--n] = '\0';
    return true;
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
        for (size_t i = 1; i < t; i++)
            if (parte[i] == '.' && parte[i - 1] == '.')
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
