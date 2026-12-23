#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "abrir.h"
#include "ajustes.h"
#include "atalhos_tela.h"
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
#include "salvador.h"
#include "sistemas.h"
#include "states.h"
#include "tela.h"
#include "velocidade.h"
#include "video.h"

#define FPS_MINIMO 55.0f           // para um jogo de 60; num PAL, a mesma proporção
#define REPETIR_AVISO 60.0         // segundos entre avisos de lentidão no log
#define RECADO_SEGUNDOS 3          // tempo de uma mensagem curta na tela de baixo

// O padrão da libctru (32 KB) é pouco para um núcleo.
u32 __stacksize__ = 512 * 1024;

static Medidor medidor;
static u64 ultimo_quadro;          // 0: não conta o intervalo (acabou de abrir ou de voltar)
static bool em_jogo;
static u32 teclas;                 // o que o jogo pode ver
static const NucleoControles *controles;
static char ajustes_do_jogo[AJUSTE_ARQUIVO_MAX];

// --- HOME Menu e tampa ---

// Chamado pelo aptMainLoop, na mesma linha de execução do jogo.
static void ao_mudar_de_estado(APT_HookType tipo, void *dado)
{
    (void)dado;
    if (!em_jogo)
        return;
    switch (tipo) {
    case APTHOOK_ONSUSPEND:
        salvador_gravar("HOME Menu");
        audio_parar();
        break;
    case APTHOOK_ONSLEEP:
        salvador_gravar("tampa fechada");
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

static const u32 DO_3DS[6] = { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R };

static uint16_t ler_botoes(void)
{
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

// Botões que o jogo aberto usa: os atalhos padrão ficam longe deles.
static u32 botoes_do_jogo(void)
{
    u32 b = KEY_START | KEY_SELECT | KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT;
    for (int i = 0; i < 6; i++)
        if (controles->botoes[i] >= 0)
            b |= DO_3DS[i];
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

// --- Tela de baixo ---

typedef enum {
    BOTAO_FILTRO, BOTAO_PROPORCAO, BOTAO_BORDA,   // os mesmos números de ImagemOpcao
    BOTAO_AVANCO, BOTAO_MODO, BOTAO_ATALHOS, BOTAO_VOLTAR, BOTAO_PULO,
    BOTAO_AVANCAR, BOTAO_LENTA, BOTAO_STATES, BOTAO_MAIS, BOTAO_NENHUM,
} Botao;
_Static_assert((int)BOTAO_BORDA == (int)OPCAO_BORDA && (int)OPCOES == 3, "os botões da imagem vêm primeiro");

static Velocidade velocidade;
static Atalhos atalhos;
static bool pode_pular;            // o sistema tem o pulo de quadros
static bool pular;                 // automático, escolhido pelo dono
static bool mais;                  // segunda página de botões
static char recado[96];
static u64 recado_fim;             // 0: não há recado

static int botoes_da_pagina(Botao *b)
{
    int total = 0;
    if (!mais) {
        for (Botao i = BOTAO_AVANCAR; i <= BOTAO_MAIS; i++)
            b[total++] = i;
        return total;
    }
    for (Botao i = BOTAO_FILTRO; i <= BOTAO_PULO; i++)
        if (i != BOTAO_PULO || pode_pular)
            b[total++] = i;
    return total;
}

static TelaBotao descrever(Botao b)
{
    switch (b) {
    case BOTAO_AVANCO:  return (TelaBotao){ "Velocidade do avanço", avanco_texto(velocidade.avanco), false };
    case BOTAO_MODO:    return (TelaBotao){ "Botão do avanço", avanco_modo_texto(velocidade.modo), false };
    case BOTAO_ATALHOS: return (TelaBotao){ "Atalhos", "Trocar", false };
    case BOTAO_PULO:    return (TelaBotao){ "Pular quadros", pular ? "Ligado" : "Desligado", false };
    case BOTAO_VOLTAR:  return (TelaBotao){ "Voltar", "Controles", false };
    case BOTAO_AVANCAR:
        return (TelaBotao){ velocidade.modo == MODO_SEGURAR ? "Avançar (segure)" : "Avançar (liga e desliga)",
                            avanco_texto(velocidade.avanco), velocidade.avancando };
    case BOTAO_LENTA:   return (TelaBotao){ "Câmera lenta", lenta_texto(velocidade.lenta), velocidade.lenta != LENTA_NAO };
    case BOTAO_STATES:  return (TelaBotao){ "Save states", "Abrir", false };
    case BOTAO_MAIS:    return (TelaBotao){ "Mais", "Tela e atalhos", false };
    default:            return (TelaBotao){ imagem_nome((ImagemOpcao)b), imagem_texto(&imagem, (ImagemOpcao)b), false };
    }
}

static const char *aviso_da_tela(void)
{
    if (recado_fim)
        return recado;
    if (salvador_falhou())
        return "O save não foi gravado. Confira o espaço no microSD.";
    if (!audio_ligado())
        return "Sem som: falta o arquivo dspfirm.cdc. Gere pelo menu da Rosalina (L + baixo + SELECT): Ferramentas, "
               "Diversos, Salvar o firmware do DSP.";
    return "";
}

static void desenhar_baixo(const char *nome)
{
    Botao b[TELA_BOTOES];
    TelaBotao botoes[TELA_BOTOES];
    int total = botoes_da_pagina(b);
    for (int i = 0; i < total; i++)
        botoes[i] = descrever(b[i]);
    char avancar[64], fechar[64], linha[176];
    atalho_escrever(avancar, sizeof avancar, atalhos.botoes[ATALHO_AVANCAR], " + ");
    atalho_escrever(fechar, sizeof fechar, atalhos.botoes[ATALHO_FECHAR], " + ");
    snprintf(linha, sizeof linha, "%s%s%s: fechar", atalhos.botoes[ATALHO_AVANCAR] ? avancar : "",
             atalhos.botoes[ATALHO_AVANCAR] ? ": avançar    " : "", fechar);
    tela_jogo_desenhar(nome, mais ? NULL : controles->ajuda, linha, botoes, total, aviso_da_tela());
}

static void mostrar_recado(void)
{
    recado_fim = svcGetSystemTick() + RECADO_SEGUNDOS * (u64)SYSCLOCK_ARM11;
    tela_jogo_mudou();
}

// --- Rodar ---

// Quanto o avanço rendeu de verdade, por velocidade escolhida, para o log.
static struct { double segundos; u64 quadros; } avancado[AVANCOS];

static void registrar_avanco(float fps_jogo)
{
    for (int i = 0; i < AVANCOS; i++)
        if (avancado[i].segundos >= 1.0)
            registrar("avanço %s: %.1f vezes a velocidade normal, em %.0f s", avanco_texto(i),
                      avancado[i].quadros / avancado[i].segundos / ritmo_fps_real(fps_jogo), avancado[i].segundos);
    memset(avancado, 0, sizeof avancado);
}

// Para o jogo e o som, e abre uma tela por cima.
static void pausar(Botao b)
{
    audio_parar();
    if (b == BOTAO_STATES)
        states_tela();
    else
        atalhos_tela(&atalhos, CONFIG, sistema, botoes_do_jogo());
    velocidade.avancando = false;
    tela_jogo_mudou();
}

// Um toque na tela de baixo. true: o jogo ficou parado, e o ritmo recomeça.
static bool tocar(Botao b)
{
    switch (b) {
    case BOTAO_FILTRO: case BOTAO_PROPORCAO: case BOTAO_BORDA:
        trocar_imagem((ImagemOpcao)b);
        return true;
    case BOTAO_AVANCO:
        velocidade.avanco = (velocidade.avanco + 1) % AVANCOS;
        gravar_ajuste(CHAVE_AVANCO, avanco_valor(velocidade.avanco));
        return true;
    case BOTAO_MODO:
        velocidade.modo = (velocidade.modo + 1) % MODOS;
        velocidade.avancando = false;
        gravar_ajuste(CHAVE_AVANCO_MODO, avanco_modo_valor(velocidade.modo));
        return true;
    case BOTAO_PULO:
        pular = !pular;
        gravar_ajuste(CHAVE_PULO, pular ? "sim" : "nao");
        return true;
    case BOTAO_ATALHOS: case BOTAO_STATES:
        pausar(b);
        return true;
    case BOTAO_LENTA:
        velocidade.lenta = (velocidade.lenta + 1) % LENTAS;
        tela_jogo_mudou();
        return false;
    case BOTAO_MAIS: case BOTAO_VOLTAR:
        mais = b == BOTAO_MAIS;
        tela_jogo_mudou();
        return false;
    default:
        return false;
    }
}

// Os atalhos de um toque só. true: o jogo ficou parado.
static bool usar_atalhos(u32 apertou)
{
    bool parou = false;
    if (apertou & 1u << ATALHO_LENTA)
        tocar(BOTAO_LENTA);
    if (apertou & (1u << ATALHO_SALVAR | 1u << ATALHO_CARREGAR)) {
        audio_parar();
        if (apertou & 1u << ATALHO_SALVAR)
            states_salvar(recado, sizeof recado);
        else
            states_carregar(recado, sizeof recado);
        mostrar_recado();
        parou = true;
    }
    if (apertou & 1u << ATALHO_STATES)
        parou = tocar(BOTAO_STATES);
    return parou;
}

static void rodar(const char *nome, float fps_jogo)
{
    pular = pode_pular && ler_pulo();
    if (pode_pular)
        registrar("pular quadros: %s", pular ? "ligado" : "desligado");
    Ritmo ritmo;
    ritmo_iniciar(&ritmo, fps_jogo, C3D_FrameCounter(0));
    medidor_iniciar(&medidor);
    ultimo_quadro = 0;
    float vezes = 1.0f;            // velocidade em que o ritmo e o som estão agora
    unsigned escondidos = 0;       // no avanço, quadros seguidos sem aparecer
    u32 ultima_tela = 0;           // atualização da tela em que saiu a última imagem
    // O botão que abriu o jogo, ou que fechou uma tela, só vale depois de solto.
    u32 presas = 0;
    bool prender = true;
    bool recomecar = false;

    while (aptMainLoop()) {
        hidScanInput();
        u32 apertadas = hidKeysHeld(), apertou;
        if (prender)
            presas = apertadas;
        prender = false;
        presas &= apertadas;
        teclas = atalhos_quadro(&atalhos, apertadas & ~presas, &apertou);
        if (apertou & 1u << ATALHO_FECHAR)
            break;

        Botao botoes[TELA_BOTOES];
        int total = botoes_da_pagina(botoes), toque = tela_jogo_tocou(total), dedo = tela_jogo_segurando();
        Botao tocado = toque >= 0 ? botoes[toque] : BOTAO_NENHUM;
        bool no_avancar = !mais && dedo >= 0 && botoes[dedo] == BOTAO_AVANCAR;
        velocidade_botao(&velocidade, no_avancar || (atalhos.ativos & 1u << ATALHO_AVANCAR),
                         tocado == BOTAO_AVANCAR || (apertou & 1u << ATALHO_AVANCAR));
        if (usar_atalhos(apertou) || tocar(tocado)) {
            prender = recomecar = true;
            continue;              // lê os botões de novo antes de rodar
        }
        if (recado_fim && svcGetSystemTick() > recado_fim) {
            recado_fim = 0;
            tela_jogo_mudou();
        }
        if (recomecar || vezes != velocidade_vezes(&velocidade)) {
            recomecar = false;
            vezes = velocidade_vezes(&velocidade);
            ritmo_velocidade(&ritmo, vezes, C3D_FrameCounter(0));
            audio_velocidade(vezes);
            ultimo_quadro = 0;
            escondidos = 0;
            tela_jogo_mudou();
        }

        // Quadro que não aparece: no avanço, porque passam vários por atualização da tela; fora dele, porque
        // está atrasado, e é o que segura a velocidade no Old. Ele roda inteiro, com som. Só em SNES e Mega
        // Drive o núcleo também deixa de desenhar.
        bool avancando = velocidade.avancando;
        bool pulou = avancando ? !velocidade_mostrar(&velocidade, escondidos, C3D_FrameCounter(0) != ultima_tela)
                               : pular && ritmo_pular(&ritmo, C3D_FrameCounter(0));
        nucleo_pular(pulou && pode_pular);

        u64 inicio = svcGetSystemTick();
        nucleo_quadro();
        float ms = (float)((svcGetSystemTick() - inicio) / CPU_TICKS_PER_MSEC);
        // No avanço, o som entra na fila junto com a imagem: um pedaço do tamanho normal por vez.
        if (!avancando || !pulou)
            audio_fim_do_quadro(escondidos + 1);
        escondidos = avancando && pulou ? escondidos + 1 : 0;
        // Alguns núcleos só descobrem se o jogo é de 50 ou 60 quadros depois de começar.
        const struct retro_system_timing *t = &nucleo_av()->timing;
        if (fabsf((float)t->fps - fps_jogo) > 0.5f) {
            fps_jogo = (float)t->fps;
            registrar("o jogo passou a %.2f quadros por segundo", fps_jogo);
            ritmo_iniciar(&ritmo, fps_jogo, C3D_FrameCounter(0));
            audio_jogo((float)t->sample_rate, fps_jogo);
            recomecar = true;
        }
        if (ultimo_quadro) {
            double intervalo = (inicio - ultimo_quadro) / (CPU_TICKS_PER_MSEC * 1000.0);
            if (avancando) {
                avancado[velocidade.avanco].segundos += intervalo;
                avancado[velocidade.avanco].quadros++;
            } else if (vezes == 1.0f) {
                // Só a velocidade normal entra no FPS médio.
                medidor.pulados += pulou;
                if (medidor_quadro(&medidor, intervalo, ms))
                    avisar_lentidao(ritmo_fps_real(fps_jogo));
            }
        }
        ultimo_quadro = inicio;

        if (!pulou && C3D_FrameBegin(0)) {
            // Os tempos são do quadro anterior: o da GPU só fecha quando este começa.
            custo.cpu += C3D_GetProcessingTime();
            custo.gpu += C3D_GetDrawingTime();
            custo.quadros++;
            video_desenhar_jogo();
            desenhar_baixo(nome);
            C3D_FrameEnd(0);
            ultima_tela = C3D_FrameCounter(0);
            // No máximo, nada mais espera a tela: sem isto, o sistema não teria vez para ver o botão HOME.
            if (vezes == 0)
                svcSleepThread(100000);
        }
        salvador_quadro();

        // Espera só o que falta: um quadro atrasado é compensado pelos seguintes.
        uint32_t alvo = ritmo_proximo(&ritmo, C3D_FrameCounter(0));
        while ((int32_t)(alvo - C3D_FrameCounter(0)) > 0)
            gspWaitForEvent(GSPGPU_EVENT_VBlank0, false);
    }
    registrar_avanco(fps_jogo);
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

    if (!salvador_abrir(p->rom, s)) {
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
    velocidade_ler(&velocidade, ajustes_do_jogo, CONFIG, s->id);
    atalhos_ler(&atalhos, CONFIG, s->id, novo_3ds, botoes_do_jogo());
    states_jogo(p->rom, s);
    pode_pular = s->pesado && nucleo_sabe_pular();
    mais = false;
    recado_fim = 0;
    tela_jogo_mudou();
    audio_jogo((float)av->timing.sample_rate, fps);

    em_jogo = true;
    rodar(caminho_nome(p->rom), fps);
    bool salvou = salvador_gravar("ao sair");
    em_jogo = false;
    audio_parar();

    registrar_custo();
    if (medidor.pulados)
        registrar("quadros pulados: %.0f%% (na tela: %.1f por segundo)", 100.0 * medidor.pulados / medidor.quadros,
                  medidor_fps(&medidor) * (1.0 - (double)medidor.pulados / medidor.quadros));
    registrar("FPS médio: %.1f em %.0f s; núcleo: %.1f ms por quadro, pior %.1f ms; som falhou %u vezes",
              medidor_fps(&medidor), medidor.segundos, medidor_ms(&medidor), medidor.ms_pior, audio_falhas());
    salvador_fechar();
    nucleo_fechar();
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
