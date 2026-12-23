#include "ftp.h"
#include "texto.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define PRAZO_SESSAO_MS     300000 // sem nenhum comando
#define PRAZO_DADOS_MS      30000
#define PRAZO_FECHAMENTO_MS 3000
#define CONFIRMAR_MS        50    // ver receber()
#define DESCANSO_MS         10000 // depois de cancelar no 3DS
#define MESMA_LEVA_MS       10000
#define EMENDAR_MS          1000  // entre um arquivo e o seguinte, a tela não pisca
#define MOSTRAR_FIM_MS      15000
#define SAIDA_BLOCO         (64 * 1024)
#define LINHA_LISTA         (CAMINHO_NOME * 4)
#define LISTA_POR_VEZ       16 // cada item custa uma consulta ao microSD: a página também precisa responder

static uint64_t agora(const Ftp *f)
{
    return f->ambiente->relogio_ms();
}

static void fechar_fd(int *fd)
{
    if (*fd >= 0)
        close(*fd);
    *fd = -1;
}

//------------------------------------------------------------------------------
// Situação, para a tela
//------------------------------------------------------------------------------

static uint64_t chegaram(const FtpSessao *s)
{
    return s->recepcao.gravador.gravados + s->recepcao.gravador.usado;
}

static const FtpSessao *recebendo(const Ftp *f)
{
    for (int i = 0; i < FTP_SESSOES; i++)
        if (f->sessoes[i].aberta && f->sessoes[i].tarefa == FTP_RECEBENDO)
            return &f->sessoes[i];
    return NULL;
}

static void nova_leva(Ftp *f)
{
    if (!recebendo(f) && agora(f) >= f->fim_ms + MESMA_LEVA_MS)
        f->situacao.gravados = f->situacao.falhas = 0;
}

static void anotar_fim(Ftp *f, const char *nome, uint64_t bytes, const char *erro)
{
    EnvioSituacao *e = &f->situacao;
    e->fase = erro ? ENVIO_FALHOU : ENVIO_CONCLUIDO;
    e->cancelado = false;
    e->recebidos = e->total = bytes;
    texto_copiar(e->nome, sizeof e->nome, nome);
    texto_copiar(e->erro, sizeof e->erro, erro ? erro : "");
    f->fim_ms = agora(f);
    if (!erro) {
        e->gravados++;
        return;
    }
    e->falhas++;
    char curto[128];
    texto_encurtar(curto, sizeof curto, nome[0] ? nome : "(sem nome)", 40);
    ambiente_registrar(f->ambiente, "Envio de %s por FTP falhou: %s", curto, erro);
}

void ftp_envio(const Ftp *f, EnvioSituacao *situacao)
{
    const FtpSessao *s = recebendo(f);
    *situacao = f->situacao;
    situacao->bytes_por_s = f->velocidade.bytes_por_s;
    if (s) {
        situacao->fase = ENVIO_RECEBENDO;
        situacao->cancelado = false;
        texto_copiar(situacao->nome, sizeof situacao->nome, s->recepcao.nome);
        situacao->recebidos = chegaram(s);
        situacao->total = s->avisado; // quase nenhum programa avisa
        situacao->faltam = -1;        // no FTP, só o computador sabe a fila
    } else if (situacao->fase == ENVIO_CONCLUIDO && agora(f) < f->fim_ms + EMENDAR_MS) {
        situacao->fase = ENVIO_RECEBENDO;
        situacao->faltam = -1;
    } else if (agora(f) >= f->fim_ms + MOSTRAR_FIM_MS) {
        situacao->fase = ENVIO_NENHUM;
    } else if (situacao->fase != ENVIO_NENHUM) {
        situacao->fase = situacao->falhas > 0 ? ENVIO_FALHOU : ENVIO_CONCLUIDO;
    }
}

bool ftp_conectado(const Ftp *f)
{
    for (int i = 0; i < FTP_SESSOES; i++)
        if (f->sessoes[i].aberta)
            return true;
    return false;
}

//------------------------------------------------------------------------------
// Sessões e respostas
//------------------------------------------------------------------------------

// Para o que estiver andando nos dados. Um arquivo pela metade é apagado.
static void parar_dados(Ftp *f, FtpSessao *s, const char *motivo)
{
    if (s->tarefa == FTP_RECEBENDO) {
        recepcao_cancelar(&s->recepcao);
        s->tarefa = FTP_PARADO;
        anotar_fim(f, s->recepcao.nome, chegaram(s), motivo);
    }
    s->tarefa = FTP_PARADO;
    s->acabou = false;
    s->avisado = 0;
    s->saida_inicio = s->saida_fim = 0;
    if (s->lista)
        closedir(s->lista);
    s->lista = NULL;
    fechar_fd(&s->arquivo);
    fechar_fd(&s->passiva);
    fechar_fd(&s->dados);
}

static void sessao_fechar(Ftp *f, FtpSessao *s, const char *motivo)
{
    parar_dados(f, s, motivo);
    fechar_fd(&s->fechando);
    fechar_fd(&s->controle);
    s->aberta = false;
}

static const char CAIU[] = "A conexão caiu ou o envio foi cancelado";

static void mandar_resposta(Ftp *f, FtpSessao *s)
{
    while (s->resposta_tamanho > 0) {
        ssize_t n = send(s->controle, s->resposta, s->resposta_tamanho, 0);
        if (n < 0 && conexao_passageiro(errno))
            return;
        if (n <= 0) {
            sessao_fechar(f, s, CAIU);
            return;
        }
        s->resposta_tamanho -= n;
        memmove(s->resposta, s->resposta + n, s->resposta_tamanho);
    }
    if (s->sair)
        sessao_fechar(f, s, CAIU);
}

// Só guarda: quem manda é o fim de cada passo. Assim nenhum comando fecha a sessão no meio.
__attribute__((format(printf, 2, 3))) static void responder(FtpSessao *s, const char *formato, ...)
{
    size_t cabe = sizeof s->resposta - s->resposta_tamanho;
    va_list args;
    va_start(args, formato);
    int n = vsnprintf(s->resposta + s->resposta_tamanho, cabe, formato, args);
    va_end(args);
    if (n < 0 || (size_t)n + 3 > cabe) {
        s->sair = true; // o outro lado não lê as respostas
        return;
    }
    memcpy(s->resposta + s->resposta_tamanho + n, "\r\n", 3);
    s->resposta_tamanho += n + 2;
}

static void parou(Ftp *f)
{
    ambiente_registrar(f->ambiente, "O FTP parou: a porta %d fechou", FTP_PORTA);
    ftp_fechar(f, "O FTP parou");
}

static void aceitar_sessao(Ftp *f)
{
    int fd;
    uint32_t ip;
    Aceitar r = conexao_aceitar(f->ambiente, f->escuta, &f->recusado, &fd, &ip);
    if (r == ACEITAR_FALHOU)
        parou(f);
    if (r != ACEITAR_OK)
        return;
    FtpSessao *s = NULL;
    for (int i = 0; i < FTP_SESSOES; i++)
        if (!f->sessoes[i].aberta)
            s = &f->sessoes[i];
    if (!s) {
        static const char CHEIO[] = "421 Conexões demais. Use uma conexão por vez.\r\n";
        (void)!send(fd, CHEIO, sizeof CHEIO - 1, 0);
        close(fd);
        return;
    }
    s->aberta = true;
    s->controle = fd;
    s->ip = ip;
    s->prazo_ms = agora(f) + PRAZO_SESSAO_MS;
    s->sair = s->linha_demais = false;
    s->linha_tamanho = s->resposta_tamanho = 0;
    s->pasta[0] = s->renomear[0] = '\0';
    s->pular = 0;
    s->lugar_controle = s->lugar_dados = -1;
    responder(s, "220 3ds-transfer");
}

//------------------------------------------------------------------------------
// Caminhos
//------------------------------------------------------------------------------

typedef struct {
    char pasta[CAMINHO_PASTA];
    char nome[FTP_LINHA]; // como veio
} Alvo;

// Uma pasta, a partir da atual. ".." só vale sozinho, para subir, e nunca passa da raiz.
static bool achar_pasta(const FtpSessao *s, const char *texto, char pasta[CAMINHO_PASTA])
{
    if (strcmp(texto, "..") == 0 || strcmp(texto, "../") == 0) {
        strcpy(pasta, s->pasta);
        size_t n = strlen(pasta);
        if (n > 0)
            pasta[n - 1] = '\0';
        char *barra = strrchr(pasta, '/');
        pasta[barra ? barra + 1 - pasta : 0] = '\0';
        return true;
    }
    if (strcmp(texto, ".") == 0)
        texto = "";
    if (*texto == '/' || strncasecmp(texto, "sdmc:", 5) == 0)
        return caminho_pasta(texto, pasta);
    char junto[CAMINHO_PASTA + FTP_LINHA];
    snprintf(junto, sizeof junto, "/%s%s", s->pasta, texto);
    return caminho_pasta(junto, pasta);
}

// Um arquivo ou uma pasta que tem de ter nome, a partir da atual.
static bool achar(const FtpSessao *s, const char *texto, Alvo *alvo)
{
    char copia[FTP_LINHA];
    texto_copiar(copia, sizeof copia, texto);
    size_t n = strlen(copia);
    while (n > 1 && copia[n - 1] == '/')
        copia[--n] = '\0';
    char *barra = strrchr(copia, '/');
    const char *nome = barra ? barra + 1 : copia;
    strcpy(alvo->nome, nome);
    if (!barra)
        return achar_pasta(s, "", alvo->pasta);
    barra[1] = '\0'; // "/a" fica na raiz, que é "/"
    return strcmp(copia, "../") != 0 && achar_pasta(s, copia, alvo->pasta);
}

// Como achar(), e o nome tem de ser aceito do jeito que veio. Responde se não for.
static bool achar_exato(FtpSessao *s, const char *texto, Alvo *alvo)
{
    char nome[CAMINHO_NOME];
    if (achar(s, texto, alvo) && caminho_nome(alvo->nome, nome) && strcmp(nome, alvo->nome) == 0)
        return true;
    responder(s, "553 Caminho inválido");
    return false;
}

static void caminho_completo(const Ftp *f, const Alvo *alvo, char *saida, size_t tamanho)
{
    snprintf(saida, tamanho, "%s%s%.*s", f->ambiente->raiz, alvo->pasta, CAMINHO_NOME - 1, alvo->nome);
}

#define COMPLETO (CAMINHO_PASTA * 2 + 64)

static OQueHa o_que_ha(const Ftp *f, const Alvo *alvo)
{
    return gravador_o_que_ha(f->ambiente->raiz, alvo->pasta, alvo->nome);
}

// Duas aspas dentro das aspas, como o padrão pede. Nenhum caminho aceito tem aspas, mas não custa.
static void responder_pasta(FtpSessao *s, int codigo, const char *pasta, const char *nome)
{
    size_t n = strlen(pasta);
    responder(s, "%d \"/%.*s%s\"", codigo, (int)(*nome || n == 0 ? n : n - 1), pasta, nome);
}

//------------------------------------------------------------------------------
// Dados
//------------------------------------------------------------------------------

static bool pronta_para_dados(FtpSessao *s)
{
    if (s->passiva >= 0 || s->dados >= 0)
        return true;
    responder(s, "425 Use o modo passivo (PASV ou EPSV) antes");
    return false;
}

static void comecar_dados(Ftp *f, FtpSessao *s, FtpTarefa tarefa)
{
    s->tarefa = tarefa;
    s->acabou = false;
    s->saida_inicio = s->saida_fim = 0;
    s->dados_ms = agora(f) + PRAZO_DADOS_MS;
    responder(s, "150 Pronto");
}

static void aceitar_dados(Ftp *f, FtpSessao *s)
{
    int fd;
    uint32_t ip;
    Aceitar r = conexao_aceitar(f->ambiente, s->passiva, &f->recusado, &fd, &ip);
    if (r == ACEITAR_FALHOU)
        fechar_fd(&s->passiva);
    if (r != ACEITAR_OK)
        return;
    if (ip != s->ip) { // outro aparelho tentando receber ou trocar o arquivo
        ambiente_registrar(f->ambiente, "FTP: conexão de dados de outro aparelho recusada");
        close(fd);
        return;
    }
    fechar_fd(&s->passiva);
    s->dados = fd;
    s->recepcao.janela = conexao_janela(fd);
}

static void terminar_saida(Ftp *f, FtpSessao *s)
{
    // Fecha só o nosso lado e espera o outro, para o fim dos dados não se perder.
    shutdown(s->dados, SHUT_WR);
    fechar_fd(&s->fechando);
    s->fechando = s->dados;
    s->fechando_ms = agora(f) + PRAZO_FECHAMENTO_MS;
    s->dados = -1;
    parar_dados(f, s, "");
    responder(s, "226 Pronto");
}

static void dados_cairam(Ftp *f, FtpSessao *s, const char *motivo)
{
    parar_dados(f, s, motivo);
    responder(s, "426 %s", motivo);
}

static int item_da_lista(const Ftp *f, const FtpSessao *s, const char *nome, char *saida, size_t tamanho)
{
    if (s->formato == FTP_NLST)
        return snprintf(saida, tamanho, "%s\r\n", nome);

    char completo[COMPLETO];
    struct stat info;
    int n = snprintf(completo, sizeof completo, "%s%s%s", f->ambiente->raiz, s->lista_pasta, nome);
    if (n >= (int)sizeof completo || stat(completo, &info) != 0)
        info = (struct stat){.st_mode = S_IFREG};
    bool pasta = S_ISDIR(info.st_mode);
    unsigned long long bytes = pasta ? 0 : info.st_size;

    // No 3DS, a libctru não diz a data dos arquivos: fica sem ela.
    time_t data = info.st_mtime;
    struct tm quando;
    gmtime_r(&data, &quando);
    char texto[32] = "";
    if (s->formato == FTP_MLSD) {
        if (data)
            strftime(texto, sizeof texto, "modify=%Y%m%d%H%M%S;", &quando);
        return snprintf(saida, tamanho, "type=%s;size=%llu;%s %s\r\n", pasta ? "dir" : "file", bytes, texto, nome);
    }
    strftime(texto, sizeof texto, "%b %d  %Y", &quando);
    return snprintf(saida, tamanho, "%s 1 3ds 3ds %llu %s %s\r\n", pasta ? "drwxrwxrwx" : "-rw-rw-rw-", bytes,
                    data ? texto : "Jan 01  1980", nome);
}

// Prepara o próximo pedaço que sai. Falso se deu erro; saida_fim zero quer dizer que acabou.
static bool encher_saida(const Ftp *f, FtpSessao *s)
{
    char *bloco = (char *)s->recepcao.gravador.bloco;
    s->saida_inicio = s->saida_fim = 0;
    if (s->tarefa == FTP_BAIXANDO) {
        ssize_t n = read(s->arquivo, bloco, SAIDA_BLOCO);
        s->saida_fim = n > 0 ? n : 0;
        return n >= 0;
    }
    for (int i = 0; i < LISTA_POR_VEZ;) {
        const struct dirent *item = readdir(s->lista);
        if (!item)
            break;
        if (strcmp(item->d_name, ".") == 0 || strcmp(item->d_name, "..") == 0)
            continue;
        int n = item_da_lista(f, s, item->d_name, bloco + s->saida_fim, LINHA_LISTA);
        if (n > 0 && n < LINHA_LISTA)
            s->saida_fim += n;
        i++;
    }
    return true;
}

static void mandar_dados(Ftp *f, FtpSessao *s)
{
    const uint8_t *bloco = s->recepcao.gravador.bloco;
    for (int vezes = 0; vezes < 4; vezes++) {
        if (s->saida_inicio == s->saida_fim) {
            if (!encher_saida(f, s)) {
                int erro = errno;
                parar_dados(f, s, "");
                responder(s, "451 O microSD não deixou ler (erro %d)", erro);
                return;
            }
            if (s->saida_fim == 0) {
                terminar_saida(f, s);
                return;
            }
        }
        ssize_t n = send(s->dados, bloco + s->saida_inicio, s->saida_fim - s->saida_inicio, 0);
        if (n < 0 && conexao_passageiro(errno))
            return;
        if (n <= 0) {
            dados_cairam(f, s, "A conexão caiu");
            return;
        }
        s->saida_inicio += n;
        s->dados_ms = agora(f) + PRAZO_DADOS_MS;
    }
}

static int codigo_da_recusa(RecusaTipo tipo)
{
    switch (tipo) {
    case RECUSA_CHEIO:
    case RECUSA_GRANDE:  return 552;
    case RECUSA_NOME:
    case RECUSA_EXISTE:  return 553;
    case RECUSA_NENHUMA:
    case RECUSA_MICROSD: break;
    }
    return 451;
}

// O mesmo texto vai para o computador, para a tela e para o log.
static void recusar_envio(Ftp *f, FtpSessao *s)
{
    Recusa r = s->recepcao.recusa;
    parar_dados(f, s, r.texto);
    responder(s, "%d %s%s", codigo_da_recusa(r.tipo), r.texto,
              r.tipo == RECUSA_EXISTE ? ". Apague ou renomeie o antigo antes" : "");
}

static void receber(Ftp *f, FtpSessao *s)
{
    // Como na página: leitura cheia quer dizer que há mais esperando.
    ssize_t n;
    int vezes = 0;
    do {
        n = recv(s->dados, f->entrada, f->entrada_tamanho, 0);
        if (n < 0 && conexao_passageiro(errno))
            return;
        if (n < 0) {
            dados_cairam(f, s, CAIU);
            return;
        }
        if (n == 0) {
            // O FTP não diz se o arquivo acabou ou se o programa desistiu. Quem desiste também fecha a conexão
            // de comandos: espera um instante para ver se isso acontece antes de dar o arquivo por inteiro.
            s->acabou = true;
            s->dados_ms = agora(f) + CONFIRMAR_MS;
            return;
        }
        s->recepcao.leituras++;
        s->dados_ms = agora(f) + PRAZO_DADOS_MS;
        if (!recepcao_dados(&s->recepcao, f->entrada, n)) {
            recusar_envio(f, s);
            return;
        }
    } while ((size_t)n == f->entrada_tamanho && ++vezes < 8);
}

static void confirmar(Ftp *f, FtpSessao *s)
{
    if (!recepcao_concluir(&s->recepcao)) {
        recusar_envio(f, s);
        return;
    }
    s->tarefa = FTP_PARADO;
    anotar_fim(f, s->recepcao.nome, s->recepcao.gravador.gravados, NULL);
    parar_dados(f, s, "");
    responder(s, "226 Gravado");
}

//------------------------------------------------------------------------------
// Comandos
//------------------------------------------------------------------------------

static void cmd_user(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "331 Qualquer senha serve");
}

static void cmd_pass(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "230 Conectado ao 3DS");
}

static void cmd_quit(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "221 Até logo");
    s->sair = true;
}

static void cmd_ok(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "200 OK");
}

static void cmd_syst(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "215 UNIX Type: L8");
}

static void cmd_feat(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "211-Recursos:\r\n EPSV\r\n PASV\r\n MLST type*;size*;modify*;\r\n REST STREAM\r\n SIZE\r\n UTF8\r\n211 Fim");
}

static void cmd_type(Ftp *f, FtpSessao *s, const char *texto)
{
    // O arquivo vai e vem sempre como está: no modo texto, nada é convertido.
    (void)f;
    responder(s, strchr("AaIiLl", *texto) && *texto ? "200 OK" : "504 Tipo desconhecido");
}

static void cmd_mode(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f;
    responder(s, strcasecmp(texto, "S") == 0 || strcasecmp(texto, "F") == 0 ? "200 OK" : "504 Não existe aqui");
}

static void cmd_pwd(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder_pasta(s, 257, s->pasta, "");
}

// Sem a barra do fim, menos na raiz: nem todo sistema aceita.
static void pasta_completa(const Ftp *f, const char *pasta, char saida[COMPLETO])
{
    int n = snprintf(saida, COMPLETO, "%s%s", f->ambiente->raiz, pasta);
    if (*pasta)
        saida[n - 1] = '\0';
}

static bool pasta_existe(const Ftp *f, const char *pasta)
{
    char completo[COMPLETO];
    struct stat info;
    pasta_completa(f, pasta, completo);
    return stat(completo, &info) == 0 && S_ISDIR(info.st_mode);
}

static void cmd_cwd(Ftp *f, FtpSessao *s, const char *texto)
{
    char pasta[CAMINHO_PASTA];
    if (!achar_pasta(s, texto, pasta)) {
        responder(s, "553 Caminho inválido");
    } else if (!pasta_existe(f, pasta)) {
        responder(s, "550 Essa pasta não existe");
    } else {
        strcpy(s->pasta, pasta);
        responder_pasta(s, 250, s->pasta, "");
    }
}

static void cmd_cdup(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)texto;
    cmd_cwd(f, s, "..");
}

static int abrir_passiva(Ftp *f, FtpSessao *s)
{
    fechar_fd(&s->passiva);
    fechar_fd(&s->dados);
    for (int i = 0; i < FTP_PASSIVAS && s->passiva < 0; i++) {
        int porta = FTP_PASSIVA + f->proxima_porta;
        f->proxima_porta = (f->proxima_porta + 1) % FTP_PASSIVAS;
        s->passiva = conexao_escutar(f->ip, porta, 1);
        if (s->passiva >= 0)
            return porta;
    }
    responder(s, "425 Nenhuma porta livre para os dados");
    return 0;
}

static void cmd_pasv(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)texto;
    uint8_t b[4];
    memcpy(b, &f->ip, sizeof b);
    int porta = abrir_passiva(f, s);
    if (porta)
        responder(s, "227 Modo passivo (%u,%u,%u,%u,%d,%d)", b[0], b[1], b[2], b[3], porta >> 8, porta & 0xFF);
}

static void cmd_epsv(Ftp *f, FtpSessao *s, const char *texto)
{
    if (strcasecmp(texto, "ALL") == 0) {
        responder(s, "200 OK");
        return;
    }
    if (*texto && strcmp(texto, "1") != 0) {
        responder(s, "522 Só IPv4 (1)");
        return;
    }
    int porta = abrir_passiva(f, s);
    if (porta)
        responder(s, "229 Modo passivo (|||%d|)", porta);
}

static void cmd_port(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "502 Só o modo passivo funciona");
}

static void listar(Ftp *f, FtpSessao *s, const char *texto, FtpFormato formato)
{
    // Opções do ls, como "-la", não mudam nada.
    while (formato != FTP_MLSD && *texto == '-') {
        texto += strcspn(texto, " ");
        texto += strspn(texto, " ");
    }
    char completo[COMPLETO];
    if (!achar_pasta(s, texto, s->lista_pasta)) {
        responder(s, "553 Caminho inválido");
        return;
    }
    if (!pronta_para_dados(s))
        return;
    pasta_completa(f, s->lista_pasta, completo);
    s->lista = opendir(completo);
    if (!s->lista) {
        parar_dados(f, s, "");
        responder(s, "550 Essa pasta não existe");
        return;
    }
    s->formato = formato;
    comecar_dados(f, s, FTP_LISTANDO);
}

static void cmd_list(Ftp *f, FtpSessao *s, const char *texto)
{
    listar(f, s, texto, FTP_LIST);
}

static void cmd_nlst(Ftp *f, FtpSessao *s, const char *texto)
{
    listar(f, s, texto, FTP_NLST);
}

static void cmd_mlsd(Ftp *f, FtpSessao *s, const char *texto)
{
    listar(f, s, texto, FTP_MLSD);
}

static void cmd_allo(Ftp *f, FtpSessao *s, const char *texto)
{
    char *fim;
    unsigned long long tamanho = strtoull(texto, &fim, 10);
    if (*texto < '0' || *texto > '9' || (*fim && *fim != ' ')) {
        responder(s, "501 Tamanho inválido");
        return;
    }
    Recusa r;
    if (!recepcao_cabe(f->ambiente, tamanho, &r)) {
        responder(s, "%d %s", codigo_da_recusa(r.tipo), r.texto);
        return;
    }
    s->avisado = tamanho;
    responder(s, "200 OK");
}

static void cmd_rest(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f;
    char *fim;
    unsigned long long pular = strtoull(texto, &fim, 10);
    if (*texto < '0' || *texto > '9' || *fim || pular > GRAVADOR_LIMITE) {
        responder(s, "501 Posição inválida");
        return;
    }
    s->pular = pular;
    responder(s, "350 Continua de %llu", pular);
}

static void cmd_stor(Ftp *f, FtpSessao *s, const char *texto)
{
    uint64_t pular = s->pular;
    s->pular = 0;
    if (!pronta_para_dados(s))
        return;
    if (pular > 0) {
        parar_dados(f, s, "");
        responder(s, "554 Não dá para continuar um envio: mande o arquivo inteiro");
        return;
    }
    if (s->ip == f->cancelado_ip && agora(f) < f->cancelado_ms) {
        parar_dados(f, s, "");
        responder(s, "550 Cancelado no 3DS. Espere alguns segundos para enviar de novo");
        return;
    }

    nova_leva(f);
    Alvo alvo;
    bool achou = achar(s, texto, &alvo);
    if (!achou) {
        s->recepcao.recusa = (Recusa){RECUSA_NOME, "Pasta inválida, ou fora do microSD"};
        texto_copiar(s->recepcao.nome, sizeof s->recepcao.nome, texto);
    }
    if (!achou || !recepcao_abrir(&s->recepcao, alvo.pasta, alvo.nome, s->avisado, EXISTE_RECUSAR)) {
        if (achou && !s->recepcao.nome[0]) // o nome não serve: mostra como veio
            texto_copiar(s->recepcao.nome, sizeof s->recepcao.nome, alvo.nome);
        anotar_fim(f, s->recepcao.nome, 0, s->recepcao.recusa.texto);
        recusar_envio(f, s);
        return;
    }
    comecar_dados(f, s, FTP_RECEBENDO);
}

static void cmd_sem_continuar(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)f, (void)texto;
    responder(s, "502 Não existe aqui: mande o arquivo inteiro, com STOR");
}

static void cmd_retr(Ftp *f, FtpSessao *s, const char *texto)
{
    Alvo alvo;
    char completo[COMPLETO];
    uint64_t pular = s->pular;
    s->pular = 0;
    if (!achar_exato(s, texto, &alvo) || !pronta_para_dados(s))
        return;
    caminho_completo(f, &alvo, completo, sizeof completo);
    if (o_que_ha(f, &alvo) == ARQUIVO_AQUI)
        s->arquivo = open(completo, O_RDONLY);
    if (s->arquivo < 0 || lseek(s->arquivo, pular, SEEK_SET) < 0) {
        parar_dados(f, s, "");
        responder(s, "550 Esse arquivo não existe ou não abriu");
        return;
    }
    comecar_dados(f, s, FTP_BAIXANDO);
}

static void cmd_size(Ftp *f, FtpSessao *s, const char *texto)
{
    Alvo alvo;
    char completo[COMPLETO];
    struct stat info;
    if (!achar_exato(s, texto, &alvo))
        return;
    caminho_completo(f, &alvo, completo, sizeof completo);
    if (stat(completo, &info) == 0 && S_ISREG(info.st_mode))
        responder(s, "213 %llu", (unsigned long long)info.st_size);
    else
        responder(s, "550 Esse arquivo não existe");
}

static void responder_microsd(FtpSessao *s, bool ok, const char *certo)
{
    if (ok)
        responder(s, "250 %s", certo);
    else
        responder(s, "550 O microSD não deixou (erro %d)", errno);
}

static void cmd_dele(Ftp *f, FtpSessao *s, const char *texto)
{
    Alvo alvo;
    char completo[COMPLETO];
    if (!achar_exato(s, texto, &alvo))
        return;
    caminho_completo(f, &alvo, completo, sizeof completo);
    if (o_que_ha(f, &alvo) == ARQUIVO_AQUI)
        responder_microsd(s, unlink(completo) == 0, "Apagado");
    else
        responder(s, "550 Esse arquivo não existe");
}

static void cmd_rmd(Ftp *f, FtpSessao *s, const char *texto)
{
    Alvo alvo;
    char completo[COMPLETO];
    if (!achar_exato(s, texto, &alvo))
        return;
    caminho_completo(f, &alvo, completo, sizeof completo);
    responder_microsd(s, rmdir(completo) == 0, "Pasta apagada");
}

static void cmd_mkd(Ftp *f, FtpSessao *s, const char *texto)
{
    Alvo alvo;
    char completo[COMPLETO];
    if (!achar_exato(s, texto, &alvo))
        return;
    caminho_completo(f, &alvo, completo, sizeof completo);
    if (o_que_ha(f, &alvo) != NADA_AQUI)
        responder(s, "550 Já existe");
    else if (mkdir(completo, 0777) == 0)
        responder_pasta(s, 257, alvo.pasta, alvo.nome);
    else
        responder_microsd(s, false, "");
}

static void cmd_rnfr(Ftp *f, FtpSessao *s, const char *texto)
{
    Alvo alvo;
    s->renomear[0] = '\0';
    if (!achar_exato(s, texto, &alvo))
        return;
    if (o_que_ha(f, &alvo) == NADA_AQUI) {
        responder(s, "550 Não existe");
        return;
    }
    snprintf(s->renomear, sizeof s->renomear, "%.*s%.*s", CAMINHO_PASTA - 1, alvo.pasta, CAMINHO_NOME - 1, alvo.nome);
    responder(s, "350 Falta o nome novo");
}

static void cmd_rnto(Ftp *f, FtpSessao *s, const char *texto)
{
    Alvo alvo;
    char de[COMPLETO], para[COMPLETO];
    if (!s->renomear[0]) {
        responder(s, "503 Use RNFR antes");
        return;
    }
    snprintf(de, sizeof de, "%s%s", f->ambiente->raiz, s->renomear);
    s->renomear[0] = '\0';
    if (!achar_exato(s, texto, &alvo))
        return;
    // O rename da libctru apaga o que estiver no lugar. E, no FAT32, "a" e "A" são o mesmo arquivo:
    // trocar só maiúsculas e minúsculas também cai aqui, senão ele apagaria o próprio arquivo.
    if (o_que_ha(f, &alvo) != NADA_AQUI) {
        responder(s, "553 Já existe algo com esse nome");
        return;
    }
    caminho_completo(f, &alvo, para, sizeof para);
    responder_microsd(s, rename(de, para) == 0, "Renomeado");
}

static void cmd_abor(Ftp *f, FtpSessao *s, const char *texto)
{
    (void)texto;
    if (s->tarefa != FTP_PARADO)
        dados_cairam(f, s, "Cancelado no computador");
    responder(s, "226 Pronto");
}

static const struct {
    const char *nome;
    void (*funcao)(Ftp *f, FtpSessao *s, const char *texto);
    bool com_texto; // sem o texto, responde erro
} COMANDOS[] = {
    {"USER", cmd_user, false}, {"PASS", cmd_pass, false}, {"QUIT", cmd_quit, false}, {"NOOP", cmd_ok, false},
    {"OPTS", cmd_ok, false},   {"SYST", cmd_syst, false}, {"FEAT", cmd_feat, false}, {"TYPE", cmd_type, true},
    {"MODE", cmd_mode, true},  {"STRU", cmd_mode, true},  {"PWD", cmd_pwd, false},   {"XPWD", cmd_pwd, false},
    {"CWD", cmd_cwd, true},    {"XCWD", cmd_cwd, true},   {"CDUP", cmd_cdup, false}, {"XCUP", cmd_cdup, false},
    {"PASV", cmd_pasv, false}, {"EPSV", cmd_epsv, false}, {"PORT", cmd_port, false}, {"EPRT", cmd_port, false},
    {"LIST", cmd_list, false}, {"NLST", cmd_nlst, false}, {"MLSD", cmd_mlsd, false}, {"ALLO", cmd_allo, true},
    {"REST", cmd_rest, true},  {"STOR", cmd_stor, true},  {"APPE", cmd_sem_continuar, false},
    {"STOU", cmd_sem_continuar, false}, {"RETR", cmd_retr, true}, {"SIZE", cmd_size, true}, {"DELE", cmd_dele, true},
    {"RMD", cmd_rmd, true},    {"XRMD", cmd_rmd, true},   {"MKD", cmd_mkd, true},    {"XMKD", cmd_mkd, true},
    {"RNFR", cmd_rnfr, true},  {"RNTO", cmd_rnto, true},  {"ABOR", cmd_abor, false},
};

static bool e_abor(const char *linha)
{
    return strcasecmp(linha, "ABOR") == 0;
}

static void executar(Ftp *f, FtpSessao *s, char *linha)
{
    char *texto = linha + strcspn(linha, " ");
    if (*texto)
        *texto++ = '\0';
    for (size_t i = 0; i < sizeof COMANDOS / sizeof *COMANDOS; i++) {
        if (strcasecmp(linha, COMANDOS[i].nome) != 0)
            continue;
        if (COMANDOS[i].com_texto && !*texto)
            responder(s, "501 Falta uma parte do comando");
        else
            COMANDOS[i].funcao(f, s, texto);
        return;
    }
    responder(s, "502 Esse comando não existe aqui");
}

// Executa as linhas completas. Durante uma transferência, só ABOR: o resto espera a vez.
static void executar_linhas(Ftp *f, FtpSessao *s)
{
    while (!s->sair) {
        char *fim = memchr(s->linha, '\n', s->linha_tamanho);
        if (!fim) {
            if (s->linha_tamanho == sizeof s->linha) {
                s->linha_tamanho = 0;
                s->linha_demais = true;
            }
            return;
        }
        size_t n = fim - s->linha;
        char linha[FTP_LINHA];
        memcpy(linha, s->linha, n);
        while (n > 0 && linha[n - 1] == '\r')
            n--;
        linha[n] = '\0';
        // O ABOR pode vir com os sinais do telnet na frente: 0xFF e mais um byte, duas vezes.
        char *comando = linha;
        while ((unsigned char)*comando >= 0xF0)
            comando++;
        if (s->tarefa != FTP_PARADO && !e_abor(comando))
            return;
        // Espaço para a maior resposta. Se faltar, o outro lado precisa ler antes.
        if (sizeof s->resposta - s->resposta_tamanho < 1024)
            return;

        size_t usado = fim + 1 - s->linha;
        s->linha_tamanho -= usado;
        memmove(s->linha, fim + 1, s->linha_tamanho);
        if (s->linha_demais || strlen(linha) != n) // comprida demais, ou com um byte zero no meio
            responder(s, "500 Comando inválido");
        else if (n > 0)
            executar(f, s, comando);
        s->linha_demais = false;
    }
}

static void ler_controle(Ftp *f, FtpSessao *s)
{
    if (s->linha_tamanho == sizeof s->linha)
        return;
    ssize_t n = recv(s->controle, s->linha + s->linha_tamanho, sizeof s->linha - s->linha_tamanho, 0);
    if (n < 0 && conexao_passageiro(errno))
        return;
    if (n <= 0) {
        sessao_fechar(f, s, CAIU);
        return;
    }
    s->linha_tamanho += n;
    s->prazo_ms = agora(f) + PRAZO_SESSAO_MS;
}

//------------------------------------------------------------------------------
// Passo a passo
//------------------------------------------------------------------------------

void ftp_iniciar(Ftp *f, const Ambiente *ambiente, uint8_t *entrada, size_t entrada_tamanho)
{
    memset(f, 0, sizeof *f);
    f->ambiente = ambiente;
    f->entrada = entrada;
    f->entrada_tamanho = entrada_tamanho;
    f->escuta = -1;
    for (int i = 0; i < FTP_SESSOES; i++) {
        FtpSessao *s = &f->sessoes[i];
        s->controle = s->passiva = s->dados = s->fechando = s->arquivo = -1;
        recepcao_iniciar(&s->recepcao, ambiente, i + 1);
    }
}

bool ftp_abrir(Ftp *f, uint32_t ip)
{
    f->ip = ip;
    f->escuta = conexao_escutar(ip, FTP_PORTA, FTP_SESSOES);
    return f->escuta >= 0;
}

bool ftp_aberto(const Ftp *f)
{
    return f->escuta >= 0;
}

void ftp_fechar(Ftp *f, const char *motivo)
{
    for (int i = 0; i < FTP_SESSOES; i++)
        if (f->sessoes[i].aberta)
            sessao_fechar(f, &f->sessoes[i], motivo);
    fechar_fd(&f->escuta);
}

int ftp_esperar(Ftp *f, struct pollfd *fds, int *espera_ms)
{
    if (f->escuta < 0)
        return 0;
    int total = 0;
    fds[total++] = (struct pollfd){.fd = f->escuta, .events = POLLIN};
    for (int i = 0; i < FTP_SESSOES; i++) {
        FtpSessao *s = &f->sessoes[i];
        s->lugar_controle = s->lugar_dados = -1;
        if (!s->aberta)
            continue;
        s->lugar_controle = total;
        fds[total++] = (struct pollfd){
            .fd = s->controle,
            .events = (s->linha_tamanho < sizeof s->linha ? POLLIN : 0) | (s->resposta_tamanho ? POLLOUT : 0),
        };
        bool espera_dados = s->dados >= 0 && s->tarefa != FTP_PARADO && !s->acabou;
        if (s->passiva >= 0 || espera_dados) {
            s->lugar_dados = total;
            fds[total++] = (struct pollfd){
                .fd = s->passiva >= 0 ? s->passiva : s->dados,
                .events = s->passiva >= 0 || s->tarefa == FTP_RECEBENDO ? POLLIN : POLLOUT,
            };
        }
        if (s->acabou && *espera_ms > CONFIRMAR_MS)
            *espera_ms = CONFIRMAR_MS;
    }
    return total;
}

static void atender_sessao(Ftp *f, FtpSessao *s, const struct pollfd *fds)
{
    if (s->lugar_controle >= 0 && fds[s->lugar_controle].revents & ~POLLOUT)
        ler_controle(f, s);
    if (s->aberta && s->lugar_dados >= 0 && fds[s->lugar_dados].revents) {
        if (s->passiva >= 0)
            aceitar_dados(f, s);
        else if (s->tarefa == FTP_RECEBENDO)
            receber(f, s);
        else if (s->tarefa != FTP_PARADO)
            mandar_dados(f, s);
    }
    if (s->aberta && s->tarefa != FTP_PARADO && agora(f) >= s->dados_ms) {
        if (s->acabou) {
            ler_controle(f, s); // última chance de saber que o programa desistiu
            if (s->aberta)
                confirmar(f, s);
        } else {
            dados_cairam(f, s, "Nada andou por 30 segundos");
        }
    }
    if (s->fechando >= 0) {
        ssize_t n = recv(s->fechando, f->entrada, f->entrada_tamanho, 0);
        if (n == 0 || (n < 0 && !conexao_passageiro(errno)) || agora(f) >= s->fechando_ms)
            fechar_fd(&s->fechando);
    }
    if (!s->aberta)
        return;
    executar_linhas(f, s);
    if (s->tarefa == FTP_PARADO && agora(f) >= s->prazo_ms && !s->sair) {
        responder(s, "421 Muito tempo parado");
        s->sair = true;
    }
    mandar_resposta(f, s);
}

void ftp_atender(Ftp *f, const struct pollfd *fds)
{
    if (f->escuta < 0)
        return;
    for (int i = 0; i < FTP_SESSOES; i++)
        if (f->sessoes[i].aberta)
            atender_sessao(f, &f->sessoes[i], fds);

    const FtpSessao *s = recebendo(f);
    if (s && (s != f->medida || chegaram(s) < f->velocidade.bytes[f->velocidade.total - 1]))
        velocidade_iniciar(&f->velocidade, agora(f));
    if (s)
        velocidade_somar(&f->velocidade, agora(f), chegaram(s));
    f->medida = s;

    if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
        parou(f);
    } else if (fds[0].revents) {
        aceitar_sessao(f);
    }
}

bool ftp_cancelar(Ftp *f, const char *motivo)
{
    FtpSessao *s = (FtpSessao *)recebendo(f);
    if (!s)
        return false;
    parar_dados(f, s, motivo);
    f->situacao.cancelado = true;
    f->cancelado_ip = s->ip;
    f->cancelado_ms = agora(f) + DESCANSO_MS;
    responder(s, "550 %s", motivo);
    return true;
}
