#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HTTP_CABECALHO 4096 // maior pedido aceito, sem o corpo
#define HTTP_FRONTEIRA 70   // limite do padrão (RFC 2046)

typedef struct {
    const char *metodo;
    const char *caminho;  // sem os parâmetros, ainda com os %XX
    const char *consulta; // o que vem depois do "?", ou ""
    uint64_t tamanho;     // Content-Length
    bool tem_tamanho;
    bool em_pedacos;      // Transfer-Encoding: não é aceito
    bool esperar_100;     // o cliente só manda o corpo depois do "100 Continue"
    bool outra_origem;    // o pedido saiu de uma página que não é a nossa
    char fronteira[HTTP_FRONTEIRA + 1]; // multipart/form-data, ou ""
} HttpPedido;

// Tamanho do cabeçalho, com a linha vazia do fim. 0 se ela ainda não chegou.
size_t http_fim(const char *dados, size_t n);

// Lê um cabeçalho completo, de n bytes. Altera os dados, e o pedido aponta para dentro deles.
// Falso se o pedido estiver malformado.
bool http_ler(char *dados, size_t n, HttpPedido *pedido);

// Procura um parâmetro na consulta e desfaz os %XX e os "+". Falso se faltar,
// não couber ou tiver um byte zero; nesse caso a saída fica vazia.
bool http_parametro(const char *consulta, const char *nome, char *saida, size_t tamanho);

// Número decimal, sem sinal. Falso se tiver outra coisa ou passar de 64 bits.
bool http_numero(const char *texto, uint64_t *valor);
