// Escolha de um jogo: primeiro o sistema, depois a lista da pasta dele.
#pragma once
#include <stdbool.h>

#include "pedido.h"

// Só os sistemas que `nucleo` atende; NULL: todos. Preenche `p` com sistema e rom. false: sair.
bool escolher_jogo(const char *nucleo, Pedido *p);
