#include "video.h"
#include "borda.h"
#include "crt.h"
#include "escala.h"

#include <3ds.h>
#include <string.h>

#define LADO_MAX 512
#define AMPLIADA_L 1024            // cabem 399 colunas e 239 linhas repetidas 2 vezes, ou 160 repetidas 3
#define AMPLIADA_A 512
#define CORTAR_LINHA(sim) ((sim) << 2)   // a linha de entrada é maior que a de saída (a libctru não dá nome)

C3D_RenderTarget *video_cima, *video_baixo;

// O núcleo desenha num buffer enquanto a GPU ainda pode estar lendo o outro.
static uint16_t *buffers[2];
static int atual;
static unsigned buf_l, buf_a;      // tamanho dos buffers, em potência de 2; a largura é a da textura
// Imagem que já está na memória da GPU, na área do próprio núcleo (Snes9x): vai sem cópia.
static const uint16_t *direta;
static unsigned direta_l;          // pixels de uma linha à outra
static C3D_Tex textura;            // uma só, para todos os quadros
static unsigned tex_l, tex_a;      // 0: não existe
static bool imagem_nova;
static unsigned jogo_l, jogo_a;
static unsigned jogo_x, jogo_y;    // onde a imagem começa no buffer: o núcleo pode pular linhas

static const Sistema *sistema;
static Imagem opcoes;
static BordaCor borda;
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
    crt_iniciar();
    return video_cima && video_baixo;
}

// Sem memória de vídeo para ela, a imagem vai direto para a tela, só um pouco mais borrada.
static void criar_ampliada(void)
{
    if (alvo_ampliada || !C3D_TexInitVRAM(&ampliada, AMPLIADA_L, AMPLIADA_A, GPU_RGB565))
        return;
    C3D_TexSetFilter(&ampliada, GPU_LINEAR, GPU_LINEAR);
    alvo_ampliada = C3D_RenderTargetCreateFromTex(&ampliada, GPU_TEXFACE_2D, 0, -1);
    if (!alvo_ampliada)
        C3D_TexDelete(&ampliada);
}

void video_jogo(const Sistema *s, const Imagem *o)
{
    if (sistema != s || opcoes.valor[OPCAO_BORDA] != o->valor[OPCAO_BORDA])
        borda_iniciar(&borda);
    sistema = s;
    opcoes = *o;
    escala_l = escala_a = 0;
}

// A GPU pode estar lendo: dois quadros vazios esperam ela terminar.
static void esperar_gpu(void)
{
    for (int i = 0; i < 2; i++)
        if (C3D_FrameBegin(0))
            C3D_FrameEnd(0);
}

static void soltar_buffers(void)
{
    if (!buf_l)
        return;
    esperar_gpu();
    for (int i = 0; i < 2; i++) {
        linearFree(buffers[i]);
        buffers[i] = NULL;
    }
    buf_l = buf_a = 0;
}

static void soltar_textura(void)
{
    if (!tex_l)
        return;
    esperar_gpu();
    C3D_TexDelete(&textura);
    tex_l = tex_a = 0;
}

void video_encerrar(void)
{
    if (alvo_ampliada) {
        C3D_RenderTargetDelete(alvo_ampliada);
        C3D_TexDelete(&ampliada);
    }
    soltar_buffers();
    soltar_textura();
    crt_encerrar();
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

static bool preparar_textura(unsigned largura, unsigned altura)
{
    if (largura == 0 || altura == 0 || largura > LADO_MAX || altura > LADO_MAX)
        return false;
    unsigned l = potencia(largura), a = potencia(altura);
    if (l <= tex_l && a <= tex_a)
        return true;
    soltar_textura();
    if (!C3D_TexInitVRAM(&textura, l, a, GPU_RGB565) && !C3D_TexInit(&textura, l, a, GPU_RGB565))
        return false;
    tex_l = l;
    tex_a = a;
    return true;
}

static bool preparar(unsigned largura, unsigned altura)
{
    if (!preparar_textura(largura, altura))
        return false;
    if (buf_l == tex_l && buf_a == tex_a)
        return true;
    soltar_buffers();
    size_t bytes = tex_l * tex_a * sizeof(uint16_t);
    for (int i = 0; i < 2; i++) {
        buffers[i] = linearAlloc(bytes);
        if (buffers[i])
            memset(buffers[i], 0, bytes);
    }
    buf_l = tex_l;
    buf_a = tex_a;
    if (!buffers[0] || !buffers[1]) {
        soltar_buffers();
        return false;
    }
    return true;
}

uint16_t *video_destino(unsigned largura, unsigned altura, size_t *passo_bytes)
{
    if (!preparar(largura, altura))
        return NULL;
    *passo_bytes = buf_l * sizeof(uint16_t);
    return buffers[atual];
}

extern u32 __ctru_linear_heap, __ctru_linear_heap_size;

// A GPU consegue ler a imagem de onde ela está? O bloco tem de ser da memória linear, alinhado, e a
// textura não pode ser mais larga que a linha dele.
static bool serve_direto(const uint16_t *imagem, unsigned largura, unsigned altura, size_t passo_bytes)
{
    u32 inicio = (u32)imagem, fim = inicio + passo_bytes * ((altura + 7) & ~7u);
    return inicio >= __ctru_linear_heap && fim <= __ctru_linear_heap + __ctru_linear_heap_size &&
           inicio % 16 == 0 && passo_bytes % 32 == 0 && passo_bytes / 2 <= 1024 &&
           preparar_textura(largura, altura) && tex_l <= passo_bytes / 2;
}

void video_receber(const uint16_t *imagem, unsigned largura, unsigned altura, size_t passo_bytes)
{
    if (!imagem)
        return;
    direta = NULL;
    if (serve_direto(imagem, largura, altura, passo_bytes)) {
        direta = imagem;
        direta_l = passo_bytes / sizeof(uint16_t);
        jogo_x = jogo_y = 0;
        jogo_l = largura;
        jogo_a = altura;
        imagem_nova = true;
        return;
    }
    if (!preparar(largura, altura))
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

const uint16_t *video_imagem(unsigned *largura, unsigned *altura, unsigned *linha)
{
    if (!jogo_l || (!direta && !buf_l))
        return NULL;
    *largura = jogo_l;
    *altura = jogo_a;
    *linha = direta ? direta_l : buf_l;
    if (direta)
        return direta;
    // Depois de ir para a GPU, a imagem fica no outro buffer.
    return buffers[imagem_nova ? atual : atual ^ 1] + jogo_y * buf_l + jogo_x;
}

void video_limpar_jogo(void)
{
    jogo_l = jogo_a = 0;
    sistema = NULL;
    imagem_nova = false;
    direta = NULL;                 // a memória é do núcleo, que vai fechar
}

// Um pedaço de uma textura, esticado para um retângulo do alvo atual. `suave`: a textura está com o
// filtro linear.
static void desenhar(C3D_Tex *tex, unsigned x, unsigned y, unsigned l, unsigned a, int para_x, int para_y, int para_l,
                     int para_a, bool suave)
{
    float rx = suave ? escala_recuo(l, para_l) : 0, ry = suave ? escala_recuo(a, para_a) : 0;
    Tex3DS_SubTexture parte = {
        .width = l, .height = a,
        .left = (x + rx) / tex->width, .top = 1.0f - (y + ry) / tex->height,
        .right = (x + l - rx) / tex->width, .bottom = 1.0f - (y + a - ry) / tex->height,
    };
    C2D_Image img = { tex, &parte };
    C2D_DrawImageAt(img, para_x, para_y, 0.5f, NULL, (float)para_l / l, (float)para_a / a);
}

// Quanto as linhas escuras do CRT tiram do brilho.
static float escurecer(void)
{
    switch (opcoes.valor[OPCAO_FILTRO]) {
    case FILTRO_CRT_FRACA: return 0.25f;
    case FILTRO_CRT_MEDIA: return 0.45f;
    case FILTRO_CRT_FORTE: return 0.70f;
    default:               return 0;
    }
}

// Manda a imagem nova do núcleo para a textura.
static void enviar(void)
{
    // O formato é o mesmo (RGB565). A GPU só rearruma as linhas nos blocos da textura.
    // O núcleo pode começar o próximo quadro com a GPU ainda lendo `direta`: ela lê a imagem
    // inteira em menos tempo do que ele leva para chegar à primeira linha visível.
    const uint16_t *origem = direta ? direta : buffers[atual];
    unsigned linha = direta ? direta_l : buf_l, linhas = (jogo_y + jogo_a + 7) & ~7u;
    if (opcoes.valor[OPCAO_BORDA] == BORDA_JOGO)
        borda_quadro(&borda, origem + jogo_y * linha + jogo_x, jogo_l, jogo_a, linha);
    GSPGPU_FlushDataCache(origem, linha * linhas * sizeof(uint16_t));
    C3D_SyncDisplayTransfer((u32 *)origem, GX_BUFFER_DIM(linha, linhas),
                            (u32 *)textura.data, GX_BUFFER_DIM(tex_l, linhas),
                            GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(1) |
                            CORTAR_LINHA(linha != tex_l) |
                            GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565) |
                            GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) |
                            GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    if (!direta)
        atual ^= 1;
    imagem_nova = false;
}

void video_desenhar_jogo(void)
{
    bool mostrar = jogo_l && tex_l && sistema;
    bool ampliar = false;
    if (mostrar) {
        if (imagem_nova)
            enviar();
        bool mudou = escala_l != jogo_l || escala_a != jogo_a;
        if (mudou) {
            escala = escala_calcular(sistema, jogo_l, jogo_a, opcoes.valor[OPCAO_FILTRO], opcoes.valor[OPCAO_PROPORCAO]);
            escala_l = jogo_l;
            escala_a = jogo_a;
        }
        if (escala.repetir_x > 1 || escala.repetir_y > 1) {
            criar_ampliada();
            ampliar = alvo_ampliada != NULL;
        }
        GPU_TEXTURE_FILTER_PARAM filtro = escala.suave && !ampliar ? GPU_LINEAR : GPU_NEAREST;
        C3D_TexSetFilter(&textura, filtro, filtro);
        if (ampliar) {
            if (mudou)
                C2D_TargetClear(alvo_ampliada, C2D_Color32(0, 0, 0, 0xFF));
            C2D_SceneBegin(alvo_ampliada);
            desenhar(&textura, jogo_x, jogo_y, jogo_l, jogo_a, 0, 0, jogo_l * escala.repetir_x,
                     jogo_a * escala.repetir_y, false);
        }
    }

    bool cor = mostrar && opcoes.valor[OPCAO_BORDA] == BORDA_JOGO;
    C2D_TargetClear(video_cima, cor ? C2D_Color32(borda.cor[0] >> 8, borda.cor[1] >> 8, borda.cor[2] >> 8, 0xFF)
                                    : C2D_Color32(0, 0, 0, 0xFF));
    C2D_SceneBegin(video_cima);
    if (!mostrar)
        return;
    // Posição inteira: com meia posição, a imagem perderia uma coluna ou linha.
    if (ampliar)
        desenhar(&ampliada, 0, 0, jogo_l * escala.repetir_x, jogo_a * escala.repetir_y, escala.x, escala.y,
                 escala.largura, escala.altura, true);
    else
        desenhar(&textura, jogo_x, jogo_y, jogo_l, jogo_a, escala.x, escala.y, escala.largura, escala.altura,
                 escala.suave);
    if (escurecer() > 0)
        crt_linhas(escala.x, escala.y, escala.largura, escala.altura, escurecer());
}
