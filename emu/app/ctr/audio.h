// Som pelo ndsp, com uma fila curta e taxa ajustada para ela nunca esvaziar.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool audio_iniciar(void);          // false: sem som (quase sempre falta o dspfirm.cdc)
void audio_encerrar(void);
bool audio_ligado(void);

void audio_jogo(float taxa, float fps_jogo);              // ao abrir um jogo
void audio_receber(const int16_t *amostras, size_t quadros);   // saída do núcleo
// Velocidade do jogo: 1 normal, menos que 1 em câmera lenta, mais que 1 no avanço e 0 no avanço máximo.
// Na câmera lenta o som fica mais grave. No avanço, baixo e sem agudos.
void audio_velocidade(float vezes);
// Põe o som na fila e acerta a taxa. `quadros`: quantos o jogo rodou desde a última chamada.
void audio_fim_do_quadro(unsigned quadros);
void audio_parar(void);            // esvazia a fila: HOME Menu, tampa fechada, fim do jogo
unsigned audio_falhas(void);       // vezes em que a fila esvaziou desde audio_jogo()
