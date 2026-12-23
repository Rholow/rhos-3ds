#pragma once
#include <stdbool.h>
#include <stdint.h>

// O que a página e o FTP usam do lugar onde rodam: o microSD, o relógio e o log.
// No 3DS vem do source/rede.c. Nos testes, uma pasta temporária faz o papel do microSD.
typedef struct {
    const char *raiz; // "sdmc:/" no 3DS
    uint64_t (*relogio_ms)(void);
    void (*registrar)(const char *linha);
    // Quem pode conectar, com o IP na ordem da rede. NULL: endereco_rede_local(), que é o certo no app.
    bool (*permitido)(uint32_t ip);
    // Bytes livres no microSD. Falso se não der para saber. NULL: statvfs().
    bool (*espaco_livre)(const char *raiz, uint64_t *bytes);
} Ambiente;

// Uma linha no log.
void ambiente_registrar(const Ambiente *a, const char *formato, ...) __attribute__((format(printf, 2, 3)));

bool ambiente_permitido(const Ambiente *a, uint32_t ip);

bool ambiente_espaco(const Ambiente *a, uint64_t *bytes);
