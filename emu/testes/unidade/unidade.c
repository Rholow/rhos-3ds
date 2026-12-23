// Testes das partes do app que não dependem do 3DS: contrato, caminhos, saves, lista, ritmo, som, ajustes e imagem.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ajustes.h"
#include "borda.h"
#include "caminhos.h"
#include "escala.h"
#include "imagem.h"
#include "lista.h"
#include "pedido.h"
#include "ritmo.h"
#include "saves.h"
#include "sistemas.h"

static int falhas, conferidos;
#define CONFERIR(cond) do { conferidos++; if (!(cond)) { falhas++; \
    printf("FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define IGUAL(a, b) CONFERIR(strcmp((a), (b)) == 0)

#define AGORA 4007059200000ull
#define ROM "sdmc:/rhos-3ds/roms/nes/Meu Jogo.nes"

static PedidoResultado ler(const char *texto, Pedido *p) { return pedido_interpretar(texto, strlen(texto), AGORA, p); }

static void testar_pedido(void)
{
    Pedido p;
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=4007059199000\norigem=scan\nfim=1\n", &p) == PEDIDO_OK);
    IGUAL(p.sistema, "nes");
    IGUAL(p.rom, ROM);
    IGUAL(p.origem, "scan");
    // Sem quebra na última linha, com chave desconhecida, repetida e "=" no nome.
    CONFERIR(ler("pedido=1\nsistema=gb\nsistema=nes\nx=y\nrom=sdmc:/a=b.nes\ncriado=4007059200000\nfim=1", &p) == PEDIDO_OK);
    IGUAL(p.sistema, "nes");
    IGUAL(p.rom, "sdmc:/a=b.nes");
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=sdmc:/Jogo..nes\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_OK);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=4007059140000\nfim=1\n", &p) == PEDIDO_OK);

    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=4007059139999\nfim=1\n", &p) == PEDIDO_VENCIDO);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=4007059200001\nfim=1\n", &p) == PEDIDO_FUTURO);
    CONFERIR(ler("pedido=2\nsistema=nes\nrom=" ROM "\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_VERSAO);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=4007059200000\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\nfim=1\ncriado=4007059200000\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("sistema=nes\npedido=1\nrom=" ROM "\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("pedido=1\nrom=" ROM "\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("pedido=1\nsistema=nes\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=12x\nfim=1\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=-5\nfim=1\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("\xEF\xBB\xBFpedido=1\nfim=1\n", &p) == PEDIDO_INCOMPLETO);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=/etc/passwd\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_ROM_INVALIDA);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=sdmc:/a/../b.nes\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_ROM_INVALIDA);
    CONFERIR(ler("pedido=1\nsistema=nes\nrom=sdmc:/a.nes\r\ncriado=4007059200000\nfim=1\n", &p) == PEDIDO_ROM_INVALIDA);

    // No limite de 512 bytes passa; com 513, não.
    char texto[PEDIDO_TAMANHO_MAX + 2], rom[CAMINHO_MAX + 2];
    memset(rom, 'a', sizeof rom);
    memcpy(rom, "sdmc:/", 6);
    rom[CAMINHO_MAX] = '\0';
    snprintf(texto, sizeof texto, "pedido=1\nsistema=nes\nrom=%s\ncriado=4007059200000\nfim=1\n", rom);
    CONFERIR(ler(texto, &p) == PEDIDO_OK && strlen(p.rom) == CAMINHO_MAX);
    snprintf(texto, sizeof texto, "pedido=1\nsistema=nes\nrom=%sb\ncriado=4007059200000\nfim=1\n", rom);
    CONFERIR(ler(texto, &p) == PEDIDO_ROM_INVALIDA);
    memset(texto, 'x', sizeof texto);
    CONFERIR(pedido_interpretar(texto, PEDIDO_TAMANHO_MAX + 1, AGORA, &p) == PEDIDO_GRANDE);

    // Lixo aleatório não pode travar (o AddressSanitizer acusa leitura fora do lugar).
    srand(1);
    for (int i = 0; i < 20000; i++) {
        size_t n = (size_t)rand() % 80;
        char *lixo = malloc(n ? n : 1);
        for (size_t j = 0; j < n; j++)
            lixo[j] = "pedidosistemaromcriadofim=1\n\0\xC3"[rand() % 31];
        pedido_interpretar(lixo, n, AGORA, &p);
        free(lixo);
    }

    FILE *f = fopen("pedido.txt", "w");
    fputs("pedido=1\nsistema=nes\nrom=" ROM "\ncriado=1\nfim=1\n", f);
    fclose(f);
    CONFERIR(pedido_ler("pedido.txt", AGORA, &p) == PEDIDO_VENCIDO);
    CONFERIR(access("pedido.txt", F_OK) != 0);   // apagado mesmo quando não serve
    CONFERIR(pedido_ler("pedido.txt", AGORA, &p) == PEDIDO_AUSENTE);

    // O que o menu grava é o que o núcleo lê, mesmo por cima de um pedido velho.
    Pedido g = { .sistema = "gbc", .rom = "sdmc:/rhos-3ds/roms/gbc/Ação (1).gbc", .origem = "menu", .criado = AGORA - 5 };
    fclose(fopen("pedido.txt", "w"));
    CONFERIR(pedido_gravar("pedido.txt", &g) && access("pedido.txt.tmp", F_OK) != 0);
    CONFERIR(pedido_ler("pedido.txt", AGORA, &p) == PEDIDO_OK);
    IGUAL(p.sistema, "gbc");
    IGUAL(p.rom, g.rom);
    IGUAL(p.origem, "menu");
    strcpy(g.rom, "jogo.gb");
    CONFERIR(!pedido_gravar("pedido.txt", &g) && !pedido_gravar("pasta-que-falta/pedido.txt", &p));
}

static void testar_argumentos(void)
{
    Pedido p;
    char *so_app[] = { "app", NULL }, *com_rom[] = { "app", ROM, "--sistema=nes", NULL };
    char *sem_disp[] = { "app", "/roms/a.nes", NULL }, *ruim[] = { "app", "jogo.nes", NULL };
    char *do_menu[] = { "app", ROM, "--sistema=nes", "--origem=menu", NULL };
    char *sistema_longo[] = { "app", ROM, "--sistema=um-nome-grande-demais", NULL };
    CONFERIR(pedido_dos_argumentos(1, so_app, &p) == PEDIDO_AUSENTE);
    CONFERIR(pedido_dos_argumentos(0, NULL, &p) == PEDIDO_AUSENTE);
    CONFERIR(pedido_dos_argumentos(3, com_rom, &p) == PEDIDO_OK);
    IGUAL(p.rom, ROM);
    IGUAL(p.sistema, "nes");
    IGUAL(p.origem, "argumento");
    CONFERIR(pedido_dos_argumentos(4, do_menu, &p) == PEDIDO_OK);
    IGUAL(p.origem, "menu");
    CONFERIR(pedido_dos_argumentos(2, sem_disp, &p) == PEDIDO_OK);
    IGUAL(p.rom, "sdmc:/roms/a.nes");
    IGUAL(p.sistema, "");
    CONFERIR(pedido_dos_argumentos(2, ruim, &p) == PEDIDO_ROM_INVALIDA);
    CONFERIR(pedido_dos_argumentos(3, sistema_longo, &p) == PEDIDO_OK);
    IGUAL(p.sistema, "?");
}

static void testar_caminhos(void)
{
    char t[64];
    IGUAL(caminho_nome("sdmc:/a/b.nes"), "b.nes");
    IGUAL(caminho_nome("b.nes"), "b.nes");
    CONFERIR(caminho_tem_extensao("a.NES", "nes") && caminho_tem_extensao("a.gen", "md|gen|smd"));
    CONFERIR(!caminho_tem_extensao("a.ne", "nes") && !caminho_tem_extensao("nes", "nes"));
    CONFERIR(!caminho_tem_extensao("pasta.nes/arquivo", "nes") && !caminho_tem_extensao("a.", "nes"));
    caminho_encurtar(t, sizeof t, "curto.nes", 12);
    IGUAL(t, "curto.nes");
    caminho_encurtar(t, sizeof t, "um nome comprido.nes", 11);
    IGUAL(t, "um n....nes");
    caminho_encurtar(t, sizeof t, "ação e emoção.nes", 13);   // não parte uma letra acentuada
    IGUAL(t, "ação ...o.nes");
    CONFERIR(caminho_criar_pastas("./x/y/z") && access("x/y/z", F_OK) == 0 && caminho_criar_pastas("./x/y/z"));
}

static long tamanho(const char *arquivo)
{
    struct stat s;
    return stat(arquivo, &s) == 0 ? (long)s.st_size : -1;
}

static void testar_saves(void)
{
    uint8_t sram[64] = { 0 }, outra[64] = { 0 };
    Save s;
    const char *arquivo = "./saves/nes/Jogo.nes.srm";
    CONFERIR(save_abrir(&s, "./saves/nes", "sdmc:/r/Jogo.nes", "srm", NULL, 0) == SAVE_NADA);
    CONFERIR(save_gravar(&s) == SAVE_NADA);
    CONFERIR(save_abrir(&s, "./saves/nes", "sdmc:/r/Jogo.nes", "srm", sram, sizeof sram) == SAVE_NADA);
    CONFERIR(save_gravar(&s) == SAVE_NADA && tamanho(arquivo) == -1);   // nada mudou: não cria arquivo
    sram[5] = 42;
    CONFERIR(save_gravar(&s) == SAVE_GRAVADO && tamanho(arquivo) == 64);
    CONFERIR(save_gravar(&s) == SAVE_NADA);
    sram[6] = 43;
    CONFERIR(save_gravar(&s) == SAVE_GRAVADO);                          // troca o que já existe
    CONFERIR(save_abrir(&s, "./saves/nes", "sdmc:/r/Jogo.nes", "srm", outra, sizeof outra) == SAVE_CARREGADO);
    CONFERIR(memcmp(sram, outra, sizeof sram) == 0 && tamanho("./saves/nes/Jogo.nes.srm.tmp") == -1);

    // Faltou energia entre apagar o velho e renomear o novo: vale o .tmp inteiro.
    memset(outra, 0, sizeof outra);
    rename(arquivo, "./saves/nes/Jogo.nes.srm.tmp");
    CONFERIR(save_abrir(&s, "./saves/nes", "sdmc:/r/Jogo.nes", "srm", outra, sizeof outra) == SAVE_CARREGADO && outra[5] == 42);
    // .tmp pela metade é ignorado.
    truncate("./saves/nes/Jogo.nes.srm.tmp", 10);
    memset(outra, 0, sizeof outra);
    CONFERIR(save_abrir(&s, "./saves/nes", "sdmc:/r/Jogo.nes", "srm", outra, sizeof outra) == SAVE_NADA && outra[5] == 0);
    // Save ilegível: não abre e nunca grava por cima.
    FILE *f = fopen(arquivo, "w");
    fclose(f);
    CONFERIR(save_abrir(&s, "./saves/nes", "sdmc:/r/Jogo.nes", "srm", outra, sizeof outra) == SAVE_ERRO);
    outra[1] = 9;
    CONFERIR(save_gravar(&s) == SAVE_NADA && tamanho(arquivo) == 0);
    // Pasta que não dá para criar: avisa em vez de fingir que gravou.
    CONFERIR(save_abrir(&s, "./saves/nes/Jogo.nes.srm/x", "a.nes", "srm", sram, sizeof sram) != SAVE_CARREGADO);
    s.memoria = sram;
    s.tamanho = sizeof sram;
    s.resumo = 0;
    CONFERIR(save_gravar(&s) == SAVE_ERRO);
}

static void testar_sistemas(void)
{
#define SISTEMA(rom, id_) do { const Sistema *s_ = sistema_da_rom(rom); CONFERIR(s_ && strcmp(s_->id, id_) == 0); } while (0)
    // A pasta decide.
    SISTEMA("sdmc:/rhos-3ds/roms/nes/Jogo.nes", "nes");
    SISTEMA("sdmc:/rhos-3ds/roms/gb/Jogo.gb", "gb");
    SISTEMA("sdmc:/rhos-3ds/roms/gbc/Jogo.gb", "gbc");
    SISTEMA("sdmc:/rhos-3ds/roms/gb/Jogo.gbc", "gb");
    SISTEMA("sdmc:/rhos-3ds/roms/SMS/Jogo.SMS", "sms");
    SISTEMA("sdmc:/rhos-3ds/roms/gg/Jogo.gg", "gg");
    SISTEMA("sdmc:/rhos-3ds/roms/pce/Jogo.pce", "pce");
    SISTEMA("sdmc:/rhos-3ds/roms/a26/Jogo.bin", "a26");
    SISTEMA("sdmc:/rhos-3ds/roms/md/Jogo.bin", "md");
    SISTEMA("sdmc:/rhos-3ds/roms/md/Jogo.SMD", "md");
    SISTEMA("sdmc:/rhos-3ds/roms/snes/Jogo.smc", "snes");
    // Fora das pastas, ou na pasta errada, decide a extensão.
    SISTEMA("sdmc:/outra/Jogo.gbc", "gbc");
    SISTEMA("sdmc:/outra/Jogo.gb", "gb");
    SISTEMA("sdmc:/rhos-3ds/roms/nes/Jogo.gg", "gg");
    SISTEMA("sdmc:/Jogo.a26", "a26");
    SISTEMA("Jogo.sms", "sms");
    SISTEMA("sdmc:/outra/Jogo.sfc", "snes");
    SISTEMA("sdmc:/outra/Jogo.gen", "md");
    SISTEMA("sdmc:/outra/Jogo.bin", "md");
    CONFERIR(!sistema_da_rom("sdmc:/rhos-3ds/roms/nes/Leia-me.txt") && !sistema_da_rom("sdmc:/x/sem-extensao"));
    CONFERIR(!sistema_da_rom("") && !sistema_da_rom("/"));

    for (int i = 0; i < SISTEMAS_TOTAL; i++) {
        const Sistema *s = &SISTEMAS[i];
        CONFERIR(sistema_por_id(s->id) == s);
        CONFERIR(nucleo_unique_id(s->nucleo_old) >= 0xFF3E1 && nucleo_unique_id(s->nucleo_new) >= 0xFF3E1);
        CONFERIR(sistema_usa(s, sistema_nucleo(s, false)) && sistema_usa(s, sistema_nucleo(s, true)));
        CONFERIR(!sistema_usa(s, ""));
    }
    // SNES: o núcleo muda com o modelo. O aviso e o pulo de quadros são só destes dois.
    const Sistema *snes = sistema_por_id("snes"), *md = sistema_por_id("md");
    IGUAL(sistema_nucleo(snes, false), "snes2002");
    IGUAL(sistema_nucleo(snes, true), "snes2005");
    IGUAL(sistema_nucleo(md, false), "gpgx");
    for (int i = 0; i < SISTEMAS_TOTAL; i++)
        CONFERIR(SISTEMAS[i].pesado == (&SISTEMAS[i] == snes || &SISTEMAS[i] == md));
    CONFERIR(nucleo_unique_id("snes2002") == 0xFF3E8 && nucleo_unique_id("snes2005") == 0xFF3E9);
    CONFERIR(nucleo_unique_id("") == 0xFF3E0 && nucleo_unique_id("nenhum") == 0);
    CONFERIR(TITLE_ID(0xFF3E3) == 0x000400000FF3E300ull);
}

static void testar_escala(void)
{
#define ESCALA(id, l, a, f, p, tl, ta, rx, ry, suave_) do { \
    Escala e = escala_calcular(sistema_por_id(id), l, a, f, p); \
    if (e.largura != tl || e.altura != ta || e.repetir_x != rx || e.repetir_y != ry) \
        printf("%s %ux%u: %dx%d %d %d\n", id, l, a, e.largura, e.altura, e.repetir_x, e.repetir_y); \
    CONFERIR(e.largura == tl && e.altura == ta && e.repetir_x == rx && e.repetir_y == ry && e.suave == suave_); \
    CONFERIR(e.x == (400 - tl) / 2 && e.y == (240 - ta) / 2); } while (0)
#define NITIDO(id, l, a, tl, ta, suave_) ESCALA(id, l, a, FILTRO_NITIDO, PROPORCAO_ORIGINAL, tl, ta, 1, 1, suave_)
// Suave e CRT têm o mesmo tamanho.
#define CHEIA(id, l, a, tl, ta) do { ESCALA(id, l, a, FILTRO_SUAVE, PROPORCAO_ORIGINAL, tl, ta, 1, 1, true); \
    ESCALA(id, l, a, FILTRO_CRT_MEDIA, PROPORCAO_ORIGINAL, tl, ta, 1, 1, true); } while (0)
    NITIDO("nes", 256u, 224u, 256, 224, false);
    NITIDO("gb", 160u, 144u, 160, 144, false);
    NITIDO("gg", 160u, 144u, 160, 144, false);
    NITIDO("sms", 256u, 192u, 256, 192, false);
    NITIDO("pce", 256u, 240u, 256, 240, false);
    NITIDO("pce", 352u, 240u, 352, 240, false);
    NITIDO("pce", 512u, 240u, 256, 240, true);           // dois pixels por ponto, na média
    NITIDO("snes", 256u, 224u, 256, 224, false);
    NITIDO("snes", 512u, 224u, 256, 224, true);
    NITIDO("snes", 512u, 448u, 256, 224, true);
    NITIDO("md", 320u, 224u, 320, 224, false);
    NITIDO("md", 256u, 224u, 256, 224, false);
    NITIDO("a26", 160u, 210u, 320, 210, false);          // pixel largo: 2 pontos
    NITIDO("a26", 160u, 250u, 320, 250, false);          // PAL: 5 linhas cortadas em cima e embaixo

    CHEIA("nes", 256u, 224u, 313, 240);                  // perto de 4:3, como na TV
    CHEIA("snes", 256u, 224u, 313, 240);
    CHEIA("snes", 512u, 224u, 313, 240);                 // alta resolução: mesmo tamanho
    CHEIA("snes", 512u, 448u, 313, 240);                 // entrelaçado: também
    CHEIA("md", 320u, 224u, 313, 240);
    CHEIA("md", 256u, 224u, 313, 240);
    CHEIA("gb", 160u, 144u, 267, 240);
    CHEIA("gbc", 160u, 144u, 267, 240);
    CHEIA("gg", 160u, 144u, 320, 240);                   // 4:3, a forma da tela do Game Gear
    CHEIA("sms", 256u, 192u, 366, 240);
    CHEIA("pce", 256u, 240u, 293, 240);
    CHEIA("pce", 352u, 240u, 293, 240);                  // mais colunas, mesma largura na TV
    CHEIA("pce", 512u, 240u, 293, 240);
    CHEIA("a26", 160u, 210u, 313, 240);
    CHEIA("a26", 160u, 250u, 263, 240);                  // PAL: cabe inteira
    CHEIA("sms", 256u, 160u, 400, 219);                  // larga demais: limita pela largura

    for (int i = 0; i < SISTEMAS_TOTAL; i++) {
        ESCALA(SISTEMAS[i].id, 256u, 224u, FILTRO_SUAVE, PROPORCAO_ESTICADA, 400, 240, 1, 1, true);
        ESCALA(SISTEMAS[i].id, 256u, 224u, FILTRO_CRT_FORTE, PROPORCAO_ESTICADA, 400, 240, 1, 1, true);
        ESCALA(SISTEMAS[i].id, 256u, 224u, FILTRO_NITIDO, PROPORCAO_ESTICADA, 400, 240, 2, 2, true);
    }
    ESCALA("gb", 160u, 144u, FILTRO_NITIDO, PROPORCAO_ESTICADA, 400, 240, 3, 2, true);
    ESCALA("snes", 512u, 448u, FILTRO_NITIDO, PROPORCAO_ESTICADA, 400, 240, 1, 1, true);

    // Com o recuo, a primeira e a última coluna da tela caem no meio do primeiro e do último pixel.
    static const struct { unsigned original; int tela; } CASOS[] = { { 160, 267 }, { 224, 240 }, { 256, 400 }, { 256, 313 } };
    for (int i = 0; i < 4; i++) {
        float o = CASOS[i].original, t = CASOS[i].tela, r = escala_recuo(CASOS[i].original, CASOS[i].tela);
        CONFERIR(fabsf(r + 0.5f / t * (o - 2 * r) - 0.5f) < 1e-3f);
        CONFERIR(r > 0 && r < 0.5f);
    }
    CONFERIR(escala_recuo(512, 313) == 0 && escala_recuo(256, 256) == 0);
}

static void gravar_texto(const char *arquivo, const char *texto)
{
    FILE *f = fopen(arquivo, "wb");
    fputs(texto, f);
    fclose(f);
}

static void testar_imagem(void)
{
    Imagem i;
    const char *jogo = "./imagem-jogo.ini", *geral = "./imagem-geral.ini";
    // Sem arquivo nenhum: o padrão do sistema.
    imagem_ler(&i, jogo, geral, "gb", FILTRO_SUAVE);
    CONFERIR(i.valor[OPCAO_FILTRO] == FILTRO_SUAVE && i.valor[OPCAO_PROPORCAO] == PROPORCAO_ORIGINAL &&
             i.valor[OPCAO_BORDA] == BORDA_PRETA);
    // O geral, o do sistema por cima dele e o do jogo por cima dos dois.
    gravar_texto(geral, "filtro=crt_forte\nfiltro_snes=crt_fraca\nborda=jogo\nproporcao=esticada\n");
    imagem_ler(&i, jogo, geral, "gb", FILTRO_SUAVE);
    CONFERIR(i.valor[OPCAO_FILTRO] == FILTRO_CRT_FORTE && i.valor[OPCAO_BORDA] == BORDA_JOGO);
    imagem_ler(&i, jogo, geral, "snes", FILTRO_NITIDO);
    CONFERIR(i.valor[OPCAO_FILTRO] == FILTRO_CRT_FRACA && i.valor[OPCAO_PROPORCAO] == PROPORCAO_ESTICADA);
    gravar_texto(jogo, "aviso_lento=continuar\nfiltro=nitido\nborda=azul\nproporcao=\n");
    imagem_ler(&i, jogo, geral, "snes", FILTRO_SUAVE);
    CONFERIR(i.valor[OPCAO_FILTRO] == FILTRO_NITIDO);
    CONFERIR(i.valor[OPCAO_BORDA] == BORDA_JOGO && i.valor[OPCAO_PROPORCAO] == PROPORCAO_ESTICADA);   // valor ruim: ignora
    // O botão passa por todos os valores e volta ao primeiro. O que ele grava é lido de volta.
    static const int TOTAL[OPCOES] = { 5, 2, 2 };
    for (ImagemOpcao o = 0; o < OPCOES; o++) {
        i.valor[o] = 0;
        for (int v = 0; v < TOTAL[o]; v++) {
            Imagem lida;
            CONFERIR(i.valor[o] == v && imagem_texto(&i, o)[0] && imagem_nome(o)[0]);
            CONFERIR(ajuste_gravar(jogo, imagem_chave(o), imagem_valor(&i, o)));
            imagem_ler(&lida, jogo, geral, "snes", FILTRO_SUAVE);
            CONFERIR(lida.valor[o] == v);
            imagem_proximo(&i, o);
        }
        CONFERIR(i.valor[o] == 0);
    }
}

static void testar_borda(void)
{
    enum { L = 160, A = 144, LINHA = 256 };
    static uint16_t img[A * LINHA];
    BordaCor b;
    // Uma cor só, já no primeiro quadro. O que está fora da imagem (fim de cada linha) não conta.
    for (int y = 0; y < A; y++)
        for (int x = 0; x < LINHA; x++)
            img[y * LINHA + x] = x < L ? 0xF800 : 0xFFFF;
    borda_iniciar(&b);
    borda_quadro(&b, img, L, A, LINHA);
    CONFERIR(b.cor[0] >> 8 == 255 && b.cor[1] == 0 && b.cor[2] == 0);
    // Metade preta, metade branca: cinza médio.
    for (int y = 0; y < A; y++)
        for (int x = 0; x < L; x++)
            img[y * LINHA + x] = y < A / 2 ? 0 : 0xFFFF;
    borda_iniciar(&b);
    borda_quadro(&b, img, L, A, LINHA);
    for (int i = 0; i < 3; i++)
        CONFERIR(b.cor[i] >> 8 == 127);
    // Preto e branco se alternando a cada quadro: a borda não pisca.
    int menor = 255, maior = 0;
    for (int q = 0; q < 600; q++) {
        memset(img, q / 8 % 2 ? 0xFF : 0, sizeof img);
        borda_quadro(&b, img, L, A, LINHA);
        if (q > 100) {
            menor = b.cor[0] >> 8 < menor ? b.cor[0] >> 8 : menor;
            maior = b.cor[0] >> 8 > maior ? b.cor[0] >> 8 : maior;
        }
    }
    CONFERIR(maior - menor < 70);
    // Mudança de cena: chega à cor nova em uns 2 segundos.
    memset(img, 0xFF, sizeof img);
    for (int q = 0; q < 120; q++)
        borda_quadro(&b, img, L, A, LINHA);
    CONFERIR(b.cor[0] >> 8 >= 253);
}

static void testar_lista(void)
{
    Lista l;
    CONFERIR(lista_carregar(&l, "./roms-vazia/nes", "nes") == 0 && access("roms-vazia/nes", F_OK) == 0);
    lista_liberar(&l);
    static const char *const NOMES[] = { "b.nes", "A.NES", "c.txt", "._a.nes", "é.nes" };
    for (int i = 0; i < 5; i++) {
        char caminho[64];
        snprintf(caminho, sizeof caminho, "./roms-vazia/nes/%s", NOMES[i]);
        fclose(fopen(caminho, "w"));
    }
    mkdir("./roms-vazia/nes/pasta.nes", 0777);
    CONFERIR(lista_carregar(&l, "./roms-vazia/nes", "nes") == 3);
    IGUAL(l.nomes[0], "A.NES");
    IGUAL(l.nomes[1], "b.nes");
    lista_liberar(&l);
    CONFERIR(lista_carregar(&l, "./pedido-que-nao-existe\0", "nes") >= 0);
    lista_liberar(&l);
}

static void testar_ritmo(void)
{
    // Jogo de 60: um quadro por vblank. PAL: 50 quadros a cada 59,83.
    Ritmo r;
    ritmo_iniciar(&r, 60.0988f, 100);
    CONFERIR(ritmo_proximo(&r, 100) == 101 && ritmo_proximo(&r, 101) == 102);
    CONFERIR(ritmo_proximo(&r, 104) == 103);   // atraso pequeno: compensa
    CONFERIR(ritmo_proximo(&r, 200) == 200);   // atraso grande: esquece
    ritmo_iniciar(&r, 50.007f, 0);
    uint32_t v = 0;
    for (int i = 0; i < 500; i++)
        v = ritmo_proximo(&r, v);
    CONFERIR(abs((int)v - 598) <= 1);

    Medidor m;
    medidor_iniciar(&m);
    CONFERIR(medidor_fps(&m) == 0 && medidor_ms(&m) == 0);
    int janelas = 0;
    for (int i = 0; i < 1000; i++)
        janelas += medidor_quadro(&m, 1.0 / 40, 20);
    CONFERIR(janelas == 2 && fabsf(m.fps_janela - 40) < 0.2f && fabsf(medidor_fps(&m) - 40) < 0.1f);
    CONFERIR(fabsf(medidor_ms(&m) - 20) < 0.01f);
}

// O laço do app/ctr/main.c com o pulo de quadros: um quadro desenhado leva `desenhado` atualizações da
// tela, um pulado leva `pulado`. Devolve a velocidade do jogo (1: normal) e quantos quadros desenhou.
static float simular_pulo(bool pular, double desenhado, double pulado, float *na_tela)
{
    Ritmo r;
    ritmo_iniciar(&r, 60.0988f, 0);
    double agora = 0;
    int desenhados = 0, seguidos = 0;
    const int total = 3000;
    for (int i = 0; i < total; i++) {
        bool pulou = pular && ritmo_pular(&r, (uint32_t)agora);
        agora += pulou ? pulado : desenhado;
        desenhados += !pulou;
        seguidos = pulou ? seguidos + 1 : 0;
        CONFERIR(seguidos <= PULO_MAX);
        uint32_t alvo = ritmo_proximo(&r, (uint32_t)agora);
        if (agora < alvo)
            agora = alvo;
    }
    *na_tela = (float)desenhados / total;
    return (float)(total / agora);
}

static void testar_pulo(void)
{
    float tela;
    CONFERIR(simular_pulo(true, 0.8, 0.5, &tela) > 0.999f && tela == 1.0f);      // no tempo: não pula nada
    CONFERIR(simular_pulo(false, 1.4, 0.6, &tela) < 0.72f && tela == 1.0f);      // desligado: câmera lenta
    float v = simular_pulo(true, 1.4, 0.6, &tela);
    printf("pulo, quadro de 1,4 e pulado de 0,6: velocidade %.2f, desenhados %.2f\n", v, tela);
    CONFERIR(v > 0.99f && tela > 0.45f && tela < 0.6f);
    v = simular_pulo(true, 2.5, 0.6, &tela);
    printf("pulo, quadro de 2,5 e pulado de 0,6: velocidade %.2f, desenhados %.2f\n", v, tela);
    CONFERIR(v > 0.88f && tela > 0.24f && tela < 0.3f);
    // Nem pulando dá: ainda assim um quadro em cada quatro aparece.
    v = simular_pulo(true, 3.0, 1.5, &tela);
    CONFERIR(v < 0.7f && tela > 0.24f && tela < 0.4f);
}

// Simula a fila do ndsp: o jogo produz um pedaço por quadro e o DSP consome sem parar.
// Mesmas contas de app/ctr/audio.c. Devolve quantas vezes a fila esvaziou depois do começo.
static int simular_som(float fps, int travada_ms, float *taxa_min, float *taxa_max)
{
    const float taxa = 32000 * TELA_HZ / 60.0988f, pedaco = 32000 / 60.0988f, alvo = 3 * pedaco;
    float fila = 0, ajuste = 1;
    SomTaxa s;
    som_iniciar(&s, alvo);
    int vazia = 0;
    bool tocando = false;
    *taxa_min = 9;
    *taxa_max = 0;
    for (int i = 0; i < 6000; i++) {
        float intervalo = 1.0f / fps + (i == 3000 ? travada_ms / 1000.0f : 0);
        if (i % 7 == 0) intervalo += 0.003f;      // quadros nunca são perfeitamente iguais
        if (i % 7 == 1) intervalo -= 0.003f;
        if (tocando) {
            fila -= taxa * ajuste * intervalo;
            if (fila <= 0) {
                fila = 0;
                tocando = false;
                vazia += i > 300;
            }
        }
        fila += pedaco;
        if (!tocando) {
            if (fila < alvo) continue;
            s.fila = fila;
            tocando = true;
        }
        ajuste = som_taxa(&s, fila, alvo, intervalo * TELA_HZ);
        if (i > 300 && i < 3000) {
            if (ajuste < *taxa_min) *taxa_min = ajuste;
            if (ajuste > *taxa_max) *taxa_max = ajuste;
        }
    }
    return vazia;
}

static void testar_som(void)
{
    float menor, maior;
    int vazia = simular_som(TELA_HZ, 0, &menor, &maior);
    printf("som a 60: fila vazia %d vezes, taxa de %.4f a %.4f\n", vazia, menor, maior);
    CONFERIR(vazia == 0 && menor >= 0.995f && maior <= 1.0051f);
    CONFERIR(simular_som(TELA_HZ, 25, &menor, &maior) == 0);    // um engasgo de 25 ms não se ouve
    CONFERIR(simular_som(TELA_HZ, 200, &menor, &maior) == 1);   // um de 200 ms corta só uma vez
    for (int fps = 58; fps >= 34; fps -= 4) {
        vazia = simular_som((float)fps, 0, &menor, &maior);
        printf("som a %d: fila vazia %d vezes, taxa de %.4f a %.4f\n", fps, vazia, menor, maior);
        CONFERIR(vazia == 0);
    }
}

static void testar_ajustes(void)
{
    char a[AJUSTE_ARQUIVO_MAX], v[16], curto[8], texto[64] = { 0 };
    CONFERIR(ajuste_arquivo_do_jogo(a, sizeof a, ".", "snes", "sdmc:/r/Ação (1).sfc"));
    IGUAL(a, "./jogos/snes/Ação (1).sfc.ini");
    CONFERIR(!ajuste_arquivo_do_jogo(curto, sizeof curto, ".", "snes", "sdmc:/r/a.sfc"));
    CONFERIR(!ajuste_ler(a, "aviso_lento", v, sizeof v));
    CONFERIR(ajuste_gravar(a, "aviso_lento", "continuar") && ajuste_ler(a, "aviso_lento", v, sizeof v));
    IGUAL(v, "continuar");
    // Troca uma chave e mantém as outras e os comentários, mesmo num arquivo escrito no Windows.
    FILE *f = fopen(a, "wb");
    fputs("# meu\r\naviso_lento=voltar\r\noutra=1\r\naviso_lento_x=2", f);
    fclose(f);
    CONFERIR(ajuste_ler(a, "aviso_lento", v, sizeof v));
    IGUAL(v, "voltar");
    CONFERIR(ajuste_gravar(a, "aviso_lento", "continuar") && ajuste_gravar(a, "pular_quadros", "nao"));
    f = fopen(a, "rb");
    size_t n = fread(texto, 1, sizeof texto - 1, f);
    fclose(f);
    texto[n < 5 ? 0 : 5] = '\0';
    IGUAL(texto, "# meu");
    CONFERIR(ajuste_ler(a, "outra", v, sizeof v) && strcmp(v, "1") == 0);
    CONFERIR(ajuste_ler(a, "aviso_lento_x", v, sizeof v) && strcmp(v, "2") == 0);
    CONFERIR(ajuste_ler(a, "aviso_lento", v, sizeof v) && strcmp(v, "continuar") == 0);
    CONFERIR(ajuste_ler(a, "pular_quadros", v, sizeof v) && strcmp(v, "nao") == 0);
    CONFERIR(!ajuste_ler(a, "aviso_lento", v, 4));       // não cabe: não vale pela metade
    // Arquivo grande demais: não lê e não estraga.
    f = fopen(a, "wb");
    for (int i = 0; i < AJUSTES_TAMANHO_MAX; i++)
        fputc('x', f);
    fclose(f);
    CONFERIR(!ajuste_ler(a, "aviso_lento", v, sizeof v) && !ajuste_gravar(a, "aviso_lento", "continuar"));
    CONFERIR(tamanho(a) == AJUSTES_TAMANHO_MAX);
    CONFERIR(!ajuste_gravar("", "a", "b"));
}

int main(int argc, char **argv)
{
    if (argc != 2 || chdir(argv[1]) != 0)
        return 1;                  // precisa de uma pasta temporária vazia
    testar_pedido();
    testar_argumentos();
    testar_caminhos();
    testar_saves();
    testar_sistemas();
    testar_escala();
    testar_imagem();
    testar_borda();
    testar_lista();
    testar_ritmo();
    testar_pulo();
    testar_ajustes();
    testar_som();
    printf("unidade: %d conferidos, %d falhas\n", conferidos, falhas);
    return falhas != 0;
}
