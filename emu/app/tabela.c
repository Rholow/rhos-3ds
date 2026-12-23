// Roda no Linux, na hora do build. Tira da tabela de sistemas o que fica fora do programa.
// Uso: tabela            escreve o nucleos.txt (emu/docs/contrato-abertura.md)
//      tabela <núcleo>   escreve o unique ID do .cia ("" para o menu)
#include <stdio.h>

#include "sistemas.h"

int main(int argc, char **argv)
{
    if (argc > 1) {
        uint32_t id = nucleo_unique_id(argv[1]);
        if (!id)
            return 1;
        printf("0x%05X\n", (unsigned)id);
        return 0;
    }
    printf("# sistema|extensões|title ID no Old|title ID no New\n");
    for (int i = 0; i < SISTEMAS_TOTAL; i++) {
        const Sistema *s = &SISTEMAS[i];
        printf("%s|", s->id);
        for (const char *p = s->extensoes; *p; p++)
            putchar(*p == '|' ? ',' : *p);
        printf("|%016llX|%016llX\n", (unsigned long long)TITLE_ID(nucleo_unique_id(s->nucleo_old)),
               (unsigned long long)TITLE_ID(nucleo_unique_id(s->nucleo_new)));
    }
    return 0;
}
