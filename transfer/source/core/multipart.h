#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "http.h"

#define MULTIPART_CABECALHO 2048 // de cada parte
#define MULTIPART_NOME      768  // 255 letras de até 3 bytes, que é o maior nome do FAT32

// Lê multipart/form-data conforme chega, em pedaços de qualquer tamanho, sem guardar o conteúdo.
// Só as partes que são arquivo geram avisos; os outros campos são ignorados.
typedef struct {
    // Qualquer um que devolva falso para a leitura.
    bool (*comecar)(void *dono, const char *nome); // nome como veio do navegador
    bool (*dados)(void *dono, const uint8_t *dados, size_t n);
    bool (*terminar)(void *dono);                  // o arquivo chegou inteiro
    void *dono;
} MultipartAvisos;

typedef enum {
    MULTIPART_CONTEUDO,   // dados da parte, procurando a fronteira
    MULTIPART_DEPOIS,     // logo depois da fronteira: "--" ou fim da linha
    MULTIPART_LENDO,      // cabeçalho da parte
    MULTIPART_FIM,
    MULTIPART_ERRO,       // malformado
    MULTIPART_PARADO,     // um aviso devolveu falso
} MultipartEstado;

typedef struct {
    MultipartAvisos avisos;
    MultipartEstado estado;
    char marca[4 + HTTP_FRONTEIRA + 1]; // "\r\n--" e a fronteira
    size_t marca_tamanho;
    size_t casados;                     // quantos bytes da marca já bateram
    bool arquivo;                       // a parte atual é um arquivo
    char cabecalho[MULTIPART_CABECALHO];
    size_t cabecalho_tamanho;
} Multipart;

void multipart_iniciar(Multipart *m, const char *fronteira, MultipartAvisos avisos);

// Falso quando não adianta mandar mais nada: veja o estado.
bool multipart_ler(Multipart *m, const uint8_t *dados, size_t n);
