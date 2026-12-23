// O FTP inteiro, com conexões de verdade e uma pasta temporária no lugar do microSD.
#define _GNU_SOURCE // strcasestr
#include "config.h"
#include "conferir.h"
#include "servidor.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static uint64_t relogio = 1000000; // só anda quando o teste manda
static uint64_t livre;             // espaço no microSD do teste
static char registro[65536];
static char raiz[64];
static Destinos destinos;
static Servidor servidor;
static Servidor *const s = &servidor;
static char resposta[8192]; // a última do FTP
static char dados[65536];   // os últimos baixados

static uint64_t ver_relogio(void)
{
    return relogio;
}

static void anotar(const char *linha)
{
    strncat(registro, linha, sizeof registro - strlen(registro) - 2);
    strcat(registro, "\n");
}

// 127.7.x.x faz o papel de uma rede de fora.
static bool permitido(uint32_t ip)
{
    return (ntohl(ip) >> 16) != (127 << 8 | 7);
}

static bool espaco(const char *onde, uint64_t *bytes)
{
    (void)onde;
    *bytes = livre;
    return true;
}

static void passos(int n)
{
    for (int i = 0; i < n; i++)
        CONFERIR(servidor_passo(s, 1));
}

static int conectar(const char *de, int porta)
{
    struct sockaddr_in meu = {.sin_family = AF_INET, .sin_addr.s_addr = inet_addr(de)};
    struct sockaddr_in dele = {.sin_family = AF_INET, .sin_port = htons(porta), .sin_addr.s_addr = inet_addr(ip_do_teste)};
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    CONFERIR(bind(fd, (struct sockaddr *)&meu, sizeof meu) == 0);
    if (connect(fd, (struct sockaddr *)&dele, sizeof dele) != 0) {
        close(fd);
        return -1;
    }
    fcntl(fd, F_SETFL, O_NONBLOCK);
    return fd;
}

// Lê uma resposta inteira, com as várias linhas se for o caso. Devolve o código, ou 0 se a conexão fechou ou nada veio.
static int ler(int fd)
{
    size_t n = 0;
    resposta[0] = '\0';
    for (int parado = 0; parado < 60; parado++) {
        passos(1);
        ssize_t k = recv(fd, resposta + n, 1, 0);
        while (k == 1) {
            parado = 0;
            resposta[++n] = '\0';
            if (resposta[n - 1] == '\n') {
                const char *linha = resposta + n - 1;
                while (linha > resposta && linha[-1] != '\n')
                    linha--;
                if (linha[0] >= '1' && linha[0] <= '5' && linha[3] == ' ')
                    return atoi(linha);
            }
            k = recv(fd, resposta + n, 1, 0);
        }
        if (k == 0)
            return 0;
    }
    return 0;
}

static int mandar(int fd, const char *linha)
{
    char texto[4096];
    int n = snprintf(texto, sizeof texto, "%s\r\n", linha);
    CONFERIR(send(fd, texto, n, 0) == n);
    return ler(fd);
}

static bool tem(const char *texto)
{
    return strstr(resposta, texto) != NULL;
}

static int entrar(void)
{
    int fd = conectar("127.0.0.1", FTP_PORTA);
    CONFERIR(fd >= 0 && ler(fd) == 220);
    CONFERIR(mandar(fd, "USER a") == 331 && mandar(fd, "PASS b") == 230);
    return fd;
}

static int porta_passiva(int fd)
{
    int a, b, c, d, alto, baixo;
    CONFERIR(mandar(fd, "PASV") == 227);
    if (sscanf(resposta, "227 Modo passivo (%d,%d,%d,%d,%d,%d)", &a, &b, &c, &d, &alto, &baixo) != 6) {
        CONFERIR(!"PASV sem endereço");
        return 0;
    }
    char ip[64];
    snprintf(ip, sizeof ip, "%d.%d.%d.%d", a, b, c, d);
    CONFERIR(strcmp(ip, ip_do_teste) == 0);
    int porta = alto << 8 | baixo;
    CONFERIR(porta >= FTP_PASSIVA && porta < FTP_PASSIVA + FTP_PASSIVAS);
    return porta;
}

static int passiva(int fd)
{
    int d = conectar("127.0.0.1", porta_passiva(fd));
    CONFERIR(d >= 0);
    return d;
}

// Manda um comando que devolve dados. Eles ficam em dados[].
static int baixar(int fd, const char *comando)
{
    int d = passiva(fd);
    size_t n = 0;
    int codigo = mandar(fd, comando);
    if (codigo != 150) {
        close(d);
        return codigo;
    }
    for (int parado = 0; parado < 100; parado++) {
        passos(1);
        ssize_t k = recv(d, dados + n, sizeof dados - 1 - n, 0);
        if (k == 0)
            break;
        if (k > 0)
            n += k, parado = 0;
    }
    dados[n] = '\0';
    close(d);
    return ler(fd);
}

static void mandar_tudo(int d, const char *conteudo, size_t n)
{
    for (size_t foi = 0; foi < n;) {
        ssize_t k = send(d, conteudo + foi, n - foi, 0);
        foi += k > 0 ? k : 0;
        passos(1);
    }
}

static int enviar(int fd, const char *comando, const char *conteudo, size_t n)
{
    int d = passiva(fd);
    int codigo = mandar(fd, comando);
    if (codigo != 150) {
        close(d);
        return codigo;
    }
    mandar_tudo(d, conteudo, n);
    close(d);
    passos(30); // o fim do arquivo ainda pode estar nos buffers do sistema
    relogio += 50; // o servidor confirma que o programa não desistiu
    return ler(fd);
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
    static char lido[2 * 1024 * 1024];
    char completo[512];
    snprintf(completo, sizeof completo, "%s%s", raiz, caminho);
    FILE *f = fopen(completo, "rb");
    if (!f)
        return false;
    size_t t = fread(lido, 1, sizeof lido, f);
    fclose(f);
    return t == n && memcmp(lido, esperado, n) == 0;
}

static bool sem_pedacos(void)
{
    char comando[256];
    snprintf(comando, sizeof comando, "test -z \"$(find '%s' -name '*.parte')\"", raiz);
    return system(comando) == 0;
}

static EnvioSituacao situacao(void)
{
    EnvioSituacao e;
    servidor_envio(s, &e);
    return e;
}

static void testar_navegar(int fd)
{
    CONFERIR(mandar(fd, "SYST") == 215 && mandar(fd, "NOOP") == 200 && mandar(fd, "TYPE I") == 200);
    CONFERIR(mandar(fd, "FEAT") == 211 && tem(" UTF8\r\n") && mandar(fd, "OPTS UTF8 ON") == 200);
    CONFERIR(mandar(fd, "AUTH TLS") == 502 && mandar(fd, "PORT 127,0,0,1,9,9") == 502 && mandar(fd, "EPRT |1|1.2.3.4|5|") == 502);
    CONFERIR(mandar(fd, "TYPE") == 501 && mandar(fd, "TYPE X") == 504 && mandar(fd, "MODE S") == 200 && mandar(fd, "stru f") == 200);
    CONFERIR(mandar(fd, "PWD") == 257 && tem("257 \"/\"\r\n"));
    CONFERIR(mandar(fd, "LIST") == 425 && mandar(fd, "STOR x") == 425 && !existe("x"));

    CONFERIR(mandar(fd, "MKD /cia") == 257 && tem("\"/cia\"") && existe("cia"));
    CONFERIR(mandar(fd, "MKD cia/ção") == 257 && tem("\"/cia/ção\"") && existe("cia/ção"));
    CONFERIR(mandar(fd, "MKD cia") == 550 && mandar(fd, "MKD nada/x") == 550);
    CONFERIR(mandar(fd, "CWD cia") == 250 && mandar(fd, "CWD ção") == 250 && mandar(fd, "PWD") == 257 && tem("\"/cia/ção\""));
    CONFERIR(mandar(fd, "CWD ..") == 250 && tem("\"/cia\"") && mandar(fd, "CDUP") == 250 && tem("\"/\""));
    CONFERIR(mandar(fd, "CDUP") == 250 && tem("\"/\"")); // da raiz não passa
    CONFERIR(mandar(fd, "CWD sdmc:/cia/") == 250 && tem("\"/cia\"") && mandar(fd, "CWD /") == 250);
    CONFERIR(mandar(fd, "CWD nada") == 550 && mandar(fd, "PWD") == 257 && tem("\"/\""));

    CONFERIR(enviar(fd, "STOR cia/Ação ポ.cia", "abc", 3) == 226 && contem("cia/Ação ポ.cia", "abc", 3));
    CONFERIR(mandar(fd, "SIZE /cia/Ação ポ.cia") == 213 && tem("213 3\r\n") && mandar(fd, "SIZE cia") == 550);
    CONFERIR(baixar(fd, "LIST") == 226 && strstr(dados, "drwxrwxrwx 1 3ds 3ds 0 ") && strstr(dados, " cia\r\n"));
    CONFERIR(baixar(fd, "LIST -la cia") == 226 && strstr(dados, "-rw-rw-rw- 1 3ds 3ds 3 ") && strstr(dados, " Ação ポ.cia\r\n"));
    CONFERIR(baixar(fd, "MLSD cia") == 226 && strstr(dados, "type=file;size=3;modify=2") && strstr(dados, "; Ação ポ.cia\r\n"));
    CONFERIR(strstr(dados, "type=dir;size=0;") != NULL);
    CONFERIR(baixar(fd, "NLST cia/ção") == 226 && dados[0] == '\0' && baixar(fd, "LIST nada") == 550);
    CONFERIR(baixar(fd, "RETR cia/Ação ポ.cia") == 226 && strcmp(dados, "abc") == 0);
    CONFERIR(mandar(fd, "REST 1") == 350 && baixar(fd, "RETR cia/Ação ポ.cia") == 226 && strcmp(dados, "bc") == 0);
    CONFERIR(baixar(fd, "RETR nada") == 550 && baixar(fd, "RETR cia") == 550);

    // EPSV, como o curl usa.
    int porta;
    CONFERIR(mandar(fd, "EPSV") == 229 && sscanf(strchr(resposta, '('), "(|||%d|)", &porta) == 1);
    int d = conectar("127.0.0.1", porta);
    CONFERIR(d >= 0 && mandar(fd, "NLST") == 150 && ler(fd) == 226 && recv(d, dados, 5, 0) == 5 && memcmp(dados, "cia\r\n", 5) == 0);
    close(d);
    CONFERIR(mandar(fd, "EPSV 2") == 522);

    // Pasta com mais itens do que cabe numa vez.
    CONFERIR(mandar(fd, "MKD muitos") == 257);
    for (int i = 0; i < 100; i++) {
        char nome[128];
        snprintf(nome, sizeof nome, "%smuitos/arquivo %d", raiz, i);
        close(open(nome, O_WRONLY | O_CREAT, 0666));
    }
    CONFERIR(baixar(fd, "LIST muitos") == 226);
    int linhas = 0;
    for (const char *p = dados; (p = strchr(p, '\n')) != NULL; p++)
        linhas++;
    CONFERIR(linhas == 100);
}

static void testar_gravar(int fd)
{
    // Grande, com o bloco do microSD no meio.
    static char grande[1000003];
    for (size_t i = 0; i < sizeof grande; i++)
        grande[i] = i * 7 + (i >> 8);
    CONFERIR(enviar(fd, "STOR grande.bin", grande, sizeof grande) == 226 && contem("grande.bin", grande, sizeof grande));
    CONFERIR(strstr(registro, "Recebido: grande.bin, 0,95 MB") != NULL);
    CONFERIR(enviar(fd, "STOR vazio", "", 0) == 226 && contem("vazio", "", 0));
    // A tela não pisca entre um arquivo e outro, e depois mostra o total.
    CONFERIR(situacao().fase == ENVIO_RECEBENDO);
    relogio += 1000;
    CONFERIR(situacao().fase == ENVIO_CONCLUIDO && situacao().gravados == 3 && strcmp(situacao().nome, "vazio") == 0);

    // Repetido: não substitui nem ao renomear.
    CONFERIR(enviar(fd, "STOR grande.bin", "abc", 3) == 553 && tem("Já existe um arquivo") && tem("Apague ou renomeie"));
    CONFERIR(contem("grande.bin", grande, sizeof grande) && situacao().fase == ENVIO_FALHOU && situacao().falhas == 1);
    CONFERIR(mandar(fd, "RNFR vazio") == 350 && mandar(fd, "RNTO grande.bin") == 553 && existe("vazio"));
    CONFERIR(mandar(fd, "RNTO outro") == 503);
    CONFERIR(mandar(fd, "RNFR vazio") == 350 && mandar(fd, "RNTO cia/novo nome") == 250 && existe("cia/novo nome") && !existe("vazio"));
    CONFERIR(mandar(fd, "RNFR vazio") == 550);
    CONFERIR(mandar(fd, "DELE cia/novo nome") == 250 && !existe("cia/novo nome") && mandar(fd, "DELE cia") == 550);
    CONFERIR(mandar(fd, "RMD cia") == 550 && mandar(fd, "MKD v") == 257 && mandar(fd, "RMD v/") == 250 && !existe("v"));
    CONFERIR(enviar(fd, "STOR cia", "abc", 3) == 553 && tem("Já existe uma pasta"));
    CONFERIR(mandar(fd, "APPE grande.bin") == 502 && mandar(fd, "REST 5") == 350 && enviar(fd, "STOR continua", "a", 1) == 554);

    // Fora do microSD e nomes ruins.
    static const char *ruins[] = {"../fora", "/../fora", "cia/../fora", "cia/../../fora", "..", "cia/..", "a..b", "nand:/x",
                                  "a:b", "a?b", "a*", "a\"b", "a|b", "<a>", "cia\\..\\..\\fora", "\xFF", "3ds-transfer.parte",
                                  "3DS-transfer-2.PARTE", "sdmc:/../x"};
    static const char *comandos[] = {"STOR", "RETR", "DELE", "MKD", "RMD", "RNFR", "SIZE"};
    for (size_t i = 0; i < sizeof ruins / sizeof *ruins; i++) {
        char linha[128];
        for (size_t j = 0; j < sizeof comandos / sizeof *comandos; j++) {
            snprintf(linha, sizeof linha, "%s %s", comandos[j], ruins[i]);
            int codigo = j == 0 ? enviar(fd, linha, "abc", 3) : j == 1 ? baixar(fd, linha) : mandar(fd, linha);
            bool reservado = strcasestr(ruins[i], ".parte") != NULL && j != 0;
            CONFERIR(reservado || codigo == 553);
        }
        if (strcmp(ruins[i], "..") != 0) {
            snprintf(linha, sizeof linha, "CWD %s", ruins[i]);
            CONFERIR(mandar(fd, linha) >= 550);
        }
    }
    CONFERIR(!existe("../fora") && !existe("fora"));
    if (existe("3ds-transfer.parte"))
        CONFERIR(mandar(fd, "RMD 3ds-transfer.parte") == 250);
    if (existe("3DS-transfer-2.PARTE"))
        CONFERIR(mandar(fd, "RMD 3DS-transfer-2.PARTE") == 250);
    CONFERIR(mandar(fd, "CWD /") == 250);

    // Espaço: antes, quando o programa avisa o tamanho, e no meio, quando não avisa.
    livre = 1000;
    CONFERIR(mandar(fd, "ALLO 1001") == 552 && tem("Não cabe no microSD") && mandar(fd, "ALLO x") == 501);
    CONFERIR(mandar(fd, "ALLO 1000") == 200);
    int d = passiva(fd);
    CONFERIR(mandar(fd, "STOR avisado") == 150 && situacao().fase == ENVIO_RECEBENDO && situacao().total == 1000);
    CONFERIR(situacao().faltam == -1 && strcmp(situacao().nome, "avisado") == 0);
    close(d);
    passos(5);
    relogio += 50;
    CONFERIR(ler(fd) == 226);
    CONFERIR(enviar(fd, "STOR demais", grande, 1001) == 552 && tem("ficou cheio") && !existe("demais") && sem_pedacos());
    CONFERIR(situacao().fase == ENVIO_FALHOU && strstr(situacao().erro, "ficou cheio"));
    livre = 1 << 30;
    CONFERIR(mandar(fd, "ALLO 4294967296") == 552 && tem("4 GB"));
}

static void testar_interromper(int fd)
{
    static const char METADE[20000];
    relogio += 60000;
    CONFERIR(situacao().fase == ENVIO_NENHUM);

    // Botão B: o computador recebe o motivo e não recomeça na hora.
    int d = passiva(fd);
    CONFERIR(mandar(fd, "STOR cortado") == 150);
    mandar_tudo(d, METADE, sizeof METADE);
    CONFERIR(situacao().fase == ENVIO_RECEBENDO && situacao().recebidos == sizeof METADE && situacao().total == 0);
    CONFERIR(existe("3ds-transfer-1.parte") || existe("3ds-transfer-2.parte") || existe("3ds-transfer-3.parte"));
    servidor_cancelar(s, "Cancelado no 3DS");
    CONFERIR(ler(fd) == 550 && tem("Cancelado no 3DS") && !existe("cortado") && sem_pedacos());
    CONFERIR(situacao().fase == ENVIO_FALHOU && situacao().cancelado && strcmp(situacao().erro, "Cancelado no 3DS") == 0);
    close(d);
    CONFERIR(enviar(fd, "STOR cortado", "abc", 3) == 550 && !existe("cortado") && situacao().falhas == 1);
    relogio += 10000;
    CONFERIR(enviar(fd, "STOR cortado", "abc", 3) == 226 && contem("cortado", "abc", 3));

    // ABOR, com e sem os sinais do telnet.
    d = passiva(fd);
    CONFERIR(mandar(fd, "STOR abor") == 150);
    mandar_tudo(d, METADE, sizeof METADE);
    CONFERIR(mandar(fd, "\xFF\xF4\xFF\xF2" "ABOR") == 426 && ler(fd) == 226 && !existe("abor") && sem_pedacos());
    CONFERIR(mandar(fd, "ABOR") == 226);
    close(d);

    // Parou de mandar.
    d = passiva(fd);
    CONFERIR(mandar(fd, "STOR parado") == 150);
    mandar_tudo(d, METADE, sizeof METADE);
    relogio += 30000;
    CONFERIR(ler(fd) == 426 && tem("30 segundos") && !existe("parado") && sem_pedacos());
    close(d);

    // Conexão dos dados derrubada, em vez de fechada.
    d = passiva(fd);
    CONFERIR(mandar(fd, "STOR derrubado") == 150);
    mandar_tudo(d, METADE, sizeof METADE);
    struct linger corta = {.l_onoff = 1};
    setsockopt(d, SOL_SOCKET, SO_LINGER, &corta, sizeof corta);
    close(d);
    CONFERIR(ler(fd) == 426 && !existe("derrubado") && sem_pedacos());

    // O programa desistiu: fecha as duas conexões, a dos dados primeiro. Não pode virar um arquivo inteiro.
    int outra = entrar();
    d = passiva(outra);
    CONFERIR(mandar(outra, "STOR desistiu") == 150);
    mandar_tudo(d, METADE, sizeof METADE);
    close(d);
    passos(3);
    close(outra);
    relogio += 50;
    passos(3);
    CONFERIR(!existe("desistiu") && sem_pedacos() && situacao().fase == ENVIO_FALHOU);
    CONFERIR(strstr(registro, "Envio de desistiu por FTP falhou: A conexão caiu ou o envio foi cancelado") != NULL);
}

static void testar_conexoes(int fd)
{
    // Rede de fora, no comando e nos dados. E outro aparelho da rede local tentando pegar os dados.
    int fora = conectar("127.7.0.1", FTP_PORTA);
    CONFERIR(ler(fora) == 0 && resposta[0] == '\0' && strstr(registro, "Conexão recusada: 127.7.0.1") != NULL);
    close(fora);
    int porta = porta_passiva(fd);
    int intruso = conectar("127.0.0.9", porta);
    passos(3);
    CONFERIR(recv(intruso, dados, 1, 0) == 0 && strstr(registro, "outro aparelho recusada") != NULL);
    close(intruso);
    int d = conectar("127.0.0.1", porta);
    CONFERIR(d >= 0 && mandar(fd, "NLST") == 150 && ler(fd) == 226);
    close(d);

    // Comandos juntos, pela metade, compridos demais e com lixo.
    CONFERIR(send(fd, "NOOP\r\nPWD\r\nNO", 13, 0) == 13 && ler(fd) == 200 && ler(fd) == 257);
    CONFERIR(send(fd, "OP\n", 3, 0) == 3 && ler(fd) == 200);
    char comprido[3000];
    memset(comprido, 'a', sizeof comprido - 1);
    comprido[sizeof comprido - 1] = '\0';
    CONFERIR(mandar(fd, comprido) == 500 && mandar(fd, "NOOP") == 200);
    CONFERIR(send(fd, "NO\0OP\r\n", 7, 0) == 7 && ler(fd) == 500);

    // Duas sessões ao mesmo tempo gravam na mesma pasta, e a página também, sem um atrapalhar o outro.
    int outra = entrar();
    int a = passiva(fd), b = passiva(outra);
    CONFERIR(mandar(fd, "STOR um") == 150 && mandar(outra, "STOR dois") == 150);
    mandar_tudo(a, "11", 2);
    mandar_tudo(b, "22", 2);
    static const char PEDIDO[] = "POST /enviar?pasta=/ HTTP/1.1\r\nContent-Type: multipart/form-data; boundary=x\r\n"
                                 "Content-Length: 67\r\n\r\n--x\r\nContent-Disposition: form-data; filename=\"tres\"\r\n\r\n33\r\n--x--\r\n";
    int pagina = conectar("127.0.0.1", s->porta);
    CONFERIR(send(pagina, PEDIDO, sizeof PEDIDO - 1, 0) == sizeof PEDIDO - 1);
    passos(20);
    shutdown(pagina, SHUT_WR);
    passos(5);
    close(pagina);
    mandar_tudo(a, "11", 2);
    close(a);
    close(b);
    passos(5);
    relogio += 50;
    CONFERIR(ler(fd) == 226 && ler(outra) == 226);
    CONFERIR(contem("um", "1111", 4) && contem("dois", "22", 2) && contem("tres", "33", 2) && sem_pedacos());

    // Sessões demais.
    int terceira = entrar(), quarta = conectar("127.0.0.1", FTP_PORTA);
    CONFERIR(ler(quarta) == 421);
    close(quarta);
    CONFERIR(mandar(terceira, "QUIT") == 221 && ler(terceira) == 0);
    close(terceira);
    close(outra);
    passos(5);

    // Sessão parada.
    outra = entrar();
    relogio += 299999;
    CONFERIR(mandar(fd, "NOOP") == 200);
    relogio += 1;
    CONFERIR(ler(outra) == 421 && ler(outra) == 0);
    CONFERIR(servidor_conectado(s) && mandar(fd, "NOOP") == 200);
    close(outra);
}

static void testar_ligar(int fd)
{
    // Desligar no meio de um envio apaga o pedaço e fecha tudo. A página continua no ar.
    int d = passiva(fd);
    CONFERIR(mandar(fd, "STOR ultimo") == 150);
    mandar_tudo(d, "abc", 3);
    servidor_ftp_desligar(s);
    CONFERIR(!existe("ultimo") && sem_pedacos() && strcmp(situacao().erro, "O FTP foi desligado") == 0);
    CONFERIR(ler(fd) == 0 && conectar("127.0.0.1", FTP_PORTA) < 0);
    close(d);
    close(fd);

    // Ligar de novo usa a mesma porta. Se ela estiver ocupada, só o FTP fica de fora.
    CONFERIR(servidor_ftp_ligar(s) && servidor_ftp_ligar(s));
    fd = entrar();
    static Servidor outro;
    ServidorConfig config = s->config;
    CONFERIR(servidor_abrir(&outro, &config, inet_addr(ip_do_teste)));
    CONFERIR(!servidor_ftp_ligar(&outro) && errno == EADDRINUSE && servidor_passo(&outro, 0));
    servidor_fechar(&outro, "");

    d = passiva(fd);
    CONFERIR(mandar(fd, "STOR ultimo") == 150);
    mandar_tudo(d, "abc", 3);
    servidor_fechar(s, "O Wi-Fi do 3DS caiu");
    CONFERIR(!existe("ultimo") && sem_pedacos() && strcmp(situacao().erro, "O Wi-Fi do 3DS caiu") == 0);
    close(d);
    close(fd);
}

static void testar_config(void)
{
    Config c;
    config_ler(&c, "");
    CONFERIR(!c.ftp); // desligado por padrão
    static const char *ligados[] = {"ftp=sim", "\xEF\xBB\xBF; nota\r\n FTP = Sim \r\n", "outra=1\nftp=1\n", "ftp=nao\nftp=sim"};
    static const char *desligados[] = {"ftp=nao", ";ftp=sim", "ftp=", "ftp", "xftp=sim", "ftp=simples", "\n\n==\n", "ftp=sim\nftp=0"};
    for (size_t i = 0; i < sizeof ligados / sizeof *ligados; i++) {
        config_ler(&c, ligados[i]);
        CONFERIR(c.ftp);
    }
    for (size_t i = 0; i < sizeof desligados / sizeof *desligados; i++) {
        config_ler(&c, desligados[i]);
        CONFERIR(!c.ftp);
    }
    char arquivo[128];
    snprintf(arquivo, sizeof arquivo, "%sconfig.ini", raiz);
    config_carregar(&c, arquivo);
    CONFERIR(!c.ftp);
    for (int i = 0; i < 4; i++) {
        c.ftp = !c.ftp;
        bool esperado = c.ftp;
        CONFERIR(config_salvar(&c, arquivo));
        config_carregar(&c, arquivo);
        CONFERIR(c.ftp == esperado);
    }
    CONFERIR(!config_salvar(&c, "/nao/existe/config.ini"));
    remove(arquivo);
}

void testar_ftp(void)
{
    strcpy(raiz, "/tmp/3ds-transfer-XXXXXX");
    CONFERIR(mkdtemp(raiz) != NULL);
    strcat(raiz, "/");
    testar_config();

    livre = 1 << 30;
    ServidorConfig config = {"", 0, &destinos, {raiz, ver_relogio, anotar, permitido, espaco}};
    CONFERIR(servidor_abrir(s, &config, inet_addr(ip_do_teste)));
    CONFERIR(conectar("127.0.0.1", FTP_PORTA) < 0); // só abre quando alguém liga
    CONFERIR(servidor_ftp_ligar(s) && !servidor_conectado(s) && situacao().fase == ENVIO_NENHUM);

    int fd = entrar();
    CONFERIR(servidor_conectado(s));
    testar_navegar(fd);
    testar_gravar(fd);
    testar_interromper(fd);
    testar_conexoes(fd);
    testar_ligar(fd);

    char apagar[128];
    snprintf(apagar, sizeof apagar, "rm -rf '%s'", raiz);
    CONFERIR(system(apagar) == 0);
}
