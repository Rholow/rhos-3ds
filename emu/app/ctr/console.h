// Modelo do console e clock.
#pragma once
#include <stdbool.h>

extern bool novo_3ds;              // New 3DS, New 3DS XL ou New 2DS XL
void console_iniciar(void);        // detecta o modelo e, no New, liga 804 MHz e o cache L2
void console_registrar(void);      // modelo e clock no log
