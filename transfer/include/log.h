#pragma once
#include <stdbool.h>

#define LOG_CAMINHO "sdmc:/3ds/3ds-transfer/log.txt"

// Cria a pasta e registra a abertura do app. Falso se o microSD não aceitar a escrita.
bool log_iniciar(const char *versao, const char *modelo);

// Acrescenta uma linha com data e hora. Abre e fecha o arquivo a cada chamada,
// para nada se perder se o app travar. Pode ser chamada de qualquer thread.
bool log_escrever(const char *formato, ...) __attribute__((format(printf, 1, 2)));
