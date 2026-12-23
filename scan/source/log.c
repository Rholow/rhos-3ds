#include "log.h"
#include "texto.h"

#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

#define LOG_LIMITE (256 * 1024)

void log_iniciar(void)
{
    // Se as pastas já existirem, o mkdir falha sem problema: quem decide é a escrita.
    mkdir("sdmc:/rhos-3ds", 0777);
    mkdir(PASTA_SCAN, 0777);

    struct stat info;
    if (stat(LOG_CAMINHO, &info) == 0 && info.st_size > LOG_LIMITE) {
        remove(LOG_ANTERIOR);
        rename(LOG_CAMINHO, LOG_ANTERIOR);
    }
}

// Abre e fecha a cada linha: se o app travar, o que já aconteceu está no arquivo.
bool log_escrever(const char *formato, ...)
{
    char texto[400], linha[440];
    va_list args;
    va_start(args, formato);
    vsnprintf(texto, sizeof texto, formato, args);
    va_end(args);

    time_t agora = time(NULL);
    struct tm quando;
    size_t n = texto_linha_log(linha, sizeof linha, localtime_r(&agora, &quando), texto);

    FILE *f = fopen(LOG_CAMINHO, "a");
    if (!f)
        return false;
    bool ok = fwrite(linha, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}
