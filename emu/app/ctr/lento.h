// Aviso antes de abrir um jogo pesado para o Old 3DS.
#pragma once
#include <stdbool.h>

#include "sistemas.h"

// false: o dono escolheu Voltar, ou o programa está fechando. No New e nos sistemas leves, sempre true.
// Continuar fica gravado por jogo e não pergunta mais. Voltar também fica: da próxima vez a pergunta
// aparece de novo, já com Voltar marcado, para um toque sem querer não trancar o jogo.
bool lento_confirmar(const char *rom, const Sistema *s);
