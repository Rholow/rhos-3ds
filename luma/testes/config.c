// Testa a leitura e a escrita do luma/rh/config.ini (include/rh_config.h) no computador do build.
#include <stdio.h>
#include <stdlib.h>
#include "../include/rh_config.h"

static int casos;

static void confere(const char *nome, const char *texto, RhConfigLeitura esperada, unsigned int cfgEsperada)
{
    char buf[RH_CFG_TAMANHO + 1];
    unsigned int cfg = 0xDEAD;
    snprintf(buf, sizeof(buf), "%s", texto);
    RhConfigLeitura r = rhConfigLer(&cfg, buf);
    if (r != esperada || cfg != cfgEsperada)
    {
        printf("FALHA: config: %s: leitura %d (esperada %d), valor %u (esperado %u)\n", nome, r, esperada, cfg, cfgEsperada);
        exit(1);
    }
    casos++;
}

int main(void)
{
    char texto[RH_CFG_TAMANHO], copia[RH_CFG_TAMANHO];

    // Tudo o que se grava volta igual
    for (unsigned int cfg = 0; cfg < 16; cfg++)
    {
        size_t n = rhConfigEscrever(texto, cfg);
        if (n >= RH_CFG_TAMANHO - 200) { printf("FALHA: config: arquivo sem folga (%zu bytes)\n", n); return 1; }
        confere("ida e volta", texto, RH_CFG_OK, cfg);
    }

    // Queda de energia no meio da gravação: cortado em qualquer ponto, nunca dá um valor que ninguém escolheu
    for (unsigned int cfg = 0; cfg < 16; cfg++)
    {
        size_t n = rhConfigEscrever(texto, cfg);
        for (size_t corte = 0; corte < n; corte++)
        {
            memcpy(copia, texto, corte);
            copia[corte] = '\0';
            unsigned int lido;
            rhConfigLer(&lido, copia);
            unsigned int cpu = lido & RH_CFG_CPU_MASCARA, servicos = lido & ~RH_CFG_CPU_MASCARA;
            // "clock+l2" cortado em "clock" ainda é um valor válido da opção
            bool cpuOk = cpu == (cfg & 3) || cpu == RH_CFG_CPU_MAXIMO || ((cfg & 3) == 3 && cpu == 1);
            if (!cpuOk || (servicos & ~cfg)) { printf("FALHA: config: corte em %zu ligou algo sozinho\n", corte); return 1; }
            casos++;
        }
    }

    confere("vazio", "", RH_CFG_CORROMPIDA, RH_CFG_PADRAO);
    confere("lixo", "\x01\x02\xFFlixo\n\x7F", RH_CFG_CORROMPIDA, RH_CFG_PADRAO);
    confere("sem versão", "cpu_new_3ds = off\ndepurador = 1\ninput_redirection = 1\n", RH_CFG_CORROMPIDA, RH_CFG_PADRAO);
    confere("outra versão", "versao = 9\ncpu_new_3ds = off\n", RH_CFG_CORROMPIDA, RH_CFG_PADRAO);
    confere("valor inválido", "versao = 1\ncpu_new_3ds = 2000mhz\n", RH_CFG_CORROMPIDA, RH_CFG_PADRAO);
    confere("chave inválida", "versao = 1\ncpu_new_3ds = off\ndepurador = sim\n", RH_CFG_CORROMPIDA, RH_CFG_PADRAO);
    confere("falta opção", "versao = 1\ncpu_new_3ds = off\n", RH_CFG_INCOMPLETA, 0);
    confere("opção nova", "versao = 1\ncpu_new_3ds = l2\ndepurador = 1\ninput_redirection = 0\nfutura = x\n", RH_CFG_OK, 2 | RH_CFG_DEPURADOR);
    confere("Bloco de Notas", "\xEF\xBB\xBF[rh_luma]\r\nversao=1\r\ncpu_new_3ds=off\r\ndepurador=0\r\ninput_redirection = 1 \r\n", RH_CFG_OK, RH_CFG_INPUTREDIRECTION);

    printf("config do RH Luma: %d casos certos\n", casos);
    return 0;
}
