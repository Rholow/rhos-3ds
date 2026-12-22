#pragma once
#include <stdbool.h>
#include <stddef.h>

// Caminhos dentro do microSD, em UTF-8 e relativos à raiz dele: "" é a própria raiz,
// "cia/" é uma pasta. Nada que saia daqui consegue apontar para fora do microSD.

#define CAMINHO_NOME  240 // bytes, com o '\0'
#define CAMINHO_PASTA 256

// Tira do nome a pasta que vier junto e troca por "_" o que o FAT32 não aceita.
// Se for comprido demais, corta o meio e mantém a extensão. Falso se não sobrar nome nenhum.
bool caminho_nome(const char *bruto, char saida[CAMINHO_NOME]);

// Aceita "sdmc:/a/b", "/a/b" e "a/b/", com barras de qualquer lado, e devolve "a/b/".
// Falso se tiver "." ou "..", outro dispositivo ou algo que o FAT32 não aceita.
bool caminho_pasta(const char *bruto, char saida[CAMINHO_PASTA]);
