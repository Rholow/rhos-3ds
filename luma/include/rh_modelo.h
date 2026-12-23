/*
*   Detecção de Old 3DS ou New 3DS do RH Luma. É a única: arm9, extensão do kernel, Rosalina, loader e pm
*   chamam rhIsN3DS(), e nenhum outro lugar decide o modelo por conta própria.
*
*   O 2DS conta como Old 3DS, e o New 2DS XL como New 3DS.
*
*   Quem lê o hardware é o arm9, uma vez por boot. O resultado segue no CfwInfo para a extensão do kernel,
*   e dela para os módulos, por svcGetSystemInfo.
*/

#pragma once

#include <stdbool.h>

// Bit do modelo em CfwInfo.flags
#define RH_FLAG_N3DS (1u << 4)

#if defined(ARM9)

static inline bool rhIsN3DS(void)
{
    // CFG11_SOCINFO: o bit 1 só existe no processador do New 3DS
    return (*(volatile unsigned int *)0x10140FFC & 2) != 0;
}

#elif defined(ARM11) // extensão do kernel

#include "globals.h"

// Só depois que o main() da extensão copiou o cfwInfo
static inline bool rhIsN3DS(void)
{
    return (cfwInfo.flags & RH_FLAG_N3DS) != 0;
}

#else // módulos do sistema

#include <3ds/svc.h>
#include <3ds/os.h>
#include <3ds/result.h>

static inline bool rhIsN3DS(void)
{
    s64 out = 0;
    if (R_SUCCEEDED(svcGetSystemInfo(&out, 0x10000, 0x201)))
        return out != 0;

    // Sem a extensão do kernel (o loader e o pm aceitam rodar assim): tipo de memória, 6 ou mais no New 3DS
    return OS_KernelConfig->app_memtype >= 6;
}

#endif
