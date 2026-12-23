#include "nucleo.h"

static const NucleoOpcao OPCOES[] = {
    { "fceumm_sndrate_hint", "32KHz" },   // o DSP do 3DS toca a 32.728 Hz: mais que isso é desperdício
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
    .id = "fceumm",
    .console = "NES",
    .opcoes = OPCOES,
    .controles = CONTROLES,
};
