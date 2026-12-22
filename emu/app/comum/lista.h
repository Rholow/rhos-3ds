// Lista de jogos de uma pasta, em ordem alfabética.
#pragma once
#include <stddef.h>

#define LISTA_MAX 2000

typedef struct {
    char **nomes;
    size_t total;
} Lista;

// Cria a pasta se ela não existir. Devolve quantos jogos achou, ou -1 se não deu para ler.
int lista_carregar(Lista *l, const char *pasta, const char *extensoes);
void lista_liberar(Lista *l);
