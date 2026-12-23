#include "servidor.h"
#include "texto.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/statvfs.h>
#include <unistd.h>

#define PRAZO_PEDIDO_MS     10000 // para o cabeçalho chegar, e para a resposta andar
#define PRAZO_ENVIO_MS      30000 // sem chegar nada do arquivo
#define PRAZO_FECHAMENTO_MS 3000  // para o navegador fechar depois da resposta
#define MOSTRAR_CONEXAO_MS  5000
#define MOSTRAR_FIM_MS      15000 // "Concluído" na tela
#define ESPERAR_PROXIMO_MS  5000  // entre um arquivo e o seguinte da mesma fila

static bool passageiro(int erro)
{
    return erro == EAGAIN || erro == EWOULDBLOCK || erro == EINTR;
}

static bool nao_bloquear(int fd)
{
    return fcntl(fd, F_SETFL, O_NONBLOCK) >= 0;
}

static int abrir_porta(uint32_t ip, int porta)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;

    // Ao reabrir logo depois de uma queda, a porta ainda está presa às conexões antigas.
    // Sem isto, o endereço mudaria e a página aberta no celular pararia de funcionar.
    int sim = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &sim, sizeof sim);

    struct sockaddr_in local = {0};
    local.sin_family = AF_INET;
    local.sin_port = htons(porta);
    local.sin_addr.s_addr = ip;
    if (bind(fd, (struct sockaddr *)&local, sizeof local) == 0 &&
        listen(fd, SERVIDOR_CLIENTES) == 0 && nao_bloquear(fd))
        return fd;

    int erro = errno;
    close(fd);
    errno = erro;
    return -1;
}

bool servidor_abrir(Servidor *s, const ServidorConfig *config, uint32_t ip)
{
    memset(s, 0, sizeof *s);
    s->config = *config;
    s->escuta = -1;
    gravador_iniciar(&s->gravador, config->relogio_ms);
    destinos_json(config->destinos, s->destinos, sizeof s->destinos);

    for (int i = 0; i < SERVIDOR_PORTAS && s->escuta < 0; i++) {
        s->porta = SERVIDOR_PORTA + i;
        s->escuta = abrir_porta(ip, s->porta);
    }
    return s->escuta >= 0;
}

static uint64_t agora(const Servidor *s)
{
    return s->config.relogio_ms();
}

__attribute__((format(printf, 2, 3))) static void registrar(const Servidor *s, const char *formato, ...)
{
    char linha[256];
    va_list args;
    va_start(args, formato);
    vsnprintf(linha, sizeof linha, formato, args);
    va_end(args);
    s->config.registrar(linha);
}

static void cliente_fechar(ServidorCliente *c)
{
    close(c->fd);
    c->estado = CLIENTE_LIVRE;
}

//------------------------------------------------------------------------------
// Respostas
//------------------------------------------------------------------------------

static const char *nome_do_codigo(int codigo)
{
    switch (codigo) {
    case 200: return "OK";
    case 400: return "Bad Request";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 408: return "Request Timeout";
    case 411: return "Length Required";
    case 413: return "Content Too Large";
    case 431: return "Request Header Fields Too Large";
    case 503: return "Service Unavailable";
    case 507: return "Insufficient Storage";
    }
    return "Internal Server Error";
}

// O corpo não é copiado: tem de continuar existindo até a conexão fechar.
static void responder(Servidor *s, ServidorCliente *c, int codigo, const char *tipo,
                      const char *corpo, size_t tamanho)
{
    c->cabecalho_tamanho = snprintf(c->cabecalho, sizeof c->cabecalho,
                                    "HTTP/1.1 %d %s\r\n"
                                    "Content-Type: %s; charset=utf-8\r\n"
                                    "Content-Length: %lu\r\n"
                                    "Cache-Control: no-store\r\n"
                                    "Connection: close\r\n\r\n",
                                    codigo, nome_do_codigo(codigo), tipo, (unsigned long)tamanho);
    c->corpo_saida = corpo;
    c->corpo_tamanho = tamanho;
    c->enviados = 0;
    c->estado = CLIENTE_RESPONDENDO;
    c->prazo_ms = agora(s) + PRAZO_PEDIDO_MS;
}

__attribute__((format(printf, 4, 5))) static void responder_json(Servidor *s, ServidorCliente *c, int codigo,
                                                                const char *formato, ...)
{
    // Vai no lugar do pedido, que já foi lido e não é mais usado.
    char *corpo = c->entrada;
    va_list args;
    va_start(args, formato);
    size_t n = vsnprintf(corpo, sizeof c->entrada, formato, args);
    va_end(args);
    responder(s, c, codigo, "application/json", corpo, n < sizeof c->entrada ? n : sizeof c->entrada - 1);
}

static void responder_texto(Servidor *s, ServidorCliente *c, int codigo, const char *texto)
{
    char escapado[1024];
    texto_json(escapado, sizeof escapado, texto);
    responder_json(s, c, codigo, "{\"ok\":%s,\"texto\":\"%s\"}", codigo == 200 ? "true" : "false", escapado);
}

static void mandar_resposta(Servidor *s, ServidorCliente *c)
{
    size_t total = c->cabecalho_tamanho + c->corpo_tamanho;
    while (c->enviados < total) {
        bool no_corpo = c->enviados >= c->cabecalho_tamanho;
        const char *dados = no_corpo ? c->corpo_saida + (c->enviados - c->cabecalho_tamanho)
                                     : c->cabecalho + c->enviados;
        size_t n = (no_corpo ? total : c->cabecalho_tamanho) - c->enviados;
        ssize_t foi = send(c->fd, dados, n, 0);
        if (foi < 0 && passageiro(errno))
            return;
        if (foi <= 0) {
            cliente_fechar(c);
            return;
        }
        c->enviados += foi;
        c->prazo_ms = agora(s) + PRAZO_PEDIDO_MS;
    }
    // Fecha só o nosso lado e espera o navegador, para a resposta não se perder.
    shutdown(c->fd, SHUT_WR);
    c->estado = CLIENTE_FECHANDO;
    c->prazo_ms = agora(s) + PRAZO_FECHAMENTO_MS;
}

//------------------------------------------------------------------------------
// Envio de arquivos
//------------------------------------------------------------------------------

static ServidorCliente *cliente_enviando(Servidor *s)
{
    for (int i = 0; i < SERVIDOR_CLIENTES; i++)
        if (s->clientes[i].estado == CLIENTE_ENVIANDO)
            return &s->clientes[i];
    return NULL;
}

static int numero_curto(const char *consulta, const char *nome)
{
    char texto[8];
    uint64_t v;
    return http_parametro(consulta, nome, texto, sizeof texto) && http_numero(texto, &v) && v < 100000 ? (int)v : 0;
}

static int na_fila(const Servidor *s, int *arquivos)
{
    int pedidos = 0;
    *arquivos = 0;
    for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
        if (s->clientes[i].estado != CLIENTE_NA_FILA)
            continue;
        pedidos++;
        *arquivos += 1 + numero_curto(s->clientes[i].pedido.consulta, "faltam");
    }
    return pedidos;
}

// Confere os parâmetros de /pode e de /enviar. Devolve o código HTTP, 200 se estiver tudo certo.
static int conferir_envio(const Servidor *s, const char *consulta, char pasta[CAMINHO_PASTA],
                          uint64_t *tamanho, const char **texto)
{
    char bruto[3 * CAMINHO_PASTA];
    if (http_parametro(consulta, "destino", bruto, sizeof bruto) && bruto[0]) {
        const char *achada = destinos_pasta(s->config.destinos, bruto);
        if (!achada) {
            *texto = "Esse destino não existe mais. Recarregue a página.";
            return 400;
        }
        texto_copiar(pasta, CAMINHO_PASTA, achada);
    } else if (!http_parametro(consulta, "pasta", bruto, sizeof bruto) || !caminho_pasta(bruto, pasta)) {
        *texto = "Pasta inválida. Use algo como sdmc:/minha pasta/";
        return 400;
    }

    char numero[24];
    *tamanho = 0;
    if (http_parametro(consulta, "tamanho", numero, sizeof numero) && !http_numero(numero, tamanho)) {
        *texto = "Tamanho inválido";
        return 400;
    }
    if (*tamanho > GRAVADOR_LIMITE) {
        *texto = "O arquivo passa de 4 GB, que é o limite do microSD (FAT32)";
        return 413;
    }
    return 200;
}

static bool envio_falhar(Servidor *s, int codigo, const char *texto)
{
    s->envio.codigo = codigo;
    texto_copiar(s->envio.situacao.erro, sizeof s->envio.situacao.erro, texto);
    return false;
}

static bool falhar_microsd(Servidor *s)
{
    switch (errno) {
    case ENOSPC: return envio_falhar(s, 507, "O microSD está cheio");
    case EFBIG:  return envio_falhar(s, 413, "O arquivo passa de 4 GB, que é o limite do microSD (FAT32)");
    case EISDIR: return envio_falhar(s, 400, "Já existe uma pasta com esse nome no destino");
    }
    char texto[64];
    snprintf(texto, sizeof texto, "O microSD não aceitou a gravação (erro %d)", errno);
    return envio_falhar(s, 500, texto);
}

static bool arquivo_comecar(void *dono, const char *bruto)
{
    Servidor *s = dono;
    Envio *e = &s->envio;
    if (!caminho_nome(bruto, e->situacao.nome))
        return envio_falhar(s, 400, "O arquivo está sem nome");
    e->arquivo_inicio_ms = agora(s);
    e->leituras = 0;
    return gravador_abrir(&s->gravador, s->config.raiz, e->pasta, e->situacao.nome) || falhar_microsd(s);
}

static bool arquivo_dados(void *dono, const uint8_t *dados, size_t n)
{
    Servidor *s = dono;
    return gravador_dados(&s->gravador, dados, n) || falhar_microsd(s);
}

static bool arquivo_terminar(void *dono)
{
    Servidor *s = dono;
    Envio *e = &s->envio;
    Gravador *g = &s->gravador;
    if (!gravador_concluir(g))
        return falhar_microsd(s);
    e->arquivos++;
    e->situacao.gravados++;

    uint64_t ms = agora(s) - e->arquivo_inicio_ms;
    char tamanho[32], velocidade[32], nome[128];
    texto_mb(tamanho, sizeof tamanho, g->gravados);
    texto_mb(velocidade, sizeof velocidade, velocidade_media(g->gravados, ms));
    texto_encurtar(nome, sizeof nome, e->situacao.nome, 40);
    registrar(s, "Recebido: %s, %s em %lu,%lu s, %s/s", nome, tamanho, (unsigned long)(ms / 1000),
              (unsigned long)(ms % 1000 / 100), velocidade);
    registrar(s, "  microSD: %lu ms no total, bloco mais lento %lu ms; rede: janela %d KB, leitura média %lu bytes",
              (unsigned long)g->escrita_ms, (unsigned long)g->maior_escrita_ms, e->janela / 1024,
              (unsigned long)(g->gravados / (e->leituras ? e->leituras : 1)));
    return true;
}

// Recebe o maior buffer que o sistema aceitar. O do 3DS recusa quando falta memória do soc.
static int abrir_janela(int fd)
{
    for (int janela = SERVIDOR_JANELA; janela >= SERVIDOR_JANELA / 4; janela /= 2)
        if (setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &janela, sizeof janela) == 0)
            break;
    int valor = 0;
    socklen_t tamanho = sizeof valor;
    return getsockopt(fd, SOL_SOCKET, SO_RCVBUF, &valor, &tamanho) == 0 ? valor : 0;
}

static void envio_encerrar(Servidor *s, bool ok, const char *resultado)
{
    Envio *e = &s->envio;
    gravador_cancelar(&s->gravador); // só faz algo se um arquivo ficou no meio
    e->resultado_ok = ok;
    texto_copiar(e->resultado, sizeof e->resultado, resultado);
    e->fim_ms = agora(s);
    e->situacao.fase = ok ? ENVIO_CONCLUIDO : ENVIO_FALHOU;
    if (!ok) {
        char nome[128];
        texto_encurtar(nome, sizeof nome, e->situacao.nome[0] ? e->situacao.nome : "(sem nome)", 40);
        e->situacao.falhas++;
        registrar(s, "Envio de %s falhou: %s", nome, resultado);
    }
}

static void envio_recusar(Servidor *s, ServidorCliente *c)
{
    // O texto é copiado antes: a resposta usa o mesmo espaço do pedido.
    char erro[sizeof s->envio.situacao.erro];
    texto_copiar(erro, sizeof erro, s->envio.situacao.erro);
    envio_encerrar(s, false, erro);
    responder_texto(s, c, s->envio.codigo, erro);
}

// O navegador sumiu: não há para quem responder.
static void envio_cortado(Servidor *s, ServidorCliente *c, const char *motivo)
{
    envio_falhar(s, 400, motivo);
    envio_encerrar(s, false, motivo);
    cliente_fechar(c);
}

static void envio_corpo(Servidor *s, ServidorCliente *c, const uint8_t *dados, size_t n)
{
    Envio *e = &s->envio;
    e->resta -= n;
    e->situacao.recebidos += n;
    e->leituras++;
    c->prazo_ms = agora(s) + PRAZO_ENVIO_MS;

    bool ok = multipart_ler(&e->multipart, dados, n);
    if (e->multipart.estado == MULTIPART_ERRO)
        envio_falhar(s, 400, "O navegador mandou um envio malformado");
    if (!ok) {
        envio_recusar(s, c);
        return;
    }
    if (e->resta > 0)
        return;

    if (e->multipart.estado != MULTIPART_FIM) {
        envio_falhar(s, 400, "O envio acabou antes do fim do arquivo");
        envio_recusar(s, c);
    } else if (e->arquivos == 0) {
        envio_falhar(s, 400, "O envio veio sem nenhum arquivo");
        envio_recusar(s, c);
    } else {
        char texto[sizeof e->resultado];
        snprintf(texto, sizeof texto, "Gravado em sdmc:/%s%s", e->pasta, e->situacao.nome);
        envio_encerrar(s, true, texto);
        responder_texto(s, c, 200, texto);
    }
}

static bool mesma_leva(const Servidor *s)
{
    const Envio *e = &s->envio;
    return e->situacao.fase != ENVIO_NENHUM && e->depois > 0 && agora(s) < e->fim_ms + ESPERAR_PROXIMO_MS;
}

static void envio_comecar(Servidor *s, ServidorCliente *c)
{
    Envio *e = &s->envio;
    int gravados = 0, falhas = 0;
    if (mesma_leva(s)) {
        gravados = e->situacao.gravados;
        falhas = e->situacao.falhas;
    }
    memset(e, 0, sizeof *e);
    e->situacao = (EnvioSituacao){.fase = ENVIO_RECEBENDO, .gravados = gravados, .falhas = falhas,
                                  .total = c->pedido.tamanho};
    e->depois = numero_curto(c->pedido.consulta, "faltam");
    http_parametro(c->pedido.consulta, "id", e->id, sizeof e->id);
    e->resta = c->pedido.tamanho;
    e->inicio_ms = agora(s);
    velocidade_iniciar(&e->velocidade, e->inicio_ms);
    multipart_iniciar(&e->multipart, c->pedido.fronteira,
                      (MultipartAvisos){arquivo_comecar, arquivo_dados, arquivo_terminar, s});
    c->estado = CLIENTE_ENVIANDO;
    c->prazo_ms = e->inicio_ms + PRAZO_ENVIO_MS;

    uint64_t tamanho;
    const char *texto;
    int codigo = conferir_envio(s, c->pedido.consulta, e->pasta, &tamanho, &texto);
    // O corpo tem o arquivo e mais uns poucos cabeçalhos.
    if (codigo == 200 && c->pedido.tamanho > GRAVADOR_LIMITE + 4 * MULTIPART_CABECALHO) {
        codigo = 413;
        texto = "O arquivo passa de 4 GB, que é o limite do microSD (FAT32)";
    }
    if (codigo != 200) {
        envio_falhar(s, codigo, texto);
        envio_recusar(s, c);
        return;
    }

    e->janela = abrir_janela(c->fd);
    size_t junto = c->entrada_tamanho - c->corpo;
    if (junto > e->resta)
        junto = e->resta;
    if (junto > 0) {
        envio_corpo(s, c, (const uint8_t *)c->entrada + c->corpo, junto);
    } else if (c->pedido.esperar_100) {
        static const char CONTINUE[] = "HTTP/1.1 100 Continue\r\n\r\n";
        // A conexão ainda não mandou nada: cabe. Se falhar, a leitura seguinte percebe.
        (void)!send(c->fd, CONTINUE, sizeof CONTINUE - 1, 0);
    }
}

static void envio_ler(Servidor *s, ServidorCliente *c)
{
    // Leitura cheia quer dizer que há mais esperando, como depois de uma pausa do microSD:
    // lê de novo sem perguntar. O limite deixa a página e a saída do app responderem.
    size_t cabe;
    ssize_t n;
    int vezes = 0;
    do {
        cabe = s->envio.resta < sizeof s->entrada ? s->envio.resta : sizeof s->entrada;
        n = recv(c->fd, s->entrada, cabe, 0);
        if (n < 0 && passageiro(errno))
            return;
        if (n <= 0) {
            envio_cortado(s, c, "A conexão caiu ou o envio foi cancelado");
            return;
        }
        envio_corpo(s, c, s->entrada, n);
    } while ((size_t)n == sizeof s->entrada && c->estado == CLIENTE_ENVIANDO && ++vezes < 8);
}

static void chamar_fila(Servidor *s)
{
    while (!cliente_enviando(s)) {
        ServidorCliente *primeiro = NULL;
        for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
            ServidorCliente *c = &s->clientes[i];
            if (c->estado == CLIENTE_NA_FILA && (!primeiro || (int32_t)(c->ordem - primeiro->ordem) < 0))
                primeiro = c;
        }
        if (!primeiro)
            return;
        envio_comecar(s, primeiro);
    }
}

//------------------------------------------------------------------------------
// Pedidos
//------------------------------------------------------------------------------

static void atender_pode(Servidor *s, ServidorCliente *c)
{
    char pasta[CAMINHO_PASTA];
    uint64_t tamanho;
    const char *texto = "";
    const char *situacao = "livre";
    struct statvfs disco;
    int arquivos;

    if (conferir_envio(s, c->pedido.consulta, pasta, &tamanho, &texto) != 200) {
        situacao = "recusado";
    } else if (cliente_enviando(s) || na_fila(s, &arquivos) > 0) {
        situacao = "ocupado";
        texto = "O 3DS está recebendo outro arquivo";
    } else if (statvfs(s->config.raiz, &disco) == 0 &&
               (uint64_t)disco.f_bavail * disco.f_frsize < tamanho) {
        situacao = "recusado";
        texto = "Não há espaço no microSD para esse arquivo";
    }
    responder_json(s, c, 200, "{\"situacao\":\"%s\",\"texto\":\"%s\"}", situacao, texto);
}

static void atender_situacao(Servidor *s, ServidorCliente *c)
{
    const Envio *e = &s->envio;
    char id[64], texto[1024];
    texto_json(id, sizeof id, e->id);
    texto_json(texto, sizeof texto, e->resultado);
    responder_json(s, c, 200, "{\"id\":\"%s\",\"recebendo\":%s,\"ok\":%s,\"texto\":\"%s\"}", id,
                   e->situacao.fase == ENVIO_RECEBENDO ? "true" : "false",
                   e->resultado_ok ? "true" : "false", texto);
}

static void atender_enviar(Servidor *s, ServidorCliente *c)
{
    int arquivos;
    if (c->pedido.outra_origem) // outro site aberto no mesmo navegador não pode gravar no console
        responder_texto(s, c, 403, "Envie pela página do 3ds-transfer");
    else if (!c->pedido.tem_tamanho || c->pedido.em_pedacos)
        responder_texto(s, c, 411, "O envio precisa informar o tamanho");
    else if (!c->pedido.fronteira[0] || c->pedido.tamanho == 0)
        responder_texto(s, c, 400, "O envio veio sem arquivo");
    else if (na_fila(s, &arquivos) >= SERVIDOR_FILA)
        responder_texto(s, c, 503, "Muitos envios esperando. Tente de novo daqui a pouco.");
    else {
        c->estado = CLIENTE_NA_FILA;
        c->ordem = s->proxima_ordem++;
    }
}

static void atender_pedido(Servidor *s, ServidorCliente *c)
{
    const char *metodo = c->pedido.metodo, *caminho = c->pedido.caminho;
    if (strcmp(caminho, "/enviar") == 0) {
        if (strcmp(metodo, "POST") == 0)
            atender_enviar(s, c);
        else
            responder_texto(s, c, 405, "Use POST");
    } else if (strcmp(metodo, "GET") != 0) {
        responder_texto(s, c, 405, "Use GET");
    } else if (strcmp(caminho, "/") == 0) {
        responder(s, c, 200, "text/html", s->config.pagina, s->config.pagina_tamanho);
    } else if (strcmp(caminho, "/destinos") == 0) {
        responder(s, c, 200, "application/json", s->destinos, strlen(s->destinos));
    } else if (strcmp(caminho, "/pode") == 0) {
        atender_pode(s, c);
    } else if (strcmp(caminho, "/situacao") == 0) {
        atender_situacao(s, c);
    } else {
        responder_texto(s, c, 404, "Não existe");
    }
}

static void ler_pedido(Servidor *s, ServidorCliente *c)
{
    ssize_t n = recv(c->fd, c->entrada + c->entrada_tamanho, sizeof c->entrada - c->entrada_tamanho, 0);
    if (n < 0 && passageiro(errno))
        return;
    if (n <= 0) {
        cliente_fechar(c);
        return;
    }
    c->entrada_tamanho += n;
    c->corpo = http_fim(c->entrada, c->entrada_tamanho);
    if (c->corpo > 0) {
        if (http_ler(c->entrada, c->corpo, &c->pedido))
            atender_pedido(s, c);
        else
            responder_texto(s, c, 400, "Pedido malformado");
    } else if (c->entrada_tamanho == sizeof c->entrada) {
        responder_texto(s, c, 431, "Pedido grande demais");
    }
}

// Depois da resposta, joga fora o que ainda chegar. Se fechasse com dados por ler,
// o navegador perderia a resposta.
static void descartar(Servidor *s, ServidorCliente *c)
{
    // Durante um envio, s->entrada está sempre livre entre uma leitura e outra.
    ssize_t n = recv(c->fd, s->entrada, sizeof s->entrada, 0);
    if (n == 0 || (n < 0 && !passageiro(errno)))
        cliente_fechar(c);
}

static void prazo_vencido(Servidor *s, ServidorCliente *c)
{
    if (c->estado == CLIENTE_ENVIANDO)
        envio_cortado(s, c, "Nada chegou por 30 segundos");
    else
        cliente_fechar(c);
}

static bool aceitar(Servidor *s, ServidorCliente *vaga)
{
    int fd = accept(s->escuta, NULL, NULL);
    if (fd < 0)
        return passageiro(errno) || errno == ECONNABORTED;
    if (!nao_bloquear(fd)) {
        close(fd);
        return true;
    }
    vaga->estado = CLIENTE_LENDO;
    vaga->fd = fd;
    vaga->entrada_tamanho = 0;
    vaga->prazo_ms = agora(s) + PRAZO_PEDIDO_MS;
    return true;
}

bool servidor_passo(Servidor *s, int espera_ms)
{
    chamar_fila(s);

    // Só entram conexões abertas: nem todo sistema aceita vagas vazias no poll.
    struct pollfd fds[SERVIDOR_CLIENTES + 1];
    int total = 0, lugar[SERVIDOR_CLIENTES];
    ServidorCliente *vaga = NULL;
    for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
        ServidorCliente *c = &s->clientes[i];
        lugar[i] = total;
        if (c->estado == CLIENTE_LIVRE) {
            vaga = c;
            continue;
        }
        short espera = c->estado == CLIENTE_RESPONDENDO ? POLLOUT
                     : c->estado == CLIENTE_NA_FILA     ? 0 // o corpo espera no navegador
                                                        : POLLIN;
        fds[total++] = (struct pollfd){.fd = c->fd, .events = espera};
    }
    // Sem vaga, quem chega espera na fila do sistema.
    struct pollfd *escuta = &fds[total];
    *escuta = (struct pollfd){.fd = s->escuta, .events = POLLIN};
    if (vaga)
        total++;

    if (poll(fds, total, espera_ms) < 0)
        return errno == EINTR;
    if (escuta->revents & (POLLERR | POLLHUP | POLLNVAL))
        return false;

    for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
        ServidorCliente *c = &s->clientes[i];
        if (c->estado == CLIENTE_LIVRE)
            continue;
        s->conectado_ate_ms = agora(s) + MOSTRAR_CONEXAO_MS;
        if (fds[lugar[i]].revents) {
            switch (c->estado) {
            case CLIENTE_LIVRE:       break;
            case CLIENTE_LENDO:       ler_pedido(s, c); break;
            case CLIENTE_NA_FILA:     cliente_fechar(c); break; // só chega aqui com a conexão caída
            case CLIENTE_ENVIANDO:    envio_ler(s, c); break;
            case CLIENTE_RESPONDENDO: mandar_resposta(s, c); break;
            case CLIENTE_FECHANDO:    descartar(s, c); break;
            }
        }
        if (c->estado != CLIENTE_LIVRE && c->estado != CLIENTE_NA_FILA && agora(s) >= c->prazo_ms)
            prazo_vencido(s, c);
    }
    if (s->envio.situacao.fase == ENVIO_RECEBENDO)
        velocidade_somar(&s->envio.velocidade, agora(s), s->envio.situacao.recebidos);

    return !(escuta->revents & POLLIN) || aceitar(s, vaga);
}

bool servidor_conectado(const Servidor *s)
{
    return agora(s) < s->conectado_ate_ms;
}

void servidor_envio(const Servidor *s, EnvioSituacao *situacao)
{
    const Envio *e = &s->envio;
    int arquivos;
    *situacao = e->situacao;
    na_fila(s, &arquivos);
    situacao->faltam = e->depois + arquivos;
    situacao->bytes_por_s = e->velocidade.bytes_por_s;
    if (situacao->fase == ENVIO_NENHUM || situacao->fase == ENVIO_RECEBENDO)
        return;

    if (arquivos > 0 || mesma_leva(s)) {
        situacao->fase = ENVIO_RECEBENDO; // o próximo já vem: a tela não pisca
        return;
    }
    if (agora(s) >= e->fim_ms + MOSTRAR_FIM_MS)
        situacao->fase = ENVIO_NENHUM;
    else
        situacao->fase = situacao->falhas > 0 ? ENVIO_FALHOU : ENVIO_CONCLUIDO;
}

void servidor_fechar(Servidor *s)
{
    for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
        ServidorCliente *c = &s->clientes[i];
        if (c->estado == CLIENTE_ENVIANDO)
            envio_cortado(s, c, "A rede do 3DS caiu ou o app foi fechado");
        else if (c->estado != CLIENTE_LIVRE)
            cliente_fechar(c);
    }
    if (s->escuta >= 0)
        close(s->escuta);
    s->escuta = -1;
}
