// Ajustes em texto "chave=valor": config.ini (geral) e jogos/<sistema>/<rom>.ini (emu/docs/microsd.md).
#pragma once
#include <stdbool.h>
#include <stddef.h>

#include "caminhos.h"

#define AJUSTES_TAMANHO_MAX 4096
#define AJUSTE_ARQUIVO_MAX (CAMINHO_MAX + 160)

// Caminho do arquivo de ajustes de um jogo. `pasta_emu`: "sdmc:/rhos-3ds/emu". false: não cabe.
bool ajuste_arquivo_do_jogo(char *arquivo, size_t tamanho, const char *pasta_emu, const char *sistema,
                            const char *rom);
// false: não há arquivo ou a chave não está nele. Chave repetida: vale a última.
bool ajuste_ler(const char *arquivo, const char *chave, char *valor, size_t tamanho);
// Procura a chave, nesta ordem, no arquivo do jogo (pode ser NULL), no geral como "<chave>_<sistema>" e
// no geral. `aceitar` guarda o valor em `dado`, ou devolve false para ele ser ignorado.
#define AJUSTE_VALOR_MAX 64
typedef bool AjusteAceitar(const char *valor, void *dado);
bool ajuste_em_camadas(const char *do_jogo, const char *geral, const char *chave, const char *sistema,
                       AjusteAceitar *aceitar, void *dado);
// Troca ou acrescenta uma chave e mantém o resto do arquivo como está. false: não gravou.
bool ajuste_gravar(const char *arquivo, const char *chave, const char *valor);
