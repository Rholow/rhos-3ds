// Log em sdmc:/rhos-3ds/emu/log.txt.
#pragma once

#define PASTA_EMU "sdmc:/rhos-3ds/emu"

void registro_iniciar(void);       // cria a pasta e guarda o log antigo se ficou grande
void registrar(const char *formato, ...) __attribute__((format(printf, 1, 2)));
