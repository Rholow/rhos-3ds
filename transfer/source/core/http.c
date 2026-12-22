#include "http.h"

#include <string.h>
#include <strings.h>

size_t http_fim(const char *dados, size_t n)
{
    for (size_t i = 3; i < n; i++)
        if (dados[i] == '\n' && memcmp(dados + i - 3, "\r\n\r\n", 4) == 0)
            return i + 1;
    return 0;
}

bool http_numero(const char *texto, uint64_t *valor)
{
    uint64_t v = 0;
    if (!*texto)
        return false;
    for (; *texto; texto++) {
        if (*texto < '0' || *texto > '9')
            return false;
        unsigned d = *texto - '0';
        if (v > (UINT64_MAX - d) / 10)
            return false;
        v = v * 10 + d;
    }
    *valor = v;
    return true;
}

static char *aparar(char *s)
{
    while (*s == ' ' || *s == '\t')
        s++;
    char *fim = s + strlen(s);
    while (fim > s && (fim[-1] == ' ' || fim[-1] == '\t'))
        *--fim = '\0';
    return s;
}

// Content-Type: multipart/form-data; boundary=xxx ou boundary="xxx"
static bool ler_fronteira(const char *tipo, char *saida)
{
    static const char FORMULARIO[] = "multipart/form-data";
    if (strncasecmp(tipo, FORMULARIO, sizeof FORMULARIO - 1) != 0)
        return true; // outro tipo: quem recebe decide se aceita

    const char *p = tipo + sizeof FORMULARIO - 1;
    while ((p = strchr(p, ';')) != NULL) {
        p++;
        while (*p == ' ' || *p == '\t')
            p++;
        if (strncasecmp(p, "boundary=", 9) != 0)
            continue;
        p += 9;
        bool aspas = *p == '"';
        p += aspas;
        size_t n = strcspn(p, aspas ? "\"" : "; \t");
        if (n == 0 || n > HTTP_FRONTEIRA)
            return false;
        memcpy(saida, p, n);
        saida[n] = '\0';
        return true;
    }
    return false;
}

bool http_ler(char *dados, size_t n, HttpPedido *pedido)
{
    *pedido = (HttpPedido){0};
    if (n < 4 || memchr(dados, '\0', n))
        return false;
    dados[n - 2] = '\0'; // no lugar da linha vazia

    char *linha = strstr(dados, "\r\n");
    *linha = '\0';
    linha += 2;

    char *caminho = strchr(dados, ' ');
    char *versao = caminho ? strchr(caminho + 1, ' ') : NULL;
    if (!versao || caminho == dados || caminho[1] != '/' || strncmp(versao + 1, "HTTP/1.", 7) != 0)
        return false;
    *caminho++ = '\0';
    *versao = '\0';
    pedido->metodo = dados;
    pedido->caminho = caminho;
    char *consulta = strchr(caminho, '?');
    if (consulta)
        *consulta++ = '\0';
    pedido->consulta = consulta ? consulta : "";

    const char *servidor = "", *origem = NULL;
    while (*linha) {
        char *fim = strstr(linha, "\r\n");
        if (!fim)
            return false;
        *fim = '\0';
        char *valor = strchr(linha, ':');
        if (!valor || valor == linha)
            return false;
        *valor = '\0';
        valor = aparar(valor + 1);

        if (strcasecmp(linha, "Content-Length") == 0) {
            uint64_t tamanho;
            if (!http_numero(valor, &tamanho) || (pedido->tem_tamanho && tamanho != pedido->tamanho))
                return false;
            pedido->tamanho = tamanho;
            pedido->tem_tamanho = true;
        } else if (strcasecmp(linha, "Transfer-Encoding") == 0) {
            pedido->em_pedacos = true;
        } else if (strcasecmp(linha, "Content-Type") == 0) {
            if (!ler_fronteira(valor, pedido->fronteira))
                return false;
        } else if (strcasecmp(linha, "Expect") == 0) {
            pedido->esperar_100 = strcasecmp(valor, "100-continue") == 0;
        } else if (strcasecmp(linha, "Host") == 0) {
            servidor = valor;
        } else if (strcasecmp(linha, "Origin") == 0) {
            origem = valor;
        }
        linha = fim + 2;
    }
    pedido->outra_origem = origem && (strncasecmp(origem, "http://", 7) != 0 ||
                                      strcasecmp(origem + 7, servidor) != 0);
    return true;
}

static int hexa(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    c |= 0x20;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

bool http_parametro(const char *consulta, const char *nome, char *saida, size_t tamanho)
{
    size_t n = strlen(nome);
    saida[0] = '\0';
    for (const char *p = consulta; p; p = strchr(p, '&') ? strchr(p, '&') + 1 : NULL) {
        if (strncmp(p, nome, n) != 0 || p[n] != '=')
            continue;
        size_t i = 0;
        for (p += n + 1; *p && *p != '&'; p++) {
            char c = *p == '+' ? ' ' : *p;
            if (c == '%') {
                int alto = hexa(p[1]), baixo = alto < 0 ? -1 : hexa(p[2]);
                if (baixo < 0)
                    break;
                c = alto << 4 | baixo;
                p += 2;
            }
            if (c == '\0' || i + 1 >= tamanho)
                break;
            saida[i++] = c;
        }
        if (*p && *p != '&') {
            saida[0] = '\0';
            return false;
        }
        saida[i] = '\0';
        return true;
    }
    return false;
}
