#include "endereco.h"

#include <stdio.h>
#include <string.h>

bool endereco_ip_valido(uint32_t ip)
{
    uint8_t b[4];
    memcpy(b, &ip, sizeof b);
    return ip != 0 && ip != UINT32_MAX && b[0] != 127 && !(b[0] == 169 && b[1] == 254);
}

bool endereco_rede_local(uint32_t ip)
{
    uint8_t b[4];
    memcpy(b, &ip, sizeof b);
    return b[0] == 10 || (b[0] == 172 && b[1] >= 16 && b[1] <= 31) || (b[0] == 192 && b[1] == 168);
}

bool endereco_montar(char *saida, size_t tamanho, const char *protocolo, uint32_t ip, int porta)
{
    uint8_t b[4];
    memcpy(b, &ip, sizeof b);
    int n = snprintf(saida, tamanho, "%s://%u.%u.%u.%u:%d", protocolo, b[0], b[1], b[2], b[3], porta);
    return n > 0 && (size_t)n < tamanho;
}
