// RH Emu: o menu. Mostra os sistemas e os jogos e abre o programa do núcleo certo.
// Não emula nada.
#include <3ds.h>
#include <string.h>

#include "abrir.h"
#include "console.h"
#include "escolha.h"
#include "lento.h"
#include "registro.h"
#include "sistemas.h"
#include "tela.h"
#include "video.h"

// Um ícone sem nucleos.txt pula para cá com o pedido pronto: só repassa.
static bool pedido_pronto(int argc, char **argv, Pedido *p)
{
    Pedido arquivo;
    PedidoResultado r = pedido_ler(PASTA_EMU "/pedido.txt", osGetTime(), &arquivo);
    if (pedido_dos_argumentos(argc, argv, p) == PEDIDO_OK)
        return true;
    if (r == PEDIDO_OK) {
        *p = arquivo;
        return true;
    }
    if (r != PEDIDO_AUSENTE)
        registrar("pedido.txt ignorado: %s", pedido_motivo(r));
    return false;
}

static bool abrir(Pedido *p, const char **erro)
{
    const Sistema *s = p->sistema[0] ? sistema_por_id(p->sistema) : sistema_da_rom(p->rom);
    if (!s) {
        *erro = "Pedido de abertura inválido. Crie o ícone de novo.";
        return false;
    }
    strcpy(p->sistema, s->id);
    registrar("ROM: %s (%s, origem: %s)", p->rom, s->nome, p->origem[0] ? p->origem : "não informada");
    return abrir_nucleo(sistema_nucleo(s, novo_3ds), p, erro);
}

int main(int argc, char **argv)
{
    console_iniciar();
    registro_iniciar();
    registrar("==== rh-emu %s ====", APP_VERSAO);
    console_registrar();
    if (!video_iniciar() || !tela_iniciar("RH Emu")) {
        registrar("ERRO: não consegui iniciar o vídeo");
        return 1;
    }

    Pedido p;
    bool pronto = pedido_pronto(argc, argv, &p), continuar = true;
    while (continuar) {
        if (!pronto) {
            if (!escolher_jogo(NULL, &p))
                break;
            strcpy(p.origem, "menu");
            // Pergunta aqui, para Voltar cair direto na lista de sistemas. O núcleo também pergunta, se ninguém
            // perguntou antes: é o caso de um ícone.
            if (!lento_confirmar(p.rom, sistema_por_id(p.sistema))) {
                if (aptShouldClose())
                    break;
                continue;
            }
        }
        pronto = false;
        const char *erro = NULL;
        if (abrir(&p, &erro))
            break;                 // o núcleo abre quando este programa terminar
        registrar("ERRO: %s", erro);
        continuar = tela_aviso(erro, p.rom) == TELA_ESCOLHER;
    }

    tela_encerrar();
    video_encerrar();
    return 0;
}
