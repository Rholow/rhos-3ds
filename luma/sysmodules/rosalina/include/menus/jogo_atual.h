/*
*   Seção Jogo atual do menu do RH Luma: ajustes gravados só para o jogo aberto. Plano em luma/docs/por-jogo.md.
*/

#pragma once

#include <3ds/types.h>
#include "menu.h"

extern Menu jogoAtualMenu;

// Chamada ao entrar na seção: descobre o jogo aberto e lê o que está salvo para ele
void JogoAtualMenu_Abrir(void);

// Chamadas pelo menuDraw: textos dos itens antes de desenhar, e as linhas de baixo
void JogoAtualMenu_AtualizarItens(void);
void JogoAtualMenu_DesenharEstado(void);

bool JogoAtualMenu_TemJogo(void);
bool JogoAtualMenu_SemJogo(void);
bool JogoAtualMenu_TemJogoNoNew3ds(void);
void JogoAtualMenu_AlternarCpu(void);
void JogoAtualMenu_AlternarPlugin(void);
void JogoAtualMenu_AlternarIps(void);
void JogoAtualMenu_VoltarAoPadrao(void);

// Uma letra de Unicode para a fonte do menu, também usada na seção Rede. 0 = não mostrar
char letraDoMenu(u16 c);
