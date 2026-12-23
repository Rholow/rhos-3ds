// rhscan.ini: as pastas de cada console e o limite de ícones. Sem nada do 3DS: roda também nos testes do Linux.
#pragma once
#include <stdbool.h>
#include <stddef.h>

#define CONFIG_PASTAS_MAX    32  // somando todos os consoles
#define CONFIG_CAMINHO_MAX   256 // em bytes UTF-8, sem o terminador
#define CONFIG_LIMITE_PADRAO 300
#define CONFIG_LIMITE_MAX    300 // o que o HOME Menu mostra (docs/plano-scan.md, seção 8)
#define CONFIG_ARQUIVO_MAX   (16 * 1024)

typedef struct {
    int sistema; // índice em SISTEMAS
    bool ligada;
    char caminho[CONFIG_CAMINHO_MAX + 1]; // "sdmc:/...", sem barra no fim
} Pasta;

typedef struct {
    Pasta pastas[CONFIG_PASTAS_MAX]; // na ordem de SISTEMAS
    int total;
    int limite;
} Config;

typedef enum {
    CONFIG_LIDA,
    CONFIG_CRIADA,      // não existia: gravou o padrão
    CONFIG_NAO_GRAVOU,  // não existia e não deu para gravar: vale o padrão
    CONFIG_ILEGIVEL,    // existe, mas não abre ou é grande demais: vale o padrão, e o arquivo fica como está
} ConfigResultado;

// Recebe cada problema do arquivo, já em frase pronta para o log.
typedef void (*ConfigAviso)(const char *texto);

void config_padrao(Config *c);
void config_ler(Config *c, const char *texto, ConfigAviso aviso);
ConfigResultado config_carregar(Config *c, const char *arquivo, ConfigAviso aviso);

// Aceita "sdmc:/x", "sd:/x" e "/x", com \ ou /. false: não é um caminho do microSD.
bool config_caminho(char *destino, size_t tamanho, const char *texto);
