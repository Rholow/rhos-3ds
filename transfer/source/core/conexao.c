#include "conexao.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define JANELA     (64 * 1024)
#define REPETIR_MS 60000 // o mesmo IP recusado só volta ao log depois disto

bool conexao_passageiro(int erro)
{
    return erro == EAGAIN || erro == EWOULDBLOCK || erro == EINTR;
}

static bool nao_bloquear(int fd)
{
    return fcntl(fd, F_SETFL, O_NONBLOCK) >= 0;
}

int conexao_escutar(uint32_t ip, int porta, int fila)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;

    // Ao reabrir logo depois de uma queda, a porta ainda está presa às conexões antigas.
    // Sem isto, o endereço mudaria e a página aberta no celular pararia de funcionar.
    int sim = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &sim, sizeof sim);

    struct sockaddr_in local = {0};
    local.sin_family = AF_INET;
    local.sin_port = htons(porta);
    local.sin_addr.s_addr = ip;
    if (bind(fd, (struct sockaddr *)&local, sizeof local) == 0 && listen(fd, fila) == 0 && nao_bloquear(fd))
        return fd;

    int erro = errno;
    close(fd);
    errno = erro;
    return -1;
}

static void registrar_recusa(const Ambiente *a, Recusado *r, uint32_t ip)
{
    uint64_t agora = a->relogio_ms();
    if (ip == r->ip && agora < r->ate_ms)
        return;
    r->ip = ip;
    r->ate_ms = agora + REPETIR_MS;
    uint8_t b[4];
    memcpy(b, &ip, sizeof b);
    ambiente_registrar(a, "Conexão recusada: %u.%u.%u.%u não é da rede local", b[0], b[1], b[2], b[3]);
}

Aceitar conexao_aceitar(const Ambiente *a, int escuta, Recusado *recusado, int *fd, uint32_t *ip)
{
    struct sockaddr_in quem = {0};
    socklen_t tamanho = sizeof quem;
    int novo = accept(escuta, (struct sockaddr *)&quem, &tamanho);
    if (novo < 0)
        return conexao_passageiro(errno) || errno == ECONNABORTED ? ACEITAR_NADA : ACEITAR_FALHOU;

    *ip = quem.sin_addr.s_addr;
    bool local = ambiente_permitido(a, *ip);
    if (!local)
        registrar_recusa(a, recusado, *ip);
    if (!local || !nao_bloquear(novo)) {
        close(novo);
        return ACEITAR_NADA;
    }
    *fd = novo;
    return ACEITAR_OK;
}

int conexao_janela(int fd)
{
    // O 3DS recusa quando falta memória do soc: aí tenta a metade.
    for (int janela = JANELA; janela >= JANELA / 4; janela /= 2)
        if (setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &janela, sizeof janela) == 0)
            break;
    int valor = 0;
    socklen_t tamanho = sizeof valor;
    return getsockopt(fd, SOL_SOCKET, SO_RCVBUF, &valor, &tamanho) == 0 ? valor : 0;
}
