// Cor da borda tirada da imagem do jogo. Conta pura, testada no Linux.
#pragma once
#include <stdint.h>

typedef struct {
    int cor[3], alvo[3];           // vermelho, verde e azul, de 0 a 255, vezes 256
    unsigned quadros;              // desde o começo do jogo
} BordaCor;

void borda_iniciar(BordaCor *b);
// Um quadro novo, em RGB565. A cor média da imagem é medida a cada 8 quadros, em 192 pontos, e a borda
// vai até ela aos poucos: uma cena que pisca não faz a tela inteira piscar junto.
// `linha`: pixels de uma linha à outra.
void borda_quadro(BordaCor *b, const uint16_t *imagem, unsigned largura, unsigned altura, unsigned linha);
