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

static bool recusar_pasta(Recusa *r)
{
    return recusar(r, RECUSA_NOME, "Já existe uma pasta com esse nome no destino");
}

static bool recusar_existe(Recusa *r)
{
    return recusar(r, RECUSA_EXISTE, "Já existe um arquivo com esse nome no destino");
}

static bool recusar_microsd(const Ambiente *a, Recusa *r)
{
    int erro = errno;
    uint64_t livre;
    if (erro == EFBIG)
        return recusar_grande(r);
    if (erro == EISDIR)
        return recusar_pasta(r);
    if (erro == EEXIST)
        return recusar_existe(r);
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

bool recepcao_nome_livre(const Ambiente *a, const char *pasta, const char *nome, char livre[CAMINHO_NOME])
{
    const char *extensao = strrchr(nome, '.');
    if (!extensao || extensao == nome || strlen(extensao) > 16)
        extensao = nome + strlen(nome);
    for (int n = 2; n < 1000; n++) {
        char fim[32], base[CAMINHO_NOME];
        size_t t = snprintf(fim, sizeof fim, " (%d)%s", n, extensao);
        snprintf(base, sizeof base, "%.*s", (int)(extensao - nome), nome);
        texto_copiar(livre, CAMINHO_NOME - t, base); // corta o nome comprido, nunca a extensão
        strcat(livre, fim);
        if (gravador_o_que_ha(a->raiz, pasta, livre) == NADA_AQUI)
            return true;
    }
    return false;
}

static bool conferir(const Ambiente *a, const char *pasta, const char *bruto, char nome[CAMINHO_NOME],
                     uint64_t tamanho, SeExistir se_existir, Recusa *recusa)
{
    if (!caminho_nome(bruto, nome))
        return recusar(recusa, RECUSA_NOME, "%s", caminho_motivo(bruto));
    if (gravador_reservado(nome))
        return recusar(recusa, RECUSA_NOME, "Esse nome é usado pelo próprio 3ds-transfer");
    OQueHa ha = gravador_o_que_ha(a->raiz, pasta, nome);
    if (ha != NADA_AQUI && se_existir == EXISTE_RENOMEAR) {
        char livre[CAMINHO_NOME];
        if (!recepcao_nome_livre(a, pasta, nome, livre))
            return recusar(recusa, RECUSA_NOME, "Há arquivos demais com esse nome");
        strcpy(nome, livre);
    } else if (ha == PASTA_AQUI) {
        return recusar_pasta(recusa);
    } else if (ha == ARQUIVO_AQUI && se_existir == EXISTE_RECUSAR) {
        return recusar_existe(recusa);
    }
    return recepcao_cabe(a, tamanho, recusa);
}

bool recepcao_conferir(const Ambiente *a, const char *pasta, char nome[CAMINHO_NOME], uint64_t tamanho,
                       SeExistir se_existir, Recusa *recusa)
{
    char bruto[CAMINHO_NOME];
    strcpy(bruto, nome);
    return conferir(a, pasta, bruto, nome, tamanho, se_existir, recusa);
}

void recepcao_iniciar(Recepcao *r, const Ambiente *ambiente, int numero)
{
    r->ambiente = ambiente;
    gravador_iniciar(&r->gravador, ambiente->relogio_ms, numero);
}

bool recepcao_aberta(const Recepcao *r)
{
    return r->gravador.fd >= 0;
}

bool recepcao_abrir(Recepcao *r, const char *pasta, const char *nome, uint64_t tamanho, SeExistir se_existir)
{
    r->recusa.tipo = RECUSA_NENHUMA;
    r->se_existir = se_existir;
    r->leituras = 0;
    r->inicio_ms = r->ambiente->relogio_ms();
    if (!conferir(r->ambiente, pasta, nome, r->nome, tamanho, se_existir, &r->recusa))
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
    if (!gravador_concluir(&r->gravador, r->se_existir == EXISTE_SUBSTITUIR))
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
