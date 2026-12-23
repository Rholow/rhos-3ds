#include "audio.h"
#include "ritmo.h"

#include <3ds.h>
#include <string.h>

#define CANAL        0
#define BLOCOS       16
#define BLOCO_MAX    1024          // quadros de som por bloco (32 kHz: 533 por quadro do jogo)
#define ALVO_QUADROS 3.0f          // atraso do som: 3 quadros do jogo, 50 ms
#define ALVO_MAXIMO  6.0f          // no avanço máximo, a velocidade varia mais
#define ABAFADO      0.3f          // volume no avanço
#define ABAFADO_HZ   2000.0f       // e só as frequências abaixo desta
#define SUBIDA       160           // amostras da subida de volume depois de um silêncio

static bool ligado, tocando;
static ndspWaveBuf blocos[BLOCOS];
static int16_t *memoria;
static int bloco;                  // o que está sendo preenchido
static size_t cheio;               // quadros de som já nele
static float taxa_normal, quadro_normal; // amostras por segundo e por quadro do jogo
static float taxa_base, alvo;
static float duracao, duracao_normal;    // de um quadro do jogo, em ticks: na velocidade atual e na normal
static float vezes = 1.0f;         // velocidade do jogo; 0: avanço máximo
static SomReduzido reduzido;       // só no avanço
static SomTaxa taxa_som;
static u64 quadro_anterior;
static unsigned falhas;
static int subida;                 // amostras que faltam para o volume cheio

bool audio_iniciar(void)
{
    if (R_FAILED(ndspInit()))
        return false;
    memoria = linearAlloc(BLOCOS * BLOCO_MAX * 2 * sizeof(int16_t));
    if (!memoria) {
        ndspExit();
        return false;
    }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ligado = true;
    return true;
}

void audio_encerrar(void)
{
    if (!ligado)
        return;
    audio_parar();
    ndspExit();
    linearFree(memoria);
    ligado = false;
}

bool audio_ligado(void) { return ligado; }
unsigned audio_falhas(void) { return falhas; }

void audio_parar(void)
{
    if (!ligado)
        return;
    ndspChnWaveBufClear(CANAL);
    ndspChnSetPaused(CANAL, true);
    memset(blocos, 0, sizeof blocos);
    for (int i = 0; i < BLOCOS; i++)
        blocos[i].data_pcm16 = memoria + i * BLOCO_MAX * 2;
    bloco = 0;
    cheio = 0;
    tocando = false;
    subida = SUBIDA;
    quadro_anterior = 0;
}

void audio_jogo(float taxa, float fps_jogo)
{
    if (!ligado)
        return;
    // O jogo de 60,1 quadros roda a 59,8 na tela: o som acompanha a mesma diferença.
    taxa_normal = taxa * ritmo_fps_real(fps_jogo) / fps_jogo;
    quadro_normal = taxa / fps_jogo;
    duracao_normal = SYSCLOCK_ARM11 / ritmo_fps_real(fps_jogo);
    falhas = 0;
    ndspChnReset(CANAL);
    ndspChnSetInterp(CANAL, NDSP_INTERP_POLYPHASE);
    ndspChnSetFormat(CANAL, NDSP_FORMAT_STEREO_PCM16);
    audio_velocidade(1.0f);
    audio_parar();
}

static bool avanco(void) { return vezes == 0 || vezes > 1.0f; }

void audio_velocidade(float nova)
{
    if (!ligado)
        return;
    vezes = nova;
    float devagar = avanco() ? 1.0f : vezes;
    taxa_base = taxa_normal * devagar;
    duracao = duracao_normal / devagar;
    alvo = (vezes == 0 ? ALVO_MAXIMO : ALVO_QUADROS) * quadro_normal;
    som_iniciar(&taxa_som, alvo);
    som_reduzido_iniciar(&reduzido, vezes == 0 ? ALVO_QUADROS : vezes);
    quadro_anterior = 0;
    float volume = avanco() ? ABAFADO : 1.0f, mix[12] = { volume, volume };
    ndspChnSetMix(CANAL, mix);
    ndspChnSetRate(CANAL, taxa_base);
    if (avanco())
        ndspChnIirMonoSetParamsLowPassFilter(CANAL, ABAFADO_HZ);
    ndspChnIirMonoSetEnable(CANAL, avanco());
}

static bool livre(const ndspWaveBuf *b)
{
    return b->status == NDSP_WBUF_FREE || b->status == NDSP_WBUF_DONE;
}

static void enviar(void)
{
    if (!cheio)
        return;
    ndspWaveBuf *b = &blocos[bloco];
    b->nsamples = cheio;
    DSP_FlushDataCache(b->data_vaddr, cheio * 2 * sizeof(int16_t));
    ndspChnWaveBufAdd(CANAL, b);
    bloco = (bloco + 1) % BLOCOS;
    cheio = 0;
}

static void juntar(const int16_t *amostras, size_t quadros)
{
    while (quadros) {
        if (!livre(&blocos[bloco]))
            return;                // fila cheia: descarta, para o atraso não crescer
        size_t n = BLOCO_MAX - cheio;
        if (n > quadros)
            n = quadros;
        int16_t *destino = blocos[bloco].data_pcm16 + cheio * 2;
        memcpy(destino, amostras, n * 2 * sizeof(int16_t));
        for (size_t i = 0; i < n && subida > 0; i++, subida--) {
            destino[i * 2] = destino[i * 2] * (SUBIDA - subida) / SUBIDA;
            destino[i * 2 + 1] = destino[i * 2 + 1] * (SUBIDA - subida) / SUBIDA;
        }
        cheio += n;
        amostras += n * 2;
        quadros -= n;
        if (cheio == BLOCO_MAX)
            enviar();
    }
}

void audio_receber(const int16_t *amostras, size_t quadros)
{
    if (!ligado)
        return;
    if (!avanco()) {
        juntar(amostras, quadros);
        return;
    }
    static int16_t menos[512 * 2];
    while (quadros) {
        size_t n = quadros < 512 ? quadros : 512;
        juntar(menos, som_reduzir(&reduzido, amostras, n, menos));
        amostras += n * 2;
        quadros -= n;
    }
}

static float na_fila(void)
{
    float total = 0;
    for (int i = 0; i < BLOCOS; i++)
        if (!livre(&blocos[i]))
            total += blocos[i].nsamples;
    float tocado = tocando ? ndspChnGetSamplePos(CANAL) : 0;
    return total > tocado ? total - tocado : 0;
}

void audio_fim_do_quadro(unsigned quadros)
{
    if (!ligado)
        return;
    u64 tick = svcGetSystemTick();
    // Tempo passado, em quadros normais, e quantos quadros de som ficaram para ele.
    float tempo = quadro_anterior ? (float)(tick - quadro_anterior) / duracao : 0;
    float com_som = avanco() ? quadros / reduzido.fator : quadros;
    float atraso = tempo > 0 ? tempo / com_som : 1.0f;
    quadro_anterior = tick;
    float antes = na_fila();
    if (tocando && antes <= 0) {
        // Esvaziou: junta de novo um pouco de som antes de voltar, com o volume subindo.
        falhas += vezes == 1.0f;   // no avanço e na câmera lenta não diz nada do desempenho
        ndspChnSetPaused(CANAL, true);
        tocando = false;
        subida = SUBIDA;
        for (size_t i = 0; i < cheio && subida > 0; i++, subida--) {
            int16_t *d = blocos[bloco].data_pcm16 + i * 2;
            d[0] = d[0] * (SUBIDA - subida) / SUBIDA;
            d[1] = d[1] * (SUBIDA - subida) / SUBIDA;
        }
    }
    enviar();
    float agora = na_fila();
    if (!tocando) {
        if (agora < alvo)
            return;
        taxa_som.fila = agora;     // o atraso médio continua: jogo lento volta já na taxa certa
        tocando = true;
        ndspChnSetPaused(CANAL, false);
    }
    if (vezes == 0 && tempo > 0)
        som_seguir(&reduzido, quadros / tempo, agora, alvo);
    ndspChnSetRate(CANAL, taxa_base * som_taxa(&taxa_som, agora, alvo, atraso));
}
