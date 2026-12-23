// Gravação segura no microSD: primeiro em .tmp, depois troca o nome.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "caminhos.h"

#define ARQUIVO_MAX (CAMINHO_MAX + 160)

typedef struct { const void *dados; size_t tamanho; } Parte;

// Grava as partes em sequência, criando a pasta. false: não gravou, e o arquivo velho continua lá.
bool arquivo_gravar(const char *arquivo, const Parte *partes, int total);
bool arquivo_tmp(const char *arquivo, char *tmp, size_t tamanho);   // nome do .tmp; false: não cabe
uint64_t resumir(const void *dados, size_t tamanho);                // FNV-1a de 64 bits
