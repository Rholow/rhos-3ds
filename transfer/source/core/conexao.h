#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "ambiente.h"

// Sockets, do mesmo jeito para a página e para o FTP. Nenhum deles trava quem chama.

// Verdadeiro se o erro só quer dizer "agora não": tente de novo mais tarde.
bool conexao_passageiro(int erro);

// Abre uma porta no IP dado (ordem da rede). -1, com errno, se não der.
int conexao_escutar(uint32_t ip, int porta, int fila);

// Guarda o último recusado, para quem insiste não encher o log.
typedef struct {
    uint32_t ip;
    uint64_t ate_ms;
} Recusado;

typedef enum {
    ACEITAR_OK,
    ACEITAR_NADA,   // ninguém, ou quem chegou foi recusado
    ACEITAR_FALHOU, // a escuta não serve mais
} Aceitar;

// Aceita uma conexão, se vier da rede local. Fora dela, fecha na hora e registra no log.
Aceitar conexao_aceitar(const Ambiente *a, int escuta, Recusado *recusado, int *fd, uint32_t *ip);

// Pede um buffer de recepção grande, para a rede não parar durante a gravação.
// Devolve o que o sistema deu, em bytes.
int conexao_janela(int fd);
