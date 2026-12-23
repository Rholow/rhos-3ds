#include "miniatura.h"
#include "escala.h"

#include <string.h>

void miniatura_fazer(Miniatura *m, const Sistema *s, const uint16_t *imagem, unsigned largura, unsigned altura,
                     unsigned linha)
{
    memset(m, 0, sizeof *m);
    if (!imagem || !largura || !altura)
        return;
    Escala e = escala_calcular(s, largura, altura, FILTRO_SUAVE, PROPORCAO_ORIGINAL);
    unsigned l = (unsigned)(MINI_A * e.largura / e.altura), a = MINI_A;
    if (l > MINI_L) {
        l = MINI_L;
        a = (unsigned)(MINI_L * e.altura / e.largura);
    }
    m->largura = l;
    m->altura = a;
    // Cada ponto é a média do pedaço da imagem que cai nele.
    for (unsigned y = 0; y < a; y++) {
        unsigned y0 = y * altura / a, y1 = (y + 1) * altura / a;
        for (unsigned x = 0; x < l; x++) {
            unsigned x0 = x * largura / l, x1 = (x + 1) * largura / l, r = 0, g = 0, b = 0, n = 0;
            for (unsigned j = y0; j < y1 || j == y0; j++)
                for (unsigned i = x0; i < x1 || i == x0; i++, n++) {
                    unsigned c = imagem[j * linha + i];
                    r += c >> 11;
                    g += c >> 5 & 63;
                    b += c & 31;
                }
            m->pontos[y * l + x] = (uint16_t)(r / n << 11 | g / n << 5 | b / n);
        }
    }
}
