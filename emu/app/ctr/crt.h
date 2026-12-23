// Linhas de varredura do filtro CRT: um shader nosso, com citro3d.
#pragma once
#include <citro2d.h>

void crt_iniciar(void);            // depois da citro2d. Se falhar, crt_linhas() não faz nada
void crt_encerrar(void);
// Escurece uma linha sim, uma não, num pedaço da tela de cima, que já tem de ser o alvo da citro2d.
// `escurecer`: quanto tirar do brilho, de 0 a 1.
void crt_linhas(float x, float y, float l, float a, float escurecer);
