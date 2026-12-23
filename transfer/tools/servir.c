// O servidor do app, rodando no Linux, para ver a página num navegador durante o desenvolvimento.
// Uso, na pasta transfer/: servir <pasta que faz o papel do microSD, com / no fim>
// kill -USR1 <processo> faz o papel do botão B.
// Compilar: gcc -std=gnu11 -O2 -Isource/core -Isource/third_party/qrcodegen source/core/*.c
//             source/third_party/qrcodegen/*.c tools/servir.c -o /tmp/servir
#include "servidor.h"

#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static uint64_t relogio(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000ULL + t.tv_nsec / 1000000;
}

static void registrar(const char *linha)
{
    puts(linha);
    fflush(stdout);
}

static bool so_este_pc(uint32_t ip)
{
    return ip == inet_addr("127.0.0.1");
}

static volatile sig_atomic_t botao_b;

static void apertar_b(int sinal)
{
    (void)sinal;
    botao_b = 1;
}

int main(int argc, char **argv)
{
    static Servidor s;
    static Destinos destinos;
    static char pagina[262144], ini[512];
    FILE *f = fopen("romfs/pagina.html", "rb");
    if (argc != 2 || !f)
        return fprintf(stderr, "uso, na pasta transfer/: servir <pasta>/\n"), 1;
    size_t n = fread(pagina, 1, sizeof pagina, f);
    fclose(f);
    signal(SIGPIPE, SIG_IGN);
    signal(SIGUSR1, apertar_b);

    snprintf(ini, sizeof ini, "%sdestinos.ini", argv[1]);
    destinos_carregar(&destinos, ini);
    ServidorConfig config = {pagina, n, &destinos, {argv[1], relogio, registrar, so_este_pc, NULL}};
    if (!servidor_abrir(&s, &config, inet_addr("127.0.0.1")))
        return perror("servidor"), 1;
    printf("http://127.0.0.1:%d\n", s.porta);
    if (servidor_ftp_ligar(&s))
        printf("ftp://127.0.0.1:%d\n", FTP_PORTA);
    fflush(stdout);
    while (servidor_passo(&s, 100)) {
        if (botao_b)
            servidor_cancelar(&s, "Cancelado no 3DS");
        botao_b = 0;
    }
    return 1;
}
