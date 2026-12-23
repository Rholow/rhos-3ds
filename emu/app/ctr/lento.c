#include "lento.h"
#include "ajustes.h"
#include "console.h"
#include "registro.h"
#include "tela.h"

#include <string.h>

#define CHAVE "aviso_lento"        // continuar ou voltar

bool lento_confirmar(const char *rom, const Sistema *s)
{
    if (novo_3ds || !s->pesado)
        return true;
    char arquivo[AJUSTE_ARQUIVO_MAX], antes[16] = "";
    bool cabe = ajuste_arquivo_do_jogo(arquivo, sizeof arquivo, PASTA_EMU, s->id, rom);
    if (cabe && ajuste_ler(arquivo, CHAVE, antes, sizeof antes) && strcmp(antes, "continuar") == 0)
        return true;

    TelaResposta r = tela_continuar("Este jogo pode ficar lento neste modelo", caminho_nome(rom),
                                    strcmp(antes, "voltar") == 0);
    if (r == TELA_SAIR)
        return false;
    const char *agora = r == TELA_ESCOLHER ? "continuar" : "voltar";
    registrar("aviso de lentidão: %s", agora);
    if (strcmp(agora, antes) != 0 && (!cabe || !ajuste_gravar(arquivo, CHAVE, agora)))
        registrar("ERRO: não consegui gravar a escolha: %s", arquivo);
    return r == TELA_ESCOLHER;
}
