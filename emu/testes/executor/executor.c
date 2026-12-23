// Roda um núcleo libretro no Linux, sem tela, e informa o resultado para o rodar.py conferir.
// Usa a mesma ponte com o núcleo que o app do 3DS (app/comum/nucleo.c).
//
// Uso: executor <rom> <quadros> [opções]
//   --botao Q:NOME[:N]   aperta NOME do quadro Q por N quadros (padrão 5)
//   --ppm ARQUIVO        guarda a última imagem
//   --state              salva o estado, roda 60 quadros, volta e confere se dá a mesma imagem
//   --mudar N            conta os quadros em que a imagem mudou (o rodar.py cobra pelo menos N)
//   --opcao CHAVE=VALOR  troca uma opção do núcleo
//   --pular N            roda N quadros sem desenhar para cada um desenhado, como o pulo automático
//   --som N              o som mais alto tem de chegar a N, de 32767 (quem cobra é o rodar.py)
//   --avanco 2|3|max     avanço rápido, com a mesma regra do app: quais quadros aparecem e o som reduzido
//   --state-em ARQUIVO   grava o state no fim, como o app, e informa a imagem de 60 quadros depois
//   --state-de ARQUIVO   roda os quadros, carrega o state e informa a imagem de 60 quadros depois. O rodar.py
//                        faz isso em outro processo, como quem abre o jogo no dia seguinte
//   --reabrir            fecha o jogo, abre de novo e confere se dá a mesma imagem
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "miniatura.h"
#include "nucleo.h"
#include "ritmo.h"
#include "velocidade.h"

#define LADO_MAX 512
#define BOTOES_MAX 32

static uint16_t imagem[LADO_MAX * LADO_MAX];
static unsigned largura, altura, imagens, desenhados, pular;
static unsigned long long som_total;
static int som_pico;
static Velocidade velocidade = { .avanco = AVANCO_2X };
static bool pula_no_avanco;        // o app só deixa de desenhar no núcleo em SNES e Mega Drive
static unsigned escondidos;        // seguidos
static SomReduzido reduzido;
static unsigned quadro;
static unsigned mudancas, ultima_mudanca;
static struct { unsigned inicio, fim; int id; } botoes[BOTOES_MAX];
static int botoes_total;

static void falhar(const char *motivo)
{
    printf("erro=%s\n", motivo);
    exit(2);
}

static void video(const uint16_t *dados, unsigned l, unsigned a, size_t passo)
{
    imagens++;
    if (!dados)
        return;
    if (l > LADO_MAX || a > LADO_MAX)
        falhar("imagem grande demais");
    desenhados++;
    largura = l;
    altura = a;
    for (unsigned y = 0; y < a; y++)
        memmove(imagem + y * l, (const uint8_t *)dados + y * passo, l * 2);
}

static void audio(const int16_t *amostras, size_t quadros)
{
    static int16_t menos[4096];
    if (velocidade.avancando) {
        if (quadros > 2048)
            falhar("som demais de uma vez");
        quadros = som_reduzir(&reduzido, amostras, quadros, menos);
        amostras = menos;
    }
    som_total += quadros;
    for (size_t i = 0; i < quadros * 2; i++)
        if (abs(amostras[i]) > som_pico)
            som_pico = abs(amostras[i]);
}

static uint16_t apertados(void)
{
    uint16_t b = 0;
    for (int i = 0; i < botoes_total; i++)
        if (quadro >= botoes[i].inicio && quadro < botoes[i].fim)
            b |= 1u << botoes[i].id;
    return b;
}

static void aviso(bool erro, const char *texto) { printf("%s=%s\n", erro ? "log_erro" : "log_aviso", texto); }

static const NucleoSaidas SAIDAS = { .video = video, .audio = audio, .botoes = apertados, .aviso = aviso };

static unsigned long long resumo(void)
{
    unsigned long long h = 14695981039346656037ull;   // FNV-1a da imagem e do tamanho dela
    const uint8_t *p = (const uint8_t *)imagem;
    for (size_t i = 0; i < (size_t)largura * altura * 2; i++)
        h = (h ^ p[i]) * 1099511628211ull;
    return (h ^ largura) * 1099511628211ull ^ altura;
}

// `faltam`: quantos quadros vêm depois deste. O último de cada rodada é sempre desenhado, para a imagem
// final ser a mesma sem pular.
static void um_quadro(unsigned faltam)
{
    if (velocidade.avancando) {
        // No máximo, faz de conta que a tela atualiza a cada 7 quadros do jogo.
        bool mostrar = velocidade_mostrar(&velocidade, escondidos, quadro % 7 == 0) || faltam == 0;
        escondidos = mostrar ? 0 : escondidos + 1;
        nucleo_pular(!mostrar && pula_no_avanco);
    } else {
        nucleo_pular(pular && faltam % (pular + 1) != 0);
    }
    nucleo_quadro();
    quadro++;
}

static void rodar(unsigned n)
{
    while (n--)
        um_quadro(n);
}

// Como rodar(), mas olhando a imagem a cada quadro.
static void rodar_contando(unsigned n)
{
    unsigned long long anterior = 0;
    for (unsigned i = 0; i < n; i++) {
        um_quadro(n - 1 - i);
        unsigned long long h = resumo();
        if (i && h != anterior) {
            mudancas++;
            ultima_mudanca = quadro;
        }
        anterior = h;
    }
}

static void ligar_avanco(const char *texto)
{
    velocidade.avancando = true;
    if (strcmp(texto, "2") == 0) velocidade.avanco = AVANCO_2X;
    else if (strcmp(texto, "3") == 0) velocidade.avanco = AVANCO_3X;
    else if (strcmp(texto, "max") == 0) velocidade.avanco = AVANCO_MAXIMO;
    else falhar("--avanco inválido");
    float vezes = velocidade_vezes(&velocidade);
    som_reduzido_iniciar(&reduzido, vezes > 0 ? vezes : 7);
}

static void usar_estado(const char *salvar, const char *carregar, const Sistema *s)
{
    if (salvar) {
        static Miniatura mini;
        miniatura_fazer(&mini, s, imagem, largura, altura, largura);
        EstadoResultado r = nucleo_estado_salvar(salvar, 1, &mini);
        if (r != ESTADO_OK)
            falhar(estado_mensagem(r));
    } else {
        EstadoResultado r = nucleo_estado_carregar(carregar);
        if (r != ESTADO_OK)
            falhar(estado_mensagem(r));
    }
    int guardados = botoes_total;
    botoes_total = 0;              // o outro processo não sabe em que quadro o roteiro dos botões estava
    rodar(60);
    botoes_total = guardados;
    printf("state_arquivo=%016llx\n", resumo());
}

static double segundos(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void ler_opcao(char *texto)
{
    char *igual = strchr(texto, '=');
    if (!igual)
        falhar("--opcao inválida");
    *igual = '\0';
    if (!nucleo_opcao(texto, igual + 1))
        falhar("opções demais");
}

static void ler_botao(const char *texto)
{
    static const char *const NOMES[] = { "B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R" };
    unsigned inicio, duracao = 5;
    char nome[16];
    if (botoes_total == BOTOES_MAX || sscanf(texto, "%u:%15[A-Z]:%u", &inicio, nome, &duracao) < 2)
        falhar("--botao inválido");
    for (int i = 0; i < 12; i++)
        if (strcmp(nome, NOMES[i]) == 0) {
            botoes[botoes_total].inicio = inicio;
            botoes[botoes_total].fim = inicio + duracao;
            botoes[botoes_total++].id = i;
            return;
        }
    falhar("botão desconhecido");
}

// As ROMs de teste usam o código ASCII como número do bloco de letra, então o texto da tela
// pode ser lido direto da memória de vídeo.
static void mostrar_texto(void)
{
    size_t n = 0;
    const uint8_t *mapa = strcmp(NUCLEO.id, "gambatte") == 0 ? nucleo_memoria("", 0x9800, &n)
                                                              : nucleo_memoria("NTARAM", 0, &n);
    if (!mapa || n < 960)
        return;
    printf("texto=");
    bool espaco = true;
    for (int i = 0; i < 960; i++) {
        bool visivel = mapa[i] > 32 && mapa[i] < 127;
        if (i % 32 == 0 && !espaco) {
            putchar(' ');
            espaco = true;
        }
        if (visivel)
            putchar(mapa[i]);
        else if (!espaco)
            putchar(' ');
        espaco = !visivel;
    }
    putchar('\n');
}

static void mostrar_codigo_blargg(void)
{
    size_t n = 0;
    const uint8_t *m = nucleo_memoria("", 0x6000, &n);
    if (m && n >= 4 && m[1] == 0xDE && m[2] == 0xB0 && m[3] == 0x61)
        printf("codigo=%u\n", m[0]);
}

static void gravar_ppm(const char *arquivo)
{
    FILE *f = fopen(arquivo, "wb");
    if (!f)
        falhar("não consegui gravar a imagem");
    fprintf(f, "P6\n%u %u\n255\n", largura, altura);
    for (size_t i = 0; i < (size_t)largura * altura; i++) {
        unsigned c = imagem[i], r = c >> 11, g = c >> 5 & 63, b = c & 31;
        fputc(r * 255 / 31, f);
        fputc(g * 255 / 63, f);
        fputc(b * 255 / 31, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "uso: executor <rom> <quadros> [--botao Q:NOME[:N]] [--ppm ARQUIVO] [--state] [--reabrir]"
                        " [--mudar N] [--pular N] [--som N] [--opcao CHAVE=VALOR]"
                        " [--avanco 2|3|max] [--state-em ARQUIVO] [--state-de ARQUIVO]\n");
        return 1;
    }
    const char *rom = argv[1], *ppm = NULL, *state_em = NULL, *state_de = NULL;
    unsigned quadros = (unsigned)atoi(argv[2]);
    bool state = false, reabrir = false, contar = false;
    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--botao") == 0 && i + 1 < argc) ler_botao(argv[++i]);
        else if (strcmp(argv[i], "--ppm") == 0 && i + 1 < argc) ppm = argv[++i];
        else if (strcmp(argv[i], "--opcao") == 0 && i + 1 < argc) ler_opcao(argv[++i]);
        else if (strcmp(argv[i], "--mudar") == 0 && i + 1 < argc) { contar = true; i++; }
        else if (strcmp(argv[i], "--pular") == 0 && i + 1 < argc) pular = (unsigned)atoi(argv[++i]);
        else if (strcmp(argv[i], "--som") == 0 && i + 1 < argc) i++;
        else if (strcmp(argv[i], "--avanco") == 0 && i + 1 < argc) ligar_avanco(argv[++i]);
        else if (strcmp(argv[i], "--state-em") == 0 && i + 1 < argc) state_em = argv[++i];
        else if (strcmp(argv[i], "--state-de") == 0 && i + 1 < argc) state_de = argv[++i];
        else if (strcmp(argv[i], "--state") == 0) state = true;
        else if (strcmp(argv[i], "--reabrir") == 0) reabrir = true;
        else falhar("opção desconhecida");
    }

    NucleoErro erro = nucleo_abrir(rom, ".", &SAIDAS);
    if (erro != NUCLEO_OK) {
        printf("abertura=%d\n", erro);
        return 3;
    }
    const Sistema *sistema = sistema_da_rom(rom);
    pula_no_avanco = sistema && sistema->pesado && nucleo_sabe_pular();
    double inicio = segundos();
    if (contar)
        rodar_contando(quadros);
    else
        rodar(quadros);
    double tempo = segundos() - inicio;
    const struct retro_system_av_info *av = nucleo_av();
    unsigned long long final = resumo();
    printf("nucleo=%s %s\n", nucleo_nome(), nucleo_versao());
    printf("imagem=%ux%u\nhash=%016llx\nimagens=%u\ndesenhados=%u\n", largura, altura, final,
           imagens, desenhados);
    printf("taxa=%.0f\nfps=%.3f\nsom=%llu\nsom_pico=%d\n", av->timing.sample_rate, av->timing.fps, som_total, som_pico);
    printf("velocidade=%.0f\n", quadros / tempo);   // quadros por segundo, sem esperar a tela
    if (contar)
        printf("mudancas=%u\nultima_mudanca=%u\n", mudancas, ultima_mudanca);
    printf("sram=%zu\n", retro_get_memory_size(RETRO_MEMORY_SAVE_RAM));
    mostrar_codigo_blargg();
    mostrar_texto();
    if (ppm)
        gravar_ppm(ppm);

    if (state_em || state_de)
        usar_estado(state_em, state_de, sistema);
    if (state) {
        size_t n = retro_serialize_size();
        void *dados = malloc(n);
        if (!n || !dados || !retro_serialize(dados, n))
            falhar("não consegui salvar o estado");
        unsigned volta = quadro;
        rodar(60);
        unsigned long long antes = resumo();
        quadro = volta;
        if (!retro_unserialize(dados, n))
            falhar("não consegui carregar o estado");
        rodar(60);
        printf("state=%s\n", resumo() == antes ? "ok" : "diferente");
        free(dados);
    }
    nucleo_fechar();

    if (reabrir) {
        quadro = 0;
        if (nucleo_abrir(rom, ".", &SAIDAS) != NUCLEO_OK)
            falhar("não reabriu");
        rodar(quadros);
        printf("reabrir=%s\n", resumo() == final ? "ok" : "diferente");
        nucleo_fechar();
    }
    return 0;
}
