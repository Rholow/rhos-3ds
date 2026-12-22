#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "destinos.h"
#include "gravador.h"
#include "http.h"
#include "multipart.h"
#include "velocidade.h"

// Só usa sockets e arquivos POSIX, que existem na libctru e no Linux: por isso é testado no CI.
// Tudo roda numa thread só. Um envio por vez; os outros esperam na fila, na ordem de chegada.
//
//   GET  /          a página
//   GET  /destinos  a lista de destinos, em JSON
//   GET  /pode      se um envio pode começar agora (parâmetros: destino ou pasta, tamanho)
//   GET  /situacao  como terminou o último envio
//   POST /enviar    o arquivo, em multipart/form-data. Parâmetros: destino ou pasta, tamanho,
//                   faltam (quantos vêm depois dele) e id (qualquer texto, volta em /situacao)

#define SERVIDOR_PORTA    8080 // primeira tentativa
#define SERVIDOR_PORTAS   10   // 8080 a 8089
#define SERVIDOR_CLIENTES 8    // conexões ao mesmo tempo
#define SERVIDOR_FILA     4    // envios esperando; o resto das vagas fica para a página
#define SERVIDOR_ENTRADA  (64 * 1024) // o máximo lido da rede de cada vez
#define SERVIDOR_JANELA   (64 * 1024) // buffer de recepção pedido para o socket do envio

typedef struct {
    const char *pagina;
    size_t pagina_tamanho;
    const Destinos *destinos;
    const char *raiz; // "sdmc:/" no 3DS
    uint64_t (*relogio_ms)(void);
    void (*registrar)(const char *linha); // log
} ServidorConfig;

typedef enum {
    CLIENTE_LIVRE,
    CLIENTE_LENDO,       // o cabeçalho do pedido
    CLIENTE_NA_FILA,     // pedido de envio esperando a vez
    CLIENTE_ENVIANDO,    // só um por vez
    CLIENTE_RESPONDENDO,
    CLIENTE_FECHANDO,    // já respondido, esperando o navegador fechar
} ClienteEstado;

typedef struct {
    ClienteEstado estado;
    int fd;
    uint64_t prazo_ms; // quando a conexão é fechada de qualquer jeito; não vale na fila
    uint32_t ordem;    // de chegada na fila

    char entrada[HTTP_CABECALHO];
    size_t entrada_tamanho;
    size_t corpo; // onde começa, na entrada, o pedaço do corpo que veio junto com o cabeçalho
    HttpPedido pedido;

    char cabecalho[1024]; // da resposta. As respostas curtas vão inteiras aqui
    const char *corpo_saida;
    size_t cabecalho_tamanho, corpo_tamanho, enviados;
} ServidorCliente;

typedef enum {
    ENVIO_NENHUM,
    ENVIO_RECEBENDO,
    ENVIO_CONCLUIDO,
    ENVIO_FALHOU,
} EnvioFase;

// O que a tela mostra.
typedef struct {
    EnvioFase fase;
    char nome[CAMINHO_NOME]; // do arquivo atual ou do último
    uint64_t recebidos, total;
    uint32_t bytes_por_s;
    int faltam;              // na fila, sem contar o atual
    int gravados, falhas;    // desta leva de arquivos
    char erro[128];
} EnvioSituacao;

typedef struct {
    EnvioSituacao situacao;
    uint64_t fim_ms;      // do último envio
    int depois;           // quantos o navegador disse que vêm depois deste
    char id[24];
    char pasta[CAMINHO_PASTA];
    char resultado[CAMINHO_PASTA + CAMINHO_NOME + 64]; // do último envio, para a página
    bool resultado_ok;
    int arquivos;         // gravados neste pedido
    int codigo;           // HTTP, quando dá erro
    uint64_t inicio_ms, arquivo_inicio_ms;
    uint64_t resta;       // bytes do corpo que ainda não chegaram
    uint32_t leituras;    // deste arquivo
    int janela;
    Velocidade velocidade;
    Multipart multipart;
} Envio;

typedef struct {
    Gravador gravador;
    _Alignas(4096) uint8_t entrada[SERVIDOR_ENTRADA];
    ServidorConfig config;
    int escuta;
    int porta;
    uint64_t conectado_ate_ms;
    uint32_t proxima_ordem;
    Envio envio;
    ServidorCliente clientes[SERVIDOR_CLIENTES];
    char destinos[DESTINOS_JSON];
} Servidor; // grande demais para a pilha

// Abre a primeira porta livre no IP dado (ordem da rede). Falso, com errno, se nenhuma abrir.
bool servidor_abrir(Servidor *s, const ServidorConfig *config, uint32_t ip);

// Espera até espera_ms por novidades e atende o que chegou.
// Falso se a rede falhou: feche e abra de novo.
bool servidor_passo(Servidor *s, int espera_ms);

// Verdadeiro com alguém conectado e por alguns segundos depois.
bool servidor_conectado(const Servidor *s);

void servidor_envio(const Servidor *s, EnvioSituacao *situacao);

// Também cancela o envio que estiver no meio e apaga o pedaço gravado.
void servidor_fechar(Servidor *s);
