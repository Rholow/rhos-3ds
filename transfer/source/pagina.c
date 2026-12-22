#include "pagina.h"
#include "log.h"

#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>

#define ARQUIVO "romfs:/pagina.html"

static const char AVISO[] =
    "<!DOCTYPE html><html lang=\"pt-BR\"><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width\"><title>3ds-transfer</title>"
    "<body style=\"font-family:sans-serif;text-align:center;margin-top:20vh\">"
    "<h1>3ds-transfer</h1><p>A página não pôde ser lida. Copie o app de novo para o microSD.</p>";

static bool ler(Pagina *p)
{
    FILE *f = fopen(ARQUIVO, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    long tamanho = ftell(f);
    rewind(f);
    p->memoria = tamanho > 0 ? malloc(tamanho) : NULL;
    bool ok = p->memoria && fread(p->memoria, 1, tamanho, f) == (size_t)tamanho;
    fclose(f);
    p->texto = p->memoria;
    p->tamanho = tamanho;
    return ok;
}

void pagina_carregar(Pagina *p)
{
    *p = (Pagina){0};
    Result rc = romfsInit();
    bool ok = R_SUCCEEDED(rc) && ler(p);
    if (R_SUCCEEDED(rc))
        romfsExit();
    if (ok)
        return;
    log_escrever("A página não abriu da romfs (%08lX)", rc);
    pagina_liberar(p);
    p->texto = AVISO;
    p->tamanho = sizeof AVISO - 1;
}

void pagina_liberar(Pagina *p)
{
    free(p->memoria);
    p->memoria = NULL;
}
