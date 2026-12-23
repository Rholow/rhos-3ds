#include "modelo.h"

#include <3ds.h>

Modelo modelo_detectar(void)
{
    Modelo m = {false, NULL};
    // Sem resposta do sistema, trata como Old, que é o piso de desempenho.
    if (R_FAILED(APT_CheckNew3DS(&m.novo)))
        m.novo = false;
    if (m.novo)
        osSetSpeedupEnable(true);

    static const char *const NOMES[] = {"3DS", "3DS XL", "New 3DS", "2DS", "New 3DS XL", "New 2DS XL"};
    u8 id;
    if (R_SUCCEEDED(cfguInit())) {
        if (R_SUCCEEDED(CFGU_GetSystemModel(&id)) && id < sizeof NOMES / sizeof *NOMES)
            m.nome = NOMES[id];
        cfguExit();
    }
    return m;
}
