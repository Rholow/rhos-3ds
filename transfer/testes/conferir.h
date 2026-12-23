#pragma once
#include <stdio.h>

extern int falhas;

#define CONFERIR(cond)                                                  \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            falhas++;                                                   \
        }                                                               \
    } while (0)

// Pedidos de verdade, gravados de navegadores. Ver pedidos/LEIA.md.
#define PEDIDO_MAX (8 * 1024 * 1024)
size_t ler_pedido_gravado(const char *nome, char *saida); // devolve o tamanho
size_t montar_pedido_grande(char *saida, const char *mais); // 5 MB, do início e do fim gravados; mais: outros parâmetros

#define GRANDE_TAMANHO (5 * 1024 * 1024 + 123)
#define GRANDE_BYTE(i) ((unsigned char)((i) * 7 + ((i) >> 8)))

void testar_http(void);
void testar_multipart(void);
void testar_caminho(void);
void testar_destinos(void);
void testar_servidor(void);
