#include "rede.h"
#include "config.h"
#include "log.h"
#include "pagina.h"

#include <3ds.h>
#include <errno.h>
#include <malloc.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SOC_ALINHAMENTO 0x1000
#define SOC_TAMANHO     0x100000 // 1 MB
#define PILHA           0x8000   // 32 KB
#define INTERVALO_MS    2000     // entre tentativas e entre conferências do Wi-Fi
#define ESPERA_MS       100      // o máximo que a thread demora para notar a saída
#define SAIDA_NS        5000000000ULL
#define DESTINOS        "sdmc:/3ds/3ds-transfer/destinos.ini"
#define CONFIG          "sdmc:/3ds/3ds-transfer/config.ini"

static LightLock s_trava;
static RedeSituacao s_situacao;
static LightEvent s_sair;
static atomic_bool s_cancelar;
static atomic_bool s_ftp; // o que o dono escolheu; a thread de rede põe em prática
static Config s_config;   // o que está gravado
static Thread s_thread;
static u32 *s_soc_memoria;
static bool s_ac_aberto;
static bool s_ndm_aberto;
static Pagina s_pagina;
static Destinos s_destinos;
static Servidor s_servidor; // com os buffers do envio: não cabe na pilha

static void publicar(RedeEstado estado, RedeMotivo motivo, const char *endereco, const EnvioSituacao *envio)
{
    LightLock_Lock(&s_trava);
    if (envio)
        s_situacao.envio = *envio;
    s_situacao.estado = estado;
    s_situacao.motivo = motivo;
    strlcpy(s_situacao.endereco, endereco, sizeof s_situacao.endereco);
    if (!endereco[0]) {
        s_situacao.ftp_endereco[0] = '\0';
        s_situacao.ftp_falhou = false;
    }
    LightLock_Unlock(&s_trava);
}

RedeSituacao rede_situacao(void)
{
    LightLock_Lock(&s_trava);
    RedeSituacao copia = s_situacao;
    LightLock_Unlock(&s_trava);
    copia.ftp = atomic_load(&s_ftp);
    return copia;
}

// Só a thread de rede muda a situação, então ela pode ler sem a trava.
static void sem_rede(RedeMotivo motivo, const char *texto, long codigo)
{
    // Uma linha por mudança, e não uma a cada tentativa.
    if (s_situacao.estado != REDE_SEM_REDE || s_situacao.motivo != motivo)
        log_escrever("Sem rede: %s (%08lX)", texto, codigo);
    publicar(REDE_SEM_REDE, motivo, "", NULL);
}

static bool wifi_ligado(void)
{
    // Sem o serviço ac, quem decide é o IP.
    u32 ponto = 0;
    return !s_ac_aberto || (R_SUCCEEDED(ACU_GetWifiStatus(&ponto)) && ponto != 0);
}

static uint64_t relogio_ms(void)
{
    return osGetTime();
}

static void registrar(const char *linha)
{
    log_escrever("%s", linha);
}

// Impede que StreetPass, SpotPass e outros serviços do sistema usem o Wi-Fi no meio de um envio.
// Se o sistema não deixar, o app funciona do mesmo jeito.
static void reservar_wifi(void)
{
    if (!s_ndm_aberto)
        return;
    Result rc = NDMU_EnterExclusiveState(NDM_EXCLUSIVE_STATE_INFRASTRUCTURE);
    if (R_SUCCEEDED(rc))
        rc = NDMU_LockState();
    if (R_FAILED(rc))
        log_escrever("O Wi-Fi não ficou só para o app (%08lX)", rc);
}

static void liberar_wifi(void)
{
    if (!s_ndm_aberto)
        return;
    NDMU_UnlockState();
    NDMU_LeaveExclusiveState();
}

static RedeEstado estado_atual(const EnvioSituacao *envio)
{
    switch (envio->fase) {
    case ENVIO_RECEBENDO: return REDE_RECEBENDO;
    case ENVIO_CONCLUIDO: return REDE_CONCLUIDO;
    case ENVIO_FALHOU:    return REDE_ENVIO_FALHOU;
    case ENVIO_NENHUM:    break;
    }
    return servidor_conectado(&s_servidor) ? REDE_CONECTADO : REDE_AGUARDANDO;
}

void rede_cancelar(void)
{
    atomic_store(&s_cancelar, true);
}

void rede_alternar_ftp(void)
{
    atomic_store(&s_ftp, !atomic_load(&s_ftp)); // só a thread da tela muda
}

static void guardar_ftp(void)
{
    bool ftp = atomic_load(&s_ftp);
    if (ftp == s_config.ftp)
        return;
    s_config.ftp = ftp;
    log_escrever("FTP %s", ftp ? "ligado" : "desligado");
    if (!config_salvar(&s_config, CONFIG))
        log_escrever("O config.ini não pôde ser gravado");
}

// Deixa o FTP como o dono escolheu. Se a porta não abrir, tenta de novo de tempos em tempos.
static void acertar_ftp(u32 ip)
{
    static u64 tentar_ms;
    guardar_ftp();
    bool aberto = ftp_aberto(&s_servidor.ftp), falhou = s_situacao.ftp_falhou;
    if (!s_config.ftp) {
        if (aberto)
            servidor_ftp_desligar(&s_servidor);
        aberto = falhou = false;
        tentar_ms = 0;
    } else if (!aberto && osGetTime() >= tentar_ms) {
        aberto = servidor_ftp_ligar(&s_servidor);
        tentar_ms = osGetTime() + INTERVALO_MS;
        if (!aberto && !falhou)
            log_escrever("O FTP não abriu a porta %d (%d)", FTP_PORTA, errno);
        falhou = !aberto;
    }

    char endereco[ENDERECO_TAMANHO] = "";
    if (aberto)
        endereco_montar(endereco, sizeof endereco, "ftp", ip, FTP_PORTA);
    if (falhou == s_situacao.ftp_falhou && strcmp(endereco, s_situacao.ftp_endereco) == 0)
        return;
    if (aberto)
        log_escrever("FTP em %s", endereco);
    LightLock_Lock(&s_trava);
    s_situacao.ftp_falhou = falhou;
    strlcpy(s_situacao.ftp_endereco, endereco, sizeof s_situacao.ftp_endereco);
    LightLock_Unlock(&s_trava);
}

// Atende até a rede cair ou o app sair. Devolve o motivo, para quem estiver no meio de um envio.
static const char *atender(u32 ip, const char *endereco)
{
    u64 conferir_ms = osGetTime() + INTERVALO_MS;
    while (!LightEvent_TryWait(&s_sair)) {
        if (atomic_exchange(&s_cancelar, false))
            servidor_cancelar(&s_servidor, "Cancelado no 3DS");
        acertar_ftp(ip);
        if (!servidor_passo(&s_servidor, ESPERA_MS)) {
            sem_rede(REDE_FALHOU, "o servidor parou", errno);
            return "A rede do 3DS falhou";
        }
        EnvioSituacao envio;
        servidor_envio(&s_servidor, &envio);
        publicar(estado_atual(&envio), REDE_PROCURANDO, endereco, &envio);

        u64 agora = osGetTime();
        if (agora >= conferir_ms) {
            if (!wifi_ligado() || (u32)gethostid() != ip) {
                sem_rede(REDE_WIFI_DESLIGADO, "o Wi-Fi caiu ou mudou de IP", 0);
                return "O Wi-Fi do 3DS caiu";
            }
            conferir_ms = agora + INTERVALO_MS;
        }
    }
    return "O 3ds-transfer foi fechado";
}

// Uma tentativa completa: abre o soc, atende e fecha tudo de novo.
static void tentar(void)
{
    if (!wifi_ligado()) {
        sem_rede(REDE_WIFI_DESLIGADO, "Wi-Fi desligado ou sem conexão", 0);
        return;
    }

    Result rc = socInit(s_soc_memoria, SOC_TAMANHO);
    if (rc != 0) {
        sem_rede(REDE_FALHOU, "socInit falhou", rc);
        return;
    }

    const ServidorConfig config = {
        .pagina = s_pagina.texto,
        .pagina_tamanho = s_pagina.tamanho,
        .destinos = &s_destinos,
        .ambiente = {.raiz = "sdmc:/", .relogio_ms = relogio_ms, .registrar = registrar},
    };
    u32 ip = (u32)gethostid();
    if (!endereco_ip_valido(ip)) {
        sem_rede(REDE_WIFI_DESLIGADO, "sem IP", ip);
    } else if (!endereco_rede_local(ip)) {
        // O servidor recusaria todo mundo: melhor avisar do que mostrar um QR Code que não abre.
        sem_rede(REDE_NAO_LOCAL, "o IP não é de uma rede local", ip);
    } else if (!servidor_abrir(&s_servidor, &config, ip)) {
        if (errno == EADDRINUSE)
            sem_rede(REDE_PORTAS_OCUPADAS, "portas 8080 a 8089 ocupadas", errno);
        else
            sem_rede(REDE_FALHOU, "nenhuma porta abriu", errno);
    } else {
        reservar_wifi();
        char endereco[ENDERECO_TAMANHO];
        endereco_montar(endereco, sizeof endereco, "http", ip, s_servidor.porta);
        log_escrever("Servidor em %s%s", endereco,
                     s_servidor.porta == SERVIDOR_PORTA ? "" : " (as portas anteriores não abriram)");
        servidor_fechar(&s_servidor, atender(ip, endereco));
        // A tela conta o que houve com o envio que estava no meio.
        EnvioSituacao envio;
        servidor_envio(&s_servidor, &envio);
        publicar(s_situacao.estado, s_situacao.motivo, "", &envio);
        liberar_wifi();
    }
    socExit();
}

static void ler_destinos(void)
{
    switch (destinos_carregar(&s_destinos, DESTINOS)) {
    case DESTINOS_LIDOS:   log_escrever("destinos.ini: %d destinos", s_destinos.total); break;
    case DESTINOS_CRIADOS: log_escrever("destinos.ini criado com os padrões"); break;
    case DESTINOS_PADRAO:  log_escrever("destinos.ini ilegível ou vazio: valem os padrões"); break;
    }
    if (s_destinos.recusados > 0)
        log_escrever("destinos.ini: %d sem pasta válida, com nome repetido ou além do limite", s_destinos.recusados);
}

static void thread_rede(void *arg)
{
    (void)arg;
    // A libctru monta os caminhos de arquivo num espaço único para o app inteiro:
    // com o app aberto, só esta thread mexe no microSD.
    ler_destinos();
    pagina_carregar(&s_pagina);
    s_ac_aberto = R_SUCCEEDED(acInit());
    s_ndm_aberto = R_SUCCEEDED(ndmuInit());
    do {
        tentar();
        guardar_ftp();
    } while (LightEvent_WaitTimeout(&s_sair, INTERVALO_MS * 1000000LL));
    guardar_ftp(); // X logo antes de sair
    if (s_ndm_aberto)
        ndmuExit();
    if (s_ac_aberto)
        acExit();
    pagina_liberar(&s_pagina);
}

void rede_iniciar(bool novo_3ds)
{
    LightLock_Init(&s_trava);
    LightEvent_Init(&s_sair, RESET_STICKY);
    config_carregar(&s_config, CONFIG); // antes da thread: a tela já abre mostrando se o FTP está ligado
    atomic_store(&s_ftp, s_config.ftp);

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
