#pragma once
#include <stdbool.h>

#include "rede.h"

// Falso se faltar memória. Chame tela_encerrar() também nesse caso.
bool tela_iniciar(void);

void tela_desenhar(const RedeSituacao *rede, bool novo_3ds, bool log_ok);

void tela_encerrar(void);
