#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "abrir.h"
#include "ajustes.h"
#include "audio.h"
#include "caminhos.h"
#include "console.h"
#include "escolha.h"
#include "imagem.h"
#include "lento.h"
#include "nucleo.h"
#include "pedido.h"
#include "registro.h"
#include "ritmo.h"
#include "saves.h"
#include "sistemas.h"
#include "tela.h"
#include "video.h"

#define FPS_MINIMO 55.0f           // para um jogo de 60; num PAL, a mesma proporção
#define REPETIR_AVISO 60.0         // segundos entre avisos de lentidão no log
#define SAVES 2                    // o save do jogo e o relógio do cartucho

// O padrão da libctru (32 KB) é pouco para um núcleo.
u32 __stacksize__ = 512 * 1024;

static Save saves[SAVES];
static Medidor medidor;
static u64 ultimo_quadro;          // 0: não conta o intervalo (acabou de abrir ou de voltar)
static bool em_jogo;
static char aviso[256];
static u32 teclas;
static const NucleoControles *controles;
static char ajustes_do_jogo[AJUSTE_ARQUIVO_MAX];

// --- Saves ---

static bool gravar_save(const char *quando)
{
    bool ok = true;
    for (int i = 0; i < SAVES; i++) {
        switch (save_gravar(&saves[i])) {
        case SAVE_GRAVADO:
            registrar("save gravado (%s): %s", quando, saves[i].arquivo);
            break;
        case SAVE_ERRO:
            registrar("ERRO: não consegui gravar o save (%s): %s", quando, saves[i].arquivo);
            snprintf(aviso, sizeof aviso, "O save não foi gravado. Confira o espaço no microSD.");
            tela_jogo_mudou();
            ok = false;
            break;
        default:
            break;
        }
    }
    return ok;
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
        if ((teclas & DO_3DS[i]) && controles->botoes[i] >= 0)
            b |= 1u << controles->botoes[i];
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

static const char *mensagem_do_erro(NucleoErro erro, const Sistema *s)
{
    static char texto[96];
    switch (erro) {
    case NUCLEO_ROM_NAO_EXISTE:
        return "Jogo não encontrado. O arquivo foi movido, renomeado ou apagado.";
    case NUCLEO_ROM_GRANDE:
        return "Este jogo é grande demais para este console.";
    case NUCLEO_ROM_RECUSADA:
        snprintf(texto, sizeof texto, "Este arquivo não parece ser um jogo de %s.", s->nome);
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

// O sistema do pedido, se este núcleo o atende. Sem ele, vale a pasta ou a extensão da ROM.
static const Sistema *sistema_do_pedido(const Pedido *p)
{
    const Sistema *s = p->sistema[0] ? sistema_por_id(p->sistema) : sistema_da_rom(p->rom);
    if (s && sistema_usa(s, NUCLEO.id))
        return s;
    for (int i = 0; i < SISTEMAS_TOTAL && !p->sistema[0]; i++)
        if (sistema_usa(&SISTEMAS[i], NUCLEO.id))
            return &SISTEMAS[i];
    return NULL;
}

// false: o save existe e não deu para ler.
static bool abrir_saves(const char *rom, const Sistema *s)
{
    static const struct { const char *tipo; unsigned memoria; } TIPOS[SAVES] = {
        { "srm", RETRO_MEMORY_SAVE_RAM }, { "rtc", RETRO_MEMORY_RTC },
    };
    char pasta[96];
    snprintf(pasta, sizeof pasta, PASTA_EMU "/saves/%s", s->id);
    for (int i = 0; i < SAVES; i++) {
        SaveResultado r = save_abrir(&saves[i], pasta, rom, TIPOS[i].tipo, retro_get_memory_data(TIPOS[i].memoria),
                                     retro_get_memory_size(TIPOS[i].memoria));
        if (r == SAVE_ERRO) {
            registrar("ERRO: o save existe, mas não deu para ler: %s", saves[i].arquivo);
            return false;
        }
        if (r == SAVE_CARREGADO)
            registrar("save: %s", saves[i].arquivo);
        else if (i == 0)
            registrar("save: %s", saves[i].memoria ? "ainda não existe" : "este jogo não usa");
    }
    return true;
}

// --- Ajustes do jogo ---

#define CONFIG PASTA_EMU "/config.ini"

// A escolha feita num botão da tela de baixo fica gravada para este jogo.
static void gravar_ajuste(const char *chave, const char *valor)
{
    registrar("%s: %s", chave, valor);
    if (!ajuste_gravar(ajustes_do_jogo, chave, valor))
        registrar("ERRO: não consegui gravar os ajustes: %s", ajustes_do_jogo);
    ultimo_quadro = 0;             // a gravação não conta como lentidão
    tela_jogo_mudou();
}

// --- Imagem ---

static const Sistema *sistema;
static Imagem imagem;
// Tempo para montar e desenhar a imagem, por quadro desenhado, desde a última troca de opção.
static struct { double cpu, gpu; unsigned quadros; } custo;

static void registrar_custo(void)
{
    if (custo.quadros)
        registrar("imagem (%s, %s, borda %s): %.2f ms do processador e %.2f ms da GPU por quadro desenhado",
                  imagem_valor(&imagem, OPCAO_FILTRO), imagem_valor(&imagem, OPCAO_PROPORCAO),
                  imagem_valor(&imagem, OPCAO_BORDA), custo.cpu / custo.quadros, custo.gpu / custo.quadros);
    memset(&custo, 0, sizeof custo);
}

static void trocar_imagem(ImagemOpcao o)
{
    registrar_custo();
    imagem_proximo(&imagem, o);
    video_jogo(sistema, &imagem);
    gravar_ajuste(imagem_chave(o), imagem_valor(&imagem, o));
}

// --- Pulo de quadros automático ---

#define CHAVE_PULO "pular_quadros"  // sim ou nao

// Vale o ajuste do jogo, depois o geral e, sem nenhum dos dois, o modelo: ligado só no Old.
static bool ler_pulo(void)
{
    char valor[8];
    if (ajuste_ler(ajustes_do_jogo, CHAVE_PULO, valor, sizeof valor) ||
        ajuste_ler(CONFIG, CHAVE_PULO, valor, sizeof valor))
        return strcmp(valor, "nao") != 0;
    return !novo_3ds;
}

// `pode_pular`: o sistema tem o pulo de quadros, e o botão dele na tela de baixo.
static void rodar(const char *nome, float fps_jogo, bool pode_pular)
{
    bool pular = pode_pular && ler_pulo();
    if (pode_pular)
        registrar("pular quadros: %s", pular ? "ligado" : "desligado");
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

        int botao = tela_jogo_tocou(pode_pular ? OPCOES + 1 : OPCOES);
        if (botao == OPCOES) {
            pular = !pular;
            gravar_ajuste(CHAVE_PULO, pular ? "sim" : "nao");
        } else if (botao >= 0) {
            trocar_imagem(botao);
        }
        // Atrasado: roda o quadro, com som, mas sem desenhar. É o que segura a velocidade no Old.
        bool pulou = pular && ritmo_pular(&ritmo, C3D_FrameCounter(0));
        nucleo_pular(pulou);
        medidor.pulados += pulou;

        u64 inicio = svcGetSystemTick();
        nucleo_quadro();
        float ms = (float)((svcGetSystemTick() - inicio) / CPU_TICKS_PER_MSEC);
        audio_fim_do_quadro();
        // Alguns núcleos só descobrem se o jogo é de 50 ou 60 quadros depois de começar.
        const struct retro_system_timing *t = &nucleo_av()->timing;
        if (fabsf((float)t->fps - fps_jogo) > 0.5f) {
            fps_jogo = (float)t->fps;
            registrar("o jogo passou a %.2f quadros por segundo", fps_jogo);
            ritmo_iniciar(&ritmo, fps_jogo, C3D_FrameCounter(0));
            audio_jogo((float)t->sample_rate, fps_jogo);
        }
        if (ultimo_quadro) {
            if (medidor_quadro(&medidor, (inicio - ultimo_quadro) / (CPU_TICKS_PER_MSEC * 1000.0), ms))
                avisar_lentidao(ritmo_fps_real(fps_jogo));
        }
        ultimo_quadro = inicio;

        if (!pulou && C3D_FrameBegin(0)) {
            TelaBotao botoes[TELA_BOTOES];
            for (int i = 0; i < OPCOES; i++)
                botoes[i] = (TelaBotao){ imagem_nome(i), imagem_texto(&imagem, i) };
            botoes[OPCOES] = (TelaBotao){ "Pular quadros", pular ? "Ligado" : "Desligado" };
            // Os tempos são do quadro anterior: o da GPU só fecha quando este começa.
            custo.cpu += C3D_GetProcessingTime();
            custo.gpu += C3D_GetDrawingTime();
            custo.quadros++;
            video_desenhar_jogo();
            tela_jogo_desenhar(nome, controles->ajuda, botoes, pode_pular ? OPCOES + 1 : OPCOES, aviso);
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
    const Sistema *s = sistema_do_pedido(p);
    if (!s) {
        registrar("ERRO: sistema \"%s\" não é deste emulador", p->sistema);
        return "Pedido de abertura inválido. Crie o ícone de novo.";
    }
    if (!lento_confirmar(p->rom, s))
        return NULL;
    controles = nucleo_controles(s->id);
    if (!ajuste_arquivo_do_jogo(ajustes_do_jogo, sizeof ajustes_do_jogo, PASTA_EMU, s->id, p->rom))
        ajustes_do_jogo[0] = '\0';

    NucleoErro erro = nucleo_abrir(p->rom, PASTA_EMU "/bios", &SAIDAS);
    if (erro != NUCLEO_OK) {
        const char *m = mensagem_do_erro(erro, s);
        registrar("ERRO: %s", m);
        return m;
    }

    if (!abrir_saves(p->rom, s)) {
        memset(saves, 0, sizeof saves);
        nucleo_fechar();
        video_limpar_jogo();
        return "Não consegui ler o save deste jogo. Para não perder o seu progresso, ele não foi aberto. Confira o microSD.";
    }

    sistema = s;
    imagem_ler(&imagem, ajustes_do_jogo, CONFIG, s->id, s->filtro);
    video_jogo(s, &imagem);
    const struct retro_system_av_info *av = nucleo_av();
    float fps = (float)av->timing.fps;
    registrar("vídeo: %ux%u a %.2f quadros por segundo; som: %.0f Hz", av->geometry.base_width,
              av->geometry.base_height, fps, av->timing.sample_rate);
    aviso[0] = '\0';
    if (!audio_ligado())
        snprintf(aviso, sizeof aviso, "Sem som: falta o arquivo dspfirm.cdc. Gere pelo menu da Rosalina (L + baixo "
                                      "+ SELECT): Ferramentas, Diversos, Salvar o firmware do DSP.");
    tela_jogo_mudou();
    audio_jogo((float)av->timing.sample_rate, fps);

    em_jogo = true;
    rodar(caminho_nome(p->rom), fps, s->pesado && nucleo_sabe_pular());
    bool salvou = gravar_save("ao sair");
    em_jogo = false;
    audio_parar();

    registrar_custo();
    if (medidor.pulados)
        registrar("quadros pulados: %.0f%% (na tela: %.1f por segundo)", 100.0 * medidor.pulados / medidor.quadros,
                  medidor_fps(&medidor) * (1.0 - (double)medidor.pulados / medidor.quadros));
    registrar("FPS médio: %.1f em %.0f s; núcleo: %.1f ms por quadro, pior %.1f ms; som falhou %u vezes",
              medidor_fps(&medidor), medidor.segundos, medidor_ms(&medidor), medidor.ms_pior, audio_falhas());
    nucleo_fechar();
    memset(saves, 0, sizeof saves);
    video_limpar_jogo();
    return salvou ? NULL : "O save deste jogo não foi gravado. Confira o espaço no microSD.";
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
    console_iniciar();
    registro_iniciar();
    registrar("==== rh-emu-%s %s ====", NUCLEO.id, APP_VERSAO);
    console_registrar();
    registrar("núcleo: %s %s", nucleo_nome(), nucleo_versao());

    static char titulo[64];
    snprintf(titulo, sizeof titulo, "RH Emu: %s", NUCLEO.console);
    if (!video_iniciar() || !tela_iniciar(titulo)) {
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
    // Quem veio do menu volta para ele. Sem o menu instalado, vale a lista daqui.
    bool do_menu = direto && strcmp(pedido.origem, "menu") == 0;
    bool continuar = true;
    if (invalido)
        continuar = tela_aviso("Pedido de abertura inválido. Crie o ícone de novo.", NULL) == TELA_ESCOLHER;

    while (continuar && (direto || escolher_jogo(NUCLEO.id, &pedido))) {
        const char *erro = jogar(&pedido);
        if (aptShouldClose())
            break;                 // fechado pelo HOME Menu: não abre mais nada
        bool escolher = erro ? tela_aviso(erro, pedido.rom) == TELA_ESCOLHER : !direto || do_menu;
        // Aberto por um ícone: sair do jogo volta ao HOME Menu.
        continuar = escolher && !(direto && abrir_menu());
        direto = false;
    }

    registrar("fechado");
    aptUnhook(&gancho);
    audio_encerrar();
    tela_encerrar();
    video_encerrar();
    return 0;
}
