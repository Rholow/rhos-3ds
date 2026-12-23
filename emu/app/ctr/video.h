// Imagem do jogo na tela de cima, com citro3d, e os quadros das duas telas.
#pragma once
#include <citro2d.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "sistemas.h"

extern C3D_RenderTarget *video_cima, *video_baixo;

bool video_iniciar(void);
void video_encerrar(void);

// Saídas do núcleo (ver NucleoSaidas).
uint16_t *video_destino(unsigned largura, unsigned altura, size_t *passo_bytes);
void video_receber(const uint16_t *imagem, unsigned largura, unsigned altura, size_t passo_bytes);

// Ao abrir um jogo e quando uma opção da imagem muda.
void video_jogo(const Sistema *s, const Imagem *opcoes);
// Última imagem do jogo, ou NULL. `linha`: pixels de uma linha à outra.
const uint16_t *video_imagem(unsigned *largura, unsigned *altura, unsigned *linha);
void video_limpar_jogo(void);      // esquece a imagem do jogo anterior
void video_desenhar_jogo(void);    // dentro de um quadro, na tela de cima, que fica escolhida no fim
