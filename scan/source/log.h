#pragma once
#include <stdbool.h>

#define PASTA_SCAN   "sdmc:/rhos-3ds/scan"
#define LOG_CAMINHO  PASTA_SCAN "/log.txt"
#define LOG_ANTERIOR PASTA_SCAN "/log-anterior.txt"

void log_iniciar(void); // cria a pasta e, se o log passou do limite, guarda como log-anterior.txt
bool log_escrever(const char *formato, ...) __attribute__((format(printf, 1, 2)));
