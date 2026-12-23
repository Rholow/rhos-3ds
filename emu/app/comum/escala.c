#include "escala.h"

#include <math.h>

#define LINHAS_CHEIAS 200          // a partir daqui a imagem já enche a tela e fica em 1:1

static int repeticoes(int tela, unsigned original)
{
    int n = (tela + (int)original - 1) / (int)original;
    return n < 1 ? 1 : n;
}

Escala escala_calcular(const Sistema *s, unsigned largura, unsigned altura)
{
    Escala e = { 0 };
    float vertical = altura < LINHAS_CHEIAS ? (float)TELA_A / altura : 1.0f;
    float colunas = s->colunas ? s->colunas : largura;
    e.altura = (int)lroundf(altura * vertical);
    e.largura = (int)lroundf(colunas * s->pixel * vertical);
    if (e.largura > TELA_L)
        e.largura = TELA_L;
    e.x = (TELA_L - e.largura) / 2;
    e.y = (TELA_A - e.altura) / 2;
    e.suave = e.largura % (int)largura != 0 || e.altura % (int)altura != 0;
    e.repetir_x = e.suave ? repeticoes(e.largura, largura) : 1;
    e.repetir_y = e.suave ? repeticoes(e.altura, altura) : 1;
    return e;
}
