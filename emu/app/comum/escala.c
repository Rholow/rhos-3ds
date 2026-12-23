#include "escala.h"

#include <math.h>

#define LINHAS_DOBRO 400           // imagem entrelaçada (SNES): duas linhas por linha da tela

static int repeticoes(int tela, unsigned original) { return (tela + (int)original - 1) / (int)original; }

// Largura do pixel sobre a altura para uma imagem deste número de colunas.
static float pixel(const Sistema *s, unsigned colunas) { return s->colunas ? s->pixel * s->colunas / colunas : s->pixel; }

Escala escala_calcular(const Sistema *s, unsigned largura, unsigned altura, Filtro filtro, Proporcao proporcao)
{
    Escala e = { .repetir_x = 1, .repetir_y = 1 };
    // Alta resolução: dois pixels por ponto, na média dos dois.
    unsigned colunas = largura > TELA_L ? largura / 2 : largura, linhas = altura >= LINHAS_DOBRO ? altura / 2 : altura;
    if (proporcao == PROPORCAO_ESTICADA) {
        e.largura = TELA_L;
        e.altura = TELA_A;
        if (filtro == FILTRO_NITIDO) {
            e.repetir_x = repeticoes(TELA_L, largura);
            e.repetir_y = repeticoes(TELA_A, altura);
        }
    } else if (filtro == FILTRO_NITIDO) {
        // Todos os consoles têm mais de 120 linhas, então na vertical só cabe 1x. Na horizontal, o
        // número inteiro mais perto da proporção: 2 no Atari 2600, 1 nos outros.
        float p = pixel(s, colunas);
        e.largura = (int)colunas * (p > 1.5f ? (int)lroundf(p) : 1);
        e.altura = (int)linhas;
    } else {
        // A altura toda, na proporção certa. Se não couber na largura, a largura toda.
        float forma = colunas * pixel(s, colunas) / linhas;
        e.altura = TELA_A;
        e.largura = (int)lroundf(TELA_A * forma);
        if (e.largura > TELA_L) {
            e.largura = TELA_L;
            e.altura = (int)lroundf(TELA_L / forma);
        }
    }
    e.x = (TELA_L - e.largura) / 2;
    e.y = (TELA_A - e.altura) / 2;
    e.suave = e.largura % (int)largura != 0 || e.altura % (int)altura != 0 || filtro != FILTRO_NITIDO;
    return e;
}

float escala_recuo(unsigned original, int na_tela)
{
    return na_tela > (int)original ? 0.5f * (na_tela - (int)original) / (na_tela - 1) : 0.0f;
}
