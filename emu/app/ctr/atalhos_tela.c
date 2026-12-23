#include "atalhos_tela.h"
#include "ajustes.h"
#include "console.h"
#include "registro.h"
#include "tela.h"

#include <3ds.h>
#include <stdio.h>

#define MESMO(a, b) _Static_assert((uint32_t)(a) == (uint32_t)(b), #a)
MESMO(BT_A, KEY_A);
MESMO(BT_B, KEY_B);
MESMO(BT_X, KEY_X);
MESMO(BT_Y, KEY_Y);
MESMO(BT_L, KEY_L);
MESMO(BT_R, KEY_R);
MESMO(BT_ZL, KEY_ZL);
MESMO(BT_ZR, KEY_ZR);
MESMO(BT_START, KEY_START);
MESMO(BT_SELECT, KEY_SELECT);
MESMO(BT_CIMA, KEY_DUP);
MESMO(BT_BAIXO, KEY_DDOWN);
MESMO(BT_ESQUERDA, KEY_DLEFT);
MESMO(BT_DIREITA, KEY_DRIGHT);
MESMO(BT_C_CIMA, KEY_CSTICK_UP);
MESMO(BT_C_BAIXO, KEY_CSTICK_DOWN);
MESMO(BT_C_ESQUERDA, KEY_CSTICK_LEFT);
MESMO(BT_C_DIREITA, KEY_CSTICK_RIGHT);

#define ESPERA 180                 // quadros sem apertar nada até desistir

static TelaArea linha(int i) { return (TelaArea){ 4, 28 + i * 25, 312, 23 }; }
static TelaArea botao(int i) { return (TelaArea){ 4 + i * 105, 200, 101, 36 }; }

static void desenhar(const Atalhos *a, const Sistema *s, int escolhido, bool ouvindo, uint32_t ouvidos, const char *recado)
{
    char texto[96];
    tela_pausa_comecar();
    snprintf(texto, sizeof texto, "Atalhos: valem para todo jogo de %s", s->nome);
    tela_texto_curto(8, 6, 0.5f, COR_CLARO, 304, texto);
    for (int i = 0; i < ATALHOS; i++) {
        TelaArea l = linha(i);
        bool este = i == escolhido;
        if (este)
            tela_area(l, ouvindo ? COR_ACESO : COR_FAIXA);
        tela_texto(l.x + 6, l.y + 3, 0.5f, este ? COR_CLARO : COR_APAGADO, atalho_nome(i));
        if (este && ouvindo && !ouvidos)
            snprintf(texto, sizeof texto, "aperte os botões...");
        else
            atalho_escrever(texto, sizeof texto, este && ouvindo ? ouvidos : a->botoes[i], " + ");
        tela_texto_curto(l.x + 134, l.y + 3, 0.5f, este ? COR_CLARO : COR_APAGADO, 172, texto);
    }
    tela_texto_curto(8, 181, 0.45f, COR_ALERTA, 304, recado);
    static const char *const NOMES[3] = { "A: trocar", "Y: nenhum", "B: voltar" };
    for (int i = 0; i < 3 && !ouvindo; i++) {
        TelaArea b = botao(i);
        tela_area(b, COR_FAIXA);
        tela_texto(b.x + 8, b.y + 10, 0.5f, COR_CLARO, NOMES[i]);
    }
    C3D_FrameEnd(0);
}

// Junta os botões apertados até todos serem soltos. 0: desistiu, ou o programa está fechando.
static uint32_t ouvir(const Atalhos *a, const Sistema *s, int escolhido)
{
    uint32_t ouvidos = 0;
    int espera = ESPERA;
    bool soltou = false;           // o A que começou a troca não conta
    while (aptMainLoop() && espera--) {
        hidScanInput();
        uint32_t teclas = hidKeysHeld() & BT_TODOS;
        soltou = soltou || !teclas;
        if (soltou) {
            ouvidos |= teclas;
            if (ouvidos && !teclas)
                return ouvidos;
            if (ouvidos)
                espera = ESPERA;
        }
        desenhar(a, s, escolhido, true, ouvidos, "Um botão ou vários juntos. Solte para gravar.");
    }
    return 0;
}

void atalhos_tela(Atalhos *a, const char *config, const Sistema *s, uint32_t do_jogo)
{
    int escolhido = 0;
    const char *recado = "";
    hidScanInput();                // o botão que abriu a tela não vale aqui
    while (aptMainLoop()) {
        hidScanInput();
        u32 apertou = hidKeysDown(), repetiu = hidKeysDownRepeat();
        if (repetiu & KEY_DOWN)
            escolhido = (escolhido + 1) % ATALHOS;
        if (repetiu & KEY_UP)
            escolhido = (escolhido + ATALHOS - 1) % ATALHOS;
        bool trocar = (apertou & KEY_A) || tela_na_area(botao(0)), nenhum = (apertou & KEY_Y) || tela_na_area(botao(1));
        for (int i = 0; i < ATALHOS; i++)
            if (tela_na_area(linha(i))) {
                trocar = i == escolhido;   // tocar na linha já escolhida também troca
                escolhido = i;
            }
        if ((apertou & KEY_B) || tela_na_area(botao(2)))
            break;
        if (nenhum && escolhido == ATALHO_FECHAR) {
            nenhum = false;
            recado = "Este precisa de um atalho: é ele que fecha o jogo.";
        }
        uint32_t botoes = trocar ? ouvir(a, s, escolhido) : 0;
        if (botoes || nenhum) {
            char chave[48], valor[AJUSTE_VALOR_MAX];
            a->botoes[escolhido] = botoes;
            snprintf(chave, sizeof chave, "%s_%s", atalho_chave(escolhido), s->id);
            atalho_escrever(valor, sizeof valor, botoes, "+");
            bool ok = ajuste_gravar(config, chave, valor);
            registrar("%s%s: %s", ok ? "" : "ERRO: não gravei ", chave, valor);
            recado = !ok ? "Não gravou. Confira o espaço no microSD."
                   : atalho_conflita(botoes, do_jogo) ? "Gravado, mas o jogo usa este botão e fica sem ele."
                   : "Gravado.";
        }
        desenhar(a, s, escolhido, false, 0, recado);
    }
    a->ativos = a->presos = 0;
}
