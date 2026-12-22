#include "rede.h"
#include "log.h"
#include "servidor.h"

#include <3ds.h>
#include <errno.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SOC_ALINHAMENTO 0x1000
#define SOC_TAMANHO     0x100000 // 1 MB
#define PILHA           0x8000   // 32 KB
#define INTERVALO_MS    2000     // entre tentativas e entre conferências do Wi-Fi
#define ESPERA_MS       100      // o máximo que a thread demora para notar a saída
#define SAIDA_NS        5000000000ULL

static LightLock s_trava;
static RedeSituacao s_situacao;
static LightEvent s_sair;
static Thread s_thread;
static u32 *s_soc_memoria;
static bool s_ac_aberto;

static void publicar(RedeEstado estado, RedeMotivo motivo, const char *endereco)
{
    LightLock_Lock(&s_trava);
    s_situacao.estado = estado;
    s_situacao.motivo = motivo;
    strlcpy(s_situacao.endereco, endereco, sizeof s_situacao.endereco);
    LightLock_Unlock(&s_trava);
}

RedeSituacao rede_situacao(void)
{
    LightLock_Lock(&s_trava);
    RedeSituacao copia = s_situacao;
    LightLock_Unlock(&s_trava);
    return copia;
}

// Só a thread de rede muda a situação, então ela pode ler sem a trava.
static void sem_rede(RedeMotivo motivo, const char *texto, long codigo)
{
    // Uma linha por mudança, e não uma a cada tentativa.
    if (s_situacao.estado != REDE_SEM_REDE || s_situacao.motivo != motivo)
        log_escrever("Sem rede: %s (%08lX)", texto, codigo);
    publicar(REDE_SEM_REDE, motivo, "");
}

static bool wifi_ligado(void)
{
    // Sem o serviço ac, quem decide é o IP.
    u32 ponto = 0;
    return !s_ac_aberto || (R_SUCCEEDED(ACU_GetWifiStatus(&ponto)) && ponto != 0);
}

// Atende até a rede cair ou o app sair.
static void atender(Servidor *servidor, u32 ip, const char *endereco)
{
    u64 conferir_ms = osGetTime() + INTERVALO_MS;
    while (!LightEvent_TryWait(&s_sair)) {
        u64 agora = osGetTime();
        if (!servidor_passo(servidor, agora, ESPERA_MS)) {
            sem_rede(REDE_FALHOU, "o servidor parou", errno);
            return;
        }
        publicar(servidor_conectado(servidor, agora) ? REDE_CONECTADO : REDE_AGUARDANDO,
                 REDE_PROCURANDO, endereco);

        if (agora >= conferir_ms) {
            if (!wifi_ligado() || (u32)gethostid() != ip) {
                sem_rede(REDE_WIFI_DESLIGADO, "o Wi-Fi caiu ou mudou de IP", 0);
                return;
            }
            conferir_ms = agora + INTERVALO_MS;
        }
    }
}

// Uma tentativa completa: abre o soc, atende e fecha tudo de novo.
static void tentar(void)
{
    if (!wifi_ligado()) {
        sem_rede(REDE_WIFI_DESLIGADO, "Wi-Fi desligado ou sem conexão", 0);
        return;
    }

    Result rc = socInit(s_soc_memoria, SOC_TAMANHO);
    if (R_FAILED(rc)) {
        sem_rede(REDE_FALHOU, "socInit falhou", rc);
        return;
    }

    u32 ip = (u32)gethostid();
    Servidor servidor;
    if (!endereco_ip_valido(ip)) {
        sem_rede(REDE_WIFI_DESLIGADO, "sem IP", ip);
    } else if (!servidor_abrir(&servidor, ip)) {
        if (errno == EADDRINUSE)
            sem_rede(REDE_PORTAS_OCUPADAS, "portas 8080 a 8089 ocupadas", errno);
        else
            sem_rede(REDE_FALHOU, "nenhuma porta abriu", errno);
    } else {
        char endereco[ENDERECO_TAMANHO];
        endereco_montar(endereco, sizeof endereco, ip, servidor.porta);
        log_escrever("Servidor em %s%s", endereco,
                     servidor.porta == SERVIDOR_PORTA ? "" : " (as portas anteriores não abriram)");
        atender(&servidor, ip, endereco);
        servidor_fechar(&servidor);
    }
    socExit();
}

static void thread_rede(void *arg)
{
    (void)arg;
    s_ac_aberto = R_SUCCEEDED(acInit());
    do
        tentar();
    while (LightEvent_WaitTimeout(&s_sair, INTERVALO_MS * 1000000LL));
    if (s_ac_aberto)
        acExit();
}

void rede_iniciar(bool novo_3ds)
{
    LightLock_Init(&s_trava);
    LightEvent_Init(&s_sair, RESET_STICKY);

    s_soc_memoria = memalign(SOC_ALINHAMENTO, SOC_TAMANHO);
    if (!s_soc_memoria) {
        sem_rede(REDE_FALHOU, "sem memória para o soc", 0);
        return;
    }

    // Um nível acima da tela: quase sempre está esperando a rede, e quando chega algo passa na frente.
    s32 prioridade = 0x30;
    svcGetThreadPriority(&prioridade, CUR_THREAD_HANDLE);
    if (prioridade > 0x18)
        prioridade--;

    // Núcleo 2 só existe no New. Se o sistema não deixar usar, vale o mesmo núcleo da tela.
    int nucleo = 2;
    if (novo_3ds)
        s_thread = threadCreate(thread_rede, NULL, PILHA, prioridade, nucleo, false);
    if (!s_thread) {
        nucleo = 0;
        s_thread = threadCreate(thread_rede, NULL, PILHA, prioridade, nucleo, false);
    }
    if (s_thread)
        log_escrever("Thread de rede: núcleo %d, prioridade 0x%lX", nucleo, prioridade);
    else
        sem_rede(REDE_FALHOU, "a thread de rede não abriu", 0);
}

void rede_encerrar(void)
{
    if (s_thread) {
        LightEvent_Signal(&s_sair);
        // O fim do tempo de espera volta como código positivo: só 0 quer dizer que terminou.
        if (threadJoin(s_thread, SAIDA_NS) != 0) {
            // A memória do soc ainda está em uso: não pode ser liberada.
            log_escrever("A thread de rede não terminou a tempo");
            return;
        }
        threadFree(s_thread);
        s_thread = NULL;
    }
    free(s_soc_memoria);
    s_soc_memoria = NULL;
}
