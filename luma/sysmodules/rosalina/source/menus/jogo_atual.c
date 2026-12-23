/*
*   Seção Jogo atual do menu do RH Luma.
*
*   Aqui só se grava o arquivo do jogo. Quem lê e aplica é o loader, quando o jogo é aberto (loader/source/jogo.c).
*
*   Textos em CP850, como em menus.c: \xA2 = ó, \xC6 = ã, \xA0 = á
*/

#include <3ds.h>
#include "menus/jogo_atual.h"
#include "menus/desempenho.h"
#include "rh_arquivos.h"
#include "rh_jogo.h"
#include "ifile.h"
#include "draw.h"
#include "fmt.h"
#include "csvc.h"
#include "pmdbgext.h"
#include "plugin.h"
#include "luma_config.h"
#include "luma_shared_config.h"

static char cpuTitulo[49];
static char pluginTitulo[49];
static char ipsTitulo[49];

Menu jogoAtualMenu = {
    "Jogo atual",
    {
        // Só informa: A não faz nada
        { "Abra um jogo para ajustar", METHOD, .method = NULL, .visibility = &JogoAtualMenu_SemJogo },
        { cpuTitulo, METHOD, .method = &JogoAtualMenu_AlternarCpu, .visibility = &JogoAtualMenu_TemJogoNoNew3ds },
        { pluginTitulo, METHOD, .method = &JogoAtualMenu_AlternarPlugin, .visibility = &JogoAtualMenu_TemJogo },
        { ipsTitulo, METHOD, .method = &JogoAtualMenu_AlternarIps, .visibility = &JogoAtualMenu_TemJogo },
        { "Voltar ao padr\xC6o", METHOD, .method = &JogoAtualMenu_VoltarAoPadrao, .visibility = &JogoAtualMenu_TemJogo },
        {},
    }
};

#define MAX_NOME 44

static u64 jogoId = 0; // 0: nenhum jogo aberto
static RhJogo escolhas;
static bool salvo;     // existe arquivo deste jogo
static bool temIps;
static char nome[MAX_NOME + 1];

bool JogoAtualMenu_TemJogo(void) { return jogoId != 0; }
bool JogoAtualMenu_SemJogo(void) { return jogoId == 0; }
bool JogoAtualMenu_TemJogoNoNew3ds(void) { return jogoId != 0 && isN3DS; }

// Uma letra do nome, de Unicode para a fonte do menu (CP437 com ã e õ). 0 = não mostrar
static char letraDoMenu(u16 c)
{
    // De 0x80 a 0xA8 na fonte
    static const u8 acentos[] = {
        0xC7, 0xFC, 0xE9, 0xE2, 0xE4, 0xE0, 0xE5, 0xE7, 0xEA, 0xEB, 0xE8, 0xEF, 0xEE, 0xEC, 0xC4, 0xC5,
        0xC9, 0xE6, 0xC6, 0xF4, 0xF6, 0xF2, 0xFB, 0xF9, 0xFF, 0xD6, 0xDC, 0xA2, 0xA3, 0xA5, 0x00, 0x00,
        0xE1, 0xED, 0xF3, 0xFA, 0xF1, 0xD1, 0xAA, 0xBA, 0xBF,
    };
    // De U+00C0 a U+00FF: a letra sem acento, para as que a fonte não tem
    static const char semAcento[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";

    if (c >= 0xFF01 && c <= 0xFF5E) c -= 0xFEE0; // letras largas dos nomes japoneses
    if (c >= 0x20 && c < 0x7F) return (char)c;

    switch (c)
    {
        case '\n': case '\t': case 0xA0: case 0x3000: return ' ';
        case 0xA9: case 0xAE: case 0x2122: case '\r': return 0; // ©, ® e TM
        case 0xA1: return '\xAD';
        case 0xE3: return '\xC6';
        case 0xF5: return '\xE4';
        case 0x2018: case 0x2019: return '\'';
        case 0x201C: case 0x201D: return '"';
        case 0x2013: case 0x2014: return '-';
        default: break;
    }

    if (c > 0xFF || c < 0xA0) return '?';
    for (u32 i = 0; i < sizeof(acentos); i++)
        if (acentos[i] == c) return (char)(0x80 + i);
    return c >= 0xC0 ? semAcento[c - 0xC0] : '?';
}

static void converterNome(char *out, const u16 *titulo, u32 letras)
{
    u32 n = 0;
    for (u32 i = 0; i < letras && titulo[i] != 0; i++)
    {
        char c = letraDoMenu(titulo[i]);
        if (c == 0 || (c == ' ' && (n == 0 || out[n - 1] == ' ')))
            continue;
        if (n == MAX_NOME)
        {
            memcpy(out + MAX_NOME - 3, "...", 3);
            break;
        }
        out[n++] = c;
    }
    while (n > 0 && out[n - 1] == ' ') n--;
    out[n] = '\0';
}

// Nome curto do ícone (SMDH), lido do próprio título. Sem ele, a seção mostra só o title ID
static void lerNome(const FS_ProgramInfo *info)
{
    enum { TAMANHO_SMDH = 0x36C0, TITULOS = 8, TAMANHO_TITULO = 0x200, IDIOMAS = 16, INGLES = 1, PORTUGUES = 9 };

    const u32 titulo[4] = { (u32)info->programId, (u32)(info->programId >> 32), info->mediaType, 0 };
    static const u32 icone[5] = { 0, 0, 2, 0x6E6F6369, 0 }; // ExeFS, "icon"
    const FS_Path caminhoTitulo = { PATH_BINARY, sizeof(titulo), titulo };
    const FS_Path caminhoIcone = { PATH_BINARY, sizeof(icone), icone };

    nome[0] = '\0';

    // Memória só para esta leitura. O endereço é o mesmo da captura de tela, que nunca roda junto
    u32 tmp, endereco = 0x0D800000, tamanho = (TAMANHO_SMDH + 0xFFF) & ~0xFFF;
    if (R_FAILED(svcControlMemoryEx(&tmp, endereco, 0, tamanho, MEMOP_ALLOC | MEMOP_REGION_SYSTEM, MEMPERM_READWRITE, true)))
        return;

    const u8 *smdh = (const u8 *)endereco;
    Handle arquivo;
    u32 lidos = 0;
    if (R_SUCCEEDED(FSUSER_OpenFileDirectly(&arquivo, ARCHIVE_SAVEDATA_AND_CONTENT, caminhoTitulo, caminhoIcone, FS_OPEN_READ, 0)))
    {
        if (R_FAILED(FSFILE_Read(arquivo, &lidos, 0, (void *)endereco, TAMANHO_SMDH)))
            lidos = 0;
        FSFILE_Close(arquivo);
    }

    if (lidos == TAMANHO_SMDH && memcmp(smdh, "SMDH", 4) == 0)
    {
        // Português, inglês e depois o primeiro que tiver nome
        for (s32 i = -2; i < IDIOMAS && nome[0] == '\0'; i++)
        {
            u32 idioma = i == -2 ? PORTUGUES : i == -1 ? INGLES : (u32)i;
            converterNome(nome, (const u16 *)(smdh + TITULOS + idioma * TAMANHO_TITULO), 0x40);
        }
    }

    svcControlMemoryEx(&tmp, endereco, 0, tamanho, MEMOP_FREE, MEMPERM_DONTCARE, false);
}

static bool ehHomebrew3dsx(u64 titleId)
{
    // A mesma conta do loader (hbldrIs3dsxTitle), sem os bits de plataforma
    return Luma_SharedConfig->use_hbldr && ((titleId ^ Luma_SharedConfig->hbldr_3dsx_tid) & ~0xF0000000ull) == 0;
}

void JogoAtualMenu_Abrir(void)
{
    FS_ProgramInfo info;
    u32 pid, launchFlags;
    char caminho[RH_JOGO_CAMINHO], texto[RH_JOGO_TAMANHO + 1];

    jogoId = 0;
    if (R_FAILED(PMDBG_GetCurrentAppInfo(&info, &pid, &launchFlags)) || !rhJogoEhJogo(info.programId) || ehHomebrew3dsx(info.programId))
        return;
    jogoId = info.programId;

    rhJogoCaminho(caminho, jogoId, "ini");
    s32 n = RhArquivos_Ler(caminho, texto, RH_JOGO_TAMANHO);
    escolhas = rhJogoPadrao;
    salvo = n >= 0 && rhJogoLer(&escolhas, texto, (size_t)n); // corrompido: o loader renomeia quando o jogo abrir

    char ips[] = "/luma/titles/0000000000000000/code.ips";
    sprintf(ips, "/luma/titles/%016llX/code.ips", jogoId);
    IFile arquivo = {0};
    temIps = R_SUCCEEDED(IFile_Open(&arquivo, RhArquivos_Local(), fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, ips), FS_OPEN_READ));
    if (temIps)
        IFile_Close(&arquivo);

    lerNome(&info);
}

// Grava antes de aceitar: o que o menu mostra é sempre o que está no cartão
static void mudar(RhJogo novas)
{
    char caminho[RH_JOGO_CAMINHO], texto[RH_JOGO_TAMANHO];
    Result res;

    rhJogoCaminho(caminho, jogoId, "ini");
    bool apagar = rhJogoTudoPadrao(&novas);
    if (apagar)
        res = RhArquivos_Apagar(caminho);
    else
        res = RhArquivos_Gravar(caminho, texto, rhJogoEscrever(texto, &novas));

    if (R_FAILED(res))
    {
        RhArquivos_AvisarFalha("Jogo atual", res);
        return;
    }
    escolhas = novas;
    salvo = !apagar;
}

void JogoAtualMenu_AlternarCpu(void)
{
    // Padrão > 804 MHz + L2 > 804 MHz > L2 > de fábrica > padrão
    static const u8 proxima[5] = { RH_JOGO_PADRAO, 2, 0, 1, 3 };
    RhJogo novas = escolhas;
    novas.cpu = proxima[escolhas.cpu];
    mudar(novas);
}

// Padrão > ligado > desligado > padrão
static u8 proximaChave(u8 atual)
{
    return atual == RH_JOGO_PADRAO ? 1 : atual == 1 ? 0 : RH_JOGO_PADRAO;
}

void JogoAtualMenu_AlternarPlugin(void)
{
    RhJogo novas = escolhas;
    novas.plugin = proximaChave(escolhas.plugin);
    mudar(novas);
}

void JogoAtualMenu_AlternarIps(void)
{
    RhJogo novas = escolhas;
    novas.ips = proximaChave(escolhas.ips);
    mudar(novas);
}

void JogoAtualMenu_VoltarAoPadrao(void)
{
    mudar(rhJogoPadrao);
}

// Completa com espaços: o texto pode encurtar com o menu aberto
static void montarTitulo(char *titulo, const char *item, bool padrao, const char *valor)
{
    int n = sprintf(titulo, "%s: [%s%s]", item, padrao ? "Padr\xC6o: " : "", valor);
    while (n < 48) titulo[n++] = ' ';
    titulo[n] = '\0';
}

static void montarChave(char *titulo, const char *item, u8 escolha, bool geral)
{
    montarTitulo(titulo, item, escolha == RH_JOGO_PADRAO, rhJogoLigado(escolha, geral) ? "ligado" : "desligado");
}

void JogoAtualMenu_AtualizarItens(void)
{
    static const char *const cpuNomes[4] = { "de f\xA0" "brica", "804 MHz", "cache L2", "804 MHz + cache L2" };

    s64 config = 0;
    svcGetSystemInfo(&config, 0x10000, 3);

    bool padrao = escolhas.cpu == RH_JOGO_PADRAO;
    montarTitulo(cpuTitulo, "Clock", padrao, cpuNomes[padrao ? rhEscolhas & RH_CFG_CPU_MASCARA : escolhas.cpu]);
    montarChave(pluginTitulo, "Plugin .3gx", escolhas.plugin, PluginLoader__IsEnabled());
    montarChave(ipsTitulo, "Patch .ips", escolhas.ips, ((config >> PATCHGAMES) & 1) != 0);
}

void JogoAtualMenu_DesenharEstado(void)
{
    if (jogoId == 0)
        return;

    u32 posY = 30 + 6 * SPACING_Y;
    if (nome[0] != '\0')
        posY = Draw_DrawFormattedString(10, posY, COLOR_TITLE, "%s\n", nome);
    posY = Draw_DrawFormattedString(10, posY, COLOR_WHITE, "Title ID: %016llX\n\n", jogoId);
    posY = Draw_DrawFormattedString(10, posY, COLOR_WHITE, "Ajustes: %s\n", salvo ? "salvos s\xA2 para este jogo" : "os do padr\xC6o             ");
    posY = Draw_DrawFormattedString(10, posY, COLOR_WHITE, "Patch no cart\xC6o: %s\n\n", temIps ? "code.ips" : "nenhum code.ips");
    Draw_DrawString(10, posY, COLOR_WHITE, "O que mudar aqui vale quando o jogo for aberto\nde novo.");
}
