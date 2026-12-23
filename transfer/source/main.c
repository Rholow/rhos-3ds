#include <3ds.h>
#include <stdlib.h>
#include <string.h>

#include "log.h"
#include "rede.h"
#include "tela.h"

#define QUADROS_REDESENHO 30 // meio segundo

// Registrada com atexit: roda em qualquer saída do programa, normal ou por erro.
static void encerrar(void)
{
    rede_encerrar();
    // Se a tampa estiver fechada, o console dorme aqui: por isso a rede fecha antes.
    aptSetSleepAllowed(true);
    tela_encerrar();
    log_escrever("3ds-transfer fechado");
}

static bool mudou(const RedeSituacao *a, const RedeSituacao *b)
{
    return a->estado != b->estado || a->motivo != b->motivo || strcmp(a->endereco, b->endereco) != 0 ||
           a->ftp != b->ftp || a->ftp_falhou != b->ftp_falhou || strcmp(a->ftp_endereco, b->ftp_endereco) != 0;
}

int main(void)
{
    // Sem resposta do sistema, trata como Old, que é o piso de desempenho.
    bool novo = false;
    if (R_FAILED(APT_CheckNew3DS(&novo)))
        novo = false;
    if (novo)
        osSetSpeedupEnable(true);

    bool log_ok = log_iniciar(APP_VERSAO, novo ? "New 3DS" : "Old 3DS");
    atexit(encerrar);

    if (!tela_iniciar()) {
        log_escrever("A tela não abriu: falta memória");
        return 1;
    }
    aptSetSleepAllowed(false);
    rede_iniciar(novo);

    // A tela só é desenhada quando algo muda ou a cada meio segundo:
    // o processador do Old 3DS fica livre para a rede.
    RedeSituacao mostrada = {0};
    int quadros = QUADROS_REDESENHO;
    while (aptMainLoop()) {
        hidScanInput();
        u32 teclas = hidKeysDown();
        if (teclas & KEY_START)
            break;

        if (teclas & KEY_X)
            rede_alternar_ftp();
        RedeSituacao atual = rede_situacao();
        if ((teclas & KEY_B) && atual.estado == REDE_RECEBENDO)
            rede_cancelar();
        if (++quadros >= QUADROS_REDESENHO || mudou(&atual, &mostrada)) {
            tela_desenhar(&atual, novo, log_ok);
            mostrada = atual;
            quadros = 0;
        }
        gspWaitForVBlank();
    }
    return 0;
}
