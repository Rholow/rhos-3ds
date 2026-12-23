// Conta o custo de cada quadro de um núcleo a partir do rastro do qemu-arm. Ver custo.sh.
//
// Entrada: a saída de "qemu-arm -d in_asm,exec,nochain". Cada bloco de código aparece uma vez com os
// seus bytes ("IN:") e depois uma linha "Trace" a cada vez que roda.
// Saída: uma linha por quadro, "quadro instruções falhas". As falhas são do cache de instruções do
// 3DS (16 KB, 4 vias, linhas de 32 bytes). Quatro bytes contam como uma instrução ARM.
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BLOCOS (1u << 20)          // potência de 2, bem maior que o total de blocos de um núcleo
#define CONJUNTOS 128
#define VIAS 4
#define LINHA 32

static struct { uint32_t endereco, bytes; } blocos[BLOCOS];
static uint32_t cache[CONJUNTOS][VIAS];
static unsigned long long instrucoes, falhas;

static unsigned achar(uint32_t endereco)
{
    unsigned i = (endereco * 2654435761u) >> 12;
    while (blocos[i].endereco && blocos[i].endereco != endereco)
        i = (i + 1) % BLOCOS;
    return i;
}

static void ler_linha(uint32_t numero)
{
    uint32_t *c = cache[numero % CONJUNTOS];
    int via = 0;
    while (via < VIAS - 1 && c[via] != numero)
        via++;
    if (c[via] != numero)
        falhas++;
    memmove(c + 1, c, via * sizeof *c);
    c[0] = numero;
}

static void rodou(uint32_t endereco)
{
    uint32_t bytes = blocos[achar(endereco)].bytes;
    if (!bytes)
        return;
    instrucoes += bytes / 4;
    for (uint32_t l = endereco / LINHA; l <= (endereco + bytes - 1) / LINHA; l++)
        ler_linha(l);
}

int main(void)
{
    static char linha[4096];
    uint32_t lendo = 0, entrada = 0;
    bool titulo = false;
    unsigned quadro = 0;
    unsigned long long antes_i = 0, antes_f = 0;
    setvbuf(stdin, NULL, _IOFBF, 1 << 22);
    while (fgets_unlocked(linha, sizeof linha, stdin)) {
        if (strncmp(linha, "Trace", 5) == 0) {           // Trace 0: 0x... [a/endereço/b/c] símbolo
            char *p = strchr(linha, '/');
            if (!p)
                continue;
            uint32_t endereco = strtoul(p + 1, &p, 16);
            char *nome = strchr(p, ']');
            if (nome && strcmp(nome + 1, " nucleo_quadro\n") == 0) {
                if (!entrada)
                    entrada = endereco;                  // os outros blocos da função têm o mesmo nome
                if (endereco == entrada) {
                    if (quadro)
                        printf("%u %llu %llu\n", quadro, instrucoes - antes_i, falhas - antes_f);
                    quadro++;
                    antes_i = instrucoes;
                    antes_f = falhas;
                }
            }
            rodou(endereco);
        } else if (strncmp(linha, "IN:", 3) == 0) {
            titulo = true;
        } else if (titulo && strncmp(linha, "0x", 2) == 0) {
            lendo = strtoul(linha, NULL, 16);
            unsigned i = achar(lendo);
            blocos[i].endereco = lendo;
            blocos[i].bytes = 0;
            titulo = false;
        } else if (lendo && strncmp(linha, "OBJD-T: ", 8) == 0) {
            blocos[achar(lendo)].bytes += strcspn(linha + 8, "\n") / 2;
        } else {
            lendo = 0;
        }
    }
    return 0;
}
