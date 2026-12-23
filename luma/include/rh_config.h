/*
*   Config própria do RH Luma: /luma/rh/config.ini no microSD (/rw/luma/rh/config.ini no boot pela memória
*   interna). É separada do config.ini do Luma3DS.
*
*   O arm9 lê o arquivo em todo boot e o recria se faltar ou estiver corrompido. As escolhas seguem no CfwInfo
*   para a extensão do kernel, e a Rosalina as pega com svcGetSystemInfo(0x10000, RH_CFG_INFO) e grava o que mudar.
*
*   Sem dependências, para o testes/config.c testar no computador do build.
*/

#pragma once

#include <stdbool.h>
#include <string.h>

#define RH_CFG_PASTA    "rh"
#define RH_CFG_ARQUIVO  RH_CFG_PASTA "/config.ini"
#define RH_CFG_VERSAO   "1"
#define RH_CFG_TAMANHO  1024 // cabe o arquivo inteiro, com folga
#define RH_CFG_INFO     0x500

// As escolhas cabem num número só. Bits 0 e 1: CPU do New 3DS, nos mesmos valores da opção NEWCPU do Luma3DS
#define RH_CFG_CPU_FABRICA      0u
#define RH_CFG_CPU_MAXIMO       3u // 804 MHz + cache L2
#define RH_CFG_CPU_MASCARA      3u
#define RH_CFG_DEPURADOR        (1u << 2)
#define RH_CFG_INPUTREDIRECTION (1u << 3)

#define RH_CFG_PADRAO           RH_CFG_CPU_MAXIMO // serviços desligados

typedef enum RhConfigLeitura {
    RH_CFG_OK = 0,
    RH_CFG_INCOMPLETA,  // falta alguma opção: vale o padrão dela, e o arquivo precisa ser gravado de novo
    RH_CFG_CORROMPIDA,  // tudo volta ao padrão
} RhConfigLeitura;

static const char *const rhConfigCpuNomes[4] = { "off", "clock", "l2", "clock+l2" };

static inline char *rhConfigAparar(char *s)
{
    while (*s == ' ' || *s == '\t') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r')) s[--n] = '\0';
    return s;
}

static inline bool rhConfigLerChave(unsigned int *cfg, unsigned int bit, const char *valor)
{
    if (strcmp(valor, "0") != 0 && strcmp(valor, "1") != 0)
        return false;
    *cfg = valor[0] == '1' ? *cfg | bit : *cfg & ~bit;
    return true;
}

// Lê o texto do arquivo (e o estraga: corta as linhas no lugar). Sempre deixa um valor válido em cfg.
static inline RhConfigLeitura rhConfigLer(unsigned int *cfg, char *texto)
{
    enum { VERSAO = 1, CPU = 2, DEPURADOR = 4, INPUT = 8, TUDO = 15 };
    unsigned int lido = RH_CFG_PADRAO, vistas = 0;

    *cfg = RH_CFG_PADRAO;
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
        if (valor == NULL) return RH_CFG_CORROMPIDA;
        *valor++ = '\0';
        linha = rhConfigAparar(linha);
        valor = rhConfigAparar(valor);

        if (strcmp(linha, "versao") == 0)
        {
            if (strcmp(valor, RH_CFG_VERSAO) != 0) return RH_CFG_CORROMPIDA;
            vistas |= VERSAO;
        }
        else if (strcmp(linha, "cpu_new_3ds") == 0)
        {
            unsigned int i;
            for (i = 0; i < 4 && strcmp(valor, rhConfigCpuNomes[i]) != 0; i++);
            if (i == 4) return RH_CFG_CORROMPIDA;
            lido = (lido & ~RH_CFG_CPU_MASCARA) | i;
            vistas |= CPU;
        }
        else if (strcmp(linha, "depurador") == 0)
        {
            if (!rhConfigLerChave(&lido, RH_CFG_DEPURADOR, valor)) return RH_CFG_CORROMPIDA;
            vistas |= DEPURADOR;
        }
        else if (strcmp(linha, "input_redirection") == 0)
        {
            if (!rhConfigLerChave(&lido, RH_CFG_INPUTREDIRECTION, valor)) return RH_CFG_CORROMPIDA;
            vistas |= INPUT;
        }
        // Opção desconhecida: de uma versão mais nova. Ignora
    }

    if (!(vistas & VERSAO)) return RH_CFG_CORROMPIDA;
    *cfg = lido;
    return vistas == TUDO ? RH_CFG_OK : RH_CFG_INCOMPLETA;
}

// Monta o arquivo em out, que tem RH_CFG_TAMANHO bytes. Devolve o tamanho.
static inline size_t rhConfigEscrever(char *out, unsigned int cfg)
{
    strcpy(out,
        "; RH Luma: escolhas da secao Desempenho do menu da Rosalina.\n"
        "; Se este arquivo faltar ou tiver um valor invalido, o RH Luma volta ao padrao e o recria.\n"
        "\n"
        "[rh_luma]\n"
        "; Nao mude esta linha.\n"
        "versao = " RH_CFG_VERSAO "\n"
        "\n"
        "[desempenho]\n"
        "; So no New 3DS: off (padrao de fabrica), clock, l2 ou clock+l2.\n"
        "; Vale no lugar do app_launch_new_3ds_cpu do config.ini do Luma3DS.\n"
        "cpu_new_3ds = ");
    strcat(out, rhConfigCpuNomes[cfg & RH_CFG_CPU_MASCARA]);
    strcat(out,
        "\n"
        "\n"
        "[servicos]\n"
        "; 1 liga o servico sozinho em todo boot, quando o Wi-Fi conectar. 0 deixa desligado.\n"
        "depurador = ");
    strcat(out, cfg & RH_CFG_DEPURADOR ? "1\n" : "0\n");
    strcat(out, "input_redirection = ");
    strcat(out, cfg & RH_CFG_INPUTREDIRECTION ? "1\n" : "0\n");
    return strlen(out);
}
