#pragma once
#include <stdbool.h>

#include "endereco.h"

typedef enum {
    REDE_SEM_REDE,
    REDE_AGUARDANDO,
    REDE_CONECTADO,
    REDE_RECEBENDO, // usado quando o envio de arquivos existir
} RedeEstado;

// Por que está em REDE_SEM_REDE.
typedef enum {
    REDE_PROCURANDO, // primeira tentativa, logo ao abrir o app
    REDE_WIFI_DESLIGADO,
    REDE_PORTAS_OCUPADAS,
    REDE_FALHOU,
} RedeMotivo;

typedef struct {
    RedeEstado estado;
    RedeMotivo motivo;
    char endereco[ENDERECO_TAMANHO]; // vazio em REDE_SEM_REDE
} RedeSituacao;

// Cria a thread de rede. Ela procura o Wi-Fi, abre o servidor e tenta de novo
// a cada 2 segundos enquanto não houver rede.
void rede_iniciar(bool novo_3ds);

// Cópia da situação atual. Pode ser chamada de qualquer thread.
RedeSituacao rede_situacao(void);

// Fecha conexões e serviços e espera a thread terminar. Pode ser chamada mais de uma vez.
void rede_encerrar(void);
