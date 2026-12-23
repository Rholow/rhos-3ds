#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ambiente.h"
#include "gravador.h"

// As regras para gravar um arquivo que chega pela rede, iguais na página e no FTP:
// confere o espaço, grava com nome provisório e não deixa pedaço para trás.

typedef enum {
    RECUSA_NENHUMA,
    RECUSA_CHEIO,   // não cabe no microSD
    RECUSA_GRANDE,  // passa do limite do FAT32
    RECUSA_NOME,    // o nome não serve
    RECUSA_EXISTE,  // já há um arquivo com esse nome, e ninguém disse o que fazer
    RECUSA_MICROSD, // o microSD não aceitou
} RecusaTipo;

typedef enum {
    EXISTE_RECUSAR, // o normal: nada é substituído sem perguntar
    EXISTE_SUBSTITUIR,
    EXISTE_RENOMEAR,
} SeExistir;

#define RECUSA_TEXTO 128

typedef struct {
    RecusaTipo tipo;
    char texto[RECUSA_TEXTO]; // para mostrar na página, no 3DS e no log
} Recusa;

typedef struct {
    Gravador gravador;
    const Ambiente *ambiente;
    char nome[CAMINHO_NOME]; // com que vai ficar no microSD
    SeExistir se_existir;
    uint64_t livre;          // no microSD, quando o arquivo começou
    uint64_t inicio_ms;
    uint32_t leituras;       // quantas vezes a rede entregou dados deste arquivo
    int janela;              // do socket, para o log
    Recusa recusa;           // por que a última função devolveu falso
} Recepcao;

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
    uint64_t recebidos, total; // total 0: não dá para saber
    uint32_t bytes_por_s;
    int faltam;              // na fila, sem contar o atual; -1 se não der para saber
    int gravados, falhas;    // desta leva de arquivos
    bool cancelado;          // o último foi cancelado por alguém, e não por um erro
    char erro[RECUSA_TEXTO];
} EnvioSituacao;

// Falso, com o motivo, se um arquivo desse tamanho não couber agora.
bool recepcao_cabe(const Ambiente *a, uint64_t tamanho, Recusa *recusa);

// Todas as regras, sem gravar nada. O nome, como veio, é trocado pelo que vai valer no microSD.
bool recepcao_conferir(const Ambiente *a, const char *pasta, char nome[CAMINHO_NOME], uint64_t tamanho,
                       SeExistir se_existir, Recusa *recusa);

// O primeiro nome livre nessa pasta: "jogo.cia" vira "jogo (2).cia". Falso se não achar.
bool recepcao_nome_livre(const Ambiente *a, const char *pasta, const char *nome, char livre[CAMINHO_NOME]);

// numero: ver gravador_iniciar().
void recepcao_iniciar(Recepcao *r, const Ambiente *ambiente, int numero);

// Verdadeiro com um arquivo no meio.
bool recepcao_aberta(const Recepcao *r);

// tamanho: 0 se não for conhecido. Aí o limite é o espaço livre de agora.
bool recepcao_abrir(Recepcao *r, const char *pasta, const char *nome, uint64_t tamanho, SeExistir se_existir);
bool recepcao_dados(Recepcao *r, const uint8_t *dados, size_t n);
// Põe o arquivo no lugar e registra o tempo e a velocidade no log.
bool recepcao_concluir(Recepcao *r);

// Apaga o que chegou do arquivo aberto. Sem arquivo aberto, não faz nada.
void recepcao_cancelar(Recepcao *r);
