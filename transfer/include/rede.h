#pragma once
#include <stdbool.h>

#include "endereco.h"
#include "servidor.h"

typedef enum {
    REDE_SEM_REDE,
    REDE_AGUARDANDO,
    REDE_CONECTADO,
    REDE_RECEBENDO,
    REDE_CONCLUIDO,    // por alguns segundos depois do último arquivo
    REDE_ENVIO_FALHOU, // idem
} RedeEstado;

// Por que está em REDE_SEM_REDE.
typedef enum {
    REDE_PROCURANDO, // primeira tentativa, logo ao abrir o app
    REDE_WIFI_DESLIGADO,
    REDE_NAO_LOCAL, // o roteador deu um IP de fora das faixas de rede local
    REDE_PORTAS_OCUPADAS,
    REDE_FALHOU,
} RedeMotivo;

typedef struct {
    RedeEstado estado;
    RedeMotivo motivo;
    char endereco[ENDERECO_TAMANHO]; // vazio em REDE_SEM_REDE
    EnvioSituacao envio;
    bool ftp;                            // ligado pelo dono, mesmo que ainda não haja rede
    bool ftp_falhou;                     // ligado, mas a porta 5000 não abriu
    char ftp_endereco[ENDERECO_TAMANHO]; // vazio enquanto não estiver no ar
} RedeSituacao;

// Cria a thread de rede. Ela procura o Wi-Fi, abre o servidor e tenta de novo
// a cada 2 segundos enquanto não houver rede.
void rede_iniciar(bool novo_3ds);

// Cópia da situação atual. Pode ser chamada de qualquer thread.
RedeSituacao rede_situacao(void);

// Liga ou desliga o FTP e guarda a escolha no config.ini. Vale na hora, com ou sem rede.
void rede_alternar_ftp(void);

// Cancela o envio atual. Só faz o pedido: quem cancela é a thread de rede, em até 0,1 segundo.
void rede_cancelar(void);

// Fecha conexões e serviços e espera a thread terminar. Pode ser chamada mais de uma vez.
void rede_encerrar(void);
