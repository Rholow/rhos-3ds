// Testes do source/core/, com gcc comum. A pasta de trabalho é temporária: ver rodar.sh.
#include "config.h"
#include "sistemas.h"
#include "texto.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int falhas, avisos;
static char ultimo_aviso[256];

#define CONFERIR(cond)                                                       \
    do {                                                                     \
        if (!(cond)) {                                                       \
            fprintf(stderr, "FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            falhas++;                                                        \
        }                                                                    \
    } while (0)

static void avisar(const char *texto)
{
    avisos++;
    snprintf(ultimo_aviso, sizeof ultimo_aviso, "%s", texto);
}

static void ler(Config *c, const char *texto)
{
    avisos = 0;
    ultimo_aviso[0] = '\0';
    config_ler(c, texto, avisar);
}

// Quantas pastas o console tem, e a primeira delas.
static int pastas_de(const Config *c, const char *id, const Pasta **primeira)
{
    int n = 0;
    for (int i = 0; i < c->total; i++)
        if (c->pastas[i].sistema == sistema_indice(id) && n++ == 0 && primeira)
            *primeira = &c->pastas[i];
    return n;
}

static void testar_padrao(void)
{
    Config c;
    config_padrao(&c);
    CONFERIR(c.limite == 300);
    CONFERIR(c.total == SISTEMAS_TOTAL);
    for (int i = 0; i < c.total; i++)
        CONFERIR(c.pastas[i].sistema == i && c.pastas[i].ligada);
    CONFERIR(strcmp(c.pastas[0].caminho, "sdmc:/rhos-3ds/roms/nds") == 0);
    CONFERIR(sistema_indice("SNES") == 3 && sistema_indice("n64") == -1);

    Config vazia;
    ler(&vazia, "");
    CONFERIR(memcmp(&c, &vazia, sizeof c) == 0 && avisos == 0);
}

static void testar_leitura(void)
{
    Config c;
    const Pasta *p = NULL;
    ler(&c, "\xEF\xBB\xBF; comentário\r\n[Geral]\r\n Limite_Icones = 120 \r\n\r\n"
            "[nes]\r\nligada = sdmc:/jogos/NES (Brasil)/\r\ndesligada=/outra\\pasta\r\n# fim\r\n"
            "[nds]\n[ GBA ]\nDESLIGADA=sd:/gba");
    CONFERIR(avisos == 0);
    CONFERIR(c.limite == 120);
    CONFERIR(pastas_de(&c, "nes", &p) == 2);
    CONFERIR(p && p->ligada && strcmp(p->caminho, "sdmc:/jogos/NES (Brasil)") == 0);
    CONFERIR(p && !p[1].ligada && strcmp(p[1].caminho, "sdmc:/outra/pasta") == 0);
    CONFERIR(pastas_de(&c, "nds", NULL) == 0); // seção vazia: nenhuma pasta
    CONFERIR(pastas_de(&c, "gba", &p) == 1 && !p->ligada && strcmp(p->caminho, "sdmc:/gba") == 0);
    CONFERIR(pastas_de(&c, "snes", &p) == 1 && p->ligada); // sem seção: a padrão
    for (int i = 1; i < c.total; i++)
        CONFERIR(c.pastas[i - 1].sistema <= c.pastas[i].sistema);
}

static void testar_erros(void)
{
    static const struct { const char *texto; int avisos, limite; } CASOS[] = {
        {"[geral]\nlimite_icones=abc", 1, 300},
        {"[geral]\nlimite_icones=0", 1, 300},
        {"[geral]\nlimite_icones=-5", 1, 300},
        {"[geral]\nlimite_icones=10x", 1, 300},
        {"[geral]\nlimite_icones=", 1, 300},
        {"[geral]\nlimite_icones=99999999999999999999", 1, 300},
        {"[geral]\nlimite_icones=1", 0, 1},
        {"[geral]\ncor=azul", 1, 300},
        {"limite_icones=5", 1, 300},
        {"[n64]\nligada=/x\nligada=/y", 1, 300}, // um aviso só, o da seção
        {"[nes]\nligada", 1, 300},
        {"[nes]\nligada=", 1, 300},
        {"[nes]\nligada=nes", 1, 300},
        {"[nes]\nligada=/a/../b", 1, 300},
        {"[nes]\nligada=/a/..", 1, 300},
        {"[nes]\nligada=/a:b", 1, 300},
        {"[nes]\nligada=/..a/b..", 0, 300},
        {"[", 1, 300},
        {"[nes]\n=/x", 1, 300},
    };
    for (size_t i = 0; i < sizeof CASOS / sizeof *CASOS; i++) {
        Config c;
        ler(&c, CASOS[i].texto);
        if (avisos != CASOS[i].avisos || c.limite != CASOS[i].limite) {
            fprintf(stderr, "FALHA no caso %zu: %d avisos, limite %d (%s)\n", i, avisos, c.limite, ultimo_aviso);
            falhas++;
        }
    }

    Config c;
    const Pasta *p = NULL;
    ler(&c, "[nes]\nligada=/a\ndesligada=/A/");
    CONFERIR(avisos == 1 && pastas_de(&c, "nes", &p) == 1 && !p->ligada);

    // Linha comprida demais, seguida de uma boa.
    char longo[1000];
    int n = snprintf(longo, sizeof longo, "[nes]\nligada=/");
    memset(longo + n, 'a', 600);
    strcpy(longo + n + 600, "\nligada=/boa");
    ler(&c, longo);
    CONFERIR(avisos == 1 && pastas_de(&c, "nes", &p) == 1 && strcmp(p->caminho, "sdmc:/boa") == 0);

    // Pastas demais: as que sobram ficam de fora, com aviso, e nada estoura.
    char muitas[2000] = "[nes]\n";
    for (int i = 0; i < CONFIG_PASTAS_MAX + 4; i++)
        sprintf(muitas + strlen(muitas), "ligada=/p%d\n", i);
    ler(&c, muitas);
    CONFERIR(c.total == CONFIG_PASTAS_MAX && avisos >= 4);
}

static void testar_caminho(void)
{
    char s[CONFIG_CAMINHO_MAX + 1], maior[400] = "/";
    CONFERIR(config_caminho(s, sizeof s, "SDMC:\\a\\\\b//") && strcmp(s, "sdmc:/a/b") == 0);
    CONFERIR(config_caminho(s, sizeof s, "/") && strcmp(s, "sdmc:/") == 0);
    CONFERIR(config_caminho(s, sizeof s, "/Pokémon") && strcmp(s, "sdmc:/Pokémon") == 0);
    CONFERIR(!config_caminho(s, sizeof s, "romfs:/a") && !config_caminho(s, sizeof s, "sdmc:"));
    CONFERIR(!config_caminho(s, 5, "/a"));
    memset(maior + 1, 'b', 250);
    CONFERIR(config_caminho(s, sizeof s, maior) && strlen(s) == CONFIG_CAMINHO_MAX);
    maior[251] = 'b';
    CONFERIR(!config_caminho(s, sizeof s, maior));
}

static void testar_arquivo(void)
{
    Config padrao, c;
    config_padrao(&padrao);
    avisos = 0;
    CONFERIR(config_carregar(&c, "rhscan.ini", avisar) == CONFIG_CRIADA);
    CONFERIR(memcmp(&c, &padrao, sizeof c) == 0);
    CONFERIR(access("rhscan.ini.tmp", F_OK) != 0);

    // O que o app grava, ele lê de volta igual e sem avisos.
    CONFERIR(config_carregar(&c, "rhscan.ini", avisar) == CONFIG_LIDA);
    CONFERIR(memcmp(&c, &padrao, sizeof c) == 0 && avisos == 0);

    CONFERIR(config_carregar(&c, "nao/existe/rhscan.ini", avisar) == CONFIG_NAO_GRAVOU);
    CONFERIR(memcmp(&c, &padrao, sizeof c) == 0);

    // Arquivo grande demais: vale o padrão e ele fica como está.
    FILE *f = fopen("grande.ini", "wb");
    for (int i = 0; i < CONFIG_ARQUIVO_MAX + 1; i++)
        fputc(';', f);
    fclose(f);
    CONFERIR(config_carregar(&c, "grande.ini", avisar) == CONFIG_ILEGIVEL);
    struct stat info;
    CONFERIR(stat("grande.ini", &info) == 0 && info.st_size == CONFIG_ARQUIVO_MAX + 1);
    CONFERIR(memcmp(&c, &padrao, sizeof c) == 0);
}

static void testar_texto(void)
{
    struct tm quando = {.tm_year = 126, .tm_mon = 11, .tm_mday = 23, .tm_hour = 14, .tm_min = 5, .tm_sec = 9};
    char s[64];
    CONFERIR(texto_linha_log(s, sizeof s, &quando, "a\nb") == 24 && strcmp(s, "2026-12-23 14:05:09 a b\n") == 0);
    CONFERIR(texto_linha_log(s, 24, &quando, "comprido") == 23 && strcmp(s, "2026-12-23 14:05:09 co\n") == 0);
    CONFERIR(texto_linha_log(s, 10, &quando, "x") == 0 && s[0] == '\0');

    texto_encurtar(s, sizeof s, "/curto", 10);
    CONFERIR(strcmp(s, "/curto") == 0);
    texto_encurtar(s, sizeof s, "abcdefghijkl", 9);
    CONFERIR(strcmp(s, "abc...jkl") == 0);
    texto_encurtar(s, sizeof s, "çãéíóúçãéíóú", 9);
    CONFERIR(strcmp(s, "çãé...íóú") == 0);
    texto_encurtar(s, 5, "abcdefgh", 8);
    CONFERIR(s[0] == '\0');
}

int main(void)
{
    testar_padrao();
    testar_leitura();
    testar_erros();
    testar_caminho();
    testar_arquivo();
    testar_texto();
    if (falhas)
        return fprintf(stderr, "%d falha(s)\n", falhas), 1;
    puts("core: tudo certo");
    return 0;
}
