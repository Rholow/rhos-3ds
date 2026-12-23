#include <3ds.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "config.h"
#include "log.h"
#include "modelo.h"
#include "sistemas.h"
#include "tela.h"

#define QUADROS_REDESENHO 30 // meio segundo

static Config s_config;
static Tela s_tela;

static void avisar(const char *texto)
{
    s_tela.config_avisos++;
    log_escrever("AVISO: %s", texto);
}

// Registrada com atexit: roda em qualquer saída do programa, normal ou por erro.
static void encerrar(void)
{
    tela_encerrar();
    log_escrever("RH Scan fechado");
}

static void carregar_config(void)
{
    s_tela.config = &s_config;
    s_tela.config_resultado = config_carregar(&s_config, PASTA_SCAN "/rhscan.ini", avisar);
    static const char *const TEXTOS[] = {
        [CONFIG_LIDA] = "rhscan.ini lido",
        [CONFIG_CRIADA] = "rhscan.ini não existia: criado com o padrão",
        [CONFIG_NAO_GRAVOU] = "AVISO: não consegui criar o rhscan.ini. Vale o padrão",
        [CONFIG_ILEGIVEL] = "AVISO: não consegui ler o rhscan.ini. Vale o padrão, e o arquivo ficou como estava",
    };
    log_escrever("%s. Limite de ícones: %d", TEXTOS[s_tela.config_resultado], s_config.limite);

    for (int i = 0; i < s_config.total; i++) {
        const Pasta *p = &s_config.pastas[i];
        struct stat info;
        s_tela.existe[i] = stat(p->caminho, &info) == 0 && S_ISDIR(info.st_mode);
        log_escrever("pasta de %s, %s%s: %s", SISTEMAS[p->sistema].nome, p->ligada ? "ligada" : "desligada",
                     s_tela.existe[i] ? "" : ", não existe", p->caminho);
    }
}

int main(void)
{
    s_tela.modelo = modelo_detectar();
    log_iniciar();
    s_tela.log_ok = log_escrever("RH Scan %s aberto. Modelo: %s (%s)", APP_VERSAO,
                                 s_tela.modelo.novo ? "New 3DS" : "Old 3DS",
                                 s_tela.modelo.nome ? s_tela.modelo.nome : "o console não informou qual");
    carregar_config();
    atexit(encerrar);

    if (!tela_iniciar()) {
        log_escrever("ERRO: a tela não abriu, falta memória");
        return 1;
    }

    // Só desenha quando algo muda ou a cada meio segundo, para poupar a bateria.
    hidSetRepeatParameters(20, 6);
    int sobra = s_config.total > TELA_LINHAS ? s_config.total - TELA_LINHAS : 0;
    int quadros = QUADROS_REDESENHO;
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START)
            break;
        u32 teclas = hidKeysDownRepeat();
        int primeira = s_tela.primeira + !!(teclas & KEY_DOWN) - !!(teclas & KEY_UP);
        if (primeira >= 0 && primeira <= sobra && primeira != s_tela.primeira) {
            s_tela.primeira = primeira;
            quadros = QUADROS_REDESENHO;
        }
        if (++quadros > QUADROS_REDESENHO) {
            tela_desenhar(&s_tela);
            quadros = 0;
        }
        gspWaitForVBlank();
    }
    return 0;
}
