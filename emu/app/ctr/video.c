#include "video.h"
#include "escala.h"

#include <3ds.h>
#include <string.h>

#define LADO_MAX 512

C3D_RenderTarget *video_cima, *video_baixo;

// O núcleo desenha num buffer enquanto a GPU ainda pode estar lendo o outro.
static uint16_t *buffers[2];
static int atual;
static unsigned buf_l, buf_a;      // tamanho dos buffers e da textura, em potência de 2
static C3D_Tex textura;
static bool tem_textura, imagem_nova;
static unsigned jogo_l, jogo_a;
static unsigned jogo_x, jogo_y;    // onde a imagem começa no buffer: o núcleo pode pular linhas

static const Sistema *sistema;
static Escala escala;
static unsigned escala_l, escala_a;   // tamanho para o qual `escala` foi calculada
// Imagem ampliada em número inteiro de vezes, antes de ser reduzida para o tamanho final.
static C3D_Tex ampliada;
static C3D_RenderTarget *alvo_ampliada;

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

// Sem memória de vídeo para ela, a imagem vai direto para a tela, só um pouco mais borrada.
static void criar_ampliada(void)
{
    if (alvo_ampliada || !C3D_TexInitVRAM(&ampliada, LADO_MAX, LADO_MAX, GPU_RGB565))
        return;
    C3D_TexSetFilter(&ampliada, GPU_LINEAR, GPU_LINEAR);
    alvo_ampliada = C3D_RenderTargetCreateFromTex(&ampliada, GPU_TEXFACE_2D, 0, -1);
    if (!alvo_ampliada)
        C3D_TexDelete(&ampliada);
}

void video_jogo(const Sistema *s)
{
    sistema = s;
    escala_l = escala_a = 0;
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
    if (alvo_ampliada) {
        C3D_RenderTargetDelete(alvo_ampliada);
        C3D_TexDelete(&ampliada);
    }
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
    const uint16_t *b = buffers[atual];
    if (imagem >= b && imagem < b + buf_l * buf_a) {
        // Já foi desenhada aqui dentro: só anota onde começa.
        jogo_x = (unsigned)(imagem - b) % buf_l;
        jogo_y = (unsigned)(imagem - b) / buf_l;
    } else {
        jogo_x = jogo_y = 0;
        for (unsigned y = 0; y < altura; y++)
            memcpy(buffers[atual] + y * buf_l, (const uint8_t *)imagem + y * passo_bytes,
                   largura * sizeof(uint16_t));
    }
    if (jogo_x + largura > buf_l || jogo_y + altura > buf_a)
        return;
    jogo_l = largura;
    jogo_a = altura;
    imagem_nova = true;
}

void video_limpar_jogo(void)
{
    jogo_l = jogo_a = 0;
    imagem_nova = false;
}

static void desenhar(C3D_Tex *tex, unsigned x, unsigned y, unsigned l, unsigned a, float para_x, float para_y,
                     float para_l, float para_a)
{
    Tex3DS_SubTexture parte = {
        .width = l, .height = a,
        .left = (float)x / tex->width, .top = 1.0f - (float)y / tex->height,
        .right = (float)(x + l) / tex->width, .bottom = 1.0f - (float)(y + a) / tex->height,
    };
    C2D_Image img = { tex, &parte };
    C2D_DrawImageAt(img, para_x, para_y, 0.5f, NULL, para_l / l, para_a / a);
}

void video_desenhar_jogo(void)
{
    bool mostrar = jogo_l && buf_l && sistema;
    bool ampliar = false;
    if (mostrar) {
        if (imagem_nova) {
            // A GPU converte a imagem em linhas para o formato em blocos da textura.
            size_t bytes = buf_l * (jogo_y + jogo_a) * sizeof(uint16_t);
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
        bool mudou = escala_l != jogo_l || escala_a != jogo_a;
        if (mudou) {
            escala = escala_calcular(sistema, jogo_l, jogo_a);
            escala_l = jogo_l;
            escala_a = jogo_a;
        }
        unsigned l = jogo_l * escala.repetir_x, a = jogo_a * escala.repetir_y;
        if ((escala.repetir_x > 1 || escala.repetir_y > 1) && l <= LADO_MAX && a <= LADO_MAX)
            criar_ampliada();
        ampliar = alvo_ampliada && (escala.repetir_x > 1 || escala.repetir_y > 1) && l <= LADO_MAX && a <= LADO_MAX;
        GPU_TEXTURE_FILTER_PARAM filtro = escala.suave && !ampliar ? GPU_LINEAR : GPU_NEAREST;
        C3D_TexSetFilter(&textura, filtro, filtro);
        if (ampliar) {
            if (mudou)
                C2D_TargetClear(alvo_ampliada, C2D_Color32(0, 0, 0, 0xFF));
            C2D_SceneBegin(alvo_ampliada);
            desenhar(&textura, jogo_x, jogo_y, jogo_l, jogo_a, 0, 0, l, a);
        }
    }

    C2D_TargetClear(video_cima, C2D_Color32(0, 0, 0, 0xFF));
    C2D_SceneBegin(video_cima);
    if (!mostrar)
        return;
    // Posição inteira: com meia posição, a imagem perderia uma coluna ou linha.
    if (ampliar)
        desenhar(&ampliada, 0, 0, jogo_l * escala.repetir_x, jogo_a * escala.repetir_y, escala.x, escala.y,
                 escala.largura, escala.altura);
    else
        desenhar(&textura, jogo_x, jogo_y, jogo_l, jogo_a, escala.x, escala.y, escala.largura, escala.altura);
}
