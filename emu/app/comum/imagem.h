// Filtro, proporção e borda da imagem do jogo: o que existe, o padrão e a escolha gravada.
#pragma once
#include <stdbool.h>

// Os valores de cada opção seguem a ordem em que o botão da tela de baixo passa por eles.
typedef enum { FILTRO_NITIDO, FILTRO_SUAVE, FILTRO_CRT_FRACA, FILTRO_CRT_MEDIA, FILTRO_CRT_FORTE } Filtro;
typedef enum { PROPORCAO_ORIGINAL, PROPORCAO_ESTICADA } Proporcao;
typedef enum { BORDA_PRETA, BORDA_JOGO } Borda;

typedef enum { OPCAO_FILTRO, OPCAO_PROPORCAO, OPCAO_BORDA, OPCOES } ImagemOpcao;
typedef struct { int valor[OPCOES]; } Imagem;

// Para cada opção vale, nesta ordem: o arquivo do jogo, "<chave>_<sistema>" no geral, "<chave>" no
// geral e o padrão (`filtro`, proporção original e borda preta). Valor desconhecido é ignorado.
void imagem_ler(Imagem *i, const char *do_jogo, const char *geral, const char *sistema, Filtro filtro);
void imagem_proximo(Imagem *i, ImagemOpcao o);           // passa ao valor seguinte; do último, ao primeiro

const char *imagem_chave(ImagemOpcao o);                 // nos ajustes: "filtro"
const char *imagem_valor(const Imagem *i, ImagemOpcao o);    // nos ajustes: "crt_media"
const char *imagem_nome(ImagemOpcao o);                  // na tela: "Filtro"
const char *imagem_texto(const Imagem *i, ImagemOpcao o);    // na tela: "CRT, média"
