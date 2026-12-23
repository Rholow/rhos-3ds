// Testes do source/core/, com gcc comum.
#define _GNU_SOURCE // memmem
#include "conferir.h"
#include "endereco.h"
#include "linha_log.h"
#include "qr.h"
#include "qr_esperado.h"
#include "texto.h"
#include "velocidade.h"

#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int falhas;
char ip_do_teste[48];

size_t ler_pedido_gravado(const char *nome, char *saida)
{
    char caminho[128];
    snprintf(caminho, sizeof caminho, "testes/pedidos/%s", nome);
    FILE *f = fopen(caminho, "rb");
    if (!f) {
        perror(caminho);
        exit(1);
    }
    size_t n = fread(saida, 1, PEDIDO_MAX, f);
    fclose(f);
    return n;
}

size_t montar_pedido_grande(char *saida, const char *mais)
{
    size_t n = ler_pedido_gravado("grande.inicio.http", saida), t = strlen(mais);
    char *fim_da_linha = memmem(saida, n, " HTTP/1.1", 9);
    memmove(fim_da_linha + t, fim_da_linha, saida + n - fim_da_linha);
    memcpy(fim_da_linha, mais, t);
    n += t;
    for (size_t i = 0; i < GRANDE_TAMANHO; i++)
        saida[n++] = GRANDE_BYTE(i);
    return n + ler_pedido_gravado("grande.fim.http", saida + n);
}

static void testar_texto(void)
{
    char s[64];
    CONFERIR(utf8_letra("a") == 1 && utf8_letra("ã") == 2 && utf8_letra("ポ") == 3 && utf8_letra("🎮") == 4);
    CONFERIR(utf8_letra("") == 0 && utf8_letra("\xE3") == 0 && utf8_letra("\xC0\x80") == 0);
    CONFERIR(utf8_letra("\xED\xA0\x80") == 0 && utf8_letra("\xF4\x90\x80\x80") == 0);

    CONFERIR(texto_copiar(s, 5, "ação") == false && strcmp(s, "aç") == 0);
    CONFERIR(texto_copiar(s, sizeof s, "ação") && strcmp(s, "ação") == 0);

    texto_encurtar(s, sizeof s, "curto.cia", 9);
    CONFERIR(strcmp(s, "curto.cia") == 0);
    texto_encurtar(s, sizeof s, "coração comprido demais.3dsx", 16);
    CONFERIR(strcmp(s, "coração...s.3dsx") == 0);

    texto_json(s, sizeof s, "a\"b\\c\nã\xFF");
    CONFERIR(strcmp(s, "a\\\"b\\\\c\\u000aã?") == 0);
    texto_json(s, 4, "ab\"");
    CONFERIR(strcmp(s, "ab") == 0);

    texto_mb(s, sizeof s, 1080033);
    CONFERIR(strcmp(s, "1,03 MB") == 0);
    texto_mb(s, sizeof s, 0xFFFFFFFFULL);
    CONFERIR(strcmp(s, "4096,00 MB") == 0);
}

static void testar_velocidade(void)
{
    Velocidade v;
    CONFERIR(velocidade_media(1000, 0) == 1000000 && velocidade_media(3000, 1500) == 2000);
    velocidade_iniciar(&v, 1000);
    velocidade_somar(&v, 1100, 5000);
    CONFERIR(v.bytes_por_s == 0); // cedo demais para medir
    for (int i = 1; i <= 100; i++)
        velocidade_somar(&v, 1000 + i * 100, i * 100000);
    CONFERIR(v.bytes_por_s == 1000000);
    // Parou de chegar: cai a zero em poucos segundos.
    for (int i = 1; i <= 50; i++)
        velocidade_somar(&v, 11000 + i * 100, 100 * 100000);
    CONFERIR(v.bytes_por_s == 0);
}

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

    static const char *locais[] = {"10.0.0.1", "10.255.255.254", "172.16.0.1", "172.31.255.254", "192.168.0.1", "192.168.255.254"};
    static const char *de_fora[] = {"9.255.255.255", "11.0.0.1", "172.15.255.255", "172.32.0.1", "192.167.1.1", "192.169.1.1",
                                    "8.8.8.8", "100.64.0.1", "127.0.0.1", "169.254.1.1", "0.0.0.0", "1.0.168.192"};
    for (size_t i = 0; i < sizeof locais / sizeof *locais; i++)
        CONFERIR(endereco_rede_local(inet_addr(locais[i])));
    for (size_t i = 0; i < sizeof de_fora / sizeof *de_fora; i++)
        CONFERIR(!endereco_rede_local(inet_addr(de_fora[i])));

    char s[ENDERECO_TAMANHO];
    CONFERIR(endereco_montar(s, sizeof s, "http", inet_addr("192.168.0.10"), 8080));
    CONFERIR(strcmp(s, "http://192.168.0.10:8080") == 0);
    CONFERIR(endereco_montar(s, sizeof s, "http", inet_addr("255.255.255.255"), 65535));
    CONFERIR(strcmp(s, "http://255.255.255.255:65535") == 0);
    CONFERIR(endereco_montar(s, sizeof s, "ftp", inet_addr("10.0.0.2"), 5000) && strcmp(s, "ftp://10.0.0.2:5000") == 0);
    CONFERIR(!endereco_montar(s, 24, "http", inet_addr("192.168.0.10"), 8080));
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
    unsigned processo = getpid();
    snprintf(ip_do_teste, sizeof ip_do_teste, "127.%u.%u.%u", 8 + (processo >> 14) % 200, processo >> 7 & 127, 1 + (processo & 127));
    testar_endereco();
    testar_qr();
    testar_texto();
    testar_velocidade();
    testar_http();
    testar_multipart();
    testar_caminho();
    testar_destinos();
    testar_servidor();
    testar_ftp();
    testar_linha_log();
    if (falhas) {
        fprintf(stderr, "%d falha(s)\n", falhas);
        return 1;
    }
    puts("core: todos os testes passaram");
    return 0;
}
