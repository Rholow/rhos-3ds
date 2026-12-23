#include "ambiente.h"
#include "endereco.h"

#include <stdarg.h>
#include <stdio.h>
#include <sys/statvfs.h>

void ambiente_registrar(const Ambiente *a, const char *formato, ...)
{
    char linha[256];
    va_list args;
    va_start(args, formato);
    vsnprintf(linha, sizeof linha, formato, args);
    va_end(args);
    a->registrar(linha);
}

bool ambiente_permitido(const Ambiente *a, uint32_t ip)
{
    return a->permitido ? a->permitido(ip) : endereco_rede_local(ip);
}

bool ambiente_espaco(const Ambiente *a, uint64_t *bytes)
{
    if (a->espaco_livre)
        return a->espaco_livre(a->raiz, bytes);
    struct statvfs disco;
    if (statvfs(a->raiz, &disco) != 0)
        return false;
    *bytes = (uint64_t)disco.f_bavail * disco.f_frsize;
    return true;
}
