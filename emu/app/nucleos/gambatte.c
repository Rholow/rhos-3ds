#include "nucleo.h"

static const NucleoOpcao OPCOES[] = {
    // Jogo de Game Boy com o verde da tela original. Os de Game Boy Color não usam esta paleta.
    { "gambatte_gb_colorization", "internal" },
    { "gambatte_gb_internal_palette", "GB - DMG" },
    // Cores do Game Boy Color como na tela dele, e não saturadas. "fast" é a conta em inteiros.
    { "gambatte_gbc_color_correction", "GBC only" },
    { "gambatte_gbc_color_correction_mode", "fast" },
    { "gambatte_audio_resampler", "sinc" },   // 32 kHz; o outro manda 64 kHz, o dobro do que o DSP toca
    { "gambatte_gb_bootloader", "disabled" }, // nunca procura a BIOS
    { 0 },
};

static const NucleoControles CONTROLES[] = {
    {
        .botoes = {
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,   // A, B
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,   // X, Y: repetem A e B
            -1, -1,
        },
        .ajuda = "A ou X: botão A\nB ou Y: botão B\nDirecional ou Circle Pad: mover\nSTART e SELECT: iguais",
    },
};

const NucleoConfig NUCLEO = {
    .id = "gambatte",
    .console = "Game Boy",
    .opcoes = OPCOES,
    .controles = CONTROLES,
};
