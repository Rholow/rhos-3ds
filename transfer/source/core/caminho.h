#pragma once
#include <stdbool.h>
#include <stddef.h>

// Caminhos dentro do microSD, em UTF-8 e relativos à raiz dele: "" é a própria raiz,
// "cia/" é uma pasta. Nada que saia daqui consegue apontar para fora do microSD.

#define CAMINHO_NOME  240 // bytes, com o '\0'
#define CAMINHO_PASTA 256

// Por que esse nome não serve, ou NULL se servir: vazio, com "..", com uma barra (seria outra pasta)
// ou com algo que o FAT32 não aceita.
const char *caminho_motivo(const char *bruto);

// Confere o nome e tira os espaços e pontos das pontas, que o FAT32 ignora.
// Se for comprido demais, corta o meio e mantém a extensão. Falso se o nome não servir.
bool caminho_nome(const char *bruto, char saida[CAMINHO_NOME]);

// Aceita "sdmc:/a/b", "/a/b" e "a/b/", com barras de qualquer lado, e devolve "a/b/".
// Falso se tiver "." ou ".." em qualquer lugar, outro dispositivo ou algo que o FAT32 não aceita.
bool caminho_pasta(const char *bruto, char saida[CAMINHO_PASTA]);
