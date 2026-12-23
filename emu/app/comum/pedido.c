#include "pedido.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool rom_valida(const char *rom)
{
    size_t n = strlen(rom);
    if (n <= 6 || n > CAMINHO_MAX || strncmp(rom, "sdmc:/", 6) != 0)
        return false;
    // ".." só é proibido como nome de pasta: "Jogo..nes" é um arquivo comum.
    for (const char *p = rom; (p = strstr(p, "/..")); p++)
        if (p[3] == '/' || p[3] == '\0')
            return false;
    return !strpbrk(rom, "\r\n");
}

static bool guardar(char *destino, size_t tamanho, const char *valor, size_t n)
{
    if (n >= tamanho)
        return false;
    memcpy(destino, valor, n);
    destino[n] = '\0';
    return true;
}

PedidoResultado pedido_interpretar(const char *texto, size_t tamanho, uint64_t agora, Pedido *p)
{
    memset(p, 0, sizeof *p);
    if (tamanho > PEDIDO_TAMANHO_MAX)
        return PEDIDO_GRANDE;

    char versao[8] = "", criado[24] = "";
    bool primeira = true, fim = false, rom_longa = false;
    const char *limite = texto + tamanho;

    while (texto < limite) {
        const char *quebra = memchr(texto, '\n', (size_t)(limite - texto));
        const char *fim_linha = quebra ? quebra : limite;
        const char *igual = memchr(texto, '=', (size_t)(fim_linha - texto));
        if (igual) {
            size_t chave = (size_t)(igual - texto), n = (size_t)(fim_linha - igual - 1);
            const char *valor = igual + 1;
#define E_CHAVE(nome) (chave == sizeof(nome) - 1 && memcmp(texto, nome, chave) == 0)
            if (primeira && !E_CHAVE("pedido"))
                return PEDIDO_INCOMPLETO;
            fim = E_CHAVE("fim") && n == 1 && *valor == '1';
            if (E_CHAVE("pedido")) {
                if (!guardar(versao, sizeof versao, valor, n)) return PEDIDO_VERSAO;
            } else if (E_CHAVE("sistema")) {
                if (!guardar(p->sistema, sizeof p->sistema, valor, n)) strcpy(p->sistema, "?");
            } else if (E_CHAVE("rom")) {
                rom_longa = !guardar(p->rom, sizeof p->rom, valor, n) || memchr(valor, '\0', n);
            } else if (E_CHAVE("criado")) {
                if (!guardar(criado, sizeof criado, valor, n)) return PEDIDO_INCOMPLETO;
            } else if (E_CHAVE("origem")) {
                if (!guardar(p->origem, sizeof p->origem, valor, n)) strcpy(p->origem, "?");
            }
#undef E_CHAVE
        } else if (fim_linha > texto || primeira) {
            fim = false;   // linha sem "=": não conta como fim do arquivo
            if (primeira) return PEDIDO_INCOMPLETO;
        }
        primeira = false;
        texto = fim_linha + (quebra ? 1 : 0);
    }

    if (versao[0] && strcmp(versao, "1") != 0)
        return PEDIDO_VERSAO;
    char *resto = criado;
    p->criado = criado[0] >= '0' && criado[0] <= '9' ? strtoull(criado, &resto, 10) : 0;
    if (!fim || !versao[0] || !p->sistema[0] || (!p->rom[0] && !rom_longa) || !criado[0] || *resto)
        return PEDIDO_INCOMPLETO;
    if (rom_longa || !rom_valida(p->rom))
        return PEDIDO_ROM_INVALIDA;
    if (p->criado > agora)
        return PEDIDO_FUTURO;
    if (agora - p->criado > PEDIDO_VALIDADE_MS)
        return PEDIDO_VENCIDO;
    return PEDIDO_OK;
}

PedidoResultado pedido_ler(const char *arquivo, uint64_t agora, Pedido *p)
{
    memset(p, 0, sizeof *p);
    FILE *f = fopen(arquivo, "rb");
    if (!f)
        return PEDIDO_AUSENTE;
    char texto[PEDIDO_TAMANHO_MAX + 1];
    size_t n = fread(texto, 1, sizeof texto, f);
    bool erro = ferror(f);
    fclose(f);
    // Apaga já: se o jogo travar, a próxima abertura não repete o travamento.
    remove(arquivo);
    return erro ? PEDIDO_ILEGIVEL : pedido_interpretar(texto, n, agora, p);
}

bool pedido_gravar(const char *arquivo, const Pedido *p)
{
    char tmp[CAMINHO_MAX];
    if (!rom_valida(p->rom) || snprintf(tmp, sizeof tmp, "%s.tmp", arquivo) >= (int)sizeof tmp)
        return false;
    FILE *f = fopen(tmp, "wb");
    if (!f)
        return false;
    bool ok = fprintf(f, "pedido=1\nsistema=%s\nrom=%s\ncriado=%llu\norigem=%s\nfim=1\n", p->sistema, p->rom,
                      (unsigned long long)p->criado, p->origem) > 0;
    ok = fclose(f) == 0 && ok;
    if (ok) {
        remove(arquivo);           // no microSD o rename não troca um arquivo que já existe
        ok = rename(tmp, arquivo) == 0;
    }
    if (!ok)
        remove(tmp);
    return ok;
}

static void opcao(const char *arg, const char *nome, char *destino, size_t tamanho)
{
    size_t n = strlen(nome);
    if (strncmp(arg, nome, n) == 0 && !guardar(destino, tamanho, arg + n, strlen(arg + n)))
        strcpy(destino, "?");
}

PedidoResultado pedido_dos_argumentos(int argc, char *const *argv, Pedido *p)
{
    memset(p, 0, sizeof *p);
    if (argc < 2 || !argv || !argv[1] || !argv[1][0])
        return PEDIDO_AUSENTE;
    strcpy(p->origem, "argumento");
    // O Homebrew Launcher às vezes passa o caminho sem o dispositivo.
    int n = snprintf(p->rom, sizeof p->rom, "%s%s", argv[1][0] == '/' ? "sdmc:" : "", argv[1]);
    for (int i = 2; i < argc; i++)
        if (argv[i]) {
            opcao(argv[i], "--sistema=", p->sistema, sizeof p->sistema);
            opcao(argv[i], "--origem=", p->origem, sizeof p->origem);
        }
    return n < (int)sizeof p->rom && rom_valida(p->rom) ? PEDIDO_OK : PEDIDO_ROM_INVALIDA;
}

const char *pedido_motivo(PedidoResultado r)
{
    switch (r) {
    case PEDIDO_OK:           return "válido";
    case PEDIDO_AUSENTE:      return "ausente";
    case PEDIDO_ILEGIVEL:     return "não deu para ler o arquivo";
    case PEDIDO_GRANDE:       return "arquivo grande demais";
    case PEDIDO_VERSAO:       return "versão desconhecida";
    case PEDIDO_INCOMPLETO:   return "incompleto";
    case PEDIDO_ROM_INVALIDA: return "caminho da ROM inválido";
    case PEDIDO_VENCIDO:      return "feito há mais de 60 segundos";
    case PEDIDO_FUTURO:       return "data no futuro";
    }
    return "?";
}
