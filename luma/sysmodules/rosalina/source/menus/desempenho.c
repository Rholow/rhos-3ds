/*
*   Seção Desempenho do menu do RH Luma.
*
*   Textos em CP850, como em menus.c: \xA2 = ó, \xC6 = ã, \x87 = ç
*/

#include <3ds.h>
#include "menus/desempenho.h"
#include "menus.h"
#include "draw.h"
#include "fmt.h"
#include "ifile.h"
#include "utils.h"
#include "plugin.h"
#include "input_redirection.h"
#include "menus/debugger.h"
#include "menus/miscellaneous.h"
#include "gdb/server.h"
#include "rh_config.h"

static char cpuTitulo[49];
static char depuradorTitulo[49];
static char inputTitulo[49];

Menu desempenhoMenu = {
    "Desempenho",
    {
        { cpuTitulo, METHOD, .method = &DesempenhoMenu_AlternarCpu, .visibility = &menuCheckN3ds },
        // Só informa: A não faz nada
        { "Clock fixo em 268 MHz neste modelo", METHOD, .method = NULL, .visibility = &DesempenhoMenu_EhOld3ds },
        { depuradorTitulo, METHOD, .method = &DesempenhoMenu_AlternarDepurador },
        { inputTitulo, METHOD, .method = &DesempenhoMenu_AlternarInputRedirection },
        { "", METHOD, .method = &DesempenhoMenu_AlternarPlugins },
        {},
    }
};

enum { ITEM_PLUGINS = 4 };

u32 rhEscolhas = RH_CFG_PADRAO;
static u32 escolhasNoBoot = RH_CFG_PADRAO;

// Serviço de fundo com chave. Ligar a chave grava a escolha e liga na hora, se houver Wi-Fi. Em todo boot seguinte,
// ele liga sozinho quando o Wi-Fi conectar, uma vez só: se cair depois, não fica tentando de novo
typedef struct Servico {
    const char *nome;
    char *titulo;
    u32 bit;
    bool (*estaLigado)(void);
    Result (*ligar)(void);
    Result (*desligar)(s64 timeout);
    bool pendente;
} Servico;

extern GDBServer gdbServer; // debugger.c

static bool depuradorEstaLigado(void) { return gdbServer.super.running; }
static bool inputEstaLigado(void) { return inputRedirectionEnabled; }

static Servico depurador = {
    "Depurador (GDB)", depuradorTitulo, RH_CFG_DEPURADOR, depuradorEstaLigado, debuggerEnable, debuggerDisable, false
};
static Servico inputRedirection = {
    "InputRedirection", inputTitulo, RH_CFG_INPUTREDIRECTION, inputEstaLigado, InputRedirection_Enable, InputRedirection_Disable, false
};

void Desempenho_Iniciar(void)
{
    s64 out;
    if (R_SUCCEEDED(svcGetSystemInfo(&out, 0x10000, RH_CFG_INFO)))
        rhEscolhas = escolhasNoBoot = (u32)out;

    depurador.pendente = (rhEscolhas & depurador.bit) != 0;
    inputRedirection.pendente = (rhEscolhas & inputRedirection.bit) != 0;
}

bool DesempenhoMenu_EhOld3ds(void)
{
    return !isN3DS;
}

static Result gravarEscolhas(u32 escolhas)
{
    char buf[RH_CFG_TAMANHO];
    size_t n = rhConfigEscrever(buf, escolhas);

    s64 out;
    svcGetSystemInfo(&out, 0x10000, 0x203);
    FS_ArchiveID archiveId = (bool)out ? ARCHIVE_SDMC : ARCHIVE_NAND_RW;

    FS_Archive archive;
    Result res = FSUSER_OpenArchive(&archive, archiveId, fsMakePath(PATH_EMPTY, ""));
    if (R_FAILED(res))
        return res;
    FSUSER_CreateDirectory(archive, fsMakePath(PATH_ASCII, "/luma/" RH_CFG_PASTA), 0); // se já existe, tudo bem
    FSUSER_CloseArchive(archive);

    IFile file = {0};
    u64 total;
    res = IFile_Open(&file, archiveId, fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, "/luma/" RH_CFG_ARQUIVO), FS_OPEN_CREATE | FS_OPEN_WRITE);
    if (R_FAILED(res))
        return res;
    res = IFile_Write(&file, &total, buf, n, FS_WRITE_FLUSH);
    if (R_SUCCEEDED(res))
        res = IFile_SetSize(&file, n);
    IFile_Close(&file);

    return res;
}

// Grava antes de aplicar: se o cartão falhar, nada muda, e o que o menu mostra é sempre o que está gravado
static bool mudarEscolhas(u32 novas)
{
    Result res = gravarEscolhas(novas);
    if (R_SUCCEEDED(res))
    {
        rhEscolhas = novas;
        return true;
    }

    do
    {
        Draw_Lock();
        Draw_DrawString(10, 10, COLOR_TITLE, "Desempenho");
        Draw_DrawFormattedString(10, 30, COLOR_WHITE, "N\xC6o deu para gravar a escolha (0x%08lx).\nNada mudou.\n\nAperte B para voltar.", (u32)res);
        Draw_FlushFramebuffer();
        Draw_Unlock();
    }
    while (!(waitInput() & KEY_B) && !menuShouldExit);

    return false;
}

void DesempenhoMenu_AlternarCpu(void)
{
    u32 cpu = (rhEscolhas & RH_CFG_CPU_MASCARA) == RH_CFG_CPU_FABRICA ? RH_CFG_CPU_MAXIMO : RH_CFG_CPU_FABRICA;

    // Quem usa a escolha é o patch que o loader faz no NS, uma vez por boot. Por isso só vale ao reiniciar
    mudarEscolhas((rhEscolhas & ~RH_CFG_CPU_MASCARA) | cpu);
}

static bool redePronta(void)
{
    if (!isServiceUsable("soc:U") || !isServiceUsable("ndm:u") || (isN3DS && !isServiceUsable("ir:rst")))
        return false;

    // Sem o Wifi__IsConnected: ele não fecha o ac, e a conexão sem fio forçada depende dessa contagem
    u32 wifi = 0, estado = 0;
    if (R_FAILED(acInit()))
        return false;
    bool pronta = R_SUCCEEDED(ACU_GetWifiStatus(&wifi)) && wifi > 0 && R_SUCCEEDED(ACU_GetStatus(&estado)) && estado != 1;
    acExit();
    return pronta;
}

static void ligarPendente(Servico *s)
{
    if (!s->pendente)
        return;
    s->pendente = false;
    if (!s->estaLigado())
        s->ligar(); // se falhar, o menu mostra "Ligado, mas parado agora"
}

// Chamada pela thread do menu a cada 50 ms, com o menu fechado
void Desempenho_LigarServicosPendentes(void)
{
    static u32 espera = 0, vezesPronta = 0;

    if ((!depurador.pendente && !inputRedirection.pendente) || preTerminationRequested || ++espera < 40)
        return;
    espera = 0;

    // Wi-Fi de pé por uns 6 segundos, para não disputar com o começo do sistema
    vezesPronta = redePronta() ? vezesPronta + 1 : 0;
    if (vezesPronta < 3)
        return;
    vezesPronta = 0;

    ligarPendente(&depurador);
    ligarPendente(&inputRedirection);
}

static void alternarServico(Servico *s)
{
    bool escolhido = (rhEscolhas & s->bit) != 0;

    if (escolhido || s->estaLigado())
    {
        if (escolhido && !mudarEscolhas(rhEscolhas & ~s->bit))
            return;
        s->pendente = false;
        s->desligar(5 * 1000 * 1000 * 1000LL);
    }
    else if (mudarEscolhas(rhEscolhas | s->bit))
    {
        s->pendente = true;
        if (redePronta())
        {
            Draw_Lock();
            Draw_DrawFormattedString(10, 10, COLOR_TITLE, "Ligando: %s...", s->nome);
            Draw_FlushFramebuffer();
            Draw_Unlock();
            ligarPendente(s);
        }
    }
}

void DesempenhoMenu_AlternarDepurador(void)
{
    alternarServico(&depurador);
}

void DesempenhoMenu_AlternarInputRedirection(void)
{
    alternarServico(&inputRedirection);
    MiscellaneousMenu_UpdateInputRedirectionEntry();
}

static void atualizarServico(const Servico *s)
{
    bool escolhido = (rhEscolhas & s->bit) != 0, ligado = s->estaLigado();
    const char *estado = escolhido
        ? (ligado ? "Ligado" : s->pendente ? "Ligado, esperando o Wi-Fi" : "Ligado, mas parado agora")
        : (ligado ? "Ligado s\xA2 agora" : "Desligado");

    // Completa com espaços: o texto pode encurtar com o menu aberto
    int n = sprintf(s->titulo, "%s: [%s]", s->nome, estado);
    while (n < 48) s->titulo[n++] = ' ';
    s->titulo[n] = '\0';
}

void DesempenhoMenu_AlternarPlugins(void)
{
    // A escolha dos plugins já tem lugar no config.ini do Luma3DS, onde os homebrews também mexem
    PluginLoader__MenuCallback();
}

void DesempenhoMenu_AtualizarItens(void)
{
    static const char *const cpuNomes[4] = { "Padr\xC6o de f\xA0" "brica", "804 MHz", "Cache L2", "804 MHz + cache L2" };

    bool mudou = ((rhEscolhas ^ escolhasNoBoot) & RH_CFG_CPU_MASCARA) != 0;
    sprintf(cpuTitulo, "Clock: [%s%s]", cpuNomes[rhEscolhas & RH_CFG_CPU_MASCARA], mudou ? ", ao reiniciar" : "");

    atualizarServico(&depurador);
    atualizarServico(&inputRedirection);
    desempenhoMenu.items[ITEM_PLUGINS].title = ferramentasMenu.items[3].title;
}

static u32 desenharMemoria(u32 posY, const char *nome, MemRegion regiao)
{
    u32 decimos = (u32)(10ll * osGetMemRegionFree(regiao) / 0x100000);
    return Draw_DrawFormattedString(10, posY, COLOR_WHITE, "  %-14s %3lu,%lu MB\n", nome, decimos / 10, decimos % 10);
}

void DesempenhoMenu_DesenharEstado(void)
{
    u32 posY = Draw_DrawString(10, 30 + 7 * SPACING_Y, COLOR_TITLE, "Agora\n");

    posY = Draw_DrawFormattedString(10, posY, COLOR_WHITE, "Modelo: %s\n", getConsoleModelName());

    if (isN3DS)
    {
        s64 clock = 0, l2 = 0;
        svcGetSystemInfo(&clock, 0x10001, 0);
        svcGetSystemInfo(&l2, 0x10001, 2);
        posY = Draw_DrawFormattedString(10, posY, COLOR_WHITE, "Clock atual: %lu MHz, cache L2 %s\n", (u32)clock, l2 ? "ligado   " : "desligado");
    }
    else
        posY = Draw_DrawString(10, posY, COLOR_WHITE, "Clock atual: 268 MHz\n");

    posY = Draw_DrawString(10, posY, COLOR_WHITE, "Mem\xA2ria livre:\n");
    posY = desenharMemoria(posY, "jogos e apps", MEMREGION_APPLICATION);
    posY = desenharMemoria(posY, "sistema", MEMREGION_SYSTEM);
    desenharMemoria(posY, "base", MEMREGION_BASE);
}
