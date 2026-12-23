#include "escala.h"

#include <math.h>

#define LINHAS_CHEIAS 200          // a partir daqui a imagem já enche a tela e fica em 1:1
#define LINHAS_DOBRO  400          // imagem entrelaçada (SNES): duas linhas por linha da tela

static int repeticoes(int tela, unsigned original)
{
    int n = (tela + (int)original - 1) / (int)original;
    return n < 1 ? 1 : n;
}

Escala escala_calcular(const Sistema *s, unsigned largura, unsigned altura)
{
    Escala e = { 0 };
    float crescer = altura < LINHAS_CHEIAS ? (float)TELA_A / altura : 1.0f;
    float linha = altura >= LINHAS_DOBRO ? 0.5f : 1.0f;
    float colunas = s->colunas ? s->colunas : largura;
    e.altura = (int)lroundf(altura * linha * crescer);
    e.largura = (int)lroundf(colunas * s->pixel * crescer);
    if (e.largura > TELA_L)
        e.largura = TELA_L;
    e.x = (TELA_L - e.largura) / 2;
    e.y = (TELA_A - e.altura) / 2;
    e.suave = e.largura % (int)largura != 0 || e.altura % (int)altura != 0;
    e.repetir_x = e.suave ? repeticoes(e.largura, largura) : 1;
    e.repetir_y = e.suave ? repeticoes(e.altura, altura) : 1;
    return e;
}
