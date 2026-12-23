// Telas de texto: lista de jogos, avisos e a tela de baixo durante o jogo.
#pragma once
#include <stdbool.h>

typedef enum { TELA_SAIR = -1, TELA_ESCOLHER = -2, TELA_VOLTAR = -3 } TelaResposta;

bool tela_iniciar(const char *titulo);   // nome do programa, no alto das telas
void tela_encerrar(void);

// Índice do item escolhido, TELA_SAIR ou, com `volta`, TELA_VOLTAR. `vazio`: texto sem itens.
int tela_lista(const char *assunto, const char *const *itens, int total, int selecionado, const char *vazio,
               bool volta);
// Aviso com A (escolher outro jogo) e B (voltar ao HOME Menu). `detalhe` pode ser NULL.
TelaResposta tela_aviso(const char *mensagem, const char *detalhe);

// Aviso com as escolhas Continuar (TELA_ESCOLHER) e Voltar (TELA_VOLTAR). `no_voltar`: começa em
// Voltar. TELA_SAIR: o programa está fechando.
TelaResposta tela_continuar(const char *mensagem, const char *detalhe, bool no_voltar);

// Durante o jogo, a tela de baixo só é redesenhada quando muda.
void tela_jogo_mudou(void);
typedef struct { const char *nome, *valor; } TelaBotao;
#define TELA_BOTOES 4              // botões de toque: dois por linha
// Dentro de um quadro.
void tela_jogo_desenhar(const char *jogo, const char *ajuda, const TelaBotao *botoes, int total, const char *aviso);
int tela_jogo_tocou(int total);    // o botão apertado agora, ou -1. Depois de hidScanInput()
