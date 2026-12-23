// Ponte entre o app e um núcleo libretro ligado no executável.
// O executor de testes do Linux usa este mesmo código.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <libretro.h>

typedef struct { const char *chave, *valor; } NucleoOpcao;

// O que muda de um executável para outro: um arquivo por núcleo em app/nucleos/.
typedef struct {
    const char *id;                // "fceumm": nome do executável sem o rh-emu-
    const char *console;           // "NES": vai no título
    const NucleoOpcao *opcoes;     // só o que difere do padrão do núcleo; termina em {0}
    // Botão do núcleo (RETRO_DEVICE_ID_JOYPAD_*) para A, B, X, Y, L e R do 3DS. -1: nenhum.
    signed char botoes[6];
    const char *ajuda;             // controles, para a tela de baixo
} NucleoConfig;

extern const NucleoConfig NUCLEO;

typedef enum {
    NUCLEO_OK,
    NUCLEO_ROM_NAO_EXISTE,
    NUCLEO_ROM_ILEGIVEL,
    NUCLEO_ROM_GRANDE,
    NUCLEO_ROM_RECUSADA,
} NucleoErro;

typedef struct {
    // `imagem` é RGB565. NULL: o quadro é igual ao anterior.
    void (*video)(const uint16_t *imagem, unsigned largura, unsigned altura, size_t passo_bytes);
    // Opcional: memória onde o núcleo pode desenhar direto, sem cópia. NULL se não houver.
    uint16_t *(*destino)(unsigned largura, unsigned altura, size_t *passo_bytes);
    void (*audio)(const int16_t *amostras, size_t quadros);   // estéreo, 16 bits
    uint16_t (*botoes)(void);      // bits RETRO_DEVICE_ID_JOYPAD_* do jogador 1
    void (*aviso)(bool erro, const char *texto);              // mensagem do núcleo para o log
} NucleoSaidas;

// Troca uma opção do núcleo, antes de nucleo_abrir. Os textos precisam continuar existindo.
bool nucleo_opcao(const char *chave, const char *valor);
NucleoErro nucleo_abrir(const char *rom, const char *pasta_bios, const NucleoSaidas *saidas);
void nucleo_quadro(void);
void nucleo_fechar(void);
const struct retro_system_av_info *nucleo_av(void);
// Memória do console emulado pelo endereço, ou NULL se o núcleo não a informa.
const uint8_t *nucleo_memoria(const char *espaco, size_t endereco, size_t *restante);
const char *nucleo_nome(void);
const char *nucleo_versao(void);
