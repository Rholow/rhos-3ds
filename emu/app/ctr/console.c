#include "console.h"
#include "registro.h"

#include <3ds.h>

bool novo_3ds;
static const char *modelo;

void console_iniciar(void)
{
    // Sem resposta do sistema, trata como Old, que é o piso de desempenho.
    if (R_FAILED(APT_CheckNew3DS(&novo_3ds)))
        novo_3ds = false;
    if (novo_3ds)
        osSetSpeedupEnable(true);  // 804 MHz e cache L2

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
}
