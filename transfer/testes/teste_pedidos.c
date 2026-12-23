// Leitura dos pedidos: cabeçalho HTTP, multipart, nomes, pastas e destinos.ini.
#include "caminho.h"
#include "conferir.h"
#include "destinos.h"
#include "http.h"
#include "multipart.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static bool ler(const char *texto, HttpPedido *p)
{
    static char copia[HTTP_CABECALHO];
    size_t n = strlen(texto);
    memcpy(copia, texto, n + 1);
    CONFERIR(http_fim(copia, n) == n);
    return http_ler(copia, n, p);
}

void testar_http(void)
{
    static char pedido[PEDIDO_MAX];
    HttpPedido p;

    size_t n = ler_pedido_gravado("acentos.http", pedido);
    size_t fim = http_fim(pedido, n);
    CONFERIR(fim > 0 && http_fim(pedido, fim - 1) == 0);
    CONFERIR(http_ler(pedido, fim, &p));
    CONFERIR(strcmp(p.metodo, "POST") == 0 && strcmp(p.caminho, "/enviar") == 0);
    CONFERIR(p.tem_tamanho && p.tamanho == n - fim);
    CONFERIR(strncmp(p.fronteira, "----WebKitFormBoundary", 22) == 0 && strlen(p.fronteira) == 38);
    CONFERIR(!p.outra_origem && !p.esperar_100 && !p.em_pedacos);
    char v[32];
    CONFERIR(http_parametro(p.consulta, "destino", v, sizeof v) && strcmp(v, "Jogos e apps") == 0);
    CONFERIR(http_parametro(p.consulta, "faltam", v, sizeof v) && strcmp(v, "2") == 0);
    CONFERIR(!http_parametro(p.consulta, "pasta", v, sizeof v) && v[0] == '\0');

    n = ler_pedido_gravado("curl.http", pedido);
    CONFERIR(http_ler(pedido, http_fim(pedido, n), &p) && p.esperar_100);

    CONFERIR(ler("GET / HTTP/1.0\r\n\r\n", &p) && !p.tem_tamanho && !p.consulta[0]);
    CONFERIR(ler("POST /enviar HTTP/1.1\r\nHOST: a:1\r\norigin:http://b\r\nTransfer-Encoding: chunked\r\n"
                 "content-type: multipart/form-data; charset=x; Boundary=\"a b\"\r\n\r\n", &p));
    CONFERIR(p.outra_origem && p.em_pedacos && strcmp(p.fronteira, "a b") == 0);
    CONFERIR(ler("GET / HTTP/1.1\r\nHost: a\r\nOrigin: null\r\n\r\n", &p) && p.outra_origem);

    static const char *ruins[] = {
        "GET /\r\n\r\n", "\r\n\r\n", " / HTTP/1.1\r\n\r\n", "GET x HTTP/1.1\r\n\r\n", "GET / FTP/1.1\r\n\r\n",
        "GET / HTTP/1.1\r\nsem dois pontos\r\n\r\n", "GET / HTTP/1.1\r\n: x\r\n\r\n",
        "GET / HTTP/1.1\r\nContent-Length: -1\r\n\r\n", "GET / HTTP/1.1\r\nContent-Length: 1x\r\n\r\n",
        "GET / HTTP/1.1\r\nContent-Length: 18446744073709551616\r\n\r\n",
        "GET / HTTP/1.1\r\nContent-Length: 1\r\nContent-Length: 2\r\n\r\n",
        "POST / HTTP/1.1\r\nContent-Type: multipart/form-data\r\n\r\n",
        "POST / HTTP/1.1\r\nContent-Type: multipart/form-data; boundary=\r\n\r\n",
        "POST / HTTP/1.1\r\nContent-Type: multipart/form-data; boundary="
        "12345678901234567890123456789012345678901234567890123456789012345678901\r\n\r\n",
    };
    for (size_t i = 0; i < sizeof ruins / sizeof *ruins; i++)
        CONFERIR(!ler(ruins[i], &p));
    char com_zero[] = "GET / HTTP/1.1\r\nA: \0\r\n\r\n";
    CONFERIR(!http_ler(com_zero, sizeof com_zero - 1, &p));

    CONFERIR(http_parametro("a=1&b=%C3%A7+%2f&c", "b", v, sizeof v) && strcmp(v, "ç /") == 0);
    CONFERIR(http_parametro("bb=1&b=", "b", v, sizeof v) && v[0] == '\0');
    CONFERIR(!http_parametro("b=%0", "b", v, sizeof v) && !http_parametro("b=%zz", "b", v, sizeof v));
    CONFERIR(!http_parametro("b=x%00y", "b", v, sizeof v) && v[0] == '\0');
    CONFERIR(!http_parametro("b=1234", "b", v, 4) && http_parametro("b=123", "b", v, 4));
    CONFERIR(!http_parametro("", "b", v, sizeof v));
}

// Guarda o que o parser avisou, em texto: "[nome]conteúdo<fim>".
typedef struct {
    char *texto;
    size_t n;
    size_t parar_em; // devolve falso ao passar daqui
} Anotado;

static bool anotar(Anotado *a, const void *dados, size_t n)
{
    memcpy(a->texto + a->n, dados, n);
    a->n += n;
    return a->n <= a->parar_em;
}

static bool aviso_comecar(void *dono, const char *nome)
{
    Anotado *a = dono;
    return anotar(a, "[", 1) && anotar(a, nome, strlen(nome)) && anotar(a, "]", 1);
}

static bool aviso_dados(void *dono, const uint8_t *dados, size_t n)
{
    return anotar(dono, dados, n);
}

static bool aviso_terminar(void *dono)
{
    return anotar(dono, "<fim>", 5);
}

// Passa o corpo em pedaços do tamanho dado e devolve o estado final.
static MultipartEstado passar(const char *fronteira, const char *corpo, size_t n, size_t pedaco, Anotado *a)
{
    static Multipart m;
    a->n = 0;
    multipart_iniciar(&m, fronteira, (MultipartAvisos){aviso_comecar, aviso_dados, aviso_terminar, a});
    for (size_t i = 0; i < n; i += pedaco)
        if (!multipart_ler(&m, (const uint8_t *)corpo + i, n - i < pedaco ? n - i : pedaco))
            break;
    return m.estado;
}

static void conferir_gravado(const char *arquivo, const char *esperado, size_t esperado_n)
{
    static char pedido[PEDIDO_MAX], texto[PEDIDO_MAX];
    size_t n = ler_pedido_gravado(arquivo, pedido);
    size_t corpo = http_fim(pedido, n);
    HttpPedido p;
    CONFERIR(http_ler(pedido, corpo, &p));
    n -= corpo;
    Anotado a = {.texto = texto, .parar_em = SIZE_MAX};

    // Pedaços de todos os tamanhos: a fronteira é cortada em todas as posições.
    for (size_t pedaco = 1; pedaco <= n; pedaco++) {
        CONFERIR(passar(p.fronteira, pedido + corpo, n, pedaco, &a) == MULTIPART_FIM);
        CONFERIR(a.n == esperado_n && memcmp(texto, esperado, esperado_n) == 0);
    }
    // Conexão cortada em cada byte: nunca chega ao fim nem avisa mais do que devia.
    for (size_t corte = 0; corte + 4 < n; corte++) { // os 4 últimos bytes são "--\r\n"
        MultipartEstado estado = passar(p.fronteira, pedido + corpo, corte, 7, &a);
        CONFERIR(estado != MULTIPART_FIM && estado != MULTIPART_ERRO);
        CONFERIR(a.n <= esperado_n && memcmp(texto, esperado, a.n) == 0);
    }
    // Um aviso que recusa para tudo na hora.
    a.parar_em = 3;
    CONFERIR(passar(p.fronteira, pedido + corpo, n, n, &a) == MULTIPART_PARADO);
}

void testar_multipart(void)
{
#define GRAVADO(arquivo, texto) conferir_gravado(arquivo, texto, sizeof texto - 1)
    GRAVADO("pequeno.http", "[ola.3dsx]3DSX pequen<fim>");
    // O Chromium trocou as aspas por %22. O conteúdo foi mandado com um byte por letra.
    GRAVADO("acentos.http", "[Pokémon ação – ポケモン \"1\".cia]conte\xFA" "do<fim>");
    GRAVADO("varios.http", "[um.txt]primeiro\r\n<fim>"
                           "[dois.bin]\r\n--\r\n------WebKitFormBoundary\r\n\r\r\n<fim>[vazio.sav]<fim>");
    GRAVADO("curl.http", "[a \"b\" c.txt]pelo curl\n<fim>");

    static char texto[PEDIDO_MAX], pedido[PEDIDO_MAX];
    Anotado a = {.texto = texto, .parar_em = SIZE_MAX};
    size_t n = montar_pedido_grande(pedido, "");
    size_t corpo = http_fim(pedido, n);
    HttpPedido p;
    CONFERIR(http_ler(pedido, corpo, &p) && p.tamanho == n - corpo);
    static const size_t pedacos[] = {1, 1460, 4096, 65536, PEDIDO_MAX};
    for (int i = 0; i < 5; i++) {
        CONFERIR(passar(p.fronteira, pedido + corpo, n - corpo, pedacos[i], &a) == MULTIPART_FIM);
        CONFERIR(a.n == GRANDE_TAMANHO + 22 && memcmp(texto, "[jogo grande.cia]", 17) == 0);
        size_t errados = 0;
        for (size_t j = 0; j < GRANDE_TAMANHO; j++)
            errados += (unsigned char)texto[17 + j] != GRANDE_BYTE(j);
        CONFERIR(errados == 0);
    }

#define PASSAR(corpo) passar("x", corpo, sizeof corpo - 1, 3, &a)
#define SAIU(esperado) (a.n == sizeof esperado - 1 && memcmp(texto, esperado, a.n) == 0)
    // Texto antes da primeira fronteira, espaço depois dela e cabeçalhos em outra ordem.
    CONFERIR(PASSAR("lixo\r\n--x  \r\ncontent-type: a\r\nCONTENT-DISPOSITION: form-data; filename=b.c; name=d\r\n\r\n"
                    "1\r\n--x--fim") == MULTIPART_FIM && SAIU("[b.c]1<fim>"));
    // Parte sem cabeçalho nenhum e campo de arquivo que ficou vazio.
    CONFERIR(PASSAR("--x\r\n\r\nabc\r\n--x\r\nContent-Disposition: form-data; name=\"a\"; filename=\"\"\r\n\r\n"
                    "\r\n--x--") == MULTIPART_FIM && SAIU(""));
    // "filename=" dentro de outro texto não é nome de arquivo.
    CONFERIR(PASSAR("--x\r\nContent-Disposition: form-data; name=\"a; filename=b\"\r\n\r\n1\r\n--x--") == MULTIPART_FIM &&
             SAIU(""));
    CONFERIR(PASSAR("--x\r\nContent-Disposition: form-data; filename=\"a\\\"b\\\\c\"\r\n\r\n1\r\n--x--") == MULTIPART_FIM &&
             SAIU("[a\"b\\c]1<fim>"));
    CONFERIR(PASSAR("--xyz") == MULTIPART_ERRO);

    size_t t = sprintf(pedido, "--x\r\nA: ");
    memset(pedido + t, 'a', MULTIPART_CABECALHO);
    CONFERIR(passar("x", pedido, t + MULTIPART_CABECALHO, 100, &a) == MULTIPART_ERRO);
}

static bool nome_vira(const char *bruto, const char *esperado)
{
    char s[CAMINHO_NOME];
    return caminho_nome(bruto, s) && strcmp(s, esperado) == 0;
}

static bool pasta_vira(const char *bruto, const char *esperado)
{
    char s[CAMINHO_PASTA];
    return caminho_pasta(bruto, s) && strcmp(s, esperado) == 0;
}

void testar_caminho(void)
{
    CONFERIR(nome_vira("jogo.cia", "jogo.cia") && nome_vira("Pokémon ポケモン.cia", "Pokémon ポケモン.cia"));
    CONFERIR(nome_vira("  a. . ", "a") && nome_vira(".nomedia", ".nomedia") && nome_vira("v1.0 (a) [b] & 'c'.x", "v1.0 (a) [b] & 'c'.x"));

    char s[CAMINHO_NOME], pasta[CAMINHO_PASTA];
    static const char *nomes_ruins[] = {"", " . ", "..", "../boot.firm", "../../boot.firm", "a/b", "/a", "a/", "a\\b", "C:\\a.txt",
                                        "sdmc:/a", "nand:", "a..cia", "...", "a..", "a:b", "a*", "a?", "a\"b", "<a", "a>", "a|b",
                                        "a\nb", "a\tb", "\x7F", "\xFF", "\xE3.a", "\xC0\xAE\xC0\xAE/a"};
    for (size_t i = 0; i < sizeof nomes_ruins / sizeof *nomes_ruins; i++)
        CONFERIR(!caminho_nome(nomes_ruins[i], s) && s[0] == '\0' && caminho_motivo(nomes_ruins[i]) != NULL);

    char longo[1024] = "";
    for (int i = 0; i < 200; i++)
        strcat(longo, "ç");
    strcat(longo, ".3dsx");
    CONFERIR(caminho_nome(longo, s) && strlen(s) >= CAMINHO_NOME - 2 && strcmp(s + strlen(s) - 7, "ç.3dsx") == 0);
    memset(longo, 'a', 600);
    longo[600] = '\0';
    CONFERIR(caminho_nome(longo, s) && strlen(s) == CAMINHO_NOME - 1);
    for (int i = 0; i < 600; i += 2)
        longo[i] = ' ', longo[i + 1] = '.';
    longo[599] = 'a';
    CONFERIR(caminho_nome(longo, s) && s[strlen(s) - 1] != '.' && s[strlen(s) - 1] != ' ');

    CONFERIR(pasta_vira("sdmc:/cia/", "cia/") && pasta_vira("/a/b", "a/b/") && pasta_vira(" SDMC:\\a\\\\ç d\\ ", "a/ç d/"));
    CONFERIR(pasta_vira("sdmc:/", "") && pasta_vira("", "") && pasta_vira("Nintendo 3DS", "Nintendo 3DS/"));
    static const char *ruins[] = {"..", "a/../b", "sdmc:/./a", "nand:/x", "a/b.", "a /b", "a?b", "a\tb", "\xC3", "a..b", "..a/b", "a/..", "sdmc:/..",
                                  "sdmc:/sdmc:/a", "romfs:/", "//../a", "a\\..\\b", "...", "a|/b"};
    for (size_t i = 0; i < sizeof ruins / sizeof *ruins; i++)
        CONFERIR(!caminho_pasta(ruins[i], pasta) && pasta[0] == '\0');
    memset(longo, 'a', sizeof longo);
    longo[CAMINHO_PASTA - 2] = '\0';
    CONFERIR(caminho_pasta(longo, pasta) && strlen(pasta) == CAMINHO_PASTA - 1);
    longo[CAMINHO_PASTA - 2] = 'a';
    longo[CAMINHO_PASTA - 1] = '\0';
    CONFERIR(!caminho_pasta(longo, pasta));
}

void testar_destinos(void)
{
    static Destinos d;
    static char json[DESTINOS_JSON];

    destinos_ler(&d, "\xEF\xBB\xBF; nota\r\npasta=/fora de seção\r\n"
                     "[NES]\r\n pasta = sdmc:/rhos-3ds/roms/nes \r\nextensoes= .NES, zip\r\n;pasta=x\r\n"
                     "[Sem pasta]\nextensoes=.a\n[Ruim]\npasta=../x\n[NES]\npasta=/repetido\n[]\npasta=/a\n"
                     "[Aspas \"]\npasta=/");
    CONFERIR(d.total == 2 && d.recusados == 4);
    CONFERIR(strcmp(destinos_pasta(&d, "NES"), "rhos-3ds/roms/nes/") == 0);
    CONFERIR(destinos_pasta(&d, "nada") == NULL);
    destinos_json(&d, json, sizeof json);
    CONFERIR(strcmp(json, "[{\"nome\":\"NES\",\"extensoes\":\".nes .zip\",\"pasta\":\"sdmc:/rhos-3ds/roms/nes/\"},"
                          "{\"nome\":\"Aspas \\\"\",\"extensoes\":\"\",\"pasta\":\"sdmc:/\"}]") == 0);

    // Lista cheia, com tudo no tamanho máximo: cabe no JSON. O que passa do limite é recusado.
    static char cheio[32768];
    size_t n = 0;
    for (int i = 0; i < DESTINOS_MAX + 2; i++)
        n += sprintf(cheio + n, "[%063d]\npasta=/%0254d\nextensoes=.%0126d\n", i, i, i);
    destinos_ler(&d, cheio);
    CONFERIR(d.total == DESTINOS_MAX && d.recusados == 2);
    destinos_json(&d, json, sizeof json);
    CONFERIR(json[strlen(json) - 1] == ']' && strstr(json, "\"nome\":\"0000000000000000000000000000000000000000000000000"
                                                            "00000000000015\""));

    char pasta[] = "/tmp/3ds-transfer-XXXXXX", arquivo[64];
    CONFERIR(mkdtemp(pasta) != NULL);
    snprintf(arquivo, sizeof arquivo, "%s/destinos.ini", pasta);
    for (int i = 0; i < 2; i++) { // na segunda vez, lê o que a primeira criou
        CONFERIR(destinos_carregar(&d, arquivo) == (i ? DESTINOS_LIDOS : DESTINOS_CRIADOS));
        CONFERIR(d.total == 4 && d.recusados == 0);
        CONFERIR(strcmp(destinos_pasta(&d, "Jogos e apps"), "cia/") == 0);
        CONFERIR(strcmp(destinos_pasta(&d, "Homebrew"), "3ds/") == 0);
        CONFERIR(strcmp(destinos_pasta(&d, "Temas"), "Themes/") == 0);
        CONFERIR(strcmp(destinos_pasta(&d, "Saves"), "3ds/Checkpoint/saves/") == 0);
    }
    // Um arquivo sem nenhum destino não é apagado, e valem os padrões.
    CONFERIR(truncate(arquivo, 0) == 0);
    struct stat info;
    CONFERIR(destinos_carregar(&d, arquivo) == DESTINOS_PADRAO && d.total == 4);
    CONFERIR(stat(arquivo, &info) == 0 && info.st_size == 0);
    remove(arquivo);
    rmdir(pasta);
    CONFERIR(destinos_carregar(&d, arquivo) == DESTINOS_PADRAO && d.total == 4);
}
