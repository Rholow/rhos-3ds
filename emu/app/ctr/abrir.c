#include "abrir.h"
#include "registro.h"
#include "sistemas.h"

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define ARGUMENTOS_TAMANHO 0x400   // o carregador sempre copia este tanto

// --- .3dsx: porta "hb:ldr" do Luma3DS ---

static Result comando_hbldr(Handle porta, u32 comando, const void *dados, u32 tamanho, u32 indice)
{
    u32 *cmd = getThreadCommandBuffer();
    cmd[0] = IPC_MakeHeader(comando, 0, 2);
    cmd[1] = IPC_Desc_StaticBuffer(tamanho, indice);
    cmd[2] = (u32)dados;
    Result r = svcSendSyncRequest(porta);
    return R_SUCCEEDED(r) ? (Result)cmd[1] : r;
}

static bool acrescentar(char *bloco, size_t *usado, const char *texto)
{
    size_t n = strlen(texto) + 1;
    if (*usado + n > ARGUMENTOS_TAMANHO)
        return false;
    memcpy(bloco + *usado, texto, n);
    *usado += n;
    return true;
}

static bool saltar_3dsx(const char *programa, const Pedido *p)
{
    static union { u32 total; char texto[ARGUMENTOS_TAMANHO]; } args;
    static char caminho[96];
    snprintf(caminho, sizeof caminho, "sdmc:/3ds/%s/%s.3dsx", programa, programa);
    if (access(caminho, F_OK) != 0)
        return false;

    memset(&args, 0, sizeof args);
    size_t usado = sizeof args.total;
    args.total = 1;
    acrescentar(args.texto, &usado, caminho);
    if (p) {
        char sistema[32], origem[32];
        snprintf(sistema, sizeof sistema, "--sistema=%s", p->sistema);
        snprintf(origem, sizeof origem, "--origem=%s", p->origem);
        args.total = 4;
        if (!acrescentar(args.texto, &usado, p->rom) || !acrescentar(args.texto, &usado, sistema) ||
            !acrescentar(args.texto, &usado, origem))
            return false;
    }

    Handle porta;
    if (R_FAILED(svcConnectToPort(&porta, "hb:ldr")))
        return false;
    const char *alvo = caminho + strlen("sdmc:");
    Result r = comando_hbldr(porta, 2, alvo, strlen(alvo) + 1, 0);
    if (R_SUCCEEDED(r))
        r = comando_hbldr(porta, 3, &args, sizeof args, 1);
    svcCloseHandle(porta);
    if (R_FAILED(r))
        registrar("ERRO: o Homebrew Launcher recusou a troca (%08lX)", r);
    return R_SUCCEEDED(r);
}

// --- .cia: salto do sistema ---

static bool instalado(u64 titulo)
{
    if (R_FAILED(amInit()))
        return true;               // sem como conferir, tenta
    AM_TitleInfo info;
    Result r = AM_GetTitleInfo(MEDIATYPE_SD, 1, &titulo, &info);
    amExit();
    return R_SUCCEEDED(r);
}

static bool saltar(const char *nucleo, const Pedido *p)
{
    char programa[32];
    snprintf(programa, sizeof programa, "rh-emu%s%s", nucleo[0] ? "-" : "", nucleo);
    bool ok;
    if (envIsHomebrew()) {
        ok = saltar_3dsx(programa, p);
    } else {
        u64 titulo = TITLE_ID(nucleo_unique_id(nucleo));
        ok = instalado(titulo);
        if (ok)
            aptSetChainloader(titulo, MEDIATYPE_SD);
    }
    registrar(ok ? "abrindo %s" : "ERRO: %s não está instalado", programa);
    return ok;
}

bool abrir_nucleo(const char *nucleo, Pedido *p, const char **erro)
{
    p->criado = osGetTime();
    if (!envIsHomebrew() && !pedido_gravar(PASTA_EMU "/pedido.txt", p)) {
        *erro = "Não consegui gravar no microSD. Confira se há espaço livre.";
        return false;
    }
    if (saltar(nucleo, p))
        return true;
    remove(PASTA_EMU "/pedido.txt");
    *erro = envIsHomebrew() ? "Falta o emulador deste sistema. Copie de novo a pasta 3ds do pacote."
                            : "Emulador não instalado. Instale os arquivos da pasta cias.";
    return false;
}

bool abrir_menu(void) { return saltar("", NULL); }
