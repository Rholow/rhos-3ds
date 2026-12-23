#include "nucleo.h"

static const NucleoOpcao OPCOES[] = {
    { "genesis_plus_gx_bios", "disabled" },   // nunca procura a BIOS
    { "genesis_plus_gx_overscan", "disabled" },
    { "genesis_plus_gx_gg_extra", "disabled" },       // Game Gear só com a parte visível: 160x144
    { "genesis_plus_gx_blargg_ntsc_filter", "disabled" },
    { "genesis_plus_gx_lcd_filter", "disabled" },
    { "genesis_plus_gx_ym2413", "auto" },     // som FM só nos jogos que o usam
    { "genesis_plus_gx_ym2413_core", "mame" },        // o outro é exato e muito mais pesado
    { 0 },
};

const NucleoConfig NUCLEO = {
    .id = "gpgx",
    .console = "Master System e Game Gear",
    .opcoes = OPCOES,
    .botoes = {
        RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,   // A: botão 2, B: botão 1
        RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,
        -1, -1,
    },
    .ajuda = "B ou Y: botão 1\nA ou X: botão 2\nDirecional ou Circle Pad: mover\nSTART: START ou PAUSE",
};
