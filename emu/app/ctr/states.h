// Save states do jogo aberto: quatro espaços, com miniatura, na tela de baixo e pelos atalhos.
#pragma once
#include <stdbool.h>
#include <stddef.h>

#include "sistemas.h"

// Ao abrir o jogo. O espaço atual é o do state mais novo, ou o 1.
void states_jogo(const char *rom, const Sistema *s);
// Os dois usam o espaço atual e escrevem em `recado` o que aconteceu. false: não deu certo.
bool states_salvar(char *recado, size_t tamanho);
bool states_carregar(char *recado, size_t tamanho);
// Tela com os quatro espaços. O jogo e o som têm de estar parados.
void states_tela(void);
