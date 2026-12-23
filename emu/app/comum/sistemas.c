#include "sistemas.h"
#include "caminhos.h"

#include <string.h>
#include <strings.h>

// Pixel das TVs NTSC: 8:7 no NES, no SNES, no Master System e no PC Engine de 256 colunas, 32:35 no Mega
// Drive de 320, 12:7 no Atari 2600. Os portáteis têm tela própria: quadrado no Game Boy, 6:5 no Game Gear.
//
// Filtro padrão: Nítido onde a imagem em 1x já ocupa quase toda a altura e a proporção quase não muda.
// Nos outros (portáteis, 192 linhas do Master System, pixel largo do Atari), Suave, que enche a tela.
const Sistema SISTEMAS[] = {
    { "nes",  "NES",            "nes",            "fceumm",   "fceumm",   8.0f / 7.0f,   0,   false, FILTRO_NITIDO },
    { "snes", "SNES",           "sfc|smc",        "snes2002", "snes2005", 8.0f / 7.0f,   256, true,  FILTRO_NITIDO },
    { "gb",   "Game Boy",       "gb|gbc",         "gambatte", "gambatte", 1.0f,          0,   false, FILTRO_SUAVE },
    { "gbc",  "Game Boy Color", "gbc|gb",         "gambatte", "gambatte", 1.0f,          0,   false, FILTRO_SUAVE },
    { "md",   "Mega Drive",     "md|gen|smd|bin", "gpgx",     "gpgx",     32.0f / 35.0f, 320, true,  FILTRO_NITIDO },
    { "sms",  "Master System",  "sms",            "gpgx",     "gpgx",     8.0f / 7.0f,   0,   false, FILTRO_SUAVE },
    { "gg",   "Game Gear",      "gg",             "gpgx",     "gpgx",     6.0f / 5.0f,   0,   false, FILTRO_SUAVE },
    { "pce",  "PC Engine",      "pce",            "pce",      "pce",      8.0f / 7.0f,   256, false, FILTRO_NITIDO },
    { "a26",  "Atari 2600",     "a26|bin",        "stella",   "stella",   12.0f / 7.0f,  0,   false, FILTRO_SUAVE },
};
const int SISTEMAS_TOTAL = sizeof SISTEMAS / sizeof *SISTEMAS;

static const struct { const char *nucleo; uint32_t id; } IDS[] = {
    { "", 0xFF3E0 }, { "fceumm", 0xFF3E2 }, { "gambatte", 0xFF3E3 },
    { "gpgx", 0xFF3E5 }, { "pce", 0xFF3E6 }, { "stella", 0xFF3E7 },
    { "snes2002", 0xFF3E8 }, { "snes2005", 0xFF3E9 },
};

const Sistema *sistema_por_id(const char *id)
{
    for (int i = 0; i < SISTEMAS_TOTAL; i++)
        if (strcasecmp(SISTEMAS[i].id, id) == 0)
            return &SISTEMAS[i];
    return NULL;
}

const Sistema *sistema_da_rom(const char *rom)
{
    // "sdmc:/rhos-3ds/roms/gbc/Jogo.gb": a pasta "gbc" decide, se aceitar a extensão.
    const char *nome = caminho_nome(rom);
    if (nome - rom > 1) {
        const char *fim = nome - 1, *inicio = fim;
        while (inicio > rom && inicio[-1] != '/')
            inicio--;
        char pasta[16];
        size_t n = (size_t)(fim - inicio);
        if (n < sizeof pasta) {
            memcpy(pasta, inicio, n);
            pasta[n] = '\0';
            const Sistema *s = sistema_por_id(pasta);
            if (s && caminho_tem_extensao(rom, s->extensoes))
                return s;
        }
    }
    // Fora dessas pastas: primeiro quem tem a extensão como principal, depois quem só a aceita.
    for (int volta = 0; volta < 2; volta++)
        for (int i = 0; i < SISTEMAS_TOTAL; i++) {
            const char *e = SISTEMAS[i].extensoes;
            char principal[8];
            size_t n = strcspn(e, "|");
            memcpy(principal, e, n);
            principal[n] = '\0';
            if (caminho_tem_extensao(rom, volta ? e : principal))
                return &SISTEMAS[i];
        }
    return NULL;
}

const char *sistema_nucleo(const Sistema *s, bool novo_3ds) { return novo_3ds ? s->nucleo_new : s->nucleo_old; }

bool sistema_usa(const Sistema *s, const char *nucleo)
{
    return strcmp(s->nucleo_old, nucleo) == 0 || strcmp(s->nucleo_new, nucleo) == 0;
}

uint32_t nucleo_unique_id(const char *nucleo)
{
    for (unsigned i = 0; i < sizeof IDS / sizeof *IDS; i++)
        if (strcmp(IDS[i].nucleo, nucleo) == 0)
            return IDS[i].id;
    return 0;
}
