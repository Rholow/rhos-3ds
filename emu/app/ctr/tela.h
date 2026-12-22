// Telas de texto: lista de jogos, avisos e a tela de baixo durante o jogo.
#pragma once
#include <stdbool.h>

#include "lista.h"

typedef enum { TELA_SAIR = -1, TELA_ESCOLHER = -2 } TelaResposta;

bool tela_iniciar(void);
void tela_encerrar(void);

// Índice do jogo escolhido, ou TELA_SAIR.
int tela_lista(const Lista *l, const char *pasta, int selecionado);
// Aviso com A (escolher outro jogo) e B (voltar ao HOME Menu). `detalhe` pode ser NULL.
TelaResposta tela_aviso(const char *mensagem, const char *detalhe);

// Durante o jogo, a tela de baixo só é redesenhada quando muda.
void tela_jogo_mudou(void);
void tela_jogo_desenhar(const char *jogo, const char *aviso);   // dentro de um quadro
