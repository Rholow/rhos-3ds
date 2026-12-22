#pragma once
#include <stdbool.h>
#include <stddef.h>

#include "caminho.h"

#define DESTINOS_MAX  16
#define DESTINOS_JSON 16384 // cabe a lista cheia, com tudo no tamanho máximo

typedef struct {
    char nome[64];
    char extensoes[128];       // separadas por espaço: ".cia .3dsx"
    char pasta[CAMINHO_PASTA]; // como sai de caminho_pasta()
} Destino;

typedef struct {
    int total;
    int recusados; // seções do arquivo sem pasta válida ou além do limite
    Destino lista[DESTINOS_MAX];
} Destinos;

typedef enum {
    DESTINOS_LIDOS,
    DESTINOS_CRIADOS, // o arquivo não existia e foi criado com os padrões
    DESTINOS_PADRAO,  // o arquivo não pôde ser lido ou criado, ou não tem nenhum destino
} DestinosOrigem;

// Lê o texto de um destinos.ini.
void destinos_ler(Destinos *d, const char *texto);

// Lê o arquivo, ou cria com os padrões. Sempre sobra uma lista utilizável.
DestinosOrigem destinos_carregar(Destinos *d, const char *arquivo);

// Pasta do destino com esse nome, ou NULL.
const char *destinos_pasta(const Destinos *d, const char *nome);

// [{"nome":"...","extensoes":".cia","pasta":"sdmc:/cia/"},...]
void destinos_json(const Destinos *d, char *saida, size_t tamanho);
