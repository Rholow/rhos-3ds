/*
*   Seção Rede do menu do RH Luma.
*
*   Só lê, e só com a tela aberta: uma vez por segundo. Com o Wi-Fi desligado, nenhum serviço de rede é chamado.
*
*   Textos em CP850, como em menus.c: \xA2 = ó, \xC6 = ã, \x87 = ç
*/

#include <3ds.h>
#include "menus/rede.h"
#include "menus/jogo_atual.h"
#include "menu.h"
#include "draw.h"
#include "fmt.h"
#include "utils.h"
#include "minisoc.h"

// Estado da rede que o sistema deixa na memória compartilhada, o mesmo que o HOME Menu mostra
enum { REDE_INTERNET = 2, REDE_LOCAL_1 = 3, REDE_LOCAL_2 = 4, REDE_LOCAL_3 = 6, REDE_DESLIGADA = 7 };

#define SINAL_MAXIMO 3
#define COR_BARRA_VAZIA RGB565(0x06, 0x0C, 0x06)

typedef enum Situacao { WIFI_DESLIGADO, WIFI_SEM_CONEXAO, WIFI_LOCAL, WIFI_CONECTADO } Situacao;

typedef struct Leitura {
    Situacao situacao;
    u32 sinal;     // 0 a 3
    char nome[33]; // na letra do menu; vazio: não deu para ler
    u32 ip;        // 0: não deu para ler
} Leitura;

static bool consultaAberta = false;

// O nome vem em bytes, quase sempre UTF-8. O que a fonte não tem vira '?'
static void converterSsid(char *out, const u8 *ssid)
{
    u32 n = 0;
    for (u32 i = 0; i < 32 && ssid[i] != 0;)
    {
        u32 c = ssid[i++];
        u32 resto = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (resto != 0) c &= 0x3F >> resto;
        else if (c >= 0x80) c = 0xFFFF;

        for (; resto != 0 && i < 32 && (ssid[i] & 0xC0) == 0x80; resto--)
            c = (c << 6) | (ssid[i++] & 0x3F);

        char letra = letraDoMenu(resto != 0 || c > 0xFFFF ? 0xFFFF : (u16)c);
        if (letra != 0)
            out[n++] = letra;
    }
    out[n] = '\0';
}

static bool lerConexao(char *nome)
{
    static u8 ssid[33]; // o serviço escreve aqui, então não pode ficar na pilha

    // Abre e fecha a cada leitura: a conexão sem fio forçada depende da contagem do ac
    if (R_FAILED(acInit()))
        return OS_SharedConfig->network_state == REDE_INTERNET;

    u32 wifi = 0, estado = 0;
    bool conectado = R_SUCCEEDED(ACU_GetWifiStatus(&wifi)) && wifi > 0 && R_SUCCEEDED(ACU_GetStatus(&estado)) && estado != 1;
    if (conectado)
    {
        memset(ssid, 0, sizeof(ssid));
        if (R_SUCCEEDED(ACU_GetSSID((char *)ssid)))
            converterSsid(nome, ssid);
    }
    acExit();
    return conectado;
}

static void fecharConsulta(void)
{
    if (consultaAberta)
        miniSocExitConsulta();
    consultaAberta = false;
}

static u32 lerIp(void)
{
    if (!consultaAberta)
        consultaAberta = R_SUCCEEDED(miniSocInitConsulta());
    if (!consultaAberta)
        return 0;

    // Sem endereço, o sistema responde 0, -1 ou 127.x.x.x
    u32 ip = (u32)socGethostid();
    return ip == 0xFFFFFFFF || (ip & 0xFF) == 127 ? 0 : ip;
}

static void ler(Leitura *l)
{
    memset(l, 0, sizeof(*l));

    u8 rede = OS_SharedConfig->network_state;
    bool radioLigado = REG32(0x10140180) & 1; // o mesmo que "Ligar ou desligar a rede sem fio" lê

    if (rede == REDE_DESLIGADA || (!radioLigado && rede != REDE_INTERNET))
        l->situacao = WIFI_DESLIGADO;
    else if (lerConexao(l->nome))
        l->situacao = WIFI_CONECTADO;
    else
        l->situacao = rede == REDE_LOCAL_1 || rede == REDE_LOCAL_2 || rede == REDE_LOCAL_3 ? WIFI_LOCAL : WIFI_SEM_CONEXAO;

    if (l->situacao == WIFI_CONECTADO)
    {
        u32 sinal = osGetWifiStrength();
        l->sinal = sinal > SINAL_MAXIMO ? SINAL_MAXIMO : sinal;
        l->ip = lerIp();
    }
    else
        fecharConsulta();
}

// Completa com espaços, para apagar o valor anterior
static u32 desenharLinha(u32 posY, const char *item, u32 cor, const char *valor)
{
    Draw_DrawString(10, posY, COLOR_WHITE, item);
    Draw_DrawFormattedString(10 + 11 * SPACING_X, posY, cor, "%-40s", valor);
    return posY + SPACING_Y;
}

static u32 desenharSinal(u32 posY, const Leitura *l)
{
    static const char *const nomes[SINAL_MAXIMO + 1] = { "muito fraco", "fraco", "m\x82" "dio", "bom" };

    if (l->situacao != WIFI_CONECTADO)
        return desenharLinha(posY, "Sinal:", COLOR_WHITE, "-");

    char texto[41];
    sprintf(texto, "    %d de %d (%s)", (int)l->sinal, SINAL_MAXIMO, nomes[l->sinal]);
    desenharLinha(posY, "Sinal:", COLOR_WHITE, texto);

    u32 cor = l->sinal == SINAL_MAXIMO ? COLOR_GREEN : l->sinal == 0 ? COLOR_RED : COLOR_WHITE;
    for (u32 i = 0; i < SINAL_MAXIMO; i++)
    {
        u32 altura = 3 * (i + 1);
        Draw_FillRect(10 + 11 * SPACING_X + 6 * i, posY + 9 - altura, 4, altura, i < l->sinal ? cor : COR_BARRA_VAZIA);
    }
    return posY + SPACING_Y;
}

static void desenhar(const Leitura *l)
{
    static const struct { u32 cor; const char *texto; } situacoes[] = {
        [WIFI_DESLIGADO]   = { COLOR_RED,   "Wi-Fi desligado" },
        [WIFI_SEM_CONEXAO] = { COLOR_WHITE, "Wi-Fi ligado, sem conex\xC6o" },
        [WIFI_LOCAL]       = { COLOR_WHITE, "Em jogo local, sem internet" },
        [WIFI_CONECTADO]   = { COLOR_GREEN, "Conectado" },
    };
    bool conectado = l->situacao == WIFI_CONECTADO;
    const char *falta = conectado ? "n\xC6o foi poss\xA1vel ler" : "-";

    char ip[16];
    const u8 *n = (const u8 *)&l->ip;
    sprintf(ip, "%hhu.%hhu.%hhu.%hhu", n[0], n[1], n[2], n[3]);

    Draw_DrawString(10, 10, COLOR_TITLE, "Rede");

    u32 posY = desenharLinha(30, "Situa\x87\xC6o:", situacoes[l->situacao].cor, situacoes[l->situacao].texto);
    posY = desenharSinal(posY, l);
    posY = desenharLinha(posY, "IP:", COLOR_WHITE, l->ip != 0 ? ip : falta);
    posY = desenharLinha(posY, "Nome:", COLOR_WHITE, l->nome[0] != '\0' ? l->nome : falta);

    posY = Draw_DrawString(10, posY + SPACING_Y, COLOR_TITLE, "Dicas para o roteador\n");
    posY = Draw_DrawString(10, posY, COLOR_WHITE,
        "- Rede de 2,4 GHz separada da de 5 GHz\n"
        "- Seguran\x87" "a WPA2-AES, sem WPA3 nem modo misto\n"
        "- Canal 1, 6 ou 11\n"
        "- Largura de canal de 20 MHz\n"
        "- Modo b/g/n\n\n"
        "Sinal fraco mesmo perto do roteador pode ser o\n"
        "cabo da antena, dentro do console.\n\n");
    Draw_DrawString(10, posY, COLOR_WHITE, "Atualiza a cada segundo. Aperte B para voltar.");

    Draw_FlushFramebuffer();
}

void RedeMenu_Mostrar(void)
{
    u32 pressed;

    do
    {
        Leitura leitura;
        ler(&leitura);

        Draw_Lock();
        desenhar(&leitura);
        Draw_Unlock();

        // Outros botões não adiantam a próxima leitura
        u64 inicio = svcGetSystemTick();
        do
            pressed = waitInputWithTimeout(50);
        while (!(pressed & KEY_B) && !menuShouldExit && svcGetSystemTick() - inicio < SYSCLOCK_ARM11);
    }
    while (!(pressed & KEY_B) && !menuShouldExit);

    fecharConsulta();
}
