#include "audio.h"
#include "ritmo.h"

#include <3ds.h>
#include <string.h>

#define CANAL        0
#define BLOCOS       16
#define BLOCO_MAX    1024          // quadros de som por bloco (32 kHz: 533 por quadro do jogo)
#define ALVO_QUADROS 3.0f          // atraso do som: 3 quadros do jogo, 50 ms
#define SUBIDA       160           // amostras da subida de volume depois de um silêncio

static bool ligado, tocando;
static ndspWaveBuf blocos[BLOCOS];
static int16_t *memoria;
static int bloco;                  // o que está sendo preenchido
static size_t cheio;               // quadros de som já nele
static float taxa_base, alvo, duracao;   // duracao: de um quadro do jogo, em ticks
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
    taxa_base = taxa * ritmo_fps_real(fps_jogo) / fps_jogo;
    alvo = ALVO_QUADROS * taxa / fps_jogo;
    duracao = SYSCLOCK_ARM11 / ritmo_fps_real(fps_jogo);
    som_iniciar(&taxa_som, alvo);
    falhas = 0;
    ndspChnReset(CANAL);
    ndspChnSetInterp(CANAL, NDSP_INTERP_POLYPHASE);
    ndspChnSetFormat(CANAL, NDSP_FORMAT_STEREO_PCM16);
    ndspChnSetRate(CANAL, taxa_base);
    float mix[12] = { 1.0f, 1.0f };
    ndspChnSetMix(CANAL, mix);
    audio_parar();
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

void audio_receber(const int16_t *amostras, size_t quadros)
{
    while (ligado && quadros) {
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

static float na_fila(void)
{
    float total = 0;
    for (int i = 0; i < BLOCOS; i++)
        if (!livre(&blocos[i]))
            total += blocos[i].nsamples;
    float tocado = tocando ? ndspChnGetSamplePos(CANAL) : 0;
    return total > tocado ? total - tocado : 0;
}

void audio_fim_do_quadro(void)
{
    if (!ligado)
        return;
    u64 tick = svcGetSystemTick();
    float atraso = quadro_anterior ? (float)(tick - quadro_anterior) / duracao : 1.0f;
    quadro_anterior = tick;
    float antes = na_fila();
    if (tocando && antes <= 0) {
        // Esvaziou: junta de novo um pouco de som antes de voltar, com o volume subindo.
        falhas++;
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
    ndspChnSetRate(CANAL, taxa_base * som_taxa(&taxa_som, agora, alvo, atraso));
}
