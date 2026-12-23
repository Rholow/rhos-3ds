#include "states.h"
#include "miniatura.h"
#include "nucleo.h"
#include "ajustes.h"
#include "registro.h"
#include "tela.h"
#include "video.h"

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define TEXTURA 128                // potência de 2 em que cabe a miniatura
#define CARTAO_L 152
#define CARTAO_A 80

static const char *rom_atual;
static const Sistema *sistema;
static int atual = 1;              // de 1 a ESPACOS

static struct {
    EstadoResultado situacao;
    char data[24];
    C3D_Tex textura;
    bool com_textura;
    unsigned largura, altura;
} espacos[ESPACOS];

static bool caminho(char *arquivo, int espaco)
{
    return estado_arquivo(arquivo, AJUSTE_ARQUIVO_MAX, PASTA_EMU, NUCLEO.id, rom_atual, espaco);
}

void states_jogo(const char *rom, const Sistema *s)
{
    rom_atual = rom;
    sistema = s;
    atual = 1;
    int64_t maior = 0;
    EstadoDono dono = nucleo_estado_dono();
    for (int i = 1; i <= ESPACOS; i++) {
        char arquivo[AJUSTE_ARQUIVO_MAX];
        int64_t hora;
        if (caminho(arquivo, i) && estado_ver(arquivo, &dono, &hora, NULL) == ESTADO_OK && hora > maior) {
            maior = hora;
            atual = i;
        }
    }
}

static bool informar(EstadoResultado r, const char *feito, char *recado, size_t tamanho)
{
    if (r == ESTADO_OK)
        snprintf(recado, tamanho, "%s %d.", feito, atual);
    else
        snprintf(recado, tamanho, "%s", estado_mensagem(r));
    registrar("%sstate, espaço %d: %s", r == ESTADO_OK || r == ESTADO_VAZIO ? "" : "ERRO: ", atual, recado);
    return r == ESTADO_OK;
}

bool states_salvar(char *recado, size_t tamanho)
{
    static Miniatura mini;
    unsigned l = 0, a = 0, linha = 0;
    const uint16_t *imagem = video_imagem(&l, &a, &linha);
    miniatura_fazer(&mini, sistema, imagem, l, a, linha);
    char arquivo[AJUSTE_ARQUIVO_MAX];
    EstadoResultado r = caminho(arquivo, atual) ? nucleo_estado_salvar(arquivo, time(NULL), &mini) : ESTADO_NAO_GRAVOU;
    return informar(r, "State salvo no espaço", recado, tamanho);
}

bool states_carregar(char *recado, size_t tamanho)
{
    char arquivo[AJUSTE_ARQUIVO_MAX];
    EstadoResultado r = caminho(arquivo, atual) ? nucleo_estado_carregar(arquivo) : ESTADO_VAZIO;
    return informar(r, "State carregado do espaço", recado, tamanho);
}

// --- Tela ---

// A textura da GPU é dividida em blocos de 8x8, com os pontos de cada bloco em zigue-zague.
static void para_textura(C3D_Tex *t, const Miniatura *m)
{
    uint16_t *destino = t->data;
    memset(destino, 0, t->size);
    for (unsigned y = 0; y < m->altura; y++)
        for (unsigned x = 0; x < m->largura; x++) {
            unsigned z = 0;
            for (unsigned b = 0; b < 3; b++)
                z |= (x >> b & 1) << (2 * b) | (y >> b & 1) << (2 * b + 1);
            destino[(y / 8 * (TEXTURA / 8) + x / 8) * 64 + z] = m->pontos[y * m->largura + x];
        }
    C3D_TexFlush(t);
}

static void ler_espaco(int i)
{
    static Miniatura mini;
    char arquivo[AJUSTE_ARQUIVO_MAX];
    int64_t hora = 0;
    EstadoDono dono = nucleo_estado_dono();
    espacos[i].largura = 0;
    espacos[i].data[0] = '\0';
    espacos[i].situacao = caminho(arquivo, i + 1) ? estado_ver(arquivo, &dono, &hora, &mini) : ESTADO_VAZIO;
    if (espacos[i].situacao != ESTADO_OK)
        return;
    time_t t = (time_t)hora;
    strftime(espacos[i].data, sizeof espacos[i].data, "%d/%m\n%H:%M", gmtime(&t));   // o relógio do 3DS já é o local
    if (!espacos[i].com_textura)
        espacos[i].com_textura = C3D_TexInit(&espacos[i].textura, TEXTURA, TEXTURA, GPU_RGB565);
    if (!espacos[i].com_textura)
        return;
    para_textura(&espacos[i].textura, &mini);
    espacos[i].largura = mini.largura;
    espacos[i].altura = mini.altura;
}

static TelaArea cartao(int i) { return (TelaArea){ 4 + i % 2 * (CARTAO_L + 8), 4 + i / 2 * (CARTAO_A + 4), CARTAO_L, CARTAO_A }; }
static TelaArea botao(int i) { return (TelaArea){ 4 + i * 105, 200, 101, 36 }; }

static void desenhar(const char *recado, bool confirmar)
{
    tela_pausa_comecar();
    for (int i = 0; i < ESPACOS; i++) {
        TelaArea a = cartao(i);
        tela_area(a, i + 1 == atual ? COR_FAIXA : C2D_Color32(0x26, 0x2A, 0x38, 0xFF));
        char numero[4];
        snprintf(numero, sizeof numero, "%d", i + 1);
        tela_texto(a.x + 106, a.y + 4, 0.7f, COR_CLARO, numero);
        if (espacos[i].largura) {
            Tex3DS_SubTexture parte = {
                .width = espacos[i].largura, .height = espacos[i].altura, .left = 0, .top = 1,
                .right = (float)espacos[i].largura / TEXTURA, .bottom = 1 - (float)espacos[i].altura / TEXTURA,
            };
            C2D_DrawImageAt((C2D_Image){ &espacos[i].textura, &parte }, a.x + 4 + (MINI_L - espacos[i].largura) / 2,
                            a.y + 4 + (MINI_A - espacos[i].altura) / 2, 0.5f, NULL, 1, 1);
        }
        if (espacos[i].situacao == ESTADO_OK)
            tela_texto(a.x + 106, a.y + 34, 0.45f, COR_CLARO, espacos[i].data);
        else
            tela_texto(a.x + 10, a.y + 32, 0.5f, COR_APAGADO,
                       espacos[i].situacao == ESTADO_VAZIO ? "Vazio" : "Não serve");
    }
    tela_texto(8, 176, 0.5f, COR_ALERTA, recado);
    const char *const NOMES[3] = { confirmar ? "A: substituir?" : "A: salvar", "X: carregar", "B: voltar" };
    for (int i = 0; i < 3; i++) {
        TelaArea a = botao(i);
        tela_area(a, i == 0 && confirmar ? COR_ACESO : COR_FAIXA);
        tela_texto(a.x + 8, a.y + 10, 0.5f, COR_CLARO, NOMES[i]);
    }
    C3D_FrameEnd(0);
}

void states_tela(void)
{
    char recado[96] = "";
    bool confirmar = false;        // salvar por cima pede um segundo toque
    for (int i = 0; i < ESPACOS; i++)
        ler_espaco(i);
    desenhar(recado, false);
    hidScanInput();                // o botão que abriu a tela não vale aqui

    while (aptMainLoop()) {
        hidScanInput();
        u32 apertou = hidKeysDown();
        int antes = atual;
        if (apertou & (KEY_LEFT | KEY_RIGHT))
            atual = ((atual - 1) ^ 1) + 1;
        if (apertou & (KEY_UP | KEY_DOWN))
            atual = ((atual - 1) ^ 2) + 1;
        for (int i = 0; i < ESPACOS; i++)
            if (tela_na_area(cartao(i)))
                atual = i + 1;
        if (atual != antes) {
            confirmar = false;
            snprintf(recado, sizeof recado, "%s",
                     espacos[atual - 1].situacao == ESTADO_VAZIO ? "" : estado_mensagem(espacos[atual - 1].situacao));
        }

        if ((apertou & KEY_B) || tela_na_area(botao(2)))
            break;
        if ((apertou & KEY_X) || tela_na_area(botao(1))) {
            if (states_carregar(recado, sizeof recado))
                break;
            confirmar = false;
        } else if ((apertou & KEY_A) || tela_na_area(botao(0))) {
            if (espacos[atual - 1].situacao != ESTADO_VAZIO && !confirmar) {
                confirmar = true;
                snprintf(recado, sizeof recado, "O espaço %d já tem um state.", atual);
            } else {
                desenhar("Salvando...", false);
                states_salvar(recado, sizeof recado);
                // Espera a GPU: a miniatura vai mudar na textura que ela pode estar lendo.
                C3D_FrameBegin(0);
                ler_espaco(atual - 1);
                C3D_FrameEnd(0);
                confirmar = false;
            }
        }
        desenhar(recado, confirmar);
    }

    C3D_FrameBegin(0);             // idem, antes de soltar as texturas
    C3D_FrameEnd(0);
    C3D_FrameBegin(0);
    C3D_FrameEnd(0);
    for (int i = 0; i < ESPACOS; i++)
        if (espacos[i].com_textura) {
            C3D_TexDelete(&espacos[i].textura);
            espacos[i].com_textura = false;
        }
}
