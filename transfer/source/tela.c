#include "tela.h"
#include "qr.h"
#include "texto.h"

#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <string.h>

#define LARGURA_CIMA  400
#define LARGURA_BAIXO 320
#define MARGEM        10
#define QR_AREA       200 // o que sobra da altura de 240 depois do endereço
#define QR_TOPO       4
#define BARRA_X       20

// O mesmo que C2D_Color32, mas aceito numa tabela constante.
#define COR(r, g, b) (0xFF000000u | (b) << 16 | (g) << 8 | (r))
#define COR_FUNDO    COR(0x16, 0x1B, 0x26)
#define COR_TEXTO    COR(0xFF, 0xFF, 0xFF)
#define COR_APAGADO  COR(0xA6, 0xB0, 0xC3)
#define COR_CLARO    COR(0xFF, 0xFF, 0xFF)
#define COR_ESCURO   COR(0x00, 0x00, 0x00)
#define COR_TRILHO   COR(0x2E, 0x38, 0x4D)
#define COR_VERMELHO COR(0xFF, 0x6B, 0x6B)
#define COR_AMARELO  COR(0xFF, 0xC8, 0x57)
#define COR_VERDE    COR(0x5B, 0xD6, 0x8A)
#define COR_AZUL     COR(0x5A, 0xB4, 0xFF)

static C3D_RenderTarget *s_cima, *s_baixo;
static C2D_TextBuf s_letras;
static bool s_gfx, s_c3d, s_c2d;
static Qr s_qr;
static char s_qr_texto[ENDERECO_TAMANHO];

bool tela_iniciar(void)
{
    gfxInitDefault();
    s_gfx = true;
    s_c3d = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    s_c2d = s_c3d && C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    if (!s_c2d)
        return false;
    C2D_Prepare();

    s_cima = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    s_baixo = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    s_letras = C2D_TextBufNew(512);
    return s_cima && s_baixo && s_letras;
}

void tela_encerrar(void)
{
    if (s_letras)
        C2D_TextBufDelete(s_letras);
    s_letras = NULL;
    if (s_c2d)
        C2D_Fini();
    if (s_c3d)
        C3D_Fini();
    if (s_gfx)
        gfxExit();
    s_c2d = s_c3d = s_gfx = false;
}

// Texto centralizado, com y no topo da linha. Diminui a letra se não couber na largura.
static void escrever(const char *texto, int largura_tela, float y, float escala, u32 cor)
{
    C2D_Text t;
    C2D_TextParse(&t, s_letras, texto);
    C2D_TextOptimize(&t);

    float largura;
    C2D_TextGetDimensions(&t, escala, escala, &largura, NULL);
    float limite = largura_tela - 2 * MARGEM;
    if (largura > limite)
        escala *= limite / largura;
    C2D_DrawText(&t, C2D_AlignCenter | C2D_WithColor, largura_tela / 2.0f, y, 0, escala, escala, cor);
}

// Para textos longos: quebra em linhas em vez de diminuir a letra.
static void escrever_linhas(const char *texto, int largura_tela, float y, float escala, u32 cor)
{
    C2D_Text t;
    C2D_TextParse(&t, s_letras, texto);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_AlignCenter | C2D_WithColor | C2D_WordWrap, largura_tela / 2.0f, y, 0, escala, escala, cor,
                 (float)(largura_tela - 2 * MARGEM));
}

static void desenhar_qr(const char *endereco)
{
    if (strcmp(s_qr_texto, endereco) != 0) {
        strlcpy(s_qr_texto, endereco, sizeof s_qr_texto);
        qr_gerar(&s_qr, endereco);
    }

    // Tudo em pixels inteiros, para as bordas dos módulos saírem nítidas.
    int modulo = qr_modulo(&s_qr, QR_AREA);
    int total = modulo * (s_qr.lado + 2 * QR_BORDA);
    int esquerda = (LARGURA_CIMA - total) / 2;
    C2D_DrawRectSolid(esquerda, QR_TOPO, 0, total, total, COR_CLARO);

    esquerda += modulo * QR_BORDA;
    int topo = QR_TOPO + modulo * QR_BORDA;
    for (int y = 0; y < s_qr.lado; y++) {
        for (int x = 0; x < s_qr.lado;) {
            // Módulos escuros vizinhos viram um retângulo só.
            int fim = x;
            while (qr_escuro(&s_qr, fim, y)) // fora do QR Code é sempre claro
                fim++;
            if (fim > x)
                C2D_DrawRectSolid(esquerda + x * modulo, topo + y * modulo, 0,
                                  (fim - x) * modulo, modulo, COR_ESCURO);
            x = fim + 1;
        }
    }
}

static const char *aviso(RedeMotivo motivo)
{
    switch (motivo) {
    case REDE_PROCURANDO:      return "Procurando a rede...";
    case REDE_WIFI_DESLIGADO:  return "Ligue o Wi-Fi do 3DS";
    case REDE_NAO_LOCAL:       return "Esta rede não é local";
    case REDE_PORTAS_OCUPADAS: return "Portas 8080 a 8089 ocupadas";
    case REDE_FALHOU:          break;
    }
    return "A rede do 3DS falhou";
}

static void desenhar_cima(const RedeSituacao *rede)
{
    if (rede->endereco[0]) {
        desenhar_qr(rede->endereco);
        if (!rede->ftp_endereco[0]) {
            escrever(rede->endereco, LARGURA_CIMA, 207, 0.9f, COR_TEXTO);
            return;
        }
        // Duas linhas no lugar de uma: sobram 38 pixels embaixo do QR Code.
        escrever(rede->endereco, LARGURA_CIMA, 202, 0.62f, COR_TEXTO);
        escrever(rede->ftp_endereco, LARGURA_CIMA, 220, 0.62f, COR_TEXTO);
        return;
    }
    escrever(aviso(rede->motivo), LARGURA_CIMA, 90, 1.1f, COR_TEXTO);
    if (rede->motivo != REDE_PROCURANDO)
        escrever("Tentando de novo a cada 2 segundos", LARGURA_CIMA, 132, 0.65f, COR_APAGADO);
}

static void desenhar_ritmo(const EnvioSituacao *envio)
{
    char texto[96], velocidade[32];
    texto_mb(velocidade, sizeof velocidade, envio->bytes_por_s);
    snprintf(texto, sizeof texto, "%s/s", velocidade);
    escrever(texto, LARGURA_BAIXO, 138, 0.9f, COR_TEXTO);

    if (envio->faltam < 0)
        strlcpy(texto, "Pelo FTP", sizeof texto);
    else if (envio->faltam == 0)
        strlcpy(texto, "Último da fila", sizeof texto);
    else
        snprintf(texto, sizeof texto, envio->faltam == 1 ? "Falta %d na fila" : "Faltam %d na fila", envio->faltam);
    escrever(texto, LARGURA_BAIXO, 172, 0.65f, COR_TEXTO);
    escrever("B cancela o envio    START sai", LARGURA_BAIXO, 206, 0.65f, COR_APAGADO);
}

static void desenhar_recebendo(const EnvioSituacao *envio)
{
    char texto[96], recebidos[32], total[32];
    texto_encurtar(texto, sizeof texto, envio->nome, 34);
    escrever(texto, LARGURA_BAIXO, 58, 0.7f, COR_TEXTO);

    if (envio->total == 0) { // o FTP não diz o tamanho: sem barra
        texto_mb(recebidos, sizeof recebidos, envio->recebidos);
        snprintf(texto, sizeof texto, "%s recebidos", recebidos);
        escrever(texto, LARGURA_BAIXO, 98, 0.7f, COR_TEXTO);
        desenhar_ritmo(envio);
        return;
    }

    float parte = (float)envio->recebidos / envio->total;
    C2D_DrawRectSolid(BARRA_X, 88, 0, LARGURA_BAIXO - 2 * BARRA_X, 22, COR_TRILHO);
    C2D_DrawRectSolid(BARRA_X, 88, 0, (LARGURA_BAIXO - 2 * BARRA_X) * parte, 22, COR_AZUL);

    texto_mb(recebidos, sizeof recebidos, envio->recebidos);
    texto_mb(total, sizeof total, envio->total);
    snprintf(texto, sizeof texto, "%d%%   %s de %s", (int)(parte * 100), recebidos, total);
    escrever(texto, LARGURA_BAIXO, 116, 0.6f, COR_APAGADO);

    desenhar_ritmo(envio);
}

static void desenhar_fim(const EnvioSituacao *envio)
{
    char texto[96];
    snprintf(texto, sizeof texto, envio->gravados == 1 ? "%d arquivo recebido" : "%d arquivos recebidos", envio->gravados);
    escrever(texto, LARGURA_BAIXO, 66, 0.75f, COR_TEXTO);
    if (envio->falhas > 0) {
        snprintf(texto, sizeof texto, "%d com falha", envio->falhas);
        escrever(texto, LARGURA_BAIXO, 92, 0.75f, COR_VERMELHO);
        escrever_linhas(envio->erro, LARGURA_BAIXO, 124, 0.6f, COR_APAGADO);
    } else {
        texto_encurtar(texto, sizeof texto, envio->nome, 34);
        escrever(texto, LARGURA_BAIXO, 96, 0.6f, COR_APAGADO);
    }
}

static void desenhar_baixo(const RedeSituacao *rede, bool novo_3ds, bool log_ok)
{
    static const struct {
        const char *texto;
        u32 cor;
    } ESTADOS[] = {
        [REDE_SEM_REDE]     = {"Sem rede", COR_VERMELHO},
        [REDE_AGUARDANDO]   = {"Aguardando", COR_AMARELO},
        [REDE_CONECTADO]    = {"Conectado", COR_VERDE},
        [REDE_RECEBENDO]    = {"Recebendo", COR_AZUL},
        [REDE_CONCLUIDO]    = {"Concluído", COR_VERDE},
        [REDE_ENVIO_FALHOU] = {"O envio falhou", COR_VERMELHO},
    };
    const char *titulo = ESTADOS[rede->estado].texto;
    u32 cor = ESTADOS[rede->estado].cor;
    C2D_DrawRectSolid(0, 0, 0, LARGURA_BAIXO, 6, cor);

    if (rede->estado == REDE_ENVIO_FALHOU && rede->envio.cancelado)
        titulo = "Envio cancelado";

    if (rede->estado == REDE_RECEBENDO) {
        escrever(titulo, LARGURA_BAIXO, 16, 1.1f, cor);
        desenhar_recebendo(&rede->envio);
        return;
    }
    if (rede->estado == REDE_CONCLUIDO || rede->estado == REDE_ENVIO_FALHOU) {
        escrever(titulo, LARGURA_BAIXO, 20, 1.2f, cor);
        desenhar_fim(&rede->envio);
    } else if (rede->estado == REDE_SEM_REDE && rede->envio.fase == ENVIO_FALHOU) {
        // A rede caiu no meio de um envio.
        char nome[96];
        texto_encurtar(nome, sizeof nome, rede->envio.nome, 34);
        escrever(titulo, LARGURA_BAIXO, 20, 1.2f, cor);
        escrever("Este arquivo não chegou inteiro:", LARGURA_BAIXO, 72, 0.6f, COR_APAGADO);
        escrever(nome, LARGURA_BAIXO, 94, 0.7f, COR_TEXTO);
        escrever_linhas(rede->envio.erro, LARGURA_BAIXO, 124, 0.6f, COR_APAGADO);
    } else {
        escrever(titulo, LARGURA_BAIXO, 50, 1.5f, cor);
        escrever(novo_3ds ? "New 3DS" : "Old 3DS", LARGURA_BAIXO, 104, 0.8f, COR_APAGADO);
        escrever(!rede->ftp ? "FTP desligado: X liga" : rede->ftp_falhou ? "FTP: a porta 5000 está ocupada. X desliga"
                                                                         : "FTP ligado: X desliga",
                 LARGURA_BAIXO, 142, 0.65f, rede->ftp_falhou ? COR_AMARELO : COR_APAGADO);
    }
    escrever("START para sair", LARGURA_BAIXO, 176, 0.95f, COR_TEXTO);
    if (!log_ok)
        escrever("Sem acesso ao log no microSD", LARGURA_BAIXO, 212, 0.6f, COR_AMARELO);
}

void tela_desenhar(const RedeSituacao *rede, bool novo_3ds, bool log_ok)
{
    C2D_TextBufClear(s_letras);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

    C2D_TargetClear(s_cima, COR_FUNDO);
    C2D_SceneBegin(s_cima);
    desenhar_cima(rede);

    C2D_TargetClear(s_baixo, COR_FUNDO);
    C2D_SceneBegin(s_baixo);
    desenhar_baixo(rede, novo_3ds, log_ok);

    C3D_FrameEnd(0);
}
