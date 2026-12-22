// Caminhos e nomes de arquivo. Sem nada do 3DS: roda também nos testes do Linux.
#pragma once
#include <stdbool.h>
#include <stddef.h>

#define CAMINHO_MAX 512            // limite do contrato, em bytes UTF-8, sem o terminador

const char *caminho_nome(const char *caminho);           // parte depois da última barra
bool caminho_tem_extensao(const char *caminho, const char *lista);   // lista: "nes|unf"
bool caminho_criar_pastas(const char *pasta);            // cria a pasta e as de cima
// Copia o texto cortando no meio, com "...", se passar de `max` caracteres. Não parte UTF-8.
void caminho_encurtar(char *destino, size_t tamanho, const char *texto, size_t max);
