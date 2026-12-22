#include "ritmo.h"

#include <math.h>
#include <string.h>

static bool acompanha_a_tela(float fps) { return fabsf(fps / TELA_HZ - 1.0f) < 0.02f; }

float ritmo_fps_real(float fps_jogo)
{
    return acompanha_a_tela(fps_jogo) ? TELA_HZ : fps_jogo;
}

void ritmo_iniciar(Ritmo *r, float fps_jogo, uint32_t vblank)
{
    r->passo = TELA_HZ / ritmo_fps_real(fps_jogo);
    r->alvo = vblank;
}

uint32_t ritmo_proximo(Ritmo *r, uint32_t vblank)
{
    r->alvo += r->passo;
    if ((double)vblank > r->alvo + 3.0)
        r->alvo = vblank;
    return (uint32_t)ceil(r->alvo - 1e-3);
}

float som_ajuste(float na_fila, float alvo)
{
    float erro = na_fila / alvo - 1.0f;
    if (erro >= -0.5f)
        return 1.0f + 0.005f * (erro > 1.0f ? 1.0f : erro);
    // De 0,9975 (meia fila) até 0,5 (fila vazia).
    float falta = (-0.5f - erro) * 2.0f;
    return 0.9975f - 0.4975f * (falta > 1.0f ? 1.0f : falta);
}

void medidor_iniciar(Medidor *m) { memset(m, 0, sizeof *m); }

bool medidor_quadro(Medidor *m, double intervalo, float ms)
{
    m->quadros++;
    m->quadros_janela++;
    m->segundos += intervalo;
    m->segundos_janela += intervalo;
    m->ms_emulacao += ms;
    if (ms > m->ms_pior)
        m->ms_pior = ms;
    if (m->segundos_janela < MEDIDOR_JANELA)
        return false;
    m->fps_janela = (float)(m->quadros_janela / m->segundos_janela);
    m->segundos_janela = 0;
    m->quadros_janela = 0;
    return true;
}

float medidor_fps(const Medidor *m)
{
    return m->segundos > 0 ? (float)(m->quadros / m->segundos) : 0;
}

float medidor_ms(const Medidor *m)
{
    return m->quadros ? (float)(m->ms_emulacao / m->quadros) : 0;
}
