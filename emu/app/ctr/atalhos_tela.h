// Tela para trocar os atalhos do emulador, com o jogo parado.
#pragma once
#include "atalhos.h"
#include "sistemas.h"

// Cada troca é gravada no config.ini e vale para todos os jogos do sistema. `do_jogo`: botões que ele usa.
void atalhos_tela(Atalhos *a, const char *config, const Sistema *s, uint32_t do_jogo);
