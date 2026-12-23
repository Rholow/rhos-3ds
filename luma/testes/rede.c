// Testa a seção Rede do menu com o sistema simulado, no computador do build.
// O rodar.sh junta aqui, no fim, o letraDoMenu de jogo_atual.c e o menus/rede.c, sem os includes do 3DS.
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t s32; typedef int32_t Result;

#define R_SUCCEEDED(r) ((r) >= 0)
#define R_FAILED(r) ((r) < 0)
#define RGB565(r, g, b) ((u32)(((r) << 11) | ((g) << 5) | (b)))
#define SPACING_X 6
#define SPACING_Y 11
#define SYSCLOCK_ARM11 268111856u
#define KEY_A 1u
#define KEY_B 2u
enum { COLOR_TITLE = 1, COLOR_WHITE, COLOR_RED, COLOR_GREEN };

// O console simulado
static struct { u8 network_state, wifi_strength; } compartilhada;
#define OS_SharedConfig (&compartilhada)
static u32 radio, wifiSlot, statusAc, ipSoc, teclas;
static const char *ssidSoc;
static bool acFalha, ssidFalha, socFalha, menuShouldExit;
static int acAbertos, socAbertos, chamadas, leiturasIp, barrasCheias, barras, voltas, sairNaVolta;
static u64 relogio;
static void (*aCadaSegundo)(int segundo);
static char tela[22][52]; // 320x240 em letras, com a margem de 10 pontos

static void falha(const char *nome) { printf("FALHA: rede: %s\n", nome); exit(1); }
#define CONFERE(ok) do { if (!(ok)) { printf("linha %d: ", __LINE__); falha(#ok); } } while (0)

#define REG32(a) (*((a) == 0x10140180 ? &radio : (falha("registrador"), &radio)))
static u32 osGetWifiStrength(void) { return compartilhada.wifi_strength; }
static Result acInit(void) { chamadas++; if (acFalha) return -1; acAbertos++; return 0; }
static void acExit(void) { acAbertos--; }
static Result ACU_GetWifiStatus(u32 *s) { chamadas++; *s = wifiSlot; return wifiSlot ? 0 : -1; }
static Result ACU_GetStatus(u32 *s) { chamadas++; *s = statusAc; return 0; }
static Result ACU_GetSSID(char *s) { chamadas++; if (ssidFalha) return -1; memcpy(s, ssidSoc, strnlen(ssidSoc, 32)); return 0; }
static Result miniSocInitConsulta(void) { chamadas++; if (socFalha) return -1; if (socAbertos++) falha("duas consultas"); return 0; }
static Result miniSocExitConsulta(void) { if (--socAbertos) falha("consulta fechada duas vezes"); return 0; }
static long socGethostid(void) { if (socAbertos != 1) falha("IP sem consulta"); leiturasIp++; return (int32_t)ipSoc; }
static u64 svcGetSystemTick(void) { return relogio; }

static void Draw_Lock(void) {}
static void Draw_Unlock(void) {}
static void Draw_FlushFramebuffer(void) {}
static u32 Draw_DrawString(u32 x, u32 y, u32 cor, const char *s)
{
    u32 coluna = (x - 10) / SPACING_X;
    (void)cor;
    for (u32 c = coluna; *s; s++)
    {
        if (*s == '\n') { y += SPACING_Y; c = coluna; continue; }
        if (c >= 51 || y + 10 > 240) falha("texto fora da tela");
        tela[(y + 1) / SPACING_Y][c++] = *s;
    }
    return y;
}
static u32 Draw_DrawFormattedString(u32 x, u32 y, u32 cor, const char *fmt, ...)
{
    char buf[513];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    return Draw_DrawString(x, y, cor, buf);
}
static void Draw_FillRect(u32 x, u32 y, u32 l, u32 a, u32 cor)
{
    if (x + l > 320 || y + a > 240) falha("barra fora da tela");
    barras++;
    barrasCheias += cor <= COLOR_GREEN;
}

static u32 waitInputWithTimeout(s32 ms)
{
    u64 antes = relogio / SYSCLOCK_ARM11;
    relogio += (u64)ms * SYSCLOCK_ARM11 / 1000;
    if (relogio / SYSCLOCK_ARM11 != antes && aCadaSegundo) aCadaSegundo((int)(relogio / SYSCLOCK_ARM11));
    if (++voltas >= sairNaVolta) return KEY_B;
    return teclas;
}

char letraDoMenu(u16 c);
void RedeMenu_Mostrar(void);

static bool tem(const char *texto)
{
    for (int i = 0; i < 22; i++)
        if (strstr(tela[i], texto)) return true;
    return false;
}

static void abrir(int voltasAteSair)
{
    memset(tela, ' ', sizeof(tela));
    for (int i = 0; i < 22; i++) tela[i][51] = '\0';
    chamadas = leiturasIp = barras = barrasCheias = voltas = 0;
    relogio = 0;
    sairNaVolta = voltasAteSair;
    RedeMenu_Mostrar();
    CONFERE(acAbertos == 0 && socAbertos == 0); // ao sair, nada fica aberto
    CONFERE(tem("2,4 GHz") && tem("WPA2-AES") && tem("1, 6 ou 11") && tem("20 MHz") && tem("b/g/n") && tem("cabo da antena"));
}

static void conectar(void)
{
    radio = 1; compartilhada.network_state = 2; compartilhada.wifi_strength = 3;
    wifiSlot = 1; statusAc = 3; ssidSoc = "Casa"; ipSoc = 0x0A01A8C0; // 192.168.1.10
    acFalha = ssidFalha = socFalha = menuShouldExit = false;
    teclas = 0; aCadaSegundo = NULL;
}

static void nome(const char *ssid, const char *esperado)
{
    conectar();
    ssidSoc = ssid;
    abrir(1);
    if (!tem(esperado)) falha(esperado);
}

static void sinalCai(int s) { compartilhada.wifi_strength = s >= 3 ? 0 : 3 - s; }
static void desligaEm2(int s) { if (s == 2) { radio = 0; compartilhada.network_state = 7; wifiSlot = 0; } }
static void fechaTampa(int s) { if (s == 1) menuShouldExit = true; }

int main(void)
{
    conectar();
    abrir(1);
    CONFERE(tem("Conectado") && tem("3 de 3 (bom)") && tem("192.168.1.10") && tem("Casa"));
    CONFERE(barras == 3 && barrasCheias == 3);

    // Uma leitura por segundo, mesmo com botões apertados
    for (teclas = 0; teclas <= KEY_A; teclas++) { abrir(100); CONFERE(leiturasIp == 5); }

    for (int s = 0; s < 4; s++)
    {
        conectar();
        compartilhada.wifi_strength = (u8)s;
        abrir(1);
        char texto[8];
        sprintf(texto, "%d de 3", s);
        CONFERE(tem(texto) && barrasCheias == s);
    }
    conectar(); compartilhada.wifi_strength = 200; abrir(1); CONFERE(tem("3 de 3"));

    conectar(); aCadaSegundo = sinalCai; abrir(75); CONFERE(tem("0 de 3 (muito fraco)"));

    // Wi-Fi desligado: avisa e não chama serviço nenhum
    for (int i = 0; i < 2; i++)
    {
        conectar();
        radio = i; compartilhada.network_state = i ? 7 : 1;
        abrir(100);
        CONFERE(tem("Wi-Fi desligado") && chamadas == 0 && barras == 0 && !tem("192.") && !tem("Casa"));
    }
    conectar(); aCadaSegundo = desligaEm2; abrir(100);
    CONFERE(tem("Wi-Fi desligado") && !tem("Conectado") && !tem("192.") && !tem("Casa") && !tem("de 3"));

    conectar(); compartilhada.network_state = 1; wifiSlot = 0; abrir(1);
    CONFERE(tem("sem conex\xC6o") && !tem("192."));
    compartilhada.network_state = 4; abrir(1); CONFERE(tem("jogo local"));

    // O que o sistema não deixar ler
    conectar(); acFalha = true; abrir(1);
    CONFERE(tem("Conectado") && tem("192.168.1.10") && tem("Nome:      n\xC6o foi poss\xA1vel ler"));
    conectar(); ssidFalha = true; abrir(1); CONFERE(tem("Nome:      n\xC6o foi"));
    conectar(); socFalha = true; abrir(1); CONFERE(tem("IP:        n\xC6o foi") && tem("Casa"));
    const u32 semIp[] = { 0, 0xFFFFFFFF, 0x0100007F };
    for (int i = 0; i < 3; i++) { conectar(); ipSoc = semIp[i]; abrir(1); CONFERE(tem("IP:        n\xC6o foi")); }

    conectar(); aCadaSegundo = fechaTampa; abrir(1000); CONFERE(voltas <= 21); // tampa fechada: sai e fecha tudo

    nome("Caf\xC3\xA9 do Jo\xC3\xA3o", "Caf\x82 do Jo\xC6o ");
    nome("\xF0\x9F\x8F\xA0 Lar", "? Lar ");
    nome("\xE5\xAE\xB6", "Nome:      ? ");
    nome("Caf\xE9", "Caf? ");
    nome("abcdefghijklmnopqrstuvwxyz012345", "abcdefghijklmnopqrstuvwxyz012345 ");
    nome("abcdefghijklmnopqrstuvwxyz01234\xC3\xA9", "abcdefghijklmnopqrstuvwxyz01234? ");
    nome("%s%n", "%s%n ");

    printf("rede: tela certa em todas as situa\xC3\xA7\xC3\xB5" "es\n");
    return 0;
}
