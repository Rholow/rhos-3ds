#pragma once
#include <stdbool.h>

typedef struct {
    bool novo;        // família New: processador de 804 MHz e mais memória
    const char *nome; // "2DS", "New 3DS XL"... NULL se o console não informou
} Modelo;

Modelo modelo_detectar(void); // no New, também liga os 804 MHz e o cache L2
