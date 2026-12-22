// Testes do source/core/, com gcc comum.
#include "endereco.h"
#include "linha_log.h"
#include "qr.h"
#include "qr_esperado.h"
#include "servidor.h"

#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int falhas;

#define CONFERIR(cond)                                                  \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            falhas++;                                                   \
        }                                                               \
    } while (0)

static void testar_linha_log(void)
{
    struct tm quando = {.tm_year = 126, .tm_mon = 11, .tm_mday = 5,
                        .tm_hour = 9, .tm_min = 7, .tm_sec = 3};
    char s[64];

    size_t n = linha_log_montar(s, sizeof s, &quando, "aberto, modelo: Old 3DS");
    CONFERIR(strcmp(s, "2026-12-05 09:07:03 aberto, modelo: Old 3DS\n") == 0);
    CONFERIR(n == strlen(s));

    linha_log_montar(s, sizeof s, &quando, "a\r\nb\tc\x7F");
    CONFERIR(strcmp(s, "2026-12-05 09:07:03 a  b c \n") == 0);

    linha_log_montar(s, sizeof s, &quando, "conexão");
    CONFERIR(strcmp(s, "2026-12-05 09:07:03 conexão\n") == 0);

    // Em qualquer tamanho: nunca passa do limite e sempre termina com "\n" e '\0'.
    for (size_t tam = 0; tam <= sizeof s; tam++) {
        memset(s, 'X', sizeof s);
        n = linha_log_montar(s, tam, &quando, "um texto comprido o bastante para ser cortado no fim");
        CONFERIR(tam < 22 ? n == 0 : n == tam - 1 || n == strlen(s));
        if (tam > 0)
            CONFERIR(n < tam && s[n] == '\0');
        if (n > 0)
            CONFERIR(s[n - 1] == '\n');
        if (tam < sizeof s)
            CONFERIR(s[tam] == 'X');
    }
}

static void testar_endereco(void)
{
    static const char *validos[] = {"192.168.0.10", "10.0.0.2", "172.16.5.4", "169.253.1.1"};
    static const char *invalidos[] = {"0.0.0.0", "255.255.255.255", "127.0.0.1", "169.254.3.4"};
    for (int i = 0; i < 4; i++) {
        CONFERIR(endereco_ip_valido(inet_addr(validos[i])));
        CONFERIR(!endereco_ip_valido(inet_addr(invalidos[i])));
    }

    char s[ENDERECO_TAMANHO];
    CONFERIR(endereco_montar(s, sizeof s, inet_addr("192.168.0.10"), 8080));
    CONFERIR(strcmp(s, "http://192.168.0.10:8080") == 0);
    CONFERIR(endereco_montar(s, sizeof s, inet_addr("255.255.255.255"), 65535));
    CONFERIR(strcmp(s, "http://255.255.255.255:65535") == 0);
    CONFERIR(!endereco_montar(s, 24, inet_addr("192.168.0.10"), 8080));
}

#define LOCAL "127.8.0.1" // só desta máquina e longe do 127.0.0.1, que outros usam

static int conectar(int porta)
{
    struct sockaddr_in d = {.sin_family = AF_INET, .sin_port = htons(porta),
                            .sin_addr.s_addr = inet_addr(LOCAL)};
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    CONFERIR(connect(fd, (struct sockaddr *)&d, sizeof d) == 0);
    return fd;
}

// Verdadeiro se o servidor fechou a conexão.
static bool fechada(int fd)
{
    char c;
    return recv(fd, &c, 1, MSG_DONTWAIT) == 0;
}

static void testar_servidor(void)
{
    uint32_t ip = inet_addr(LOCAL);
    Servidor s[SERVIDOR_PORTAS], extra;

    // Cada servidor aberto ocupa uma porta e o seguinte passa para a próxima.
    // Algum outro programa da máquina de teste pode já ter uma delas: pular também é o certo.
    int abertos = 0, ultima = SERVIDOR_PORTA - 1;
    while (abertos < SERVIDOR_PORTAS && servidor_abrir(&s[abertos], ip)) {
        CONFERIR(s[abertos].porta > ultima);
        ultima = s[abertos++].porta;
    }
    CONFERIR(abertos >= 2 && ultima <= 8089);
    CONFERIR(!servidor_abrir(&extra, ip) && errno == EADDRINUSE);
    for (int i = 1; i < abertos; i++)
        servidor_fechar(&s[i]);

    Servidor *a = &s[0];
    uint64_t t = 1000;
    CONFERIR(servidor_passo(a, t, 0));
    CONFERIR(!servidor_conectado(a, t));

    // Uma conexão parada, como as que o celular abre de reserva, não segura as outras.
    int parada = conectar(a->porta);
    CONFERIR(servidor_passo(a, t, 1000));
    int fd = conectar(a->porta);
    CONFERIR(servidor_passo(a, t, 1000));

    // Pedido em dois pedaços, cortado no meio do fim do cabeçalho.
    CONFERIR(send(fd, "GET / HTTP/1.1\r\nHost: x\r\n\r", 26, 0) == 26);
    CONFERIR(servidor_passo(a, t, 1000));
    char r[2048];
    CONFERIR(recv(fd, r, sizeof r, MSG_DONTWAIT) < 0);
    CONFERIR(send(fd, "\n", 1, 0) == 1);
    CONFERIR(servidor_passo(a, t, 1000));
    size_t n = 0;
    ssize_t k;
    while ((k = recv(fd, r + n, sizeof r - 1 - n, 0)) > 0)
        n += k;
    r[n] = '\0';
    CONFERIR(k == 0);
    CONFERIR(strncmp(r, "HTTP/1.1 200 OK\r\n", 17) == 0);
    CONFERIR(strstr(r, "\r\n\r\n<!DOCTYPE html>") && strstr(r, "</html>"));
    CONFERIR(servidor_conectado(a, t));
    close(fd);
    CONFERIR(servidor_passo(a, t, 1000));

    // A conexão parada cai no prazo, e a tela volta a "Aguardando".
    CONFERIR(servidor_passo(a, t + 9999, 0));
    CONFERIR(!fechada(parada));
    CONFERIR(servidor_passo(a, t + 10000, 0));
    CONFERIR(fechada(parada));
    close(parada);
    CONFERIR(servidor_passo(a, t + 10001, 0));
    CONFERIR(servidor_conectado(a, t + 10001));
    CONFERIR(!servidor_conectado(a, t + 15000));

    // Com todas as vagas ocupadas, quem sobra espera e entra quando uma vaga abre.
    int cheios[SERVIDOR_CLIENTES + 1];
    for (int i = 0; i <= SERVIDOR_CLIENTES; i++) {
        cheios[i] = conectar(a->porta);
        CONFERIR(servidor_passo(a, 20000, i < SERVIDOR_CLIENTES ? 1000 : 0));
    }
    int ultimo = cheios[SERVIDOR_CLIENTES];
    CONFERIR(send(ultimo, "GET / HTTP/1.0\r\n\r\n", 18, 0) == 18);
    CONFERIR(servidor_passo(a, 20000, 0));
    CONFERIR(recv(ultimo, r, sizeof r, MSG_DONTWAIT) < 0);
    close(cheios[0]);
    for (int i = 0; i < 3; i++)
        CONFERIR(servidor_passo(a, 20000, 100));
    CONFERIR(recv(ultimo, r, sizeof r, MSG_DONTWAIT) > 0);

    servidor_fechar(a);
    for (int i = 1; i <= SERVIDOR_CLIENTES; i++)
        close(cheios[i]);
}

static void testar_qr(void)
{
    Qr qr;
    for (size_t i = 0; i < sizeof QR_ESPERADO / sizeof *QR_ESPERADO; i++) {
        CONFERIR(qr_gerar(&qr, QR_ESPERADO[i].texto));
        CONFERIR(qr.lado == 25);
        int diferentes = 0;
        for (int y = 0; y < 25; y++)
            for (int x = 0; x < 25; x++)
                diferentes += qr_escuro(&qr, x, y) != (QR_ESPERADO[i].linhas[y][x] == '#');
        CONFERIR(diferentes == 0);
        // Na área de 200 pixels da tela de cima, cada módulo tem 6 pixels.
        CONFERIR(qr_modulo(&qr, 200) == 6);
    }

    char longo[100];
    memset(longo, 'a', sizeof longo - 1);
    longo[sizeof longo - 1] = '\0';
    CONFERIR(!qr_gerar(&qr, longo) && qr.lado == 0);
    longo[78] = '\0';
    CONFERIR(qr_gerar(&qr, longo));
}

int main(void)
{
    signal(SIGPIPE, SIG_IGN); // no 3DS não existe
    testar_endereco();
    testar_qr();
    testar_servidor();
    testar_linha_log();
    if (falhas) {
        fprintf(stderr, "%d falha(s)\n", falhas);
        return 1;
    }
    puts("core: todos os testes passaram");
    return 0;
}
