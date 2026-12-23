#include "nucleo.h"

static const NucleoOpcao OPCOES[] = {
    { "snes9x_2005_frameskip", "auto" },      // o app decide quando pular (nucleo_pular)
    { "snes9x_2005_low_pass_filter", "disabled" },
    { 0 },
};

static const NucleoControles CONTROLES[] = {
    {
        .botoes = {
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_X,
            RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_R,
        },
        .ajuda = "A, B, X, Y, L e R: iguais\nDirecional ou Circle Pad: mover\nSTART e SELECT: iguais",
    },
};

const NucleoConfig NUCLEO = {
    .id = "snes2005",
    .console = "SNES",
    .opcoes = OPCOES,
    .controles = CONTROLES,
};
