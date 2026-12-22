#pragma once
#include <stddef.h>
#include <time.h>

// Monta "AAAA-MM-DD HH:MM:SS <texto>\n" em saida, cortando o texto se não couber.
// Caracteres de controle viram espaço: um texto nunca ocupa mais de uma linha.
// Devolve o tamanho escrito, sem contar o '\0', ou 0 se nem a data couber.
size_t linha_log_montar(char *saida, size_t tamanho, const struct tm *quando, const char *texto);
