// Tabela de sistemas: pasta, extensões, núcleo de cada modelo e forma da imagem.
// É a única fonte: o menu, os núcleos, o nucleos.txt e os title IDs dos .cia saem daqui.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "imagem.h"

typedef struct {
    const char *id;                // "gb": pasta de jogos, pasta de saves e nome no pedido
    const char *nome;              // "Game Boy"
    const char *extensoes;         // "gb|gbc": aceitas na pasta; a primeira é a principal
    const char *nucleo_old, *nucleo_new;   // executável sem o rh-emu-
    // Proporção: largura do pixel sobre a altura, na tela original.
    float pixel;
    // Consoles que mudam o número de colunas sem mudar a largura na TV (PC Engine): colunas a que
    // `pixel` se refere. 0: a largura acompanha as colunas.
    unsigned colunas;
    // Pesado para o Old: avisa antes de abrir. Também é onde existe o pulo de quadros automático,
    // ligado por padrão no Old e desligado no New.
    bool pesado;
    Filtro filtro;                 // padrão do sistema
} Sistema;

extern const Sistema SISTEMAS[];
extern const int SISTEMAS_TOTAL;

const Sistema *sistema_por_id(const char *id);           // NULL se não existe
// Pela pasta em que a ROM está; se ela não for de um sistema, pela extensão. NULL: não é um jogo.
const Sistema *sistema_da_rom(const char *rom);
const char *sistema_nucleo(const Sistema *s, bool novo_3ds);
bool sistema_usa(const Sistema *s, const char *nucleo);  // o núcleo atende este sistema?

// Unique ID do .cia de um núcleo, ou do menu com "". 0 se não existe.
uint32_t nucleo_unique_id(const char *nucleo);
#define TITLE_ID(unique) (0x0004000000000000ull | (uint64_t)(unique) << 8)
