// Telas de texto: lista de jogos, avisos e a tela de baixo durante o jogo.
#pragma once
#include <citro2d.h>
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
typedef struct { const char *nome, *valor; bool aceso; } TelaBotao;
#define TELA_BOTOES 8              // botões de toque: dois por linha
// Dentro de um quadro. Sem `ajuda` (NULL), os botões ficam com a tela toda.
void tela_jogo_desenhar(const char *jogo, const char *ajuda, const char *atalhos, const TelaBotao *botoes, int total,
                        const char *aviso);
// Os três pedem um hidScanInput() antes. O botão apertado agora, ou -1:
int tela_jogo_tocou(int total);
int tela_jogo_segurando(void);     // o mesmo botão, enquanto o dedo não sai da tela

// --- Telas por cima do jogo parado ---
#define COR_FAIXA  C2D_Color32(0x2E, 0x5A, 0x88, 0xFF)
#define COR_ACESO  C2D_Color32(0xB8, 0x5C, 0x1E, 0xFF)
#define COR_CLARO  C2D_Color32(0xF2, 0xF4, 0xF8, 0xFF)
#define COR_APAGADO C2D_Color32(0x9A, 0xA4, 0xB4, 0xFF)
#define COR_ALERTA C2D_Color32(0xFF, 0xC8, 0x57, 0xFF)

void tela_pausa_comecar(void);     // abre o quadro, com o jogo parado em cima e a tela de baixo limpa
void tela_texto(float x, float y, float tamanho, u32 cor, const char *texto);
void tela_texto_curto(float x, float y, float tamanho, u32 cor, float largura, const char *texto);   // corta no meio
typedef struct { int x, y, l, a; } TelaArea;
void tela_area(TelaArea area, u32 cor);
bool tela_na_area(TelaArea area);  // o toque começou agora, aqui dentro
