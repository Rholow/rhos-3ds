// Tamanho da imagem do jogo na tela de cima. Conta pura, testada no Linux.
#pragma once
#include "imagem.h"
#include "sistemas.h"

#define TELA_L 400
#define TELA_A 240

typedef struct {
    int largura, altura;           // na tela; pode passar de 240 linhas (Atari 2600 PAL): sobra cortada
    int x, y;                      // canto, centralizado
    // Só no Nítido esticado: antes de ir para a tela, a imagem é repetida este número de vezes em cada
    // direção, sem suavizar, e só depois é reduzida, suavizando. Os pixels ficam limpos e iguais mesmo
    // em 1,25x. 1 e 1: vai direto.
    int repetir_x, repetir_y;
    bool suave;                    // false: cada pixel vira um número inteiro de pontos
} Escala;

Escala escala_calcular(const Sistema *s, unsigned largura, unsigned altura, Filtro filtro, Proporcao proporcao);
// Ao ampliar suavizando, a GPU mistura as pontas da imagem com o que está ao lado dela na textura.
// Quanto recuar em cada ponta, em pixels da imagem, para isso não acontecer.
float escala_recuo(unsigned original, int na_tela);
