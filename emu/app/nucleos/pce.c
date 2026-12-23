#include "nucleo.h"

static const NucleoOpcao OPCOES[] = {
    { "pce_fast_palette", "RGB" },
    { "pce_fast_frameskip", "disabled" },
    { "pce_fast_initial_scanline", "3" },     // com a última, 240 linhas: a altura da tela
    { "pce_fast_last_scanline", "242" },
    { 0 },
};

static const NucleoControles CONTROLES[] = {
    {
        .botoes = {
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,   // A: I, B: II
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,
            -1, -1,
        },
        .ajuda = "A ou X: botão I\nB ou Y: botão II\nDirecional ou Circle Pad: mover\nSTART: RUN; SELECT: igual",
    },
};

const NucleoConfig NUCLEO = {
    .id = "pce",
    .console = "PC Engine",
    .opcoes = OPCOES,
    .controles = CONTROLES,
};
