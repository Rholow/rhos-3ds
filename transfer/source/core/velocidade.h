#pragma once
#include <stdint.h>

// Velocidade dos últimos segundos, para mostrar na tela sem ficar pulando.

#define VELOCIDADE_AMOSTRAS    8
#define VELOCIDADE_INTERVALO_MS 500

typedef struct {
    uint64_t quando_ms[VELOCIDADE_AMOSTRAS];
    uint64_t bytes[VELOCIDADE_AMOSTRAS];
    int total;
    uint32_t bytes_por_s;
} Velocidade;

void velocidade_iniciar(Velocidade *v, uint64_t agora_ms);

// bytes: total recebido desde o início.
void velocidade_somar(Velocidade *v, uint64_t agora_ms, uint64_t bytes);

// Média de um trecho inteiro. Nunca divide por zero.
uint32_t velocidade_media(uint64_t bytes, uint64_t ms);
