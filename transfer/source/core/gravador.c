#include "gravador.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

void gravador_iniciar(Gravador *g, uint64_t (*relogio_ms)(void), int numero)
{
    g->numero = numero;
    g->fd = -1;
    g->relogio_ms = relogio_ms;
}

bool gravador_reservado(const char *nome)
{
    size_t n = strlen(nome);
    return n >= sizeof GRAVADOR_PROVISORIO - 1 && strncasecmp(nome, "3ds-transfer", 12) == 0 &&
           strcasecmp(nome + n - 6, ".parte") == 0;
}

static void criar_pastas(char *caminho, size_t raiz)
{
    // Pasta que já existe também dá erro: quem decide é a abertura do arquivo.
    for (char *p = caminho + raiz; (p = strchr(p, '/')) != NULL; p++) {
        *p = '\0';
        mkdir(caminho, 0777);
        *p = '/';
    }
}

static OQueHa o_que_ha(const char *caminho)
{
    struct stat info;
    if (stat(caminho, &info) != 0)
        return NADA_AQUI;
    return S_ISDIR(info.st_mode) ? PASTA_AQUI : ARQUIVO_AQUI;
}

OQueHa gravador_o_que_ha(const char *raiz, const char *pasta, const char *nome)
{
    char caminho[CAMINHO_PASTA + CAMINHO_NOME + 16];
    snprintf(caminho, sizeof caminho, "%s%s%s", raiz, pasta, nome);
    return o_que_ha(caminho);
}

bool gravador_abrir(Gravador *g, const char *raiz, const char *pasta, const char *nome)
{
    snprintf(g->final, sizeof g->final, "%s%s%s", raiz, pasta, nome);
    char provisorio[32] = GRAVADOR_PROVISORIO;
    if (g->numero > 0)
        snprintf(provisorio, sizeof provisorio, "3ds-transfer-%d.parte", g->numero);
    snprintf(g->provisorio, sizeof g->provisorio, "%s%s%s", raiz, pasta, provisorio);
    g->usado = 0;
    g->gravados = 0;
    g->escrita_ms = g->maior_escrita_ms = 0;

    if (o_que_ha(g->final) == PASTA_AQUI) {
        errno = EISDIR;
        return false;
    }
    criar_pastas(g->provisorio, strlen(raiz));
    g->fd = open(g->provisorio, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    return g->fd >= 0;
}

static bool gravar_bloco(Gravador *g)
{
    uint64_t inicio = g->relogio_ms();
    for (size_t feito = 0; feito < g->usado;) {
        ssize_t n = write(g->fd, g->bloco + feito, g->usado - feito);
        if (n < 0 && errno == EINTR)
            continue;
        if (n == 0)
            errno = ENOSPC;
        if (n <= 0)
            return false;
        feito += n;
    }
    uint32_t tempo = g->relogio_ms() - inicio;
    g->escrita_ms += tempo;
    if (tempo > g->maior_escrita_ms)
        g->maior_escrita_ms = tempo;
    g->gravados += g->usado;
    g->usado = 0;
    return true;
}

bool gravador_dados(Gravador *g, const uint8_t *dados, size_t n)
{
    if (g->gravados + g->usado + n > GRAVADOR_LIMITE) {
        errno = EFBIG;
        return false;
    }
    while (n > 0) {
        size_t cabe = sizeof g->bloco - g->usado;
        size_t t = n < cabe ? n : cabe;
        memcpy(g->bloco + g->usado, dados, t);
        g->usado += t;
        dados += t;
        n -= t;
        if (g->usado == sizeof g->bloco && !gravar_bloco(g))
            return false;
    }
    return true;
}

bool gravador_concluir(Gravador *g, bool substituir)
{
    if (!gravar_bloco(g))
        return false;
    int fd = g->fd;
    g->fd = -1;
    // Confere de novo: o rename apaga sem perguntar o arquivo que estiver no lugar.
    bool ocupado = !substituir && o_que_ha(g->final) != NADA_AQUI;
    if (close(fd) == 0 && !ocupado && rename(g->provisorio, g->final) == 0)
        return true;
    int erro = ocupado ? EEXIST : errno;
    remove(g->provisorio);
    errno = erro;
    return false;
}

void gravador_cancelar(Gravador *g)
{
    if (g->fd < 0)
        return;
    close(g->fd);
    g->fd = -1;
    remove(g->provisorio);
}
