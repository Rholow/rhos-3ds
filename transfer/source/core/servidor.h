#pragma once
#include <stdbool.h>
#include <stdint.h>

// Só usa sockets POSIX, que existem na libctru e no Linux: por isso é testado no CI.
// Tudo roda numa thread só e nenhuma chamada passa do tempo de espera pedido.

#define SERVIDOR_PORTA    8080 // primeira tentativa
#define SERVIDOR_PORTAS   10   // 8080 a 8089
#define SERVIDOR_CLIENTES 4    // conexões ao mesmo tempo

typedef struct {
    int fd;            // -1: vaga livre
    int fim;           // quantos caracteres do "\r\n\r\n" final já chegaram
    bool respondido;
    uint64_t prazo_ms; // quando a conexão é fechada de qualquer jeito
} ServidorCliente;

typedef struct {
    int escuta;
    int porta;
    uint64_t conectado_ate_ms;
    ServidorCliente clientes[SERVIDOR_CLIENTES];
} Servidor;

// Abre a primeira porta livre no IP dado (ordem da rede). Falso, com errno, se nenhuma abrir.
bool servidor_abrir(Servidor *s, uint32_t ip);

// Espera até espera_ms por novidades e atende o que chegou.
// Falso se a rede falhou: feche e abra de novo.
bool servidor_passo(Servidor *s, uint64_t agora_ms, int espera_ms);

// Verdadeiro com alguém conectado e por alguns segundos depois.
bool servidor_conectado(const Servidor *s, uint64_t agora_ms);

void servidor_fechar(Servidor *s);
