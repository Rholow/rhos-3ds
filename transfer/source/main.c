#include <3ds.h>
#include <stdio.h>
#include <string.h>

#include "log.h"
#include "rede.h"

#define COLUNAS_CIMA  50
#define COLUNAS_BAIXO 40

// Escreve o texto centralizado na linha pedida da tela atual.
static void centralizar(int colunas, int linha, const char *texto)
{
    int coluna = (colunas - (int)strlen(texto)) / 2 + 1;
    printf("\x1b[%d;%dH%s", linha, coluna < 1 ? 1 : coluna, texto);
}

int main(void)
{
    gfxInitDefault();

    // Sem resposta do sistema, trata como Old, que é o piso de desempenho.
    bool novo = false;
    if (R_FAILED(APT_CheckNew3DS(&novo)))
        novo = false;
    if (novo)
        osSetSpeedupEnable(true);

    bool log_ok = log_iniciar(APP_VERSAO, novo ? "New 3DS" : "Old 3DS");

    rede_iniciar(novo);

    PrintConsole cima, baixo;
    consoleInit(GFX_TOP, &cima);
    consoleInit(GFX_BOTTOM, &baixo);

    consoleSelect(&cima);
    centralizar(COLUNAS_CIMA, 14, "3ds-transfer");
    centralizar(COLUNAS_CIMA, 16, "v" APP_VERSAO);

    consoleSelect(&baixo);
    centralizar(COLUNAS_BAIXO, 15, "START para sair");
    if (!log_ok)
        centralizar(COLUNAS_BAIXO, 28, "Sem acesso ao log no microSD");

    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START)
            break;
        RedeSituacao rede = rede_situacao();
        consoleSelect(&cima);
        printf("\x1b[18;1H\x1b[2K");
        centralizar(COLUNAS_CIMA, 18, rede.endereco[0] ? rede.endereco : "Ligue o Wi-Fi do 3DS");
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    rede_encerrar();
    log_escrever("3ds-transfer fechado");
    gfxExit();
    return 0;
}
