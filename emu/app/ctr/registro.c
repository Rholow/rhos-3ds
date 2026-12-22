#include "registro.h"
#include "caminhos.h"

#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

#define ARQUIVO  PASTA_EMU "/log.txt"
#define ANTERIOR PASTA_EMU "/log-anterior.txt"
#define LIMITE   (256 * 1024)

void registro_iniciar(void)
{
    caminho_criar_pastas(PASTA_EMU);
    struct stat info;
    if (stat(ARQUIVO, &info) == 0 && info.st_size > LIMITE) {
        remove(ANTERIOR);
        rename(ARQUIVO, ANTERIOR);
    }
}

// Abre e fecha a cada linha: se o console travar, o que já foi escrito está salvo.
void registrar(const char *formato, ...)
{
    FILE *f = fopen(ARQUIVO, "a");
    if (!f)
        return;
    time_t agora = time(NULL);
    struct tm t;
    char hora[32] = "";
    if (localtime_r(&agora, &t))
        strftime(hora, sizeof hora, "%Y-%m-%d %H:%M:%S", &t);
    fprintf(f, "%s  ", hora);
    va_list args;
    va_start(args, formato);
    vfprintf(f, formato, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}
