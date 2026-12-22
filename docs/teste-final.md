# Teste final

Um teste só, do sistema todo, feito no console no fim do grupo. Console do teste: Old 3DS. Cada prompt preenche a seção da sua pasta. Nada aqui precisa ser feito antes do fechamento.

## Antes de começar
O teste parte de um console que já liga com boot9strap (custom firmware instalado). O pacote troca os arquivos do microSD e não instala o boot9strap.

## 1. Preparar o microSD
1. **Backup.** Desligue o console, coloque o microSD no computador e copie tudo para uma pasta no computador, incluindo a pasta `Nintendo 3DS` (jogos instalados e saves). Confira se a cópia abre antes de seguir.
2. **Formatar.** Formate o microSD em **FAT32 com cluster (tamanho da unidade de alocação) de 32 KB**. O formatador do Windows costuma não oferecer FAT32 acima de 32 GB. Nesse caso, use um programa como o guiformat. Formatar apaga tudo: só siga com o backup conferido.
3. **Baixar.** Entre na sua conta do GitHub (o repositório é privado e, sem login, a página dá erro 404), abra https://github.com/Rholow/rhos-3ds/releases e baixe o `RH-3DS-<versão>.zip` da release v0.1.
4. **Extrair e copiar.** Extraia o zip no computador e copie o conteúdo para a **raiz** do microSD. O `boot.firm` tem de ficar direto na raiz, ao lado das pastas `luma`, `3ds` e `cias`, e não dentro de outra pasta.
5. **Devolver os seus dados.** Copie do backup a pasta `Nintendo 3DS` de volta para a raiz.
6. Ejete o microSD com segurança, coloque no console e ligue.

## 2. Testes por pasta

### luma/

### transfer/
Siga o roteiro em [transfer/docs/teste-final.md](../transfer/docs/teste-final.md).

### emu/

### scan/

### conquistas/

### pack/

## 3. Se algo der errado
Desligue o console, apague o que foi copiado para o microSD e copie o backup de volta para a raiz.
