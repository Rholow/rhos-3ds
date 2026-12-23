#include "borda.h"

#include <string.h>

#define COLUNAS 16
#define LINHAS  12
#define MEDIR_A_CADA 8             // quadros
#define SUAVIZAR 16                // a cada quadro, anda 1/16 do que falta

void borda_iniciar(BordaCor *b) { memset(b, 0, sizeof *b); }

static void medir(BordaCor *b, const uint16_t *imagem, unsigned largura, unsigned altura, unsigned linha)
{
    unsigned r = 0, g = 0, az = 0;
    for (unsigned j = 0; j < LINHAS; j++) {
        const uint16_t *p = imagem + (2 * j + 1) * altura / (2 * LINHAS) * linha;
        for (unsigned i = 0; i < COLUNAS; i++) {
            unsigned c = p[(2 * i + 1) * largura / (2 * COLUNAS)];
            r += c >> 11;
            g += c >> 5 & 63;
            az += c & 31;
        }
    }
    b->alvo[0] = (int)(r * 255 * 256 / (31 * COLUNAS * LINHAS));
    b->alvo[1] = (int)(g * 255 * 256 / (63 * COLUNAS * LINHAS));
    b->alvo[2] = (int)(az * 255 * 256 / (31 * COLUNAS * LINHAS));
}

void borda_quadro(BordaCor *b, const uint16_t *imagem, unsigned largura, unsigned altura, unsigned linha)
{
    if (b->quadros % MEDIR_A_CADA == 0)
        medir(b, imagem, largura, altura, linha);
    for (int i = 0; i < 3; i++)
        b->cor[i] = b->quadros ? b->cor[i] + (b->alvo[i] - b->cor[i]) / SUAVIZAR : b->alvo[i];
    b->quadros++;
}
