/*
*   Seção Desempenho do menu do RH Luma: clock do New 3DS, chaves dos serviços de fundo e estado do console.
*/

#pragma once

#include <3ds/types.h>
#include "menu.h"

extern Menu desempenhoMenu;

// Escolhas atuais, no formato de include/rh_config.h
extern u32 rhEscolhas;

void Desempenho_Iniciar(void);
void Desempenho_LigarServicosPendentes(void);

// Chamadas pelo menuDraw: textos dos itens antes de desenhar, e as linhas de estado embaixo deles
void DesempenhoMenu_AtualizarItens(void);
void DesempenhoMenu_DesenharEstado(void);

bool DesempenhoMenu_EhOld3ds(void);
void DesempenhoMenu_AlternarCpu(void);
void DesempenhoMenu_AlternarDepurador(void);
void DesempenhoMenu_AlternarInputRedirection(void);
void DesempenhoMenu_AlternarPlugins(void);
