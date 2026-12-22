#include "velocidade.h"

#include <string.h>

uint32_t velocidade_media(uint64_t bytes, uint64_t ms)
{
    uint64_t v = bytes * 1000 / (ms ? ms : 1);
    return v > UINT32_MAX ? UINT32_MAX : v;
}

void velocidade_iniciar(Velocidade *v, uint64_t agora_ms)
{
    memset(v, 0, sizeof *v);
    v->quando_ms[0] = agora_ms;
    v->total = 1;
}

void velocidade_somar(Velocidade *v, uint64_t agora_ms, uint64_t bytes)
{
    if (agora_ms < v->quando_ms[v->total - 1] + VELOCIDADE_INTERVALO_MS)
        return;
    if (v->total == VELOCIDADE_AMOSTRAS) {
        v->total--;
        memmove(v->quando_ms, v->quando_ms + 1, v->total * sizeof *v->quando_ms);
        memmove(v->bytes, v->bytes + 1, v->total * sizeof *v->bytes);
    }
    v->quando_ms[v->total] = agora_ms;
    v->bytes[v->total] = bytes;
    v->total++;
    v->bytes_por_s = velocidade_media(bytes - v->bytes[0], agora_ms - v->quando_ms[0]);
}
