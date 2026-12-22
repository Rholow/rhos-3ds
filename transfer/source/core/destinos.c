#include "destinos.h"
#include "texto.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define ARQUIVO_MAX 8192

static const char PADRAO[] =
    "; Destinos que aparecem na página de envio do 3ds-transfer.\r\n"
    "; Cada destino tem o nome entre colchetes, a pasta (sempre no microSD) e as extensões\r\n"
    "; que a página sugere para ele, separadas por espaço. Linhas com ; são ignoradas.\r\n"
    "; As mudanças valem na próxima vez que o app abrir. Para voltar ao padrão, apague este arquivo.\r\n"
    "\r\n"
    "[Jogos e apps]\r\n"
    "pasta=sdmc:/cia/\r\n"
    "extensoes=.cia\r\n"
    "\r\n"
    "[Homebrew]\r\n"
    "pasta=sdmc:/3ds/\r\n"
    "extensoes=.3dsx\r\n"
    "\r\n"
    "[Temas]\r\n"
    "pasta=sdmc:/Themes/\r\n"
    "extensoes=.zip\r\n"
    "\r\n"
    "[Saves]\r\n"
    "pasta=sdmc:/3ds/Checkpoint/saves/\r\n"
    "extensoes=.sav\r\n";

static bool vazio(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static char *aparar(char *s)
{
    while (vazio(*s))
        s++;
    char *fim = s + strlen(s);
    while (fim > s && vazio(fim[-1]))
        *--fim = '\0';
    return s;
}

// ".CIA, 3dsx" vira ".cia .3dsx".
static void ler_extensoes(const char *valor, char *saida, size_t tamanho)
{
    size_t n = 0;
    saida[0] = '\0';
    while (*valor) {
        valor += strspn(valor, " ,;\t.");
        size_t t = strcspn(valor, " ,;\t");
        if (t == 0 || n + t + 3 > tamanho)
            break;
        if (n > 0)
            saida[n++] = ' ';
        saida[n++] = '.';
        for (size_t i = 0; i < t; i++)
            saida[n++] = valor[i] >= 'A' && valor[i] <= 'Z' ? valor[i] | 0x20 : valor[i];
        saida[n] = '\0';
        valor += t;
    }
}

void destinos_ler(Destinos *d, const char *texto)
{
    memset(d, 0, sizeof *d);
    if (strncmp(texto, "\xEF\xBB\xBF", 3) == 0) // o Bloco de Notas pode pôr isso no começo
        texto += 3;

    Destino atual;
    bool aberto = false, com_pasta = false;
    for (;;) {
        char linha[512];
        size_t n = strcspn(texto, "\n");
        snprintf(linha, sizeof linha, "%.*s", (int)n, texto);
        char *s = aparar(linha);
        bool acabou = texto[n] == '\0';
        char *fecha = *s == '[' ? strchr(s, ']') : NULL;

        if (!fecha && aberto) {
            char *valor = strchr(s, '=');
            if (valor && *s != ';' && *s != '#') {
                *valor = '\0';
                char *chave = aparar(s);
                valor = aparar(valor + 1);
                if (strcasecmp(chave, "pasta") == 0)
                    com_pasta = caminho_pasta(valor, atual.pasta);
                else if (strcasecmp(chave, "extensoes") == 0 || strcasecmp(chave, "extensões") == 0)
                    ler_extensoes(valor, atual.extensoes, sizeof atual.extensoes);
            }
        }
        if ((fecha || acabou) && aberto) {
            if (com_pasta && atual.nome[0] && d->total < DESTINOS_MAX && !destinos_pasta(d, atual.nome))
                d->lista[d->total++] = atual;
            else
                d->recusados++;
            aberto = false;
        }
        if (fecha) {
            *fecha = '\0';
            memset(&atual, 0, sizeof atual);
            texto_copiar(atual.nome, sizeof atual.nome, aparar(s + 1));
            aberto = true;
            com_pasta = false;
            if (acabou)
                d->recusados++;
        }
        if (acabou)
            return;
        texto += n + 1;
    }
}

DestinosOrigem destinos_carregar(Destinos *d, const char *arquivo)
{
    static char texto[ARQUIVO_MAX + 1]; // só a thread de rede chama, e uma vez por abertura do app
    DestinosOrigem origem = DESTINOS_PADRAO;

    FILE *f = fopen(arquivo, "rb");
    if (f) {
        size_t n = fread(texto, 1, ARQUIVO_MAX, f);
        bool ok = !ferror(f);
        fclose(f);
        texto[n] = '\0';
        if (ok) {
            destinos_ler(d, texto);
            if (d->total > 0)
                return DESTINOS_LIDOS;
        }
    } else if (errno == ENOENT && (f = fopen(arquivo, "wb")) != NULL) {
        bool ok = fwrite(PADRAO, 1, sizeof PADRAO - 1, f) == sizeof PADRAO - 1;
        if (fclose(f) == 0 && ok)
            origem = DESTINOS_CRIADOS;
        else
            remove(arquivo);
    }
    destinos_ler(d, PADRAO);
    return origem;
}

const char *destinos_pasta(const Destinos *d, const char *nome)
{
    for (int i = 0; i < d->total; i++)
        if (strcmp(d->lista[i].nome, nome) == 0)
            return d->lista[i].pasta;
    return NULL;
}

void destinos_json(const Destinos *d, char *saida, size_t tamanho)
{
    size_t n = snprintf(saida, tamanho, "[");
    for (int i = 0; i < d->total; i++) {
        // O pior caso do JSON é 6 letras para cada uma.
        char nome[6 * sizeof d->lista[i].nome], extensoes[6 * sizeof d->lista[i].extensoes];
        char item[sizeof nome + sizeof extensoes + CAMINHO_PASTA + 64];
        texto_json(nome, sizeof nome, d->lista[i].nome);
        texto_json(extensoes, sizeof extensoes, d->lista[i].extensoes);
        int t = snprintf(item, sizeof item, "%s{\"nome\":\"%s\",\"extensoes\":\"%s\",\"pasta\":\"sdmc:/%s\"}",
                         i ? "," : "", nome, extensoes, d->lista[i].pasta);
        if (n + t + 2 > tamanho)
            break;
        memcpy(saida + n, item, t);
        n += t;
    }
    memcpy(saida + n, "]", 2);
}
