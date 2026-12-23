// Testa os ajustes por jogo, luma/rh/jogos/<title ID>.ini (include/rh_jogo.h), no computador do build.
#include <stdio.h>
#include <stdlib.h>
#include "../include/rh_jogo.h"

static int casos;

static void falha(const char *nome) { printf("FALHA: jogo: %s\n", nome); exit(1); }

static bool igual(const RhJogo *a, const RhJogo *b)
{
    return a->cpu == b->cpu && a->plugin == b->plugin && a->ips == b->ips;
}

static void confere(const char *nome, const char *texto, size_t n, bool certo, RhJogo esperado)
{
    char *buf = malloc(n + 1); // tamanho exato, para o sanitizer pegar leitura fora do texto
    RhJogo jogo = { 9, 9, 9 };
    memcpy(buf, texto, n);
    if (rhJogoLer(&jogo, buf, n) != certo || !igual(&jogo, &esperado)) falha(nome);
    free(buf);
    casos++;
}

#define TEXTO(nome, texto, certo, ...) confere(nome, texto, sizeof(texto) - 1, certo, (RhJogo){ __VA_ARGS__ })
#define P RH_JOGO_PADRAO

int main(void)
{
    static const unsigned char chaves[3] = { 0, 1, P };
    char texto[RH_JOGO_TAMANHO], caminho[RH_JOGO_CAMINHO];

    for (unsigned char cpu = 0; cpu <= P; cpu++)
        for (int i = 0; i < 9; i++)
        {
            RhJogo jogo = { cpu, chaves[i / 3], chaves[i % 3] };
            size_t n = rhJogoEscrever(texto, &jogo);
            if (n >= RH_JOGO_TAMANHO - 100) falha("arquivo sem folga");
            confere("ida e volta", texto, n, true, jogo);
            if (rhJogoTudoPadrao(&jogo) != (cpu == P && i == 8)) falha("tudo no padrão");

            // Gravação interrompida: só o arquivo inteiro vale, com ou sem a última quebra de linha
            for (size_t corte = 0; corte < n - 1; corte++)
            {
                confere("cortado", texto, corte, false, rhJogoPadrao);

                // O tamanho certo, mas com zeros no lugar do fim
                char zeros[RH_JOGO_TAMANHO] = { 0 };
                memcpy(zeros, texto, corte);
                confere("zeros no fim", zeros, n, false, rhJogoPadrao);
            }
            confere("sem a última quebra", texto, n - 1, true, jogo);
        }

    TEXTO("vazio", "", false, P, P, P);
    TEXTO("lixo", "\x01\x02\xFFlixo\n\x7F", false, P, P, P);
    TEXTO("sem versão", "cpu_new_3ds = off\nplugin = 1\n", false, P, P, P);
    TEXTO("outra versão", "plugin = 1\nversao = 9\n", false, P, P, P);
    TEXTO("clock inválido", "cpu_new_3ds = 2000mhz\nversao = 1\n", false, P, P, P);
    TEXTO("chave inválida", "plugin = sim\nversao = 1\n", false, P, P, P);
    TEXTO("linha sem valor", "patch_ips\nversao = 1\n", false, P, P, P);
    TEXTO("lixo depois da versão", "plugin = 1\nversao = 1\nlixo", false, P, P, P);
    TEXTO("falta opção", "patch_ips = 0\nversao = 1\n", true, P, P, 0);
    TEXTO("opção nova", "futura = x\nplugin = 1\nversao = 1\n", true, P, 1, P);
    TEXTO("Bloco de Notas", "\xEF\xBB\xBF[jogo]\r\ncpu_new_3ds=l2\r\nplugin=0\r\npatch_ips = 1 \r\nversao=1\r\n", true, 2, 0, 1);

    rhJogoCaminho(caminho, 0x00040000001A2B00ull, "ini");
    if (strcmp(caminho, "/luma/rh/jogos/00040000001A2B00.ini") != 0 || strlen(caminho) + 1 != RH_JOGO_CAMINHO) falha("caminho");
    rhJogoCaminho(caminho, 0xFEDCBA9876543210ull, "bak");
    if (strcmp(caminho, "/luma/rh/jogos/FEDCBA9876543210.bak") != 0) falha("caminho cheio");

    if (!rhJogoEhJogo(0x0004000000030800ull) || !rhJogoEhJogo(0x00040002000AAA00ull)) falha("jogo e demonstração");
    if (rhJogoEhJogo(0x0004001000021000ull) || rhJogoEhJogo(0x0004003000008F02ull) || rhJogoEhJogo(0x0004013000001702ull) || rhJogoEhJogo(0))
        falha("título do sistema");
    if (!rhJogoLigado(P, true) || rhJogoLigado(P, false) || !rhJogoLigado(1, false) || rhJogoLigado(0, true)) falha("escolha e padrão");

    printf("jogo: %d casos certos\n", casos);
    return 0;
}
