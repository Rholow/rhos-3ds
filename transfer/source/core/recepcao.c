#include "recepcao.h"
#include "texto.h"
#include "velocidade.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

__attribute__((format(printf, 3, 4))) static bool recusar(Recusa *r, RecusaTipo tipo, const char *formato, ...)
{
    va_list args;
    va_start(args, formato);
    vsnprintf(r->texto, sizeof r->texto, formato, args);
    va_end(args);
    r->tipo = tipo;
    return false;
}

static bool recusar_grande(Recusa *r)
{
    return recusar(r, RECUSA_GRANDE, "O arquivo passa de 4 GB, que é o limite do microSD (FAT32)");
}

static bool recusar_microsd(const Ambiente *a, Recusa *r)
{
    int erro = errno;
    uint64_t livre;
    if (erro == EFBIG)
        return recusar_grande(r);
    if (erro == EISDIR)
        return recusar(r, RECUSA_NOME, "Já existe uma pasta com esse nome no destino");
    // Nem todo erro de microSD cheio vem com o código certo.
    if (erro == ENOSPC || (ambiente_espaco(a, &livre) && livre < GRAVADOR_BLOCO))
        return recusar(r, RECUSA_CHEIO, "O microSD ficou cheio");
    return recusar(r, RECUSA_MICROSD, "O microSD não aceitou a gravação (erro %d)", erro);
}

bool recepcao_cabe(const Ambiente *a, uint64_t tamanho, Recusa *recusa)
{
    if (tamanho > GRAVADOR_LIMITE)
        return recusar_grande(recusa);
    // O espaço livre vem em blocos inteiros do FAT32: se o tamanho cabe nele, os blocos também cabem.
    uint64_t livre;
    if (!ambiente_espaco(a, &livre) || tamanho <= livre)
        return true; // sem resposta do sistema, quem decide é a gravação
    char precisa[32], tem[32];
    texto_mb(precisa, sizeof precisa, tamanho);
    texto_mb(tem, sizeof tem, livre);
    return recusar(recusa, RECUSA_CHEIO, "Não cabe no microSD: precisa de %s e há %s livres", precisa, tem);
}

void recepcao_iniciar(Recepcao *r, const Ambiente *ambiente)
{
    r->ambiente = ambiente;
    gravador_iniciar(&r->gravador, ambiente->relogio_ms);
}

bool recepcao_aberta(const Recepcao *r)
{
    return r->gravador.fd >= 0;
}

bool recepcao_abrir(Recepcao *r, const char *pasta, const char *nome, uint64_t tamanho)
{
    r->recusa.tipo = RECUSA_NENHUMA;
    r->leituras = 0;
    r->inicio_ms = r->ambiente->relogio_ms();
    if (!caminho_nome(nome, r->nome))
        return recusar(&r->recusa, RECUSA_NOME, "O arquivo está sem nome");
    if (!recepcao_cabe(r->ambiente, tamanho, &r->recusa))
        return false;
    if (!ambiente_espaco(r->ambiente, &r->livre))
        r->livre = UINT64_MAX;
    return gravador_abrir(&r->gravador, r->ambiente->raiz, pasta, r->nome) || recusar_microsd(r->ambiente, &r->recusa);
}

bool recepcao_dados(Recepcao *r, const uint8_t *dados, size_t n)
{
    // Vale para quem não disse o tamanho, ou mentiu: para antes de encher o microSD.
    if (r->gravador.gravados + r->gravador.usado + n > r->livre)
        return recusar(&r->recusa, RECUSA_CHEIO, "O microSD ficou cheio");
    return gravador_dados(&r->gravador, dados, n) || recusar_microsd(r->ambiente, &r->recusa);
}

bool recepcao_concluir(Recepcao *r)
{
    const Gravador *g = &r->gravador;
    if (!gravador_concluir(&r->gravador))
        return recusar_microsd(r->ambiente, &r->recusa);

    uint64_t ms = r->ambiente->relogio_ms() - r->inicio_ms;
    char tamanho[32], velocidade[32], nome[128];
    texto_mb(tamanho, sizeof tamanho, g->gravados);
    texto_mb(velocidade, sizeof velocidade, velocidade_media(g->gravados, ms));
    texto_encurtar(nome, sizeof nome, r->nome, 40);
    ambiente_registrar(r->ambiente, "Recebido: %s, %s em %lu,%lu s, %s/s", nome, tamanho,
                       (unsigned long)(ms / 1000), (unsigned long)(ms % 1000 / 100), velocidade);
    ambiente_registrar(r->ambiente,
                       "  microSD: %lu ms no total, bloco mais lento %lu ms; rede: janela %d KB, leitura média %lu bytes",
                       (unsigned long)g->escrita_ms, (unsigned long)g->maior_escrita_ms, r->janela / 1024,
                       (unsigned long)(g->gravados / (r->leituras ? r->leituras : 1)));
    return true;
}

void recepcao_cancelar(Recepcao *r)
{
    gravador_cancelar(&r->gravador);
}
