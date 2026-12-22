#include "multipart.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

void multipart_iniciar(Multipart *m, const char *fronteira, MultipartAvisos avisos)
{
    *m = (Multipart){.avisos = avisos, .estado = MULTIPART_CONTEUDO};
    m->marca_tamanho = snprintf(m->marca, sizeof m->marca, "\r\n--%s", fronteira);
    m->casados = 2; // a primeira fronteira pode vir sem a quebra de linha antes
}

static bool parar(Multipart *m, MultipartEstado estado)
{
    m->estado = estado;
    return false;
}

static bool entregar(Multipart *m, const void *dados, size_t n)
{
    if (n == 0 || !m->arquivo || m->avisos.dados(m->avisos.dono, dados, n))
        return true;
    return parar(m, MULTIPART_PARADO);
}

// Acha filename="..." e desfaz o que o navegador trocou. Falso se a parte não for um arquivo.
static bool ler_nome(const char *disposicao, char *saida, size_t tamanho)
{
    const char *p = disposicao;
    for (;;) {
        // Anda até o próximo ";" fora de aspas.
        bool aspas = false;
        for (; *p && (aspas || *p != ';'); p++) {
            if (aspas && *p == '\\' && p[1])
                p++;
            else if (*p == '"')
                aspas = !aspas;
        }
        if (!*p)
            return false;
        do
            p++;
        while (*p == ' ' || *p == '\t');
        if (strncasecmp(p, "filename=", 9) == 0)
            break;
    }
    p += 9;

    bool aspas = *p == '"';
    p += aspas;
    size_t n = 0;
    while (*p && *p != (aspas ? '"' : ';')) {
        char c = *p++;
        if (c == '\\' && (*p == '"' || *p == '\\')) // curl e navegadores antigos
            c = *p++;
        else if (c == '%' && strncmp(p, "22", 2) == 0) { // navegadores de hoje
            c = '"';
            p += 2;
        }
        if (n + 1 >= tamanho)
            break; // o nome é cortado de novo, com cuidado, ao virar caminho
        saida[n++] = c;
    }
    saida[n] = '\0';
    return true;
}

static bool cabecalho_pronto(Multipart *m)
{
    m->cabecalho[m->cabecalho_tamanho - 2] = '\0';
    if (strlen(m->cabecalho) != m->cabecalho_tamanho - 2)
        return parar(m, MULTIPART_ERRO);

    m->arquivo = false;
    m->casados = 0;
    m->estado = MULTIPART_CONTEUDO;
    for (char *linha = m->cabecalho, *fim; (fim = strstr(linha, "\r\n")) != NULL; linha = fim + 2) {
        *fim = '\0';
        char nome[MULTIPART_NOME];
        if (strncasecmp(linha, "Content-Disposition:", 20) != 0 || !ler_nome(linha + 20, nome, sizeof nome))
            continue;
        // Campo de arquivo vazio: o navegador manda o nome em branco.
        if (nome[0]) {
            if (!m->avisos.comecar(m->avisos.dono, nome))
                return parar(m, MULTIPART_PARADO);
            m->arquivo = true;
        }
        break;
    }
    return true;
}

static bool ler_conteudo(Multipart *m, const uint8_t **p, const uint8_t *fim)
{
    if (m->casados == 0) {
        // Quase todo o arquivo passa por aqui: vai de uma vez até o próximo "\r".
        const uint8_t *r = memchr(*p, '\r', fim - *p);
        const uint8_t *ate = r ? r : fim;
        if (!entregar(m, *p, ate - *p))
            return false;
        *p = ate;
        if (r) {
            m->casados = 1;
            (*p)++;
        }
        return true;
    }

    if (**p == (uint8_t)m->marca[m->casados]) {
        (*p)++;
        if (++m->casados == m->marca_tamanho) {
            if (m->arquivo && !m->avisos.terminar(m->avisos.dono))
                return parar(m, MULTIPART_PARADO);
            m->arquivo = false;
            m->estado = MULTIPART_DEPOIS;
            m->cabecalho_tamanho = 0;
        }
        return true;
    }
    // Não era a fronteira: o que tinha batido é conteúdo. O "\r" só existe no começo da marca,
    // então este byte é o único que pode começar outra.
    size_t n = m->casados;
    m->casados = 0;
    return entregar(m, m->marca, n);
}

bool multipart_ler(Multipart *m, const uint8_t *p, size_t n)
{
    const uint8_t *fim = p + n;
    while (p < fim) {
        switch (m->estado) {
        case MULTIPART_CONTEUDO:
            if (!ler_conteudo(m, &p, fim))
                return false;
            break;

        case MULTIPART_DEPOIS: {
            char c = *p++;
            if ((c == ' ' || c == '\t') && m->cabecalho_tamanho == 0)
                break; // espaço permitido pelo padrão
            m->cabecalho[m->cabecalho_tamanho++] = c;
            if (m->cabecalho_tamanho < 2)
                break;
            if (memcmp(m->cabecalho, "--", 2) == 0)
                m->estado = MULTIPART_FIM;
            else if (memcmp(m->cabecalho, "\r\n", 2) == 0)
                m->estado = MULTIPART_LENDO;
            else
                return parar(m, MULTIPART_ERRO);
            m->cabecalho_tamanho = 0;
            break;
        }

        case MULTIPART_LENDO: {
            if (m->cabecalho_tamanho == sizeof m->cabecalho)
                return parar(m, MULTIPART_ERRO);
            char c = *p++;
            m->cabecalho[m->cabecalho_tamanho++] = c;
            size_t t = m->cabecalho_tamanho;
            if (c == '\n' && ((t == 2 && m->cabecalho[0] == '\r') ||
                              (t >= 4 && memcmp(m->cabecalho + t - 4, "\r\n\r\n", 4) == 0)) &&
                !cabecalho_pronto(m))
                return false;
            break;
        }

        case MULTIPART_FIM: // o que vem depois da última fronteira não importa
            return true;

        case MULTIPART_ERRO:
        case MULTIPART_PARADO:
            return false;
        }
    }
    return true;
}
