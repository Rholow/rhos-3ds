#pragma once
#include "config.h"
#include "modelo.h"

#include <stdbool.h>

#define TELA_LINHAS 11 // pastas visíveis de uma vez

typedef struct {
    Modelo modelo;
    const Config *config;
    ConfigResultado config_resultado;
    int config_avisos;             // linhas do rhscan.ini com problema
    bool existe[CONFIG_PASTAS_MAX];
    bool log_ok;
    int primeira;                  // primeira pasta visível
} Tela;

bool tela_iniciar(void);
void tela_encerrar(void);
void tela_desenhar(const Tela *t);
