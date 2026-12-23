#include "servidor.h"
#include "texto.h"

#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PRAZO_PEDIDO_MS     10000 // para o cabeçalho chegar, e para a resposta andar
#define PRAZO_ENVIO_MS      30000 // sem chegar nada do arquivo
#define PRAZO_FECHAMENTO_MS 3000  // para o navegador fechar depois da resposta
#define MOSTRAR_CONEXAO_MS  5000
#define MOSTRAR_FIM_MS      15000 // "Concluído" na tela
#define ESPERAR_PROXIMO_MS  5000  // entre um arquivo e o seguinte da mesma fila

bool servidor_abrir(Servidor *s, const ServidorConfig *config, uint32_t ip)
{
    memset(s, 0, sizeof *s);
    s->config = *config;
    s->ip = ip;
    s->escuta = -1;
    recepcao_iniciar(&s->recepcao, &s->config.ambiente, 0);
    ftp_iniciar(&s->ftp, &s->config.ambiente, s->entrada, sizeof s->entrada);
    destinos_json(config->destinos, s->destinos, sizeof s->destinos);

    for (int i = 0; i < SERVIDOR_PORTAS && s->escuta < 0; i++) {
        s->porta = SERVIDOR_PORTA + i;
        s->escuta = conexao_escutar(ip, s->porta, SERVIDOR_CLIENTES);
    }
    return s->escuta >= 0;
}

static uint64_t agora(const Servidor *s)
{
    return s->config.ambiente.relogio_ms();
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
    case 409: return "Conflict";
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

// Como terminou o último envio: a resposta de /situacao e a de /enviar.
static void responder_resultado(Servidor *s, ServidorCliente *c, int codigo)
{
    const Envio *e = &s->envio;
    char id[64], texto[1024];
    texto_json(id, sizeof id, e->id);
    texto_json(texto, sizeof texto, e->resultado);
    responder_json(s, c, codigo, "{\"id\":\"%s\",\"recebendo\":%s,\"ok\":%s,\"existe\":%s,\"cancelado\":%s,"
                   "\"texto\":\"%s\"}", id,
                   e->situacao.fase == ENVIO_RECEBENDO ? "true" : "false", e->resultado_ok ? "true" : "false",
                   e->existe ? "true" : "false", e->situacao.cancelado ? "true" : "false", texto);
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
        if (foi < 0 && conexao_passageiro(errno))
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

static SeExistir ler_se_existir(const char *consulta)
{
    char texto[16];
    http_parametro(consulta, "existe", texto, sizeof texto);
    return strcmp(texto, "substituir") == 0 ? EXISTE_SUBSTITUIR
         : strcmp(texto, "renomear") == 0   ? EXISTE_RENOMEAR
                                            : EXISTE_RECUSAR;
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

// Confere os parâmetros de /pode e de /enviar, sem olhar o microSD. Devolve o código HTTP, 200 se estiver certo.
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
    return 200;
}

static bool envio_falhar(Servidor *s, int codigo, const char *texto)
{
    s->envio.codigo = codigo;
    texto_copiar(s->envio.situacao.erro, sizeof s->envio.situacao.erro, texto);
    return false;
}

static int codigo_da_recusa(RecusaTipo tipo)
{
    switch (tipo) {
    case RECUSA_CHEIO:   return 507;
    case RECUSA_GRANDE:  return 413;
    case RECUSA_NOME:    return 400;
    case RECUSA_EXISTE:  return 409;
    case RECUSA_NENHUMA:
    case RECUSA_MICROSD: break;
    }
    return 500;
}

static bool falhar_recusa(Servidor *s, const Recusa *r)
{
    s->envio.existe = r->tipo == RECUSA_EXISTE;
    return envio_falhar(s, codigo_da_recusa(r->tipo), r->texto);
}

static bool arquivo_comecar(void *dono, const char *bruto)
{
    Servidor *s = dono;
    Envio *e = &s->envio;
    // O tamanho já foi conferido no começo, pelo pedido inteiro.
    bool ok = recepcao_abrir(&s->recepcao, e->pasta, bruto, 0, e->se_existir);
    texto_copiar(e->situacao.nome, sizeof e->situacao.nome, s->recepcao.nome);
    return ok || falhar_recusa(s, &s->recepcao.recusa);
}

static bool arquivo_dados(void *dono, const uint8_t *dados, size_t n)
{
    Servidor *s = dono;
    return recepcao_dados(&s->recepcao, dados, n) || falhar_recusa(s, &s->recepcao.recusa);
}

static bool arquivo_terminar(void *dono)
{
    Servidor *s = dono;
    if (!recepcao_concluir(&s->recepcao))
        return falhar_recusa(s, &s->recepcao.recusa);
    s->envio.arquivos++;
    s->envio.situacao.gravados++;
    return true;
}

static void envio_encerrar(Servidor *s, bool ok, const char *resultado)
{
    Envio *e = &s->envio;
    recepcao_cancelar(&s->recepcao); // só faz algo se um arquivo ficou no meio
    e->resultado_ok = ok;
    texto_copiar(e->resultado, sizeof e->resultado, resultado);
    e->fim_ms = agora(s);
    e->situacao.fase = ok ? ENVIO_CONCLUIDO : ENVIO_FALHOU;
    if (!ok) {
        char nome[128];
        texto_encurtar(nome, sizeof nome, e->situacao.nome[0] ? e->situacao.nome : "(sem nome)", 40);
        e->situacao.falhas++;
        ambiente_registrar(&s->config.ambiente, "Envio de %s falhou: %s", nome, resultado);
    }
}

static void envio_recusar(Servidor *s, ServidorCliente *c)
{
    envio_encerrar(s, false, s->envio.situacao.erro);
    responder_resultado(s, c, s->envio.codigo);
}

// O navegador sumiu: não há para quem responder.
static void envio_cortado(Servidor *s, ServidorCliente *c, const char *motivo)
{
    envio_falhar(s, 400, motivo);
    envio_encerrar(s, false, motivo);
    s->envio.depois = 0; // a página também para a fila
    cliente_fechar(c);
}

void servidor_cancelar(Servidor *s, const char *motivo)
{
    ServidorCliente *c = cliente_enviando(s);
    if (!c) {
        ftp_cancelar(&s->ftp, motivo);
        return;
    }
    s->envio.situacao.cancelado = true;
    s->envio.depois = 0;
    envio_falhar(s, 503, motivo);
    envio_recusar(s, c); // o que ainda chegar é jogado fora
}

static void envio_corpo(Servidor *s, ServidorCliente *c, const uint8_t *dados, size_t n)
{
    Envio *e = &s->envio;
    e->resta -= n;
    e->situacao.recebidos += n;
    s->recepcao.leituras++;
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
        responder_resultado(s, c, 200);
    }
}

static bool mesma_leva(const Servidor *s)
{
    const Envio *e = &s->envio;
    return e->situacao.fase != ENVIO_NENHUM && e->depois > 0 && agora(s) < e->fim_ms + ESPERAR_PROXIMO_MS;
}

// Prepara um envio com os parâmetros do pedido, continuando a contagem da leva.
static void envio_preparar(Servidor *s, const char *consulta, uint64_t total)
{
    Envio *e = &s->envio;
    int gravados = 0, falhas = 0;
    if (mesma_leva(s)) {
        gravados = e->situacao.gravados;
        falhas = e->situacao.falhas;
    }
    memset(e, 0, sizeof *e);
    e->situacao = (EnvioSituacao){.fase = ENVIO_RECEBENDO, .gravados = gravados, .falhas = falhas, .total = total};
    e->resta = total;
    e->depois = numero_curto(consulta, "faltam");
    http_parametro(consulta, "id", e->id, sizeof e->id);
    http_parametro(consulta, "nome", e->situacao.nome, sizeof e->situacao.nome); // até chegar o de verdade
    e->se_existir = ler_se_existir(consulta);
    velocidade_iniciar(&e->velocidade, agora(s));
}

// Se não vier o nome, sobra só o espaço para conferir: o resto fica para quando o arquivo começar.
static bool conferir_microsd(const Servidor *s, const char *consulta, const char *pasta, uint64_t tamanho,
                             char nome[CAMINHO_NOME], Recusa *recusa)
{
    const Ambiente *a = &s->config.ambiente;
    return http_parametro(consulta, "nome", nome, CAMINHO_NOME)
               ? recepcao_conferir(a, pasta, nome, tamanho, ler_se_existir(consulta), recusa)
               : recepcao_cabe(a, tamanho, recusa);
}

static void envio_comecar(Servidor *s, ServidorCliente *c)
{
    Envio *e = &s->envio;
    envio_preparar(s, c->pedido.consulta, c->pedido.tamanho);
    multipart_iniciar(&e->multipart, c->pedido.fronteira,
                      (MultipartAvisos){arquivo_comecar, arquivo_dados, arquivo_terminar, s});
    c->estado = CLIENTE_ENVIANDO;
    c->prazo_ms = agora(s) + PRAZO_ENVIO_MS;

    uint64_t tamanho;
    const char *texto;
    Recusa recusa;
    char nome[CAMINHO_NOME];
    int codigo = conferir_envio(s, c->pedido.consulta, e->pasta, &tamanho, &texto);
    // Sem o tamanho do arquivo, vale o do pedido, que tem o arquivo e mais uns poucos cabeçalhos.
    if (tamanho == 0)
        tamanho = c->pedido.tamanho;
    if (codigo != 200)
        envio_falhar(s, codigo, texto);
    else if (!conferir_microsd(s, c->pedido.consulta, e->pasta, tamanho, nome, &recusa))
        falhar_recusa(s, &recusa);
    if (e->codigo) {
        envio_recusar(s, c);
        return;
    }

    s->recepcao.janela = conexao_janela(c->fd);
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
        if (n < 0 && conexao_passageiro(errno))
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
    char pasta[CAMINHO_PASTA], nome[CAMINHO_NOME], livre[CAMINHO_NOME] = "", novo[2 * CAMINHO_NOME];
    uint64_t tamanho;
    const char *texto = "";
    const char *situacao = "livre";
    Recusa recusa;
    int arquivos;

    if (conferir_envio(s, c->pedido.consulta, pasta, &tamanho, &texto) != 200) {
        situacao = "recusado";
    } else if (cliente_enviando(s) || na_fila(s, &arquivos) > 0) {
        situacao = "ocupado";
        texto = "O 3DS está recebendo outro arquivo";
    } else if (!conferir_microsd(s, c->pedido.consulta, pasta, tamanho, nome, &recusa)) {
        texto = recusa.texto;
        if (recusa.tipo == RECUSA_EXISTE) {
            situacao = "existe";
            recepcao_nome_livre(&s->config.ambiente, pasta, nome, livre);
        } else {
            // A página nem vai mandar o arquivo: o 3DS também precisa avisar.
            situacao = "recusado";
            envio_preparar(s, c->pedido.consulta, tamanho);
            falhar_recusa(s, &recusa);
            envio_encerrar(s, false, texto);
        }
    }
    texto_json(novo, sizeof novo, livre);
    responder_json(s, c, 200, "{\"situacao\":\"%s\",\"texto\":\"%s\",\"novo\":\"%s\"}", situacao, texto, novo);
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

static void atender_cancelar(Servidor *s, ServidorCliente *c)
{
    char id[sizeof s->envio.id];
    if (c->pedido.outra_origem) {
        responder_texto(s, c, 403, "Cancele pela página do 3ds-transfer");
        return;
    }
    // Só o próprio envio: o que estiver andando pode ser de outro aparelho.
    if (http_parametro(c->pedido.consulta, "id", id, sizeof id) && id[0] && strcmp(id, s->envio.id) == 0)
        servidor_cancelar(s, "Cancelado na página");
    responder_texto(s, c, 200, "");
}

static void atender_pedido(Servidor *s, ServidorCliente *c)
{
    const char *metodo = c->pedido.metodo, *caminho = c->pedido.caminho;
    bool enviar = strcmp(caminho, "/enviar") == 0;
    if (enviar || strcmp(caminho, "/cancelar") == 0) {
        if (strcmp(metodo, "POST") != 0)
            responder_texto(s, c, 405, "Use POST");
        else if (enviar)
            atender_enviar(s, c);
        else
            atender_cancelar(s, c);
    } else if (strcmp(metodo, "GET") != 0) {
        responder_texto(s, c, 405, "Use GET");
    } else if (strcmp(caminho, "/") == 0) {
        responder(s, c, 200, "text/html", s->config.pagina, s->config.pagina_tamanho);
    } else if (strcmp(caminho, "/destinos") == 0) {
        responder(s, c, 200, "application/json", s->destinos, strlen(s->destinos));
    } else if (strcmp(caminho, "/pode") == 0) {
        atender_pode(s, c);
    } else if (strcmp(caminho, "/situacao") == 0) {
        responder_resultado(s, c, 200);
    } else {
        responder_texto(s, c, 404, "Não existe");
    }
}

static void ler_pedido(Servidor *s, ServidorCliente *c)
{
    ssize_t n = recv(c->fd, c->entrada + c->entrada_tamanho, sizeof c->entrada - c->entrada_tamanho, 0);
    if (n < 0 && conexao_passageiro(errno))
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
    if (n == 0 || (n < 0 && !conexao_passageiro(errno)))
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
    int fd;
    uint32_t ip;
    Aceitar r = conexao_aceitar(&s->config.ambiente, s->escuta, &s->recusado, &fd, &ip);
    if (r != ACEITAR_OK)
        return r != ACEITAR_FALHOU;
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
    struct pollfd fds[SERVIDOR_CLIENTES + 1 + FTP_FDS];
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
    const struct pollfd *fds_ftp = &fds[total];
    total += ftp_esperar(&s->ftp, &fds[total], &espera_ms);

    if (poll(fds, total, espera_ms) < 0)
        return errno == EINTR;
    short novidade = vaga ? escuta->revents : 0;
    if (novidade & (POLLERR | POLLHUP | POLLNVAL))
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

    ftp_atender(&s->ftp, fds_ftp);

    return !(novidade & POLLIN) || aceitar(s, vaga);
}

bool servidor_conectado(const Servidor *s)
{
    return agora(s) < s->conectado_ate_ms || ftp_conectado(&s->ftp);
}

static void envio_da_pagina(const Servidor *s, EnvioSituacao *situacao)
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

void servidor_envio(const Servidor *s, EnvioSituacao *situacao)
{
    EnvioSituacao ftp;
    envio_da_pagina(s, situacao);
    ftp_envio(&s->ftp, &ftp);
    // Quem está recebendo aparece primeiro. Com os dois parados, o que terminou por último.
    if (situacao->fase == ENVIO_RECEBENDO || ftp.fase == ENVIO_NENHUM)
        return;
    if (ftp.fase == ENVIO_RECEBENDO || situacao->fase == ENVIO_NENHUM || s->ftp.fim_ms > s->envio.fim_ms)
        *situacao = ftp;
}

bool servidor_ftp_ligar(Servidor *s)
{
    return ftp_aberto(&s->ftp) || ftp_abrir(&s->ftp, s->ip);
}

void servidor_ftp_desligar(Servidor *s)
{
    ftp_fechar(&s->ftp, "O FTP foi desligado");
}

void servidor_fechar(Servidor *s, const char *motivo)
{
    ftp_fechar(&s->ftp, motivo);
    for (int i = 0; i < SERVIDOR_CLIENTES; i++) {
        ServidorCliente *c = &s->clientes[i];
        if (c->estado == CLIENTE_ENVIANDO)
            envio_cortado(s, c, motivo);
        else if (c->estado != CLIENTE_LIVRE)
            cliente_fechar(c);
    }
    if (s->escuta >= 0)
        close(s->escuta);
    s->escuta = -1;
}
