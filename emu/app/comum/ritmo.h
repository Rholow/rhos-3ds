// Contas de tempo: quando rodar o próximo quadro, a que velocidade tocar o som e o FPS médio.
// Tudo aqui é conta pura, testada no Linux.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TELA_HZ 59.8261f           // taxa real da tela do 3DS

// --- Quadros ---
#define PULO_MAX 3                 // quadros seguidos sem desenhar: mesmo lento, a imagem anda

typedef struct {
    double alvo;
    float passo, normal;           // atualizações da tela por quadro: agora e na velocidade normal
    uint32_t proximo;              // vblank em que o próximo quadro deveria começar
    bool perdido;                  // o atraso passou do limite e foi esquecido
    unsigned pulados;              // seguidos, até agora
} Ritmo;

// Um jogo de ~60 quadros roda um por atualização da tela; um PAL (50) roda no tempo certo.
void ritmo_iniciar(Ritmo *r, float fps_jogo, uint32_t vblank);
// Muda a velocidade do jogo: 2 é o dobro, 0.5 é a metade, e 0 não espera nunca.
void ritmo_velocidade(Ritmo *r, float vezes, uint32_t vblank);
// Número de vblank a esperar antes do próximo quadro. Atraso de mais de 3 é perdoado.
uint32_t ritmo_proximo(Ritmo *r, uint32_t vblank);
// Pulo de quadros automático: o quadro que começa neste vblank está atrasado e não deve ser desenhado?
// Quem chama faz isso uma vez por quadro, antes de rodá-lo.
bool ritmo_pular(Ritmo *r, uint32_t vblank);
float ritmo_fps_real(float fps_jogo);   // quadros por segundo que o jogo terá na tela

// --- Som ---
typedef struct { float fila, atraso; } SomTaxa;    // médias

void som_iniciar(SomTaxa *s, float alvo);
// Multiplicador da taxa do som. `na_fila`: amostras esperando. `atraso`: duração do último quadro
// sobre a duração normal. Com a fila perto do alvo, ajusta até 0,5%, que não se ouve. Se o jogo não
// dá conta de encher a fila, o som acompanha a velocidade dele (mais grave) em vez de estalar.
float som_taxa(SomTaxa *s, float na_fila, float alvo, float atraso);

// Avanço rápido: o jogo faz `fator` vezes o som que cabe no tempo. Cada saída é a média de `fator`
// amostras, o que também tira os agudos.
typedef struct { float fator, fase; int32_t soma[2]; int somadas; } SomReduzido;

void som_reduzido_iniciar(SomReduzido *s, float fator);
size_t som_reduzir(SomReduzido *s, const int16_t *entrada, size_t quadros, int16_t *saida);   // quantos saíram
// Avanço no máximo: a velocidade não é conhecida, então o fator segue a medida. `medida`: quadros do jogo
// no tempo de um normal, desde a última chamada.
void som_seguir(SomReduzido *s, float medida, float na_fila, float alvo);

// --- FPS ---
typedef struct {
    double segundos, segundos_janela, ms_emulacao;
    uint64_t quadros;
    uint32_t quadros_janela;
    float fps_janela;              // da última janela completa
    float ms_pior;
    uint64_t pulados;              // quadros que o jogo rodou sem desenhar
} Medidor;

#define MEDIDOR_JANELA 10.0        // segundos

void medidor_iniciar(Medidor *m);
// `intervalo`: segundos desde o quadro anterior. `ms`: tempo gasto pelo núcleo.
// Devolve true quando fecha uma janela.
bool medidor_quadro(Medidor *m, double intervalo, float ms);
float medidor_fps(const Medidor *m);
float medidor_ms(const Medidor *m);
