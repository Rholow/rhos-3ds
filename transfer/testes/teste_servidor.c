// O servidor inteiro, com conexões de verdade e uma pasta temporária no lugar do microSD.
#include "conferir.h"
#include "servidor.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#define LOCAL "127.8.0.1" // só desta máquina e longe do 127.0.0.1, que outros usam

static uint64_t relogio = 1000; // só anda quando o teste manda
static char registro[65536];
static char raiz[64];
static Destinos destinos;
static Servidor s_principal, s_outros[SERVIDOR_PORTAS];
static Servidor *const s = &s_principal;
static char resposta[262144];

static uint64_t ver_relogio(void)
{
    return relogio;
}

static void anotar(const char *linha)
{
    strncat(registro, linha, sizeof registro - strlen(registro) - 2);
    strcat(registro, "\n");
}

// No teste, 127.7.x.x faz o papel de uma rede de fora. O resto de 127.x é a rede local.
static bool permitido(uint32_t ip)
{
    return (ntohl(ip) >> 16) != (127 << 8 | 7);
}

// Conecta saindo do IP dado.
static int conectar_de(const char *ip)
{
    struct sockaddr_in de = {.sin_family = AF_INET, .sin_addr.s_addr = inet_addr(ip)};
    struct sockaddr_in d = {.sin_family = AF_INET, .sin_port = htons(s->porta),
                            .sin_addr.s_addr = inet_addr(LOCAL)};
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    CONFERIR(bind(fd, (struct sockaddr *)&de, sizeof de) == 0);
    CONFERIR(connect(fd, (struct sockaddr *)&d, sizeof d) == 0);
    fcntl(fd, F_SETFL, O_NONBLOCK);
    return fd;
}

static int conectar(void)
{
    return conectar_de("127.0.0.1");
}

// Dá alguns passos até não haver mais nada para fazer.
static void passos(void)
{
    for (int i = 0; i < 20; i++)
        CONFERIR(servidor_passo(s, 2));
}

// Verdadeiro se o servidor fechou a conexão.
static bool fechada(int fd)
{
    char c;
    return recv(fd, &c, 1, 0) == 0;
}

// Manda tudo e lê até o fim, com o servidor andando no meio. Devolve o código HTTP, ou 0 sem resposta.
static int trocar(int fd, const char *dados, size_t n)
{
    size_t foi = 0, veio = 0;
    for (int parado = 0; parado < 100; parado++) {
        if (foi < n) {
            ssize_t k = send(fd, dados + foi, n - foi, 0);
            if (k > 0) {
                foi += k;
                parado = 0;
            }
        }
        CONFERIR(servidor_passo(s, 1));
        ssize_t k = recv(fd, resposta + veio, sizeof resposta - 1 - veio, 0);
        if (k > 0) {
            veio += k;
            parado = 0;
        } else if (k == 0) {
            break;
        }
    }
    resposta[veio] = '\0';
    close(fd);
    passos();
    const char *r = resposta;
    if (strncmp(r, "HTTP/1.1 100 Continue\r\n\r\n", 25) == 0)
        r += 25;
    return strncmp(r, "HTTP/1.1 ", 9) == 0 ? atoi(r + 9) : 0;
}

static int pedir(const char *pedido)
{
    return trocar(conectar(), pedido, strlen(pedido));
}

static bool tem(const char *texto)
{
    return strstr(resposta, texto) != NULL;
}

static bool existe(const char *caminho)
{
    char completo[512];
    struct stat info;
    snprintf(completo, sizeof completo, "%s%s", raiz, caminho);
    return stat(completo, &info) == 0;
}

static bool contem(const char *caminho, const char *esperado, size_t n)
{
    static char lido[PEDIDO_MAX];
    char completo[512];
    snprintf(completo, sizeof completo, "%s%s", raiz, caminho);
    FILE *f = fopen(completo, "rb");
    if (!f)
        return false;
    size_t t = fread(lido, 1, sizeof lido, f);
    fclose(f);
    return t == n && memcmp(lido, esperado, n) == 0;
}

static EnvioSituacao situacao(void)
{
    EnvioSituacao e;
    servidor_envio(s, &e);
    return e;
}

// Anda até o envio atual acabar: o que já estava nos buffers do sistema leva vários passos.
static void ate_acabar(void)
{
    for (int i = 0; i < 2000 && situacao().fase == ENVIO_RECEBENDO; i++)
        CONFERIR(servidor_passo(s, 2));
}

static void testar_paginas(void)
{
    CONFERIR(pedir("GET / HTTP/1.1\r\nHost: x\r\n\r\n") == 200);
    CONFERIR(tem("Content-Type: text/html; charset=utf-8\r\n"));
    const char *corpo = strstr(resposta, "\r\n\r\n") + 4;
    CONFERIR(strlen(corpo) == s->config.pagina_tamanho && strcmp(corpo, s->config.pagina) == 0);

    CONFERIR(pedir("GET /destinos HTTP/1.1\r\n\r\n") == 200 && tem("{\"nome\":\"Jogos e apps\",\"extensoes\":\".cia\""));
    CONFERIR(pedir("GET /nada HTTP/1.1\r\n\r\n") == 404 && pedir("POST / HTTP/1.1\r\n\r\n") == 405);
    CONFERIR(pedir("GET /enviar HTTP/1.1\r\n\r\n") == 405 && pedir("oi\r\n\r\n") == 400);

    CONFERIR(pedir("GET /pode?destino=Homebrew&tamanho=10 HTTP/1.1\r\n\r\n") == 200 && tem("\"livre\""));
    CONFERIR(pedir("GET /pode?pasta=/a/b&tamanho=4294967295 HTTP/1.1\r\n\r\n") == 200 && !tem("4 GB"));
    CONFERIR(pedir("GET /pode?pasta=/a&tamanho=4294967296 HTTP/1.1\r\n\r\n") == 200 && tem("\"recusado\"") && tem("4 GB"));
    CONFERIR(pedir("GET /pode?pasta=/../a&tamanho=1 HTTP/1.1\r\n\r\n") == 200 && tem("Pasta inválida"));
    CONFERIR(pedir("GET /pode?tamanho=1 HTTP/1.1\r\n\r\n") == 200 && tem("Pasta inválida"));
    CONFERIR(pedir("GET /pode?destino=sumiu HTTP/1.1\r\n\r\n") == 200 && tem("não existe mais"));

    static char enorme[HTTP_CABECALHO + 1];
    memset(enorme, 'a', HTTP_CABECALHO);
    CONFERIR(pedir(enorme) == 431);
}

static void testar_conexoes(void)
{
    // Uma conexão parada, como as que o celular abre de reserva, não segura as outras.
    int parada = conectar();
    passos();
    int fd = conectar();
    passos();
    CONFERIR(send(fd, "GET / HTTP/1.1\r\nHost: x\r\n\r", 26, 0) == 26);
    passos();
    CONFERIR(recv(fd, resposta, sizeof resposta, 0) < 0);
    CONFERIR(trocar(fd, "\n", 1) == 200);
    CONFERIR(servidor_conectado(s));

    // A conexão parada cai no prazo, e a tela volta a "Aguardando".
    relogio += 9999;
    passos();
    CONFERIR(!fechada(parada));
    relogio += 1;
    passos();
    CONFERIR(fechada(parada));
    close(parada);
    CONFERIR(servidor_conectado(s));
    relogio += 5000;
    CONFERIR(!servidor_conectado(s));

    // Com todas as vagas ocupadas, quem sobra espera e entra quando uma vaga abre.
    int cheios[SERVIDOR_CLIENTES];
    for (int i = 0; i < SERVIDOR_CLIENTES; i++)
        cheios[i] = conectar();
    passos();
    int ultimo = conectar();
    CONFERIR(send(ultimo, "GET / HTTP/1.0\r\n\r\n", 18, 0) == 18);
    passos();
    CONFERIR(recv(ultimo, resposta, sizeof resposta, 0) < 0);
    close(cheios[0]);
    passos();
    CONFERIR(recv(ultimo, resposta, sizeof resposta, 0) > 0);
    close(ultimo);
    for (int i = 1; i < SERVIDOR_CLIENTES; i++)
        close(cheios[i]);
    passos();
}

static int vezes(const char *texto)
{
    int n = 0;
    for (const char *p = registro; (p = strstr(p, texto)) != NULL; p++)
        n++;
    return n;
}

static void testar_rede_local(void)
{
    static const char PEDIDO[] = "GET / HTTP/1.1\r\n\r\n";
    // De fora: fecha sem responder nada, e insistir não enche o log.
    for (int i = 0; i < 3; i++)
        CONFERIR(trocar(conectar_de("127.7.0.1"), PEDIDO, sizeof PEDIDO - 1) == 0 && resposta[0] == '\0');
    CONFERIR(vezes("Conexão recusada: 127.7.0.1 não é da rede local") == 1);
    CONFERIR(trocar(conectar_de("127.7.0.2"), PEDIDO, sizeof PEDIDO - 1) == 0);
    CONFERIR(vezes("Conexão recusada: 127.7.0.2") == 1);
    relogio += 60000;
    CONFERIR(trocar(conectar_de("127.7.0.2"), PEDIDO, sizeof PEDIDO - 1) == 0);
    CONFERIR(vezes("Conexão recusada: 127.7.0.2") == 2);
    CONFERIR(trocar(conectar_de("127.6.0.1"), PEDIDO, sizeof PEDIDO - 1) == 200);

    // Como no app, sem a regra do teste: 127.x não é rede local.
    s->config.ambiente.permitido = NULL;
    CONFERIR(trocar(conectar(), PEDIDO, sizeof PEDIDO - 1) == 0);
    CONFERIR(vezes("Conexão recusada: 127.0.0.1") == 1);
    s->config.ambiente.permitido = permitido;
}

// Os nomes gravados têm aspas, que o FAT32 não aceita. O navegador manda cada uma como %22.
static void trocar_aspas(char *pedido, size_t n)
{
    for (size_t i = 0; i + 3 <= n; i++)
        if (memcmp(pedido + i, "%22", 3) == 0)
            memcpy(pedido + i, "___", 3);
}

static void testar_envios(void)
{
    static char pedido[PEDIDO_MAX];

    CONFERIR(situacao().fase == ENVIO_NENHUM);
    size_t n = ler_pedido_gravado("pequeno.http", pedido);
    CONFERIR(trocar(conectar(), pedido, n) == 200 && tem("\"ok\":true") && tem("Gravado em sdmc:/3ds/ola.3dsx"));
    CONFERIR(contem("3ds/ola.3dsx", "3DSX pequen", 11));
    CONFERIR(strstr(registro, "Recebido: ola.3dsx, 0,00 MB") != NULL);
    CONFERIR(situacao().fase == ENVIO_CONCLUIDO && situacao().gravados == 1 && situacao().faltam == 0);
    CONFERIR(pedir("GET /situacao HTTP/1.1\r\n\r\n") == 200 && tem("\"id\":\"a1\",\"recebendo\":false,\"ok\":true"));

    // Este diz que ainda faltam 2: a tela continua em "Recebendo" por uns segundos.
    n = ler_pedido_gravado("acentos.http", pedido);
    trocar_aspas(pedido, n);
    CONFERIR(trocar(conectar(), pedido, n) == 200);
    CONFERIR(contem("cia/Pokémon ação – ポケモン ___1___.cia", "conte\xFA" "do", 8));
    CONFERIR(situacao().fase == ENVIO_RECEBENDO && situacao().gravados == 1 && situacao().faltam == 2);

    // Mesma leva: a conta continua. A pasta é criada na hora.
    n = ler_pedido_gravado("varios.http", pedido);
    CONFERIR(trocar(conectar(), pedido, n) == 200);
    CONFERIR(contem("minha pasta/um.txt", "primeiro\r\n", 10) && contem("minha pasta/vazio.sav", "", 0));
    CONFERIR(contem("minha pasta/dois.bin", "\r\n--\r\n------WebKitFormBoundary\r\n\r\r\n", 35));
    CONFERIR(situacao().fase == ENVIO_CONCLUIDO && situacao().gravados == 4);
    relogio += 15000;
    CONFERIR(situacao().fase == ENVIO_NENHUM);

    // Direto na raiz. O curl espera o "100 Continue" antes de mandar o corpo.
    n = ler_pedido_gravado("curl.http", pedido);
    CONFERIR(trocar(conectar(), pedido, n) == 400 && tem("não aceita") && !existe("a "));
    trocar_aspas(pedido, n);
    size_t corpo = http_fim(pedido, n);
    int fd = conectar();
    CONFERIR(send(fd, pedido, corpo, 0) == (ssize_t)corpo);
    passos();
    CONFERIR(recv(fd, resposta, sizeof resposta, 0) == 25 && memcmp(resposta, "HTTP/1.1 100 Continue\r\n\r\n", 25) == 0);
    CONFERIR(trocar(fd, pedido + corpo, n - corpo) == 200);
    CONFERIR(contem("a ___b___ c.txt", "pelo curl\n", 10));

    // Arquivo grande.
    n = montar_pedido_grande(pedido, "");
    size_t dados = n - GRANDE_TAMANHO;
    static char esperado[GRANDE_TAMANHO];
    for (size_t i = 0; i < GRANDE_TAMANHO; i++)
        esperado[i] = GRANDE_BYTE(i);
    CONFERIR(trocar(conectar(), pedido, n) == 200);
    CONFERIR(contem("cia/jogo grande.cia", esperado, GRANDE_TAMANHO));
    CONFERIR(dados < 2048 && strstr(registro, "Recebido: jogo grande.cia, 5,00 MB") != NULL);

    // Repetido, sem dizer o que fazer: recusado, e o antigo continua lá.
    CONFERIR(trocar(conectar(), pedido, n) == 409 && tem("\"existe\":true") && tem("Já existe um arquivo"));
    CONFERIR(contem("cia/jogo grande.cia", esperado, GRANDE_TAMANHO));
    n = montar_pedido_grande(pedido, "&existe=substituir");

    // Conexão cortada em vários pontos: o arquivo antigo fica inteiro e não sobra pedaço.
    for (size_t corte = http_fim(pedido, n); corte < n; corte += n / 7) {
        fd = conectar();
        size_t foi = 0;
        while (foi < corte) {
            ssize_t k = send(fd, pedido + foi, corte - foi, 0);
            foi += k > 0 ? k : 0;
            CONFERIR(servidor_passo(s, 1));
        }
        if (corte > n / 7) {
            passos();
            CONFERIR(existe("cia/" GRAVADOR_PROVISORIO) && situacao().fase == ENVIO_RECEBENDO);
            CONFERIR(situacao().total == n - http_fim(pedido, n) && situacao().recebidos > 0);
        }
        close(fd);
        passos();
        ate_acabar();
        CONFERIR(!existe("cia/" GRAVADOR_PROVISORIO) && situacao().fase == ENVIO_FALHOU);
        CONFERIR(contem("cia/jogo grande.cia", esperado, GRANDE_TAMANHO));
    }
    CONFERIR(strstr(registro, "Envio de jogo grande.cia falhou: A conexão caiu") != NULL);
    CONFERIR(pedir("GET /situacao HTTP/1.1\r\n\r\n") == 200 && tem("\"id\":\"g1\",\"recebendo\":false,\"ok\":false"));

    // Conexão que para de mandar sem fechar.
    fd = conectar();
    CONFERIR(send(fd, pedido, 5000, 0) == 5000);
    passos();
    relogio += 29999;
    passos();
    CONFERIR(situacao().fase == ENVIO_RECEBENDO);
    relogio += 1;
    passos();
    CONFERIR(situacao().fase == ENVIO_FALHOU && fechada(fd) && !existe("cia/" GRAVADOR_PROVISORIO));
    close(fd);
}

static int enviar(const char *consulta, const char *cabecalhos, const char *corpo)
{
    char pedido[4096];
    size_t n = snprintf(pedido, sizeof pedido,
                        "POST /enviar?%s HTTP/1.1\r\nHost: a\r\nContent-Type: multipart/form-data; boundary=x\r\n"
                        "%sContent-Length: %zu\r\n\r\n%s", consulta, cabecalhos, strlen(corpo), corpo);
    return trocar(conectar(), pedido, n);
}

#define ARQUIVO(nome) "--x\r\nContent-Disposition: form-data; name=a; filename=\"" nome "\"\r\n\r\nabc\r\n--x--\r\n"

static void testar_recusas(void)
{
    CONFERIR(enviar("pasta=/r", "Origin: http://a\r\n", ARQUIVO("ok")) == 200 && contem("r/ok", "abc", 3));
    CONFERIR(enviar("pasta=/r", "Origin: http://outro.site\r\n", ARQUIVO("mau")) == 403 && !existe("r/mau"));
    CONFERIR(enviar("pasta=/r/../..", "", ARQUIVO("mau")) == 400 && tem("Pasta inválida"));
    static const char *ruins[] = {"%2e%2e%2f", "/../x", "a/../../x", "sdmc%3A/a/..", "nand:/", "a%00b", "a%3Fb", "..%5C..%5C"};
    for (size_t i = 0; i < sizeof ruins / sizeof *ruins; i++) {
        char consulta[128];
        snprintf(consulta, sizeof consulta, "pasta=%s", ruins[i]);
        CONFERIR(enviar(consulta, "", ARQUIVO("mau")) == 400 && tem("Pasta inválida"));
    }
    CONFERIR(enviar("pasta=/r", "", ARQUIVO("../../fora")) == 400 && tem("\\\"..\\\""));
    CONFERIR(enviar("pasta=/r", "", ARQUIVO("a..cia")) == 400 && enviar("pasta=/r", "", ARQUIVO("sub/a")) == 400);
    CONFERIR(enviar("pasta=/r", "", ARQUIVO("a:b?")) == 400 && tem("não aceita"));
    // Avisa antes de o arquivo sair do celular, e nos dois lados.
    CONFERIR(pedir("GET /pode?pasta=/r&nome=..%2Fa&tamanho=1 HTTP/1.1\r\n\r\n") == 200 && tem("\"recusado\""));
    CONFERIR(situacao().fase == ENVIO_FALHOU && strstr(situacao().erro, "não é aceito") != NULL);
    // O nome do endereço está certo, mas o do arquivo não.
    CONFERIR(enviar("pasta=/r&nome=bom", "", ARQUIVO("../mau")) == 400 && !existe("r/bom") && !existe("mau"));
    CONFERIR(!existe("fora") && !existe("../fora") && !existe("r/fora") && !existe("r/" GRAVADOR_PROVISORIO));
    CONFERIR(enviar("pasta=/r&tamanho=4294967296", "", ARQUIVO("mau")) == 413 && tem("4 GB"));
    CONFERIR(enviar("pasta=/", "", ARQUIVO("r")) == 400 && tem("Já existe uma pasta"));
    CONFERIR(enviar("pasta=/r/ok", "", ARQUIVO("mau")) == 500 && tem("microSD não aceitou"));
    CONFERIR(enviar("pasta=/r", "", ARQUIVO(" . ")) == 400 && tem("sem nome"));
    CONFERIR(enviar("pasta=/r", "", "--x--") == 400 && tem("sem nenhum arquivo"));
    CONFERIR(enviar("pasta=/r", "", "--xruim") == 400 && tem("malformado"));
    CONFERIR(enviar("pasta=/r", "", "--x\r\nContent-Disposition: form-data; filename=\"pela metade\"\r\n\r\nabc") == 400);
    CONFERIR(tem("antes do fim") && !existe("r/pela metade") && !existe("r/" GRAVADOR_PROVISORIO));
    CONFERIR(situacao().fase == ENVIO_FALHOU && strstr(situacao().erro, "antes do fim") != NULL);

    CONFERIR(pedir("POST /enviar?pasta=/ HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n") == 411);
    CONFERIR(pedir("POST /enviar?pasta=/ HTTP/1.1\r\nContent-Length: 3\r\n\r\nabc") == 400);
    // Maior que 4 GB, sem o parâmetro: recusado pelo Content-Length, sem esperar o corpo.
    CONFERIR(pedir("POST /enviar?pasta=/ HTTP/1.1\r\nContent-Type: multipart/form-data; boundary=x\r\n"
                   "Content-Length: 5000000000\r\n\r\n") == 413);

    // O limite também vale para o que chega de fato, sem confiar no que foi declarado.
    static Gravador g;
    gravador_iniciar(&g, ver_relogio);
    CONFERIR(gravador_abrir(&g, raiz, "r/", "limite"));
    g.gravados = GRAVADOR_LIMITE - 3;
    CONFERIR(gravador_dados(&g, (const uint8_t *)"abc", 3));
    CONFERIR(!gravador_dados(&g, (const uint8_t *)"d", 1) && errno == EFBIG);
    gravador_cancelar(&g);
    CONFERIR(!existe("r/limite") && !existe("r/" GRAVADOR_PROVISORIO));
}

static void testar_repetidos(void)
{
    relogio += 60000;
    CONFERIR(enviar("pasta=/rep", "", ARQUIVO("a.b.cia")) == 200);
    CONFERIR(situacao().gravados == 1);

    // A página pergunta. Ainda não é uma falha: o 3DS não mostra nada.
    CONFERIR(pedir("GET /pode?pasta=/rep&nome=a.b.cia&tamanho=3 HTTP/1.1\r\n\r\n") == 200);
    CONFERIR(tem("\"situacao\":\"existe\"") && tem("\"novo\":\"a.b (2).cia\""));
    CONFERIR(situacao().fase == ENVIO_CONCLUIDO && situacao().falhas == 0);
    CONFERIR(pedir("GET /pode?pasta=/rep&nome=a.b.cia&tamanho=3&existe=substituir HTTP/1.1\r\n\r\n") == 200 && tem("\"livre\""));
    CONFERIR(pedir("GET /pode?pasta=/rep&nome=a.b.cia&tamanho=3&existe=renomear HTTP/1.1\r\n\r\n") == 200 && tem("\"livre\""));
    CONFERIR(pedir("GET /pode?pasta=/rep&nome=outro.cia&tamanho=3 HTTP/1.1\r\n\r\n") == 200 && tem("\"livre\""));

#define OUTRO(nome) "--x\r\nContent-Disposition: form-data; name=a; filename=\"" nome "\"\r\n\r\nnovo\r\n--x--\r\n"
    // Sem resposta, com e sem o nome no endereço, e com uma resposta que não existe.
    CONFERIR(enviar("pasta=/rep", "", OUTRO("a.b.cia")) == 409 && tem("\"existe\":true"));
    CONFERIR(enviar("pasta=/rep&nome=a.b.cia&id=r1", "", OUTRO("a.b.cia")) == 409);
    CONFERIR(enviar("pasta=/rep&existe=sim", "", OUTRO("a.b.cia")) == 409);
    CONFERIR(contem("rep/a.b.cia", "abc", 3) && !existe("rep/" GRAVADOR_PROVISORIO));
    // Se a resposta se perder, a página descobre por aqui.
    CONFERIR(enviar("pasta=/rep&nome=a.b.cia&id=r1", "", OUTRO("a.b.cia")) == 409);
    CONFERIR(pedir("GET /situacao HTTP/1.1\r\n\r\n") == 200 && tem("\"id\":\"r1\"") && tem("\"existe\":true"));

    CONFERIR(enviar("pasta=/rep&existe=renomear", "", OUTRO("a.b.cia")) == 200 && tem("Gravado em sdmc:/rep/a.b (2).cia"));
    CONFERIR(enviar("pasta=/rep&existe=renomear", "", OUTRO("a.b.cia")) == 200 && tem("a.b (3).cia"));
    CONFERIR(contem("rep/a.b.cia", "abc", 3) && contem("rep/a.b (2).cia", "novo", 4) && contem("rep/a.b (3).cia", "novo", 4));
    CONFERIR(enviar("pasta=/rep&existe=renomear", "", OUTRO("livre")) == 200 && existe("rep/livre"));
    CONFERIR(enviar("pasta=/rep&existe=renomear", "", OUTRO("livre")) == 200 && existe("rep/livre (2)"));
    CONFERIR(enviar("pasta=/rep&existe=substituir", "", OUTRO("a.b.cia")) == 200 && contem("rep/a.b.cia", "novo", 4));

    // Uma pasta nunca é substituída.
    CONFERIR(enviar("pasta=/&existe=substituir", "", OUTRO("rep")) == 400 && tem("Já existe uma pasta") && existe("rep/livre"));
    CONFERIR(enviar("pasta=/&existe=renomear", "", OUTRO("rep")) == 200 && contem("rep (2)", "novo", 4));

    // Nome no limite: corta o meio, e a extensão fica.
    char comprido[CAMINHO_NOME], livre[CAMINHO_NOME];
    memset(comprido, 'n', sizeof comprido);
    memcpy(comprido, "ação", 6);
    strcpy(comprido + sizeof comprido - 5, ".cia");
    CONFERIR(recepcao_nome_livre(&s->config.ambiente, "", comprido, livre));
    CONFERIR(strlen(livre) == CAMINHO_NOME - 1 && strcmp(livre + strlen(livre) - 8, " (2).cia") == 0);

    // O arquivo apareceu durante o envio: também não é substituído.
    static Recepcao r;
    recepcao_iniciar(&r, &s->config.ambiente);
    CONFERIR(recepcao_abrir(&r, "rep/", "corrida", 3, EXISTE_RECUSAR));
    CONFERIR(enviar("pasta=/rep2", "", ARQUIVO("x")) == 200);
    CONFERIR(recepcao_dados(&r, (const uint8_t *)"xyz", 3));
    char de[128], para[128];
    snprintf(de, sizeof de, "%srep2/x", raiz);
    snprintf(para, sizeof para, "%srep/corrida", raiz);
    CONFERIR(rename(de, para) == 0);
    CONFERIR(!recepcao_concluir(&r) && r.recusa.tipo == RECUSA_EXISTE && !recepcao_aberta(&r));
    CONFERIR(contem("rep/corrida", "abc", 3) && !existe("rep/" GRAVADOR_PROVISORIO));
}

// O microSD do teste tem o tamanho que o teste quiser.
static uint64_t livre;

static bool espaco_do_teste(const char *onde, uint64_t *bytes)
{
    CONFERIR(strcmp(onde, raiz) == 0);
    *bytes = livre;
    return true;
}

static void testar_espaco(void)
{
    static char grande[PEDIDO_MAX];
    size_t n = montar_pedido_grande(grande, "&existe=substituir");
    s->config.ambiente.espaco_livre = espaco_do_teste;
    relogio += 60000;
    CONFERIR(situacao().fase == ENVIO_NENHUM);

    // Cabe na conta exata. Um byte a mais, não, e o 3DS avisa também.
    livre = 32768;
    CONFERIR(pedir("GET /pode?pasta=/e&nome=a.cia&tamanho=32768 HTTP/1.1\r\n\r\n") == 200 && tem("\"livre\""));
    CONFERIR(situacao().fase == ENVIO_NENHUM);
    CONFERIR(pedir("GET /pode?pasta=/e&nome=a.cia&tamanho=536870912 HTTP/1.1\r\n\r\n") == 200 && tem("\"recusado\""));
    CONFERIR(tem("Não cabe no microSD: precisa de 512,00 MB e há 0,03 MB livres"));
    CONFERIR(situacao().fase == ENVIO_FALHOU && situacao().falhas == 1 && strcmp(situacao().nome, "a.cia") == 0);
    CONFERIR(strstr(situacao().erro, "Não cabe no microSD") != NULL);
    CONFERIR(strstr(registro, "Envio de a.cia falhou: Não cabe no microSD") != NULL);

    // Numa fila, o que não cabe conta como falha e os outros seguem.
    CONFERIR(pedir("GET /pode?pasta=/e&nome=b.cia&tamanho=32769&faltam=1 HTTP/1.1\r\n\r\n") == 200 && tem("\"recusado\""));
    CONFERIR(situacao().fase == ENVIO_RECEBENDO && situacao().faltam == 1);
    CONFERIR(enviar("pasta=/e&nome=ok&tamanho=3", "", ARQUIVO("ok")) == 200 && contem("e/ok", "abc", 3));
    CONFERIR(situacao().fase == ENVIO_FALHOU && situacao().falhas == 1 && situacao().gravados == 1);

    // Quem manda sem perguntar é recusado antes de o arquivo começar.
    size_t corpo = http_fim(grande, n);
    int fd = conectar();
    CONFERIR(send(fd, grande, corpo, 0) == (ssize_t)corpo);
    CONFERIR(trocar(fd, "", 0) == 507 && tem("Não cabe no microSD") && !existe("cia/" GRAVADOR_PROVISORIO));
    CONFERIR(situacao().fase == ENVIO_FALHOU);

    // Mentiu no tamanho: para antes de encher o cartão, sem deixar pedaço.
    livre = 2;
    CONFERIR(enviar("pasta=/e&tamanho=1", "", ARQUIVO("mentira")) == 507 && tem("ficou cheio"));
    CONFERIR(!existe("e/mentira") && !existe("e/" GRAVADOR_PROVISORIO));

    // O cartão enche no meio da gravação, com o erro que o sistema dá.
    livre = 1 << 30;
    static Recepcao r;
    static uint8_t bloco[GRAVADOR_BLOCO];
    recepcao_iniciar(&r, &s->config.ambiente);
    CONFERIR(recepcao_abrir(&r, "e/", "cheio", 0, EXISTE_RECUSAR));
    int cheio = open("/dev/full", O_WRONLY);
    CONFERIR(dup2(cheio, r.gravador.fd) >= 0);
    close(cheio);
    CONFERIR(!recepcao_dados(&r, bloco, sizeof bloco) && r.recusa.tipo == RECUSA_CHEIO);
    CONFERIR(strcmp(r.recusa.texto, "O microSD ficou cheio") == 0);
    recepcao_cancelar(&r);
    CONFERIR(!recepcao_aberta(&r) && !existe("e/cheio") && !existe("e/" GRAVADOR_PROVISORIO));

    // Vazio cabe até no cartão cheio.
    livre = 0;
    CONFERIR(pedir("GET /pode?pasta=/e&nome=v&tamanho=0 HTTP/1.1\r\n\r\n") == 200 && tem("\"livre\""));
    s->config.ambiente.espaco_livre = NULL;
}

// Começa um envio grande e deixa no meio.
static int comecar(const char *grande)
{
    int fd = conectar();
    CONFERIR(send(fd, grande, 5000, 0) == 5000);
    passos();
    CONFERIR(situacao().fase == ENVIO_RECEBENDO && existe("cia/" GRAVADOR_PROVISORIO));
    return fd;
}

static void testar_cancelar(void)
{
    static char grande[PEDIDO_MAX];
    size_t n = montar_pedido_grande(grande, "&existe=substituir");
    char *faltam = strstr(grande, "faltam=0");
    faltam[7] = '3'; // com mais três na fila da página
    relogio += 60000;

    // Sem envio nenhum, não faz nada.
    servidor_cancelar(s, "Cancelado no 3DS");
    CONFERIR(situacao().fase == ENVIO_NENHUM);

    // Botão B: a página recebe o motivo, e o que ela ainda mandar é jogado fora.
    int fd = comecar(grande);
    CONFERIR(situacao().faltam == 3);
    servidor_cancelar(s, "Cancelado no 3DS");
    CONFERIR(!existe("cia/" GRAVADOR_PROVISORIO) && existe("cia/jogo grande.cia"));
    CONFERIR(situacao().fase == ENVIO_FALHOU && situacao().cancelado && situacao().faltam == 0);
    CONFERIR(strcmp(situacao().erro, "Cancelado no 3DS") == 0);
    CONFERIR(trocar(fd, grande + 5000, n - 5000) == 503 && tem("\"cancelado\":true") && tem("Cancelado no 3DS"));
    CONFERIR(strstr(registro, "Envio de jogo grande.cia falhou: Cancelado no 3DS") != NULL);
    CONFERIR(!existe("cia/" GRAVADOR_PROVISORIO));

    // Botão da página: só vale para o envio com o mesmo id, e só vindo da própria página.
    fd = comecar(grande);
    CONFERIR(pedir("GET /cancelar?id=g1 HTTP/1.1\r\n\r\n") == 405);
    CONFERIR(pedir("POST /cancelar?id=outro HTTP/1.1\r\n\r\n") == 200 && pedir("POST /cancelar?id= HTTP/1.1\r\n\r\n") == 200);
    CONFERIR(pedir("POST /cancelar?id=g1 HTTP/1.1\r\nHost: a\r\nOrigin: http://b\r\n\r\n") == 403);
    CONFERIR(situacao().fase == ENVIO_RECEBENDO && existe("cia/" GRAVADOR_PROVISORIO));
    CONFERIR(pedir("POST /cancelar?id=g1 HTTP/1.1\r\nHost: a\r\nOrigin: http://a\r\n\r\n") == 200);
    CONFERIR(situacao().fase == ENVIO_FALHOU && situacao().cancelado && !existe("cia/" GRAVADOR_PROVISORIO));
    CONFERIR(strcmp(situacao().erro, "Cancelado na página") == 0);
    CONFERIR(pedir("GET /situacao HTTP/1.1\r\n\r\n") == 200 && tem("\"cancelado\":true"));
    close(fd);
    passos();

    // O seguinte começa do zero, e a queda não conta como cancelamento.
    fd = comecar(grande);
    CONFERIR(situacao().falhas == 0 && !situacao().cancelado);
    close(fd);
    ate_acabar();
    passos();
    CONFERIR(situacao().fase == ENVIO_FALHOU && !situacao().cancelado && !existe("cia/" GRAVADOR_PROVISORIO));

    // Cancelar um deixa entrar quem esperava na fila.
    fd = comecar(grande);
    int outro = conectar();
    static const char PEQUENO[] = "POST /enviar?pasta=/fim HTTP/1.1\r\nContent-Type: multipart/form-data; boundary=x\r\n"
                                  "Content-Length: 70\r\n\r\n--x\r\nContent-Disposition: form-data; filename=\"ok\"\r\n\r\nabc\r\n--x--\r\n     ";
    CONFERIR(send(outro, PEQUENO, sizeof PEQUENO - 1, 0) == sizeof PEQUENO - 1);
    passos();
    servidor_cancelar(s, "Cancelado no 3DS");
    passos();
    CONFERIR(contem("fim/ok", "abc", 3));
    close(fd);
    close(outro);
    passos();
}

static void testar_fila(void)
{
    static char grande[PEDIDO_MAX];
    size_t n = montar_pedido_grande(grande, "&existe=substituir");
    relogio += 60000;

    // O primeiro fica no meio. Os seguintes esperam, e a página continua respondendo.
    int primeiro = conectar();
    CONFERIR(send(primeiro, grande, 5000, 0) == 5000);
    passos();
    int fila[SERVIDOR_FILA];
    for (int i = 0; i < SERVIDOR_FILA; i++) {
        char pedido[512], corpo[256];
        int c = snprintf(corpo, sizeof corpo, "--x\r\nContent-Disposition: form-data; filename=\"f%d\"\r\n\r\n%d\r\n--x--", i, i);
        int t = snprintf(pedido, sizeof pedido, "POST /enviar?pasta=/fila&faltam=%d HTTP/1.1\r\nContent-Type: multipart/form-data;"
                         " boundary=x\r\nContent-Length: %d\r\n\r\n%s", i == 0 ? 2 : 0, c, corpo);
        fila[i] = conectar();
        CONFERIR(send(fila[i], pedido, t, 0) == t);
        passos();
    }
    CONFERIR(situacao().fase == ENVIO_RECEBENDO && situacao().faltam == SERVIDOR_FILA + 2);
    CONFERIR(!existe("fila/f0"));
    CONFERIR(enviar("pasta=/fila", "", ARQUIVO("demais")) == 503);
    CONFERIR(pedir("GET / HTTP/1.1\r\n\r\n") == 200);
    CONFERIR(pedir("GET /pode?pasta=/a&tamanho=1 HTTP/1.1\r\n\r\n") == 200 && tem("\"ocupado\""));

    // Quem espera não cai por tempo. Quem desiste sai da fila sem atrapalhar.
    relogio += 25000;
    passos();
    struct linger corta = {.l_onoff = 1};
    setsockopt(fila[1], SOL_SOCKET, SO_LINGER, &corta, sizeof corta);
    close(fila[1]);
    CONFERIR(trocar(primeiro, grande + 5000, n - 5000) == 200);
    passos();
    CONFERIR(contem("fila/f0", "0", 1) && !existe("fila/f1") && contem("fila/f2", "2", 1) && contem("fila/f3", "3", 1));
    for (int i = 0; i < SERVIDOR_FILA; i++)
        if (i != 1)
            close(fila[i]);
    passos();

    // Fechar o servidor no meio de um envio não deixa pedaço no microSD.
    primeiro = conectar();
    CONFERIR(send(primeiro, grande, 5000, 0) == 5000);
    passos();
    CONFERIR(existe("cia/" GRAVADOR_PROVISORIO));
    servidor_fechar(s, "O Wi-Fi do 3DS caiu");
    CONFERIR(!existe("cia/" GRAVADOR_PROVISORIO) && situacao().fase == ENVIO_FALHOU && !situacao().cancelado);
    CONFERIR(strcmp(situacao().erro, "O Wi-Fi do 3DS caiu") == 0 && strcmp(situacao().nome, "jogo grande.cia") == 0);
    CONFERIR(strstr(registro, "Envio de jogo grande.cia falhou: O Wi-Fi do 3DS caiu") != NULL);
    close(primeiro);

    // Reaberto em seguida, volta na mesma porta.
    int porta = s->porta;
    ServidorConfig config = s->config;
    CONFERIR(servidor_abrir(s, &config, inet_addr(LOCAL)) && s->porta == porta);
    CONFERIR(pedir("GET / HTTP/1.1\r\n\r\n") == 200);
    servidor_fechar(s, "");
}

void testar_servidor(void)
{
    strcpy(raiz, "/tmp/3ds-transfer-XXXXXX");
    CONFERIR(mkdtemp(raiz) != NULL);
    strcat(raiz, "/");
    char ini[128], apagar[128];
    snprintf(ini, sizeof ini, "%sdestinos.ini", raiz);
    destinos_carregar(&destinos, ini);

    // Maior que os buffers do sistema, para a resposta sair em mais de um pedaço.
    static char pagina[200001];
    memset(pagina, 'p', sizeof pagina - 1);
    ServidorConfig config = {pagina, sizeof pagina - 1, &destinos, {raiz, ver_relogio, anotar, permitido, NULL}};
    uint32_t ip = inet_addr(LOCAL);

    // Cada servidor aberto ocupa uma porta e o seguinte passa para a próxima.
    // Algum outro programa da máquina de teste pode já ter uma delas: pular também é o certo.
    CONFERIR(servidor_abrir(s, &config, ip));
    int abertos = 0, ultima = s->porta;
    while (abertos < SERVIDOR_PORTAS && servidor_abrir(&s_outros[abertos], &config, ip)) {
        CONFERIR(s_outros[abertos].porta > ultima);
        ultima = s_outros[abertos++].porta;
    }
    CONFERIR(abertos >= 1 && abertos < SERVIDOR_PORTAS && ultima <= 8089 && errno == EADDRINUSE);
    while (abertos > 0)
        servidor_fechar(&s_outros[--abertos], "");
    CONFERIR(servidor_passo(s, 0) && !servidor_conectado(s));

    testar_paginas();
    testar_conexoes();
    testar_rede_local();
    testar_envios();
    testar_recusas();
    testar_repetidos();
    testar_espaco();
    testar_cancelar();
    testar_fila();

    snprintf(apagar, sizeof apagar, "rm -rf '%s'", raiz);
    CONFERIR(system(apagar) == 0);
}
