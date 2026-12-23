#include "nucleo.h"

static const NucleoOpcao OPCOES[] = {
    { "genesis_plus_gx_bios", "disabled" },   // nunca procura a BIOS
    { "genesis_plus_gx_overscan", "disabled" },
    { "genesis_plus_gx_gg_extra", "disabled" },       // Game Gear só com a parte visível: 160x144
    { "genesis_plus_gx_blargg_ntsc_filter", "disabled" },
    { "genesis_plus_gx_lcd_filter", "disabled" },
    { "genesis_plus_gx_ym2413", "auto" },     // som FM só nos jogos que o usam
    { "genesis_plus_gx_ym2413_core", "mame" },        // o outro é exato e muito mais pesado
    // O app decide quando pular, e só no Mega Drive (nucleo_pular).
    { "genesis_plus_gx_frameskip", "auto" },
    { "genesis_plus_gx_ym2612", "mame (ym2612)" },    // o outro ("nuked") é exato e pesado demais
    { "genesis_plus_gx_render", "single field" },     // tela de 448 linhas cabe em 224
    { 0 },
};

static const NucleoControles CONTROLES[] = {
    {
        .sistema = "md",           // A, B e C ficam na ordem do controle original: Y, B e A do 3DS
        .botoes = {
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,   // A: C, B: B
            RETRO_DEVICE_ID_JOYPAD_X, RETRO_DEVICE_ID_JOYPAD_Y,   // X: Y, Y: A
            RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_R,   // L: X, R: Z
        },
        .ajuda = "Y: botão A; B: botão B; A: botão C\nL: botão X; X: botão Y; R: botão Z\n"
                 "Direcional ou Circle Pad: mover\nSTART: igual; SELECT: MODE",
    },
    {
        .botoes = {
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,   // A: botão 2, B: botão 1
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B,
            -1, -1,
        },
        .ajuda = "B ou Y: botão 1\nA ou X: botão 2\nDirecional ou Circle Pad: mover\nSTART: START ou PAUSE",
    },
};

const NucleoConfig NUCLEO = {
    .id = "gpgx",
    .console = "consoles da Sega",
    .opcoes = OPCOES,
    .controles = CONTROLES,
};
