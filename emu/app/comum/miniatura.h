// Miniatura do save state. Conta pura, testada no Linux.
#pragma once
#include "estados.h"
#include "sistemas.h"

// Imagem reduzida, na proporção da TV. `linha`: pixels de uma linha à outra.
void miniatura_fazer(Miniatura *m, const Sistema *s, const uint16_t *imagem, unsigned largura, unsigned altura,
                     unsigned linha);
