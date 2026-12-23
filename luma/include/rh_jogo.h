/*
*   Ajustes por jogo do RH Luma: /luma/rh/jogos/<title ID>.ini. O plano está em docs/por-jogo.md.
*
*   A Rosalina grava (seção Jogo atual), e o loader lê e aplica ao abrir o jogo.
*
*   Sem dependências, para o testes/jogo.c testar no computador do build.
*/

#pragma once

#include "rh_config.h"

#define RH_JOGO_PASTA    "/luma/" RH_CFG_PASTA "/jogos"
#define RH_JOGO_VERSAO   "1"
#define RH_JOGO_TAMANHO  512 // arquivo maior que isto não é nosso
#define RH_JOGO_CAMINHO  (sizeof(RH_JOGO_PASTA "/0123456789ABCDEF.ini"))

// svcKernelSetState(RH_CPU_JOGO, valor), só no New 3DS. Valor: os bits do tipo 10 (0 = 804 MHz, 1 = L2) com
// RH_CPU_JOGO_VALE, enquanto o jogo estiver aberto, ou 0 para encerrar e voltar ao último pedido do sistema
#define RH_CPU_JOGO      0x10500
#define RH_CPU_JOGO_VALE (1u << 7)

// Terceiro valor do comando 1 da porta plg:ldr. O bit 0 é o do Luma3DS: homebrew
#define RH_PLG_ESCOLHIDO (1u << 8) // o jogo tem escolha própria, e o bit de baixo diz qual
#define RH_PLG_LIGADO    (1u << 9)

// Clock: 0 a 3, como em rhConfigCpuNomes. Plugin e patch: 0 ou 1. Ou RH_JOGO_PADRAO, que segue a opção geral
#define RH_JOGO_PADRAO   4u

typedef struct RhJogo {
    unsigned char cpu, plugin, ips;
} RhJogo;

static const RhJogo rhJogoPadrao = { RH_JOGO_PADRAO, RH_JOGO_PADRAO, RH_JOGO_PADRAO };

static inline bool rhJogoTudoPadrao(const RhJogo *jogo)
{
    return jogo->cpu == RH_JOGO_PADRAO && jogo->plugin == RH_JOGO_PADRAO && jogo->ips == RH_JOGO_PADRAO;
}

// Jogos e aplicativos (00040000) e demonstrações (00040002). Aplicativos do sistema ficam de fora
static inline bool rhJogoEhJogo(unsigned long long titleId)
{
    unsigned int alto = (unsigned int)(titleId >> 32);
    return alto == 0x00040000 || alto == 0x00040002;
}

// Vale para um valor de plugin ou de ips
static inline bool rhJogoLigado(unsigned int escolha, bool geral)
{
    return escolha == RH_JOGO_PADRAO ? geral : escolha != 0;
}

// out tem RH_JOGO_CAMINHO bytes, e extensao tem 3 letras
static inline void rhJogoCaminho(char *out, unsigned long long titleId, const char *extensao)
{
    strcpy(out, RH_JOGO_PASTA "/0000000000000000.");
    strcat(out, extensao);
    for (char *p = out + sizeof(RH_JOGO_PASTA "/0000000000000000") - 2; titleId != 0; titleId >>= 4)
        *p-- = "0123456789ABCDEF"[titleId & 0xF];
}

static inline bool rhJogoLerValor(unsigned char *out, const char *valor, const char *const *nomes, unsigned int quantos)
{
    if (strcmp(valor, "padrao") == 0)
    {
        *out = RH_JOGO_PADRAO;
        return true;
    }
    for (unsigned int i = 0; i < quantos; i++)
        if (strcmp(valor, nomes[i]) == 0)
        {
            *out = (unsigned char)i;
            return true;
        }
    return false;
}

static const char *const rhJogoChaveNomes[2] = { "0", "1" };

// Lê os n bytes do arquivo. O texto precisa de um byte livre depois deles, e sai cortado em linhas.
// Devolve false se estiver corrompido, com tudo no padrão
static inline bool rhJogoLer(RhJogo *jogo, char *texto, size_t n)
{
    RhJogo lido = rhJogoPadrao;
    bool versao = false;

    *jogo = rhJogoPadrao;
    texto[n] = '\0';
    if (strlen(texto) != n) return false; // zeros no meio: cartão com defeito ou gravação interrompida
    if (strncmp(texto, "\xEF\xBB\xBF", 3) == 0) // marca que o Bloco de Notas do Windows põe no começo
        texto += 3;

    while (texto != NULL)
    {
        char *linha = texto;
        texto = strchr(linha, '\n');
        if (texto != NULL) *texto++ = '\0';

        linha = rhConfigAparar(linha);
        if (*linha == '\0' || *linha == ';' || *linha == '#' || *linha == '[')
            continue;

        char *valor = strchr(linha, '=');
        if (valor == NULL) return false;
        *valor++ = '\0';
        linha = rhConfigAparar(linha);
        valor = rhConfigAparar(valor);

        bool certo = true; // opção desconhecida: de uma versão mais nova. Ignora
        if (strcmp(linha, "versao") == 0)
            certo = versao = strcmp(valor, RH_JOGO_VERSAO) == 0;
        else if (strcmp(linha, "cpu_new_3ds") == 0)
            certo = rhJogoLerValor(&lido.cpu, valor, rhConfigCpuNomes, 4);
        else if (strcmp(linha, "plugin") == 0)
            certo = rhJogoLerValor(&lido.plugin, valor, rhJogoChaveNomes, 2);
        else if (strcmp(linha, "patch_ips") == 0)
            certo = rhJogoLerValor(&lido.ips, valor, rhJogoChaveNomes, 2);
        if (!certo) return false;
    }

    if (!versao) return false;
    *jogo = lido;
    return true;
}

// Monta o arquivo em out, que tem RH_JOGO_TAMANHO bytes. Devolve o tamanho.
static inline size_t rhJogoEscrever(char *out, const RhJogo *jogo)
{
    strcpy(out,
        "; RH Luma: ajustes so deste jogo. Apagar este arquivo volta ao padrao.\n"
        "[jogo]\n"
        "; So no New 3DS: padrao, off (o que o jogo pede), clock, l2 ou clock+l2.\n"
        "cpu_new_3ds = ");
    strcat(out, jogo->cpu < 4 ? rhConfigCpuNomes[jogo->cpu] : "padrao");
    strcat(out, "\n; padrao, 0 (desligado) ou 1 (ligado).\nplugin = ");
    strcat(out, jogo->plugin < 2 ? rhJogoChaveNomes[jogo->plugin] : "padrao");
    strcat(out, "\npatch_ips = ");
    strcat(out, jogo->ips < 2 ? rhJogoChaveNomes[jogo->ips] : "padrao");
    strcat(out,
        "\n; Nao mude esta linha. Ela fica no fim: se faltar, o arquivo foi cortado.\n"
        "versao = " RH_JOGO_VERSAO "\n");
    return strlen(out);
}
