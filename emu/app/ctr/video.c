#include "video.h"

#include <3ds.h>
#include <string.h>

#define TELA_L 400
#define TELA_A 240
#define LADO_MAX 512

C3D_RenderTarget *video_cima, *video_baixo;

// O núcleo desenha num buffer enquanto a GPU ainda pode estar lendo o outro.
static uint16_t *buffers[2];
static int atual;
static unsigned buf_l, buf_a;      // tamanho dos buffers e da textura, em potência de 2
static C3D_Tex textura;
static bool tem_textura, imagem_nova;
static unsigned jogo_l, jogo_a;

bool video_iniciar(void)
{
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))
        return false;
    if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS))
        return false;
    C2D_Prepare();
    video_cima = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    video_baixo = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    return video_cima && video_baixo;
}

static void soltar_buffers(void)
{
    // A GPU pode estar lendo: um quadro vazio espera ela terminar.
    if (C3D_FrameBegin(0))
        C3D_FrameEnd(0);
    if (C3D_FrameBegin(0))
        C3D_FrameEnd(0);
    if (tem_textura)
        C3D_TexDelete(&textura);
    tem_textura = false;
    for (int i = 0; i < 2; i++) {
        linearFree(buffers[i]);
        buffers[i] = NULL;
    }
    buf_l = buf_a = 0;
}

void video_encerrar(void)
{
    if (buf_l)
        soltar_buffers();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
}

static unsigned potencia(unsigned n)
{
    unsigned p = 64;
    while (p < n)
        p *= 2;
    return p;
}

static bool preparar(unsigned largura, unsigned altura)
{
    if (largura == 0 || altura == 0 || largura > LADO_MAX || altura > LADO_MAX)
        return false;
    unsigned l = potencia(largura), a = potencia(altura);
    if (l <= buf_l && a <= buf_a)
        return true;
    if (buf_l)
        soltar_buffers();
    size_t bytes = l * a * sizeof(uint16_t);
    for (int i = 0; i < 2; i++) {
        buffers[i] = linearAlloc(bytes);
        if (buffers[i])
            memset(buffers[i], 0, bytes);
    }
    tem_textura = C3D_TexInitVRAM(&textura, l, a, GPU_RGB565) || C3D_TexInit(&textura, l, a, GPU_RGB565);
    if (!buffers[0] || !buffers[1] || !tem_textura) {
        soltar_buffers();
        return false;
    }
    C3D_TexSetFilter(&textura, GPU_NEAREST, GPU_NEAREST);
    buf_l = l;
    buf_a = a;
    return true;
}

uint16_t *video_destino(unsigned largura, unsigned altura, size_t *passo_bytes)
{
    if (!preparar(largura, altura))
        return NULL;
    *passo_bytes = buf_l * sizeof(uint16_t);
    return buffers[atual];
}

void video_receber(const uint16_t *imagem, unsigned largura, unsigned altura, size_t passo_bytes)
{
    if (!imagem || !preparar(largura, altura))
        return;
    if (imagem != buffers[atual])
        for (unsigned y = 0; y < altura; y++)
            memcpy(buffers[atual] + y * buf_l, (const uint8_t *)imagem + y * passo_bytes,
                   largura * sizeof(uint16_t));
    jogo_l = largura;
    jogo_a = altura;
    imagem_nova = true;
}

void video_limpar_jogo(void)
{
    jogo_l = jogo_a = 0;
    imagem_nova = false;
}

void video_desenhar_jogo(void)
{
    if (!jogo_l || !buf_l)
        return;
    if (imagem_nova) {
        // A GPU converte a imagem em linhas para o formato em blocos da textura.
        size_t bytes = buf_l * jogo_a * sizeof(uint16_t);
        GSPGPU_FlushDataCache(buffers[atual], bytes);
        C3D_SyncDisplayTransfer((u32 *)buffers[atual], GX_BUFFER_DIM(buf_l, buf_a),
                                (u32 *)textura.data, GX_BUFFER_DIM(buf_l, buf_a),
                                GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(1) |
                                GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565) |
                                GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) |
                                GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
        atual ^= 1;
        imagem_nova = false;
    }
    unsigned ex = TELA_L / jogo_l, ey = TELA_A / jogo_a, escala = ex < ey ? ex : ey;
    if (escala < 1)
        escala = 1;
    Tex3DS_SubTexture parte = {
        .width = jogo_l, .height = jogo_a,
        .left = 0.0f, .top = 1.0f,
        .right = (float)jogo_l / buf_l, .bottom = 1.0f - (float)jogo_a / buf_a,
    };
    C2D_Image img = { &textura, &parte };
    // Posição inteira: com meia posição, a imagem perderia uma coluna ou linha.
    int x = (TELA_L - (int)(jogo_l * escala)) / 2, y = (TELA_A - (int)(jogo_a * escala)) / 2;
    C2D_DrawImageAt(img, x, y, 0.5f, NULL, escala, escala);
}
