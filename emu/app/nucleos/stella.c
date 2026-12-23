#include "nucleo.h"

static const NucleoOpcao OPCOES[] = {
    { "stella2014_color_depth", "16bit" },
    { "stella2014_palette", "standard" },     // NTSC, PAL ou SECAM, conforme o jogo
    { "stella2014_mix_frames", "disabled" },
    { "stella2014_low_pass_filter", "disabled" },
    { 0 },
};

static const NucleoControles CONTROLES[] = {
    {
        .botoes = {
            RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_B,   // o controle só tem um botão
            RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_B,
            -1, -1,
        },
        .ajuda = "A, B, X ou Y: atirar\nDirecional ou Circle Pad: mover\nSTART: RESET (começar)\nSELECT: escolher o modo",
    },
};

const NucleoConfig NUCLEO = {
    .id = "stella",
    .console = "Atari 2600",
    .opcoes = OPCOES,
    .controles = CONTROLES,
};
