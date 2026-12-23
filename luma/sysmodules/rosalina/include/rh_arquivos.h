/*
*   Arquivos do RH Luma em /luma/rh, gravados pela Rosalina.
*/

#pragma once

#include <3ds/types.h>
#include <3ds/services/fs.h>

// Onde está a pasta /luma: microSD ou, no boot pela memória interna, a própria memória
FS_ArchiveID RhArquivos_Local(void);

// Cria as pastas que faltarem e troca o arquivo inteiro
Result RhArquivos_Gravar(const char *caminho, const void *dados, u32 tamanho);
// Arquivo que já não existe conta como apagado
Result RhArquivos_Apagar(const char *caminho);
// Lê até maximo bytes. Devolve o tamanho lido, ou -1 se não existir, não couber ou não der para ler
s32 RhArquivos_Ler(const char *caminho, void *dados, u32 maximo);

// Tela de aviso, até apertar B
void RhArquivos_AvisarFalha(const char *titulo, Result res);
