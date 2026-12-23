// Consoles que o RH Scan conhece. Sem nada do 3DS: roda também nos testes do Linux.
#pragma once

typedef struct {
    const char *id;   // nome da seção no rhscan.ini e da pasta em sdmc:/rhos-3ds/roms/
    const char *nome; // o que aparece na tela
} Sistema;

#define SISTEMAS_TOTAL 11
extern const Sistema SISTEMAS[SISTEMAS_TOTAL];

int sistema_indice(const char *id); // -1 se não existir
