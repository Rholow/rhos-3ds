#pragma once
#include <stdbool.h>

// sdmc:/3ds/3ds-transfer/config.ini
typedef struct {
    bool ftp; // desligado por padrão
} Config;

void config_ler(Config *c, const char *texto);

// Sem o arquivo, ou com ele ilegível, valem os padrões.
void config_carregar(Config *c, const char *arquivo);

bool config_salvar(const Config *c, const char *arquivo);
