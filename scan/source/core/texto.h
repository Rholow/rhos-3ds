// Textos do log e da tela. Sem nada do 3DS: roda também nos testes do Linux.
#pragma once
#include <stddef.h>
#include <time.h>

// "2026-12-23 14:05:09 texto\n". Quebras de linha no meio viram espaço. Devolve o tamanho.
size_t texto_linha_log(char *saida, size_t tamanho, const struct tm *quando, const char *texto);
// Copia cortando no meio, com "...", se passar de `max` letras. Não parte UTF-8.
void texto_encurtar(char *saida, size_t tamanho, const char *texto, size_t max);
