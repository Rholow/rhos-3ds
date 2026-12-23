#pragma once

#include <3ds/types.h>
#include <3ds/exheader.h>
#include "rh_jogo.h"

// Escolhas do título que está sendo carregado. Tudo no padrão se não for um jogo com arquivo próprio
extern RhJogo jogoAjustes;

void jogoCarregarAjustes(const ExHeader_Info *exhi);

// Terceiro valor do pedido de plugin à Rosalina, sem o bit de homebrew
u32 jogoEscolhaPlugin(void);
