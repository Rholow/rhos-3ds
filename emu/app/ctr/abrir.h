// Troca de programa: do menu para o núcleo certo, e do núcleo de volta para o menu.
// Num .cia vale o salto do sistema com o pedido.txt; num .3dsx, o carregador do Homebrew Launcher
// com argumentos. O outro programa só começa depois que este terminar.
#pragma once
#include <stdbool.h>

#include "pedido.h"

// `p` precisa de sistema, rom e origem. false: não deu, e o motivo está em `*erro`.
bool abrir_nucleo(const char *nucleo, Pedido *p, const char **erro);
bool abrir_menu(void);             // false: o menu não está instalado
