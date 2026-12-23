#include "config.h"
#include "sistemas.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define PASTA_ROMS "sdmc:/rhos-3ds/roms/"

static void avisar(ConfigAviso aviso, const char *formato, ...)
{
    if (!aviso)
        return;
    char texto[200];
    va_list args;
    va_start(args, formato);
    vsnprintf(texto, sizeof texto, formato, args);
    va_end(args);
    aviso(texto);
}

static void acrescentar_padrao(Config *c, int sistema)
{
    if (c->total == CONFIG_PASTAS_MAX)
        return;
    Pasta *p = &c->pastas[c->total++];
    p->sistema = sistema;
    p->ligada = true;
    snprintf(p->caminho, sizeof p->caminho, PASTA_ROMS "%s", SISTEMAS[sistema].id);
}

void config_padrao(Config *c)
{
    memset(c, 0, sizeof *c);
    c->limite = CONFIG_LIMITE_PADRAO;
    for (int i = 0; i < SISTEMAS_TOTAL; i++)
        acrescentar_padrao(c, i);
}

bool config_caminho(char *destino, size_t tamanho, const char *texto)
{
    if (strncasecmp(texto, "sdmc:", 5) == 0)
        texto += 5;
    else if (strncasecmp(texto, "sd:", 3) == 0)
        texto += 3;
    if (*texto != '/' && *texto != '\\')
        return false;

    char limpo[CONFIG_CAMINHO_MAX + 1] = "sdmc:";
    size_t n = 5;
    for (; *texto; texto++) {
        char letra = *texto == '\\' ? '/' : *texto;
        if (letra == '/' && limpo[n - 1] == '/')
            continue;
        if (n == sizeof limpo - 1 || (unsigned char)letra < 0x20 || strchr(":*?\"<>|", letra))
            return false;
        limpo[n++] = letra;
    }
    if (limpo[n - 1] == '/' && n > 6) // só a raiz fica com a barra
        n--;
    limpo[n] = '\0';

    for (const char *p = limpo; (p = strstr(p, "/..")); p += 3)
        if (p[3] == '/' || p[3] == '\0')
            return false;
    if (n >= tamanho)
        return false;
    memcpy(destino, limpo, n + 1);
    return true;
}

// Tira os espaços das pontas, no lugar.
static char *aparar(char *s)
{
    s += strspn(s, " \t\r");
    size_t n = strlen(s);
    while (n > 0 && strchr(" \t\r", s[n - 1]))
        s[--n] = '\0';
    return s;
}

static void ler_limite(Config *c, const char *valor, int linha, ConfigAviso aviso)
{
    char *fim;
    long n = strtol(valor, &fim, 10);
    if (fim == valor || *fim || n < 1) {
        avisar(aviso, "rhscan.ini, linha %d: limite_icones tem de ser um número de 1 a %d. Vale %d", linha,
               CONFIG_LIMITE_MAX, c->limite);
        return;
    }
    if (n > CONFIG_LIMITE_MAX) {
        avisar(aviso, "rhscan.ini, linha %d: o HOME Menu mostra até %d ícones. Vale %d", linha, CONFIG_LIMITE_MAX,
               CONFIG_LIMITE_MAX);
        n = CONFIG_LIMITE_MAX;
    }
    c->limite = (int)n;
}

static void ler_pasta(Config *c, int sistema, bool ligada, const char *valor, int linha, ConfigAviso aviso)
{
    char caminho[CONFIG_CAMINHO_MAX + 1];
    if (!config_caminho(caminho, sizeof caminho, valor)) {
        avisar(aviso, "rhscan.ini, linha %d: caminho recusado. Ele começa com sdmc:/ e não tem ..", linha);
        return;
    }
    for (int i = 0; i < c->total; i++)
        if (c->pastas[i].sistema == sistema && strcasecmp(c->pastas[i].caminho, caminho) == 0) {
            avisar(aviso, "rhscan.ini, linha %d: pasta repetida em [%s]. Vale a última", linha, SISTEMAS[sistema].id);
            c->pastas[i].ligada = ligada;
            return;
        }
    if (c->total == CONFIG_PASTAS_MAX) {
        avisar(aviso, "rhscan.ini, linha %d: passou de %d pastas. Esta ficou de fora", linha, CONFIG_PASTAS_MAX);
        return;
    }
    Pasta *p = &c->pastas[c->total++];
    p->sistema = sistema;
    p->ligada = ligada;
    strcpy(p->caminho, caminho);
}

void config_ler(Config *c, const char *texto, ConfigAviso aviso)
{
    enum { NENHUMA = -1, GERAL = -2, ANTES = -3 }; // ANTES: ainda não apareceu seção nenhuma
    bool vista[SISTEMAS_TOTAL] = {false};
    Config lida;
    memset(&lida, 0, sizeof lida);
    lida.limite = CONFIG_LIMITE_PADRAO;

    if (strncmp(texto, "\xEF\xBB\xBF", 3) == 0) // o Bloco de Notas pode pôr isso no começo
        texto += 3;
    int secao = ANTES;
    for (int linha = 1; *texto; linha++) {
        char copia[CONFIG_CAMINHO_MAX + 64];
        size_t n = strcspn(texto, "\n");
        bool longa = n >= sizeof copia;
        if (!longa) {
            memcpy(copia, texto, n);
            copia[n] = '\0';
        }
        texto += n + (texto[n] == '\n');
        if (longa) {
            avisar(aviso, "rhscan.ini, linha %d: comprida demais, foi ignorada", linha);
            continue;
        }

        char *s = aparar(copia);
        if (!*s || *s == ';' || *s == '#')
            continue;
        if (*s == '[') {
            char *fim = strchr(s, ']');
            if (fim)
                *fim = '\0';
            char *nome = aparar(s + 1);
            secao = strcasecmp(nome, "geral") == 0 ? GERAL : sistema_indice(nome);
            if (secao >= 0)
                vista[secao] = true;
            else if (secao == NENHUMA)
                avisar(aviso, "rhscan.ini, linha %d: não conheço a seção [%s]", linha, nome);
            continue;
        }
        char *igual = strchr(s, '=');
        if (!igual) {
            avisar(aviso, "rhscan.ini, linha %d: falta o sinal de igual", linha);
            continue;
        }
        if (secao == NENHUMA)
            continue; // a seção desconhecida já foi avisada
        if (secao == ANTES) {
            avisar(aviso, "rhscan.ini, linha %d: está fora de uma seção", linha);
            continue;
        }
        *igual = '\0';
        char *chave = aparar(s), *valor = aparar(igual + 1);
        if (secao == GERAL && strcasecmp(chave, "limite_icones") == 0)
            ler_limite(&lida, valor, linha, aviso);
        else if (secao >= 0 && strcasecmp(chave, "ligada") == 0)
            ler_pasta(&lida, secao, true, valor, linha, aviso);
        else if (secao >= 0 && strcasecmp(chave, "desligada") == 0)
            ler_pasta(&lida, secao, false, valor, linha, aviso);
        else
            avisar(aviso, "rhscan.ini, linha %d: não conheço \"%.40s\" aqui", linha, chave);
    }

    // Um console sem seção fica com a pasta padrão: assim um rhscan.ini antigo ganha os consoles novos.
    for (int i = 0; i < SISTEMAS_TOTAL; i++)
        if (!vista[i])
            acrescentar_padrao(&lida, i);

    // Na ordem dos consoles, e dentro de cada um na ordem do arquivo.
    memset(c, 0, sizeof *c);
    c->limite = lida.limite;
    for (int i = 0; i < SISTEMAS_TOTAL; i++)
        for (int j = 0; j < lida.total; j++)
            if (lida.pastas[j].sistema == i)
                c->pastas[c->total++] = lida.pastas[j];
}

static bool gravar(const Config *c, const char *arquivo)
{
    char temporario[CONFIG_CAMINHO_MAX];
    if ((size_t)snprintf(temporario, sizeof temporario, "%s.tmp", arquivo) >= sizeof temporario)
        return false;
    FILE *f = fopen(temporario, "wb");
    if (!f)
        return false;
    fprintf(f,
            "; RH Scan: as pastas onde ele procura jogos.\r\n"
            ";\r\n"
            "; Cada console tem a sua seção, com uma linha por pasta:\r\n"
            ";   ligada=sdmc:/caminho       procura jogos nesta pasta\r\n"
            ";   desligada=sdmc:/caminho    guarda a pasta na lista, mas não procura nela\r\n"
            "; Pode ter mais de uma pasta por console. No total, até %d.\r\n"
            "; Apagar este arquivo volta tudo ao padrão.\r\n"
            "\r\n[geral]\r\n"
            "; Quantos ícones o RH Scan pode criar, de 1 a %d.\r\n"
            "limite_icones=%d\r\n",
            CONFIG_PASTAS_MAX, CONFIG_LIMITE_MAX, c->limite);
    for (int i = 0; i < SISTEMAS_TOTAL; i++) {
        fprintf(f, "\r\n; %s\r\n[%s]\r\n", SISTEMAS[i].nome, SISTEMAS[i].id);
        for (int j = 0; j < c->total; j++)
            if (c->pastas[j].sistema == i)
                fprintf(f, "%s=%s\r\n", c->pastas[j].ligada ? "ligada" : "desligada", c->pastas[j].caminho);
    }
    bool ok = !ferror(f);
    ok = fclose(f) == 0 && ok;
    ok = ok && rename(temporario, arquivo) == 0;
    if (!ok)
        remove(temporario);
    return ok;
}

ConfigResultado config_carregar(Config *c, const char *arquivo, ConfigAviso aviso)
{
    config_padrao(c);
    errno = 0;
    FILE *f = fopen(arquivo, "rb");
    if (!f) {
        // Só cria quando o arquivo não existe mesmo: um erro de leitura não pode apagar as escolhas do dono.
        if (errno != ENOENT)
            return CONFIG_ILEGIVEL;
        return gravar(c, arquivo) ? CONFIG_CRIADA : CONFIG_NAO_GRAVOU;
    }
    char *texto = malloc(CONFIG_ARQUIVO_MAX + 1);
    size_t n = texto ? fread(texto, 1, CONFIG_ARQUIVO_MAX + 1, f) : 0;
    bool ok = texto && !ferror(f) && n <= CONFIG_ARQUIVO_MAX;
    fclose(f);
    if (ok) {
        texto[n] = '\0';
        config_ler(c, texto, aviso);
    }
    free(texto);
    return ok ? CONFIG_LIDA : CONFIG_ILEGIVEL;
}
