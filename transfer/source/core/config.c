#include "config.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

void config_ler(Config *c, const char *texto)
{
    *c = (Config){0};
    if (strncmp(texto, "\xEF\xBB\xBF", 3) == 0) // o Bloco de Notas pode pôr isso no começo
        texto += 3;
    for (; *texto; texto += strcspn(texto, "\n"), texto += *texto == '\n') {
        char chave[16], valor[16];
        // Linhas com ; ou sem "chave=valor" são ignoradas.
        if (sscanf(texto, " %15[^=; \t\r\n] = %15[^; \t\r\n]", chave, valor) == 2 && strcasecmp(chave, "ftp") == 0)
            c->ftp = strcasecmp(valor, "sim") == 0 || strcmp(valor, "1") == 0;
    }
}

void config_carregar(Config *c, const char *arquivo)
{
    char texto[1024];
    size_t n = 0;
    FILE *f = fopen(arquivo, "rb");
    if (f) {
        n = fread(texto, 1, sizeof texto - 1, f);
        fclose(f);
    }
    texto[n] = '\0';
    config_ler(c, texto);
}

bool config_salvar(const Config *c, const char *arquivo)
{
    FILE *f = fopen(arquivo, "wb");
    if (!f)
        return false;
    bool ok = fprintf(f, "; Opções do 3ds-transfer. O botão X do app também muda esta linha.\r\nftp=%s\r\n",
                      c->ftp ? "sim" : "nao") > 0;
    return fclose(f) == 0 && ok;
}
