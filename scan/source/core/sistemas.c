#include "sistemas.h"

#include <strings.h>

// DS e GBA abrem no próprio 3DS. Os outros são os do emulador do grupo, com os nomes do
// emu/docs/contrato-abertura.md.
const Sistema SISTEMAS[SISTEMAS_TOTAL] = {
    {"nds",  "DS"},
    {"gba",  "GBA"},
    {"nes",  "NES"},
    {"snes", "SNES"},
    {"gb",   "Game Boy"},
    {"gbc",  "Game Boy Color"},
    {"md",   "Mega Drive"},
    {"sms",  "Master System"},
    {"gg",   "Game Gear"},
    {"pce",  "PC Engine"},
    {"a26",  "Atari 2600"},
};

int sistema_indice(const char *id)
{
    for (int i = 0; i < SISTEMAS_TOTAL; i++)
        if (strcasecmp(SISTEMAS[i].id, id) == 0)
            return i;
    return -1;
}
