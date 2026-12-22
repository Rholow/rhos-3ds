#pragma once
#include <stddef.h>

// A página de envio, guardada na romfs do app.
typedef struct {
    char *memoria; // NULL: a romfs não abriu e vale a página de aviso
    const char *texto;
    size_t tamanho;
} Pagina;

void pagina_carregar(Pagina *p);
void pagina_liberar(Pagina *p);
