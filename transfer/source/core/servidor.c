#include "servidor.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PRAZO_PEDIDO_MS     10000 // para o pedido chegar inteiro
#define PRAZO_FECHAMENTO_MS 2000  // para o navegador fechar depois da resposta
#define MOSTRAR_CONEXAO_MS  5000

#define CORPO                                                                      \
    "<!DOCTYPE html><html lang=\"pt-BR\"><head><meta charset=\"utf-8\">"           \
    "<meta name=\"viewport\" content=\"width=device-width\">"                      \
    "<title>3ds-transfer</title></head>"                                           \
    "<body style=\"font-family:sans-serif;text-align:center;margin-top:20vh\">"    \
    "<h1>3ds-transfer</h1><p>Conectado ao 3DS.</p></body></html>"

static const char RESPOSTA[] =
    "HTTP/1.1 200 OK\r\n"
    "Content-Type: text/html; charset=utf-8\r\n"
    "Cache-Control: no-store\r\n"
    "Connection: close\r\n"
    "\r\n" CORPO;

static bool nao_bloquear(int fd)
{
    return fcntl(fd, F_SETFL, O_NONBLOCK) >= 0;
}

static int abrir_porta(uint32_t ip, int porta)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;

    struct sockaddr_in local = {0};
    local.sin_family = AF_INET;
    local.sin_port = htons(porta);
    local.sin_addr.s_addr = ip;
    if (bind(fd, (struct sockaddr *)&local, sizeof local) == 0 &&
        listen(fd, SERVIDOR_CLIENTES) == 0 && nao_bloquear(fd))
        return fd;

    int erro = errno;
    close(fd);
    errno = erro;
    return -1;
}

bool servidor_abrir(Servidor *s, uint32_t ip)
{
    memset(s, 0, sizeof *s);
    s->escuta = -1;
    for (int i = 0; i < SERVIDOR_CLIENTES; i++)
        s->clientes[i].fd = -1;

    for (int i = 0; i < SERVIDOR_PORTAS && s->escuta < 0; i++) {
        s->porta = SERVIDOR_PORTA + i;
        s->escuta = abrir_porta(ip, s->porta);
    }
    return s->escuta >= 0;
}

static void cliente_fechar(ServidorCliente *c)
{
    close(c->fd);
    c->fd = -1;
}

static void cliente_atender(ServidorCliente *c, uint64_t agora_ms)
{
    char dados[1024];
    ssize_t n = recv(c->fd, dados, sizeof dados, 0);
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
        return;
    if (n <= 0) {
        cliente_fechar(c);
        return;
    }
    if (c->respondido)
        return;

    for (ssize_t i = 0; i < n && c->fim < 4; i++) {
        if (dados[i] == "\r\n\r\n"[c->fim])
            c->fim++;
        else
            c->fim = dados[i] == '\r';
    }
    if (c->fim < 4)
        return;

    // A resposta é pequena e a conexão acabou de abrir: cabe inteira num envio só.
    ssize_t tamanho = sizeof RESPOSTA - 1;
    if (send(c->fd, RESPOSTA, tamanho, 0) != tamanho) {
        cliente_fechar(c);
        return;
    }
    // Fecha só o nosso lado e espera o navegador, para a resposta não se perder.
    shutdown(c->fd, SHUT_WR);
    c->respondido = true;
    c->prazo_ms = agora_ms + PRAZO_FECHAMENTO_MS;
}

static bool aceitar(Servidor *s, ServidorCliente *vaga, uint64_t agora_ms)
{
    int fd = accept(s->escuta, NULL, NULL);
    if (fd < 0)
        return errno == EAGAIN || errno == EWOULDBLOCK || errno == ECONNABORTED || errno == EINTR;
    if (!nao_bloquear(fd)) {
        close(fd);
        return true;
    }
    *vaga = (ServidorCliente){.fd = fd, .prazo_ms = agora_ms + PRAZO_PEDIDO_MS};
    return true;
}

bool servidor_passo(Servidor *s, uint64_t agora_ms, int espera_ms)
{
    struct pollfd fds[SERVIDOR_CLIENTES + 1];
    ServidorCliente *vaga = NULL;
    for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
        fds[i] = (struct pollfd){.fd = s->clientes[i].fd, .events = POLLIN};
        if (s->clientes[i].fd < 0)
            vaga = &s->clientes[i];
    }
    // Sem vaga, quem chega espera na fila do sistema.
    struct pollfd *escuta = &fds[SERVIDOR_CLIENTES];
    *escuta = (struct pollfd){.fd = vaga ? s->escuta : -1, .events = POLLIN};

    if (poll(fds, SERVIDOR_CLIENTES + 1, espera_ms) < 0)
        return errno == EINTR;
    if (escuta->revents & (POLLERR | POLLHUP | POLLNVAL))
        return false;

    for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
        ServidorCliente *c = &s->clientes[i];
        if (c->fd < 0)
            continue;
        s->conectado_ate_ms = agora_ms + MOSTRAR_CONEXAO_MS;
        if (fds[i].revents)
            cliente_atender(c, agora_ms);
        if (c->fd >= 0 && agora_ms >= c->prazo_ms)
            cliente_fechar(c);
    }

    return !(escuta->revents & POLLIN) || aceitar(s, vaga, agora_ms);
}

bool servidor_conectado(const Servidor *s, uint64_t agora_ms)
{
    return agora_ms < s->conectado_ate_ms;
}

void servidor_fechar(Servidor *s)
{
    for (int i = 0; i < SERVIDOR_CLIENTES; i++)
        if (s->clientes[i].fd >= 0)
            cliente_fechar(&s->clientes[i]);
    if (s->escuta >= 0)
        close(s->escuta);
    s->escuta = -1;
}
