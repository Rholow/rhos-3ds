#include "salvador.h"
#include "nucleo.h"
#include "registro.h"
#include "saves.h"
#include "tela.h"

#include <3ds.h>
#include <stdio.h>

#define SAVES 2                    // o save do jogo e o relógio do cartucho
#define INTERVALO (60ull * SYSCLOCK_ARM11)
#define PILHA (32 * 1024)

static Save saves[SAVES];
static u64 ultima;                 // última vez em que o save foi conferido
static bool falhou;

// Gravação com o jogo rodando. Enquanto `tarefa` existe, os saves marcados são só dela.
static Thread tarefa;
static bool na_tarefa[SAVES];
static SaveResultado resultado[SAVES];
static volatile bool pronta;

static void anotar(int i, SaveResultado r, const char *quando)
{
    if (r == SAVE_GRAVADO)
        registrar("save gravado (%s): %s", quando, saves[i].arquivo);
    else if (r == SAVE_ERRO)
        registrar("ERRO: não consegui gravar o save (%s): %s", quando, saves[i].arquivo);
    if (r == SAVE_NADA || falhou == (r == SAVE_ERRO))
        return;
    falhou = r == SAVE_ERRO;
    tela_jogo_mudou();
}

static void gravar_copias(void *dado)
{
    (void)dado;
    for (int i = 0; i < SAVES; i++)
        if (na_tarefa[i])
            resultado[i] = save_gravar_copia(&saves[i]);
    pronta = true;
}

static void esperar_tarefa(void)
{
    if (!tarefa)
        return;
    threadJoin(tarefa, U64_MAX);
    threadFree(tarefa);
    tarefa = NULL;
    for (int i = 0; i < SAVES; i++)
        if (na_tarefa[i])
            anotar(i, resultado[i], "a cada 60 s");
}

bool salvador_abrir(const char *rom, const Sistema *s)
{
    static const struct { const char *tipo; unsigned memoria; } TIPOS[SAVES] = {
        { "srm", RETRO_MEMORY_SAVE_RAM }, { "rtc", RETRO_MEMORY_RTC },
    };
    char pasta[96];
    snprintf(pasta, sizeof pasta, PASTA_EMU "/saves/%s", s->id);
    falhou = false;
    for (int i = 0; i < SAVES; i++) {
        SaveResultado r = save_abrir(&saves[i], pasta, rom, TIPOS[i].tipo, retro_get_memory_data(TIPOS[i].memoria),
                                     retro_get_memory_size(TIPOS[i].memoria));
        if (r == SAVE_ERRO) {
            registrar("ERRO: o save existe, mas não deu para ler: %s", saves[i].arquivo);
            salvador_fechar();
            return false;
        }
        if (r == SAVE_CARREGADO)
            registrar("save: %s", saves[i].arquivo);
        else if (i == 0)
            registrar("save: %s", saves[i].memoria ? "ainda não existe" : "este jogo não usa");
    }
    ultima = svcGetSystemTick();
    return true;
}

bool salvador_gravar(const char *quando)
{
    esperar_tarefa();
    bool ok = true;
    for (int i = 0; i < SAVES; i++) {
        SaveResultado r = save_gravar(&saves[i]);
        anotar(i, r, quando);
        ok = ok && r != SAVE_ERRO;
    }
    ultima = svcGetSystemTick();
    return ok;
}

void salvador_quadro(void)
{
    if (tarefa) {
        if (pronta)
            esperar_tarefa();
        return;
    }
    u64 agora = svcGetSystemTick();
    if (agora - ultima < INTERVALO)
        return;
    ultima = agora;
    bool mudou = false;
    for (int i = 0; i < SAVES; i++)
        mudou |= na_tarefa[i] = save_copiar(&saves[i]);
    if (!mudou)
        return;
    // Mais prioridade que o jogo: quase todo o tempo é espera pelo microSD, e num jogo lento uma tarefa
    // menos importante nunca teria vez.
    s32 prioridade = 0x30;
    svcGetThreadPriority(&prioridade, CUR_THREAD_HANDLE);
    pronta = false;
    tarefa = threadCreate(gravar_copias, NULL, PILHA, prioridade - 1, -2, false);
    if (!tarefa)
        salvador_gravar("a cada 60 s");
}

bool salvador_falhou(void) { return falhou; }

void salvador_fechar(void)
{
    esperar_tarefa();
    for (int i = 0; i < SAVES; i++)
        save_fechar(&saves[i]);
}
