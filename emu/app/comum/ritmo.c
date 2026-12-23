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
    r->alvo = r->proximo = vblank;
    r->perdido = false;
    r->pulados = 0;
}

uint32_t ritmo_proximo(Ritmo *r, uint32_t vblank)
{
    r->alvo += r->passo;
    bool perdido = (double)vblank > r->alvo + 3.0;
    if (perdido)
        r->alvo = vblank;
    r->perdido = perdido;
    r->proximo = (uint32_t)ceil(r->alvo - 1e-3);
    return r->proximo;
}

bool ritmo_pular(Ritmo *r, uint32_t vblank)
{
    bool atrasado = r->perdido || (int32_t)(vblank - r->proximo) > 0;
    if (!atrasado || r->pulados == PULO_MAX) {
        r->pulados = 0;
        return false;
    }
    r->pulados++;
    return true;
}

static float limitar(float v, float menor, float maior) { return v < menor ? menor : v > maior ? maior : v; }

void som_iniciar(SomTaxa *s, float alvo)
{
    s->fila = alvo;
    s->atraso = 1.0f;
}

float som_taxa(SomTaxa *s, float na_fila, float alvo, float atraso)
{
    s->fila += (na_fila - s->fila) * 0.5f;
    s->atraso += (limitar(atraso, 0.0f, 2.0f) - s->atraso) / 16.0f;

    float cheia = s->fila / alvo;
    float fino = 1.0f + 0.005f * limitar(cheia - 1.0f, -1.0f, 1.0f);
    float velocidade = 1.0f / limitar(s->atraso, 1.0f, 2.0f);
    // Um engasgo isolado quase não baixa a fila. Só a lentidão que dura chega a 70% dela.
    float lento = limitar((1.0f - cheia) / 0.3f, 0.0f, 1.0f);
    // Reserva de segurança: abaixo de meia fila, freia mais.
    float freio = limitar(0.5f + cheia, 0.5f, 1.0f);
    return (fino + (velocidade - fino) * lento) * freio;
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
