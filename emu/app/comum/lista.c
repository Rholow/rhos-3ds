#include "lista.h"
#include "caminhos.h"

#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static int comparar(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int r = strcasecmp(x, y);
    return r ? r : strcmp(x, y);
}

int lista_carregar(Lista *l, const char *pasta, const char *extensoes)
{
    memset(l, 0, sizeof *l);
    caminho_criar_pastas(pasta);
    DIR *d = opendir(pasta);
    if (!d)
        return -1;
    size_t espaco = 0;
    struct dirent *e;
    while (l->total < LISTA_MAX && (e = readdir(d))) {
        // Os "._nome" são sobras do macOS, não jogos.
        if (e->d_name[0] == '.' || e->d_type == DT_DIR || !caminho_tem_extensao(e->d_name, extensoes))
            continue;
        if (l->total == espaco) {
            size_t novo = espaco ? espaco * 2 : 64;
            char **maior = realloc(l->nomes, novo * sizeof *maior);
            if (!maior)
                break;
            l->nomes = maior;
            espaco = novo;
        }
        char *nome = strdup(e->d_name);
        if (!nome)
            break;
        l->nomes[l->total++] = nome;
    }
    closedir(d);
    if (l->total)
        qsort(l->nomes, l->total, sizeof *l->nomes, comparar);
    return (int)l->total;
}

void lista_liberar(Lista *l)
{
    for (size_t i = 0; i < l->total; i++)
        free(l->nomes[i]);
    free(l->nomes);
    memset(l, 0, sizeof *l);
}
