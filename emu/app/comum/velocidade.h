// Avanço rápido e câmera lenta: as opções e quais quadros aparecem. Conta pura, testada no Linux.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum { AVANCO_2X, AVANCO_3X, AVANCO_MAXIMO, AVANCOS } Avanco;
typedef enum { MODO_SEGURAR, MODO_ALTERNAR, MODOS } AvancoModo;
typedef enum { LENTA_NAO, LENTA_75, LENTA_50, LENTAS } Lenta;

typedef struct {
    int avanco, modo;              // gravados nos ajustes
    int lenta;                     // estes dois começam sempre desligados
    bool avancando;                // vale mais que a câmera lenta
} Velocidade;

#define CHAVE_AVANCO "avanco"            // 2x, 3x ou maximo
#define CHAVE_AVANCO_MODO "avanco_modo"  // segurar ou alternar

void velocidade_ler(Velocidade *v, const char *do_jogo, const char *geral, const char *sistema);
// `segurando`: o botão do avanço está apertado. `apertou`: foi agora.
void velocidade_botao(Velocidade *v, bool segurando, bool apertou);
float velocidade_vezes(const Velocidade *v);     // 1: normal; 0: sem limite, o mais rápido que der
// No avanço, só um quadro em cada tantos aparece. `seguidos`: quadros escondidos desde o último
// mostrado. `tela_nova`: a tela já foi atualizada depois dele.
bool velocidade_mostrar(const Velocidade *v, unsigned seguidos, bool tela_nova);

const char *avanco_valor(int avanco);            // nos ajustes: "maximo"
const char *avanco_texto(int avanco);            // na tela: "Máximo"
const char *avanco_modo_valor(int modo);
const char *avanco_modo_texto(int modo);
const char *lenta_texto(int lenta);
