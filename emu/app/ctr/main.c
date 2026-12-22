#include <3ds.h>
#include <stdio.h>
#include <string.h>

#include "audio.h"
#include "caminhos.h"
#include "lista.h"
#include "nucleo.h"
#include "pedido.h"
#include "registro.h"
#include "ritmo.h"
#include "saves.h"
#include "tela.h"
#include "video.h"

#define PASTA_ROMS "sdmc:/rhos-3ds/roms/"
#define FPS_MINIMO 55.0f           // para um jogo de 60; num PAL, a mesma proporção
#define REPETIR_AVISO 60.0         // segundos entre avisos de lentidão no log

// O padrão da libctru (32 KB) é pouco para um núcleo.
u32 __stacksize__ = 512 * 1024;

static bool novo_3ds;
static const char *modelo;
static Save save;
static Medidor medidor;
static u64 ultimo_quadro;          // 0: não conta o intervalo (acabou de abrir ou de voltar)
static bool em_jogo;
static char aviso[256];
static u32 teclas;

// --- Sistema ---

static void detectar_modelo(void)
{
    // Sem resposta do sistema, trata como Old, que é o piso de desempenho.
    if (R_FAILED(APT_CheckNew3DS(&novo_3ds)))
        novo_3ds = false;
    if (novo_3ds)
        osSetSpeedupEnable(true);  // 804 MHz e cache L2

    static const char *const NOMES[] = { "3DS", "3DS XL", "New 3DS", "2DS", "New 3DS XL", "New 2DS XL" };
    u8 id = 0xFF;
    if (R_SUCCEEDED(cfguInit())) {
        if (R_FAILED(CFGU_GetSystemModel(&id)))
            id = 0xFF;
        cfguExit();
    }
    modelo = id < sizeof NOMES / sizeof *NOMES ? NOMES[id] : "desconhecido";
}

static bool gravar_save(const char *quando)
{
    switch (save_gravar(&save)) {
    case SAVE_GRAVADO:
        registrar("save gravado (%s): %s", quando, save.arquivo);
        return true;
    case SAVE_ERRO:
        registrar("ERRO: não consegui gravar o save (%s): %s", quando, save.arquivo);
        snprintf(aviso, sizeof aviso, "O save não foi gravado. Confira o espaço no microSD.");
        tela_jogo_mudou();
        return false;
    default:
        return true;
    }
}

// Chamado pelo aptMainLoop, na mesma linha de execução do jogo.
static void ao_mudar_de_estado(APT_HookType tipo, void *dado)
{
    (void)dado;
    if (!em_jogo)
        return;
    switch (tipo) {
    case APTHOOK_ONSUSPEND:
        gravar_save("HOME Menu");
        audio_parar();
        break;
    case APTHOOK_ONSLEEP:
        gravar_save("tampa fechada");
        audio_parar();
        break;
    case APTHOOK_ONRESTORE:
    case APTHOOK_ONWAKEUP:
        ultimo_quadro = 0;
        tela_jogo_mudou();
        break;
    default:
        break;
    }
}

// --- Ligação com o núcleo ---

static uint16_t ler_botoes(void)
{
    static const u32 DO_3DS[6] = { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R };
    uint16_t b = 0;
    for (int i = 0; i < 6; i++)
        if ((teclas & DO_3DS[i]) && NUCLEO.botoes[i] >= 0)
            b |= 1u << NUCLEO.botoes[i];
    // KEY_UP e as outras já somam o direcional e o Circle Pad. Direções opostas se anulam.
    bool cima = teclas & KEY_UP, baixo = teclas & KEY_DOWN;
    bool esquerda = teclas & KEY_LEFT, direita = teclas & KEY_RIGHT;
    if (cima && !baixo)       b |= 1u << RETRO_DEVICE_ID_JOYPAD_UP;
    if (baixo && !cima)       b |= 1u << RETRO_DEVICE_ID_JOYPAD_DOWN;
    if (esquerda && !direita) b |= 1u << RETRO_DEVICE_ID_JOYPAD_LEFT;
    if (direita && !esquerda) b |= 1u << RETRO_DEVICE_ID_JOYPAD_RIGHT;
    if (teclas & KEY_START)   b |= 1u << RETRO_DEVICE_ID_JOYPAD_START;
    if (teclas & KEY_SELECT)  b |= 1u << RETRO_DEVICE_ID_JOYPAD_SELECT;
    return b;
}

static void aviso_do_nucleo(bool erro, const char *texto)
{
    registrar("%s do núcleo: %s", erro ? "ERRO" : "aviso", texto);
}

static const NucleoSaidas SAIDAS = {
    .video = video_receber,
    .destino = video_destino,
    .audio = audio_receber,
    .botoes = ler_botoes,
    .aviso = aviso_do_nucleo,
};

// --- Jogo ---

static const char *mensagem_do_erro(NucleoErro erro)
{
    static char texto[96];
    switch (erro) {
    case NUCLEO_ROM_NAO_EXISTE:
        return "Jogo não encontrado. O arquivo foi movido, renomeado ou apagado.";
    case NUCLEO_ROM_GRANDE:
        return "Este jogo é grande demais para este console.";
    case NUCLEO_ROM_RECUSADA:
        snprintf(texto, sizeof texto, "Este arquivo não parece ser um jogo de %s.", NUCLEO.console);
        return texto;
    default:
        return "Não consegui ler o jogo. Confira o microSD.";
    }
}

static void avisar_lentidao(float normal)
{
    static double ultimo;
    float minimo = FPS_MINIMO * normal / 60.0f;
    if (medidor.segundos < 2 * MEDIDOR_JANELA)
        ultimo = -REPETIR_AVISO;   // jogo novo
    if (novo_3ds || medidor.fps_janela >= minimo || medidor.segundos - ultimo < REPETIR_AVISO)
        return;
    ultimo = medidor.segundos;
    registrar("AVISO: FPS abaixo de %.0f no Old 3DS: %.1f nos últimos %.0f s (núcleo: %.1f ms por quadro)",
              minimo, medidor.fps_janela, MEDIDOR_JANELA, medidor_ms(&medidor));
}

static void rodar(const char *nome, float fps_jogo)
{
    Ritmo ritmo;
    ritmo_iniciar(&ritmo, fps_jogo, C3D_FrameCounter(0));
    medidor_iniciar(&medidor);
    ultimo_quadro = 0;
    // O botão que abriu o jogo só vale depois de solto.
    u32 presas = 0;
    bool primeira = true;

    while (aptMainLoop()) {
        hidScanInput();
        teclas = hidKeysHeld();
        if (primeira) {
            presas = teclas;
            primeira = false;
        }
        presas &= teclas;
        teclas &= ~presas;
        if ((teclas & (KEY_L | KEY_R | KEY_START)) == (KEY_L | KEY_R | KEY_START))
            break;

        u64 inicio = svcGetSystemTick();
        nucleo_quadro();
        float ms = (float)((svcGetSystemTick() - inicio) / CPU_TICKS_PER_MSEC);
        audio_fim_do_quadro();
        if (ultimo_quadro) {
            if (medidor_quadro(&medidor, (inicio - ultimo_quadro) / (CPU_TICKS_PER_MSEC * 1000.0), ms))
                avisar_lentidao(ritmo_fps_real(fps_jogo));
        }
        ultimo_quadro = inicio;

        if (C3D_FrameBegin(0)) {
            C2D_TargetClear(video_cima, C2D_Color32(0, 0, 0, 0xFF));
            C2D_SceneBegin(video_cima);
            video_desenhar_jogo();
            tela_jogo_desenhar(nome, aviso);
            C3D_FrameEnd(0);
        }

        // Espera só o que falta: um quadro atrasado é compensado pelos seguintes.
        uint32_t alvo = ritmo_proximo(&ritmo, C3D_FrameCounter(0));
        while ((int32_t)(alvo - C3D_FrameCounter(0)) > 0)
            gspWaitForEvent(GSPGPU_EVENT_VBlank0, false);
    }
}

// Abre e roda um jogo. Devolve NULL se deu certo, ou a mensagem para a tela.
static const char *jogar(const Pedido *p)
{
    registrar("ROM: %s (origem: %s)", p->rom, p->origem[0] ? p->origem : "não informada");
    if (p->sistema[0] && strcmp(p->sistema, NUCLEO.sistema) != 0) {
        registrar("ERRO: sistema \"%s\" não é deste emulador", p->sistema);
        return "Pedido de abertura inválido. Crie o ícone de novo.";
    }

    NucleoErro erro = nucleo_abrir(p->rom, PASTA_EMU "/bios", &SAIDAS);
    if (erro != NUCLEO_OK) {
        const char *m = mensagem_do_erro(erro);
        registrar("ERRO: %s", m);
        return m;
    }

    char pasta[96];
    snprintf(pasta, sizeof pasta, PASTA_EMU "/saves/%s", NUCLEO.sistema);
    SaveResultado s = save_abrir(&save, pasta, p->rom, retro_get_memory_data(RETRO_MEMORY_SAVE_RAM),
                                 retro_get_memory_size(RETRO_MEMORY_SAVE_RAM));
    if (s == SAVE_ERRO) {
        registrar("ERRO: o save existe, mas não deu para ler: %s", save.arquivo);
        nucleo_fechar();
        video_limpar_jogo();
        return "Não consegui ler o save deste jogo. Para não perder o seu progresso, ele não foi aberto. Confira o microSD.";
    }
    registrar("save: %s", s == SAVE_CARREGADO ? save.arquivo : save.memoria ? "ainda não existe" : "este jogo não usa");

    const struct retro_system_av_info *av = nucleo_av();
    float fps = (float)av->timing.fps;
    registrar("vídeo: %ux%u a %.2f quadros por segundo; som: %.0f Hz", av->geometry.base_width,
              av->geometry.base_height, fps, av->timing.sample_rate);
    aviso[0] = '\0';
    if (!audio_ligado())
        snprintf(aviso, sizeof aviso, "Sem som: falta o arquivo dspfirm.cdc. Gere pelo menu Rosalina (L + baixo "
                                      "+ SELECT): Miscellaneous options, Dump DSP firmware.");
    tela_jogo_mudou();
    audio_jogo((float)av->timing.sample_rate, fps);

    em_jogo = true;
    rodar(caminho_nome(p->rom), fps);
    bool salvou = gravar_save("ao sair");
    em_jogo = false;
    audio_parar();

    registrar("FPS médio: %.1f em %.0f s; núcleo: %.1f ms por quadro, pior %.1f ms; som falhou %u vezes",
              medidor_fps(&medidor), medidor.segundos, medidor_ms(&medidor), medidor.ms_pior, audio_falhas());
    nucleo_fechar();
    memset(&save, 0, sizeof save);
    video_limpar_jogo();
    return salvou ? NULL : "O save deste jogo não foi gravado. Confira o espaço no microSD.";
}

// Mostra a lista e devolve true com o pedido preenchido, ou false para sair.
static bool escolher(Pedido *p)
{
    static int selecionado;
    char pasta[64];
    snprintf(pasta, sizeof pasta, PASTA_ROMS "%s", NUCLEO.sistema);
    Lista l;
    int total = lista_carregar(&l, pasta, NUCLEO.extensoes);
    if (total < 0)
        registrar("ERRO: não consegui ler a pasta %s", pasta);
    else
        registrar("lista: %d jogos em %s", total, pasta);

    int i;
    bool valido;
    do {
        i = tela_lista(&l, pasta, selecionado);
        valido = false;
        if (i >= 0) {
            selecionado = i;
            memset(p, 0, sizeof *p);
            strcpy(p->origem, "lista");
            valido = snprintf(p->rom, sizeof p->rom, "%s/%s", pasta, l.nomes[i]) < (int)sizeof p->rom;
            if (!valido)
                registrar("ERRO: nome de arquivo longo demais: %s", l.nomes[i]);
        }
    } while (i >= 0 && !valido);
    lista_liberar(&l);
    return valido;
}

static bool receber_pedido(int argc, char **argv, Pedido *p, bool *invalido)
{
    // Lê o arquivo mesmo quando há argumento: um pedido velho não pode ficar para depois.
    Pedido arquivo;
    PedidoResultado r = pedido_ler(PASTA_EMU "/pedido.txt", osGetTime(), &arquivo);
    PedidoResultado a = pedido_dos_argumentos(argc, argv, p);
    if (a == PEDIDO_OK)
        return true;
    if (a != PEDIDO_AUSENTE) {
        registrar("argumento ignorado: %s", pedido_motivo(a));
        *invalido = true;
        return false;
    }
    if (r == PEDIDO_OK) {
        *p = arquivo;
        return true;
    }
    if (r != PEDIDO_AUSENTE)
        registrar("pedido.txt ignorado: %s", pedido_motivo(r));
    return false;
}

int main(int argc, char **argv)
{
    detectar_modelo();
    registro_iniciar();
    registrar("==== rh-emu-%s %s ====", NUCLEO.id, APP_VERSAO);
    registrar("modelo: %s 3DS (%s), %s", novo_3ds ? "New" : "Old", modelo,
              novo_3ds ? "804 MHz com cache L2" : "268 MHz");
    registrar("núcleo: %s %s", nucleo_nome(), nucleo_versao());

    if (!video_iniciar() || !tela_iniciar()) {
        registrar("ERRO: não consegui iniciar o vídeo");
        return 1;
    }
    if (!audio_iniciar())
        registrar("ERRO: sem som. O ndsp não iniciou (falta sdmc:/3ds/dspfirm.cdc?)");

    aptHookCookie gancho;
    aptHook(&gancho, ao_mudar_de_estado, NULL);

    Pedido pedido;
    bool invalido = false;
    bool direto = receber_pedido(argc, argv, &pedido, &invalido);
    bool continuar = true;
    if (invalido)
        continuar = tela_aviso("Pedido de abertura inválido. Crie o ícone de novo.", NULL) == TELA_ESCOLHER;

    while (continuar && (direto || escolher(&pedido))) {
        const char *erro = jogar(&pedido);
        if (erro)
            continuar = tela_aviso(erro, pedido.rom) == TELA_ESCOLHER;
        else if (direto)
            continuar = false;     // aberto por um ícone: sair do jogo volta ao HOME Menu
        direto = false;
    }

    registrar("fechado");
    aptUnhook(&gancho);
    audio_encerrar();
    tela_encerrar();
    video_encerrar();
    return 0;
}
