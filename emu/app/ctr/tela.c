#include "tela.h"
#include "caminhos.h"
#include "video.h"

#include <3ds.h>
#include <stdio.h>
#include <string.h>

#define FUNDO     C2D_Color32(0x16, 0x18, 0x22, 0xFF)
#define FAIXA     C2D_Color32(0x2E, 0x5A, 0x88, 0xFF)
#define CLARO     C2D_Color32(0xF2, 0xF4, 0xF8, 0xFF)
#define APAGADO   C2D_Color32(0x9A, 0xA4, 0xB4, 0xFF)
#define ALERTA    C2D_Color32(0xFF, 0xC8, 0x57, 0xFF)
#define LARGURA_BAIXO 320.0f
#define LINHAS    9
#define LINHA_A   20.0f
// Botões de toque durante o jogo
#define BOTAO_X   8
#define BOTAO_Y   112
#define BOTAO_L   148
#define BOTAO_A   40
#define ENTRE_X   8
#define ENTRE_Y   4

static C2D_TextBuf textos;
static const char *titulo;
static bool mudou;

bool tela_iniciar(const char *nome)
{
    titulo = nome;
    textos = C2D_TextBufNew(4096);
    hidSetRepeatParameters(20, 5);
    return textos != NULL;
}

void tela_encerrar(void)
{
    if (textos)
        C2D_TextBufDelete(textos);
}

static void escrever(float x, float y, float tamanho, u32 cor, float largura, const char *texto)
{
    C2D_Text t;
    C2D_TextParse(&t, textos, texto);
    C2D_TextOptimize(&t);
    u32 opcoes = C2D_WithColor | (largura > 0 ? C2D_WordWrap : 0);
    C2D_DrawText(&t, opcoes, x, y, 0.5f, tamanho, tamanho, cor, largura);
}

// Corta no meio até caber na largura: as letras da fonte do sistema variam de tamanho.
static void escrever_nome(float x, float y, float tamanho, u32 cor, float largura, const char *nome)
{
    char curto[CAMINHO_MAX + 8];
    for (size_t max = 60; max >= 8; max -= 2) {
        caminho_encurtar(curto, sizeof curto, nome, max);
        C2D_Text t;
        float l = 0;
        C2D_TextParse(&t, textos, curto);
        C2D_TextGetDimensions(&t, tamanho, tamanho, &l, NULL);
        if (l <= largura)
            break;
    }
    escrever(x, y, tamanho, cor, 0, curto);
}

static void comecar(void)
{
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TextBufClear(textos);
    C2D_TargetClear(video_cima, FUNDO);
    C2D_SceneBegin(video_cima);
    escrever(24, 20, strlen(titulo) > 24 ? 0.7f : 0.9f, CLARO, 0, titulo);
    escrever(24, 48, 0.5f, APAGADO, 0, "versão " APP_VERSAO);
}

static void parte_de_baixo(void)
{
    C2D_TargetClear(video_baixo, FUNDO);
    C2D_SceneBegin(video_baixo);
}

int tela_lista(const char *assunto, const char *const *itens, int total, int selecionado, const char *vazio,
               bool volta)
{
    char texto[512];
    if (selecionado < 0 || selecionado >= total)
        selecionado = 0;
    const char *sair = volta ? "B: voltar\nSTART: sair" : "START: sair";

    while (aptMainLoop()) {
        hidScanInput();
        u32 apertou = hidKeysDown(), repetiu = hidKeysDownRepeat();
        if (apertou & KEY_START)
            return TELA_SAIR;
        if (volta && (apertou & KEY_B))
            return TELA_VOLTAR;
        if (total) {
            if (apertou & KEY_A)
                return selecionado;
            // Nas pontas, dá a volta só com um toque novo, não com o botão segurado.
            if ((repetiu & KEY_DOWN) && (selecionado < total - 1 || (apertou & KEY_DOWN)))
                selecionado = (selecionado + 1) % total;
            if ((repetiu & KEY_UP) && (selecionado > 0 || (apertou & KEY_UP)))
                selecionado = (selecionado + total - 1) % total;
            if (repetiu & (KEY_RIGHT | KEY_R))
                selecionado = selecionado + LINHAS < total ? selecionado + LINHAS : total - 1;
            if (repetiu & (KEY_LEFT | KEY_L))
                selecionado = selecionado > LINHAS ? selecionado - LINHAS : 0;
        }

        comecar();
        if (total)
            snprintf(texto, sizeof texto, "%s: %d de %d\n\nA: abrir\nDirecional: escolher%s\n%s", assunto,
                     selecionado + 1, total, total > LINHAS ? "\nL e R: pular página" : "", sair);
        else
            snprintf(texto, sizeof texto, "%s\n\n%s", vazio, sair);
        escrever(24, 84, 0.6f, CLARO, 352, texto);

        parte_de_baixo();
        int primeiro = selecionado - selecionado % LINHAS;
        for (int i = 0; i < LINHAS && primeiro + i < total; i++) {
            float y = 14 + i * (LINHA_A + 4);
            bool este = primeiro + i == selecionado;
            if (este)
                C2D_DrawRectSolid(8, y - 2, 0.4f, LARGURA_BAIXO - 16, LINHA_A + 3, FAIXA);
            escrever_nome(16, y, 0.55f, este ? CLARO : APAGADO, LARGURA_BAIXO - 32, itens[primeiro + i]);
        }
        C3D_FrameEnd(0);
    }
    return TELA_SAIR;
}

TelaResposta tela_aviso(const char *mensagem, const char *detalhe)
{
    while (aptMainLoop()) {
        hidScanInput();
        u32 apertou = hidKeysDown();
        if (apertou & KEY_A)
            return TELA_ESCOLHER;
        if (apertou & (KEY_B | KEY_START))
            return TELA_SAIR;
        comecar();
        escrever(24, 92, 0.65f, ALERTA, 352, mensagem);
        if (detalhe)
            escrever_nome(24, 180, 0.5f, APAGADO, 352, detalhe);
        parte_de_baixo();
        escrever(24, 90, 0.65f, CLARO, 0, "A: escolher outro jogo\n\nB: voltar ao HOME Menu");
        C3D_FrameEnd(0);
    }
    return TELA_SAIR;
}

TelaResposta tela_continuar(const char *mensagem, const char *detalhe, bool no_voltar)
{
    static const char *const ITENS[] = { "Continuar", "Voltar" };
    int escolhido = no_voltar;
    hidScanInput();                // o A que abriu o jogo não responde a pergunta
    while (aptMainLoop()) {
        hidScanInput();
        u32 apertou = hidKeysDown();
        if (apertou & KEY_B)
            return TELA_VOLTAR;
        if (apertou & KEY_A)
            return escolhido ? TELA_VOLTAR : TELA_ESCOLHER;
        if (apertou & (KEY_UP | KEY_DOWN))
            escolhido = !escolhido;
        comecar();
        escrever(24, 92, 0.65f, ALERTA, 352, mensagem);
        escrever_nome(24, 124, 0.5f, APAGADO, 352, detalhe);
        escrever(24, 172, 0.5f, APAGADO, 352, "Continuar não pergunta de novo para este jogo.");
        parte_de_baixo();
        for (int i = 0; i < 2; i++) {
            float y = 82 + i * 36;
            if (i == escolhido)
                C2D_DrawRectSolid(60, y - 5, 0.4f, LARGURA_BAIXO - 120, 30, FAIXA);
            escrever(76, y, 0.65f, i == escolhido ? CLARO : APAGADO, 0, ITENS[i]);
        }
        escrever(20, 206, 0.5f, APAGADO, 0, "Direcional: escolher    A: confirmar    B: voltar");
        C3D_FrameEnd(0);
    }
    return TELA_SAIR;
}

void tela_jogo_mudou(void) { mudou = true; }

static void canto_do_botao(int i, int *x, int *y)
{
    *x = BOTAO_X + i % 2 * (BOTAO_L + ENTRE_X);
    *y = BOTAO_Y + i / 2 * (BOTAO_A + ENTRE_Y);
}

int tela_jogo_tocou(int total)
{
    if (!(hidKeysDown() & KEY_TOUCH))
        return -1;
    touchPosition t;
    hidTouchRead(&t);
    for (int i = 0; i < total; i++) {
        int x, y;
        canto_do_botao(i, &x, &y);
        if (t.px >= x && t.px < x + BOTAO_L && t.py >= y && t.py < y + BOTAO_A)
            return i;
    }
    return -1;
}

void tela_jogo_desenhar(const char *jogo, const char *ajuda, const TelaBotao *botoes, int total, const char *aviso)
{
    if (!mudou)
        return;
    mudou = false;
    C2D_TextBufClear(textos);
    parte_de_baixo();
    escrever_nome(12, 4, 0.55f, CLARO, LARGURA_BAIXO - 24, jogo);
    escrever(12, 25, 0.5f, APAGADO, 0, ajuda);
    escrever(12, 90, 0.5f, CLARO, 0, "L + R + START: fechar o jogo");
    int y = BOTAO_Y;
    for (int i = 0; i < total; i++) {
        int x;
        canto_do_botao(i, &x, &y);
        C2D_DrawRectSolid(x, y, 0.4f, BOTAO_L, BOTAO_A, FAIXA);
        escrever(x + 8, y + 3, 0.45f, CLARO, 0, botoes[i].nome);
        escrever(x + 8, y + 17, 0.6f, CLARO, 0, botoes[i].valor);
    }
    if (aviso && aviso[0])
        escrever(12, y + BOTAO_A + 3, 0.42f, ALERTA, LARGURA_BAIXO - 24, aviso);
}
