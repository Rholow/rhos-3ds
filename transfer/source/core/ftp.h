#pragma once
#include <dirent.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>

#include "ambiente.h"
#include "conexao.h"
#include "recepcao.h"
#include "velocidade.h"

// Servidor FTP pequeno, só em modo passivo, com as mesmas regras da página: só a rede local, só dentro
// do microSD, conferindo o espaço e sem substituir nada. Roda na mesma thread do servidor da página.

#define FTP_PORTA    5000
#define FTP_PASSIVA  5001 // as portas dos dados vão de 5001 a 5100: o 3DS não escolhe porta sozinho
#define FTP_PASSIVAS 100
#define FTP_SESSOES  3
#define FTP_FDS      (1 + 2 * FTP_SESSOES) // o máximo que ftp_esperar() pede
#define FTP_LINHA    1024

typedef enum {
    FTP_PARADO,
    FTP_LISTANDO,
    FTP_BAIXANDO,  // do 3DS para o computador
    FTP_RECEBENDO, // do computador para o 3DS
} FtpTarefa;

typedef enum {
    FTP_LIST,
    FTP_NLST,
    FTP_MLSD,
} FtpFormato;

typedef struct {
    Recepcao recepcao; // ao listar e baixar, o bloco dela guarda o que vai sair: nunca é usado para as duas coisas
    bool aberta;
    int controle;
    uint32_t ip;
    uint64_t prazo_ms; // sem nenhum comando
    bool sair;         // fecha depois de mandar a resposta

    char linha[FTP_LINHA];
    size_t linha_tamanho;
    bool linha_demais; // passou do limite: ignora até o fim dela
    char resposta[2048];
    size_t resposta_tamanho;

    char pasta[CAMINHO_PASTA]; // a atual, como sai de caminho_pasta()
    char renomear[CAMINHO_PASTA + CAMINHO_NOME];
    uint64_t pular;   // REST, para continuar um download
    uint64_t avisado; // ALLO, o tamanho do próximo envio

    FtpTarefa tarefa;
    int passiva; // esperando a conexão dos dados
    int dados;
    uint64_t dados_ms; // prazo sem nada andar nos dados
    bool acabou;       // os dados chegaram ao fim: falta confirmar
    int fechando;      // dados já mandados, esperando o outro lado fechar
    uint64_t fechando_ms;

    int arquivo; // FTP_BAIXANDO
    DIR *lista;  // FTP_LISTANDO
    char lista_pasta[CAMINHO_PASTA];
    FtpFormato formato;
    size_t saida_inicio, saida_fim;

    int lugar_controle, lugar_dados; // na lista do poll, ou -1
} FtpSessao;

typedef struct {
    FtpSessao sessoes[FTP_SESSOES];
    const Ambiente *ambiente;
    uint8_t *entrada; // emprestada do servidor da página, só durante uma leitura
    size_t entrada_tamanho;
    int escuta; // -1: desligado
    uint32_t ip;
    int proxima_porta;
    Recusado recusado;

    EnvioSituacao situacao; // do último arquivo; o atual é montado na hora
    uint64_t fim_ms;
    const FtpSessao *medida; // de quem é a velocidade
    Velocidade velocidade;
    uint32_t cancelado_ip; // quem foi cancelado no 3DS não recomeça sozinho
    uint64_t cancelado_ms;
} Ftp;

void ftp_iniciar(Ftp *f, const Ambiente *ambiente, uint8_t *entrada, size_t entrada_tamanho);

// Abre a porta 5000 no IP dado. Falso, com errno, se não der.
bool ftp_abrir(Ftp *f, uint32_t ip);
bool ftp_aberto(const Ftp *f);

// Interrompe o que estiver no meio, com o motivo, e fecha tudo.
void ftp_fechar(Ftp *f, const char *motivo);

// Antes do poll: põe em fds o que o FTP espera e diminui espera_ms se precisar. Devolve quantos pôs.
int ftp_esperar(Ftp *f, struct pollfd *fds, int *espera_ms);
// Depois do poll, com a mesma lista.
void ftp_atender(Ftp *f, const struct pollfd *fds);

// Cancela o arquivo que aparece na tela. Falso se não houver nenhum chegando.
bool ftp_cancelar(Ftp *f, const char *motivo);

bool ftp_conectado(const Ftp *f);
void ftp_envio(const Ftp *f, EnvioSituacao *situacao);
