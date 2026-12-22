#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Bytes da próxima letra UTF-8, ou 0 se ela for inválida ou o texto tiver acabado.
int utf8_letra(const char *s);

// Copia sem partir uma letra no meio. Falso se não coube inteiro.
bool texto_copiar(char *saida, size_t tamanho, const char *texto);

// Copia com, no máximo, `letras` letras. O que sobra no meio vira "...", para a extensão continuar à vista.
void texto_encurtar(char *saida, size_t tamanho, const char *texto, int letras);

// Copia trocando o que não pode ir dentro de aspas num JSON. Corta se não couber.
void texto_json(char *saida, size_t tamanho, const char *texto);

// "1,03 MB". 1 MB são 1024 * 1024 bytes.
void texto_mb(char *saida, size_t tamanho, uint64_t bytes);
