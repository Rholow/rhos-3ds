#include "tela.h"
#include "sistemas.h"
#include "texto.h"

#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <string.h>

#define LARGURA_CIMA  400
#define LARGURA_BAIXO 320
#define MARGEM        12
#define LINHA_TOPO    31
#define LINHA_ALTURA  17

// O mesmo que C2D_Color32, mas aceito numa tabela constante.
#define COR(r, g, b) (0xFF000000u | (b) << 16 | (g) << 8 | (r))
#define COR_FUNDO    COR(0x16, 0x1B, 0x26)
#define COR_FAIXA    COR(0x20, 0x28, 0x38)
#define COR_TEXTO    COR(0xFF, 0xFF, 0xFF)
#define COR_APAGADO  COR(0xA6, 0xB0, 0xC3)
#define COR_AMARELO  COR(0xFF, 0xC8, 0x57)
#define COR_VERDE    COR(0x5B, 0xD6, 0x8A)
#define COR_AZUL     COR(0x5A, 0xB4, 0xFF)

static C3D_RenderTarget *s_cima, *s_baixo;
static C2D_TextBuf s_letras;
static bool s_gfx, s_c3d, s_c2d;

bool tela_iniciar(void)
{
    gfxInitDefault();
    s_gfx = true;
    s_c3d = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    s_c2d = s_c3d && C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    if (!s_c2d)
        return false;
    C2D_Prepare();
    s_cima = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    s_baixo = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    s_letras = C2D_TextBufNew(2048);
    return s_cima && s_baixo && s_letras;
}

void tela_encerrar(void)
{
    if (s_letras)
        C2D_TextBufDelete(s_letras);
    s_letras = NULL;
    if (s_c2d)
        C2D_Fini();
    if (s_c3d)
        C3D_Fini();
    if (s_gfx)
        gfxExit();
    s_c2d = s_c3d = s_gfx = false;
}

// y é o topo da linha. A letra diminui se não couber em `largura`.
static void escrever(const char *texto, u32 alinhamento, float x, float y, float largura, float escala, u32 cor)
{
    C2D_Text t;
    C2D_TextParse(&t, s_letras, texto);
    C2D_TextOptimize(&t);
    float ocupa;
    C2D_TextGetDimensions(&t, escala, escala, &ocupa, NULL);
    float horizontal = ocupa > largura ? escala * largura / ocupa : escala;
    C2D_DrawText(&t, alinhamento | C2D_WithColor, x, y, 0, horizontal, escala, cor);
}

static void linha_cima(const char *rotulo, const char *valor, float y, u32 cor)
{
    escrever(rotulo, C2D_AlignLeft, 28, y, 84, 0.55f, COR_APAGADO);
    escrever(valor, C2D_AlignLeft, 116, y, LARGURA_CIMA - 116 - MARGEM, 0.55f, cor);
}

static void desenhar_cima(const Tela *t)
{
    char texto[96];
    C2D_DrawRectSolid(0, 0, 0, LARGURA_CIMA, 6, COR_AZUL);
    escrever("RH Scan", C2D_AlignCenter, LARGURA_CIMA / 2.0f, 22, 300, 1.2f, COR_TEXTO);
    escrever("Versão " APP_VERSAO, C2D_AlignCenter, LARGURA_CIMA / 2.0f, 60, 300, 0.55f, COR_APAGADO);

    const char *familia = t->modelo.novo ? "New 3DS" : "Old 3DS";
    if (t->modelo.nome)
        snprintf(texto, sizeof texto, "%s (este é um %s)", familia, t->modelo.nome);
    else
        snprintf(texto, sizeof texto, "%s", familia);
    linha_cima("Modelo", texto, 96, COR_TEXTO);

    int ligadas = 0;
    for (int i = 0; i < t->config->total; i++)
        ligadas += t->config->pastas[i].ligada;
    snprintf(texto, sizeof texto, ligadas == 1 ? "%d ligada de %d" : "%d ligadas de %d", ligadas, t->config->total);
    linha_cima("Pastas", texto, 118, COR_TEXTO);

    snprintf(texto, sizeof texto, "até %d", t->config->limite);
    linha_cima("Ícones", texto, 140, COR_TEXTO);

    u32 cor = COR_TEXTO;
    switch (t->config_resultado) {
    case CONFIG_LIDA:
        snprintf(texto, sizeof texto, "rhscan.ini");
        if (t->config_avisos) {
            snprintf(texto, sizeof texto, "rhscan.ini com erros (%d): veja o log", t->config_avisos);
            cor = COR_AMARELO;
        }
        break;
    case CONFIG_CRIADA:
        snprintf(texto, sizeof texto, "rhscan.ini criado agora");
        break;
    case CONFIG_NAO_GRAVOU:
        snprintf(texto, sizeof texto, "não gravou o rhscan.ini: vale o padrão");
        cor = COR_AMARELO;
        break;
    case CONFIG_ILEGIVEL:
        snprintf(texto, sizeof texto, "não li o rhscan.ini: vale o padrão");
        cor = COR_AMARELO;
        break;
    }
    linha_cima("Ajustes", texto, 162, cor);
    linha_cima("Log", t->log_ok ? "log.txt" : "não gravou: confira o microSD", 184, t->log_ok ? COR_TEXTO : COR_AMARELO);
    escrever("Os dois ficam em rhos-3ds/scan, no microSD", C2D_AlignCenter, LARGURA_CIMA / 2.0f, 212,
             LARGURA_CIMA - 2 * MARGEM, 0.5f, COR_APAGADO);
}

static void desenhar_baixo(const Tela *t)
{
    const Config *c = t->config;
    escrever("Pastas", C2D_AlignLeft, MARGEM, 6, 200, 0.65f, COR_TEXTO);
    if (c->total > TELA_LINHAS) {
        char texto[48];
        int ultima = t->primeira + TELA_LINHAS;
        snprintf(texto, sizeof texto, "%d a %d de %d", t->primeira + 1, ultima, c->total);
        escrever(texto, C2D_AlignRight, LARGURA_BAIXO - MARGEM, 9, 140, 0.5f, COR_APAGADO);
    }

    for (int i = 0; i < TELA_LINHAS && t->primeira + i < c->total; i++) {
        int n = t->primeira + i;
        const Pasta *p = &c->pastas[n];
        float y = LINHA_TOPO + i * LINHA_ALTURA;
        if (i % 2 == 0)
            C2D_DrawRectSolid(0, y, 0, LARGURA_BAIXO, LINHA_ALTURA, COR_FAIXA);

        const char *estado = !p->ligada ? "desligada" : t->existe[n] ? "ligada" : "não existe";
        u32 cor = !p->ligada ? COR_APAGADO : t->existe[n] ? COR_VERDE : COR_AMARELO;
        char caminho[96];
        texto_encurtar(caminho, sizeof caminho, p->caminho + strlen("sdmc:"), 26);
        escrever(SISTEMAS[p->sistema].nome, C2D_AlignLeft, MARGEM, y + 1, 88, 0.45f,
                 p->ligada ? COR_TEXTO : COR_APAGADO);
        escrever(caminho, C2D_AlignLeft, 106, y + 1, 142, 0.45f, COR_APAGADO);
        escrever(estado, C2D_AlignRight, LARGURA_BAIXO - MARGEM, y + 1, 56, 0.45f, cor);
    }
    escrever(c->total > TELA_LINHAS ? "Cima e baixo: ver mais    START: sair" : "START: sair", C2D_AlignCenter,
             LARGURA_BAIXO / 2.0f, 221, LARGURA_BAIXO - 2 * MARGEM, 0.5f, COR_APAGADO);
}

void tela_desenhar(const Tela *t)
{
    C2D_TextBufClear(s_letras);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(s_cima, COR_FUNDO);
    C2D_SceneBegin(s_cima);
    desenhar_cima(t);
    C2D_TargetClear(s_baixo, COR_FUNDO);
    C2D_SceneBegin(s_baixo);
    desenhar_baixo(t);
    C3D_FrameEnd(0);
}
