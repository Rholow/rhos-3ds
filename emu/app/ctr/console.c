#include "console.h"
#include "registro.h"

#include <3ds.h>

bool novo_3ds;
static const char *modelo;
static float ganho;                // velocidade do processador depois de acelerar, sobre a de antes

// Tempo de uma conta fixa, em ticks (o relógio dos ticks não muda com o clock).
static u32 cronometrar(void)
{
    u32 voltas = 100000;
    u64 inicio = svcGetSystemTick();
    __asm__ volatile("1: subs %0, %0, #1\n bne 1b" : "+r"(voltas) : : "cc");
    return (u32)(svcGetSystemTick() - inicio);
}

void console_iniciar(void)
{
    // Sem resposta do sistema, trata como Old, que é o piso de desempenho.
    if (R_FAILED(APT_CheckNew3DS(&novo_3ds)))
        novo_3ds = false;
    if (novo_3ds) {
        // 804 MHz e cache L2, sempre ligados. A libctru pede de novo na volta do HOME Menu e da tampa.
        osSetSpeedupEnable(false);
        u32 antes = cronometrar();
        osSetSpeedupEnable(true);
        u32 depois = cronometrar();
        ganho = depois ? (float)antes / depois : 0;
    }

    static const char *const NOMES[] = { "3DS", "3DS XL", "New 3DS", "2DS", "New 3DS XL", "New 2DS XL" };
    u8 id = 0xFF;
    if (R_SUCCEEDED(cfguInit())) {
        if (R_FAILED(CFGU_GetSystemModel(&id)))
            id = 0xFF;
        cfguExit();
    }
    modelo = id < sizeof NOMES / sizeof *NOMES ? NOMES[id] : "desconhecido";
}

void console_registrar(void)
{
    registrar("modelo: %s 3DS (%s), %s", novo_3ds ? "New" : "Old", modelo,
              novo_3ds ? "804 MHz com cache L2" : "268 MHz");
    if (novo_3ds)
        registrar("processador acelerado: %.1f vezes (o esperado é 3,0)", ganho);
}
