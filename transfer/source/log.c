#include "log.h"
#include "linha_log.h"

#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

#define LOG_LIMITE (64 * 1024)

bool log_iniciar(const char *versao, const char *modelo)
{
    // Se as pastas já existirem, o mkdir falha sem problema: quem decide é a escrita.
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/3ds-transfer", 0777);

    struct stat info;
    if (stat(LOG_CAMINHO, &info) == 0 && info.st_size > LOG_LIMITE)
        remove(LOG_CAMINHO);

    return log_escrever("3ds-transfer v%s aberto, modelo: %s", versao, modelo);
}

bool log_escrever(const char *formato, ...)
{
    char texto[256], linha[300];
    va_list args;
    va_start(args, formato);
    vsnprintf(texto, sizeof texto, formato, args);
    va_end(args);

    time_t agora = time(NULL);
    struct tm quando;
    size_t n = linha_log_montar(linha, sizeof linha, localtime_r(&agora, &quando), texto);

    FILE *f = fopen(LOG_CAMINHO, "a");
    if (!f)
        return false;
    bool ok = fwrite(linha, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}
