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

#### RH Luma: base
1. Com o console desligado, coloque o microSD no computador e copie o `boot.firm` que está na raiz para uma pasta no computador. É o seu backup.
2. Copie o `boot.firm` novo para a raiz do microSD, no lugar do antigo. Ele está no zip do pacote.
3. Coloque o microSD no console e ligue. Se aparecer a tela "RH Luma 0.1: configuração", aperte START para salvar e continuar. É normal quando o Luma anterior era de outra versão: as opções voltam ao padrão.
   - [ ] O 3DS inicia e chega ao HOME Menu.
4. No HOME Menu, aperte **L + ↓ (direcional) + Select** ao mesmo tempo.
   - [ ] A Rosalina abre na tela de baixo ("Rosalina menu"). B fecha.
5. Com a Rosalina aberta, veja se o item "New 3DS menu..." aparece.
   - [ ] No Old 3DS e no 2DS, não aparece. No New 3DS e no New 2DS XL, aparece.

Se o console não ligar: desligue segurando o botão POWER, devolva o `boot.firm` do backup à raiz do microSD e ligue de novo.

Bom saber: ao subir de versão, o Luma3DS também copia o `boot.firm` novo para a memória interna do console, para ligar sem o microSD. Isso é do original. Para não copiar, crie antes do primeiro boot um arquivo vazio chamado `.i_am_fine_with_outdated_luma_on_nand` na pasta `luma` do microSD.

#### RH Luma: identidade
Faça depois do teste "RH Luma: base", com a pasta `luma` do pacote também copiada para o microSD: a splash está nela.
1. Desligue o console. Segure **Select** e ligue, até aparecer a tela de configuração.
   - [ ] O título é "RH Luma 0.1: configuração", com o ç e o ã certos.
2. Veja a linha "Splash". O x tem de estar em "After". Se não estiver, vá até ela com o direcional e aperte A até chegar lá. Aperte START para salvar e continuar.
   - [ ] A splash aparece por uns 3 segundos: "RH LUMA" na tela de cima e "Baseado no Luma3DS, da LumaTeam" na de baixo.
   - [ ] Depois dela, o 3DS chega ao HOME Menu.
3. Desligue e ligue de novo, sem segurar nada.
   - [ ] A splash aparece outra vez. Ao reiniciar pelo sistema ela não aparece, e isso é normal.
4. No HOME Menu, aperte **L + ↓ (direcional) + Select**.
   - [ ] O canto de baixo, à esquerda, mostra "RH Luma 0.1".
5. Entre em "Sobre o RH Luma".
   - [ ] Mostra "RH Luma 0.1" e "Versão modificada do Luma3DS v13.5".
   - [ ] "Modelo:" mostra o console certo: Old 3DS, Old 3DS XL, 2DS, New 3DS, New 3DS XL ou New 2DS XL. Se aparecer "família Old 3DS" ou "família New 3DS", o console não informou o modelo exato: anote.
   - [ ] Os créditos do Luma3DS aparecem inteiros. B volta.

### transfer/
Siga o roteiro em [transfer/docs/teste-final.md](../transfer/docs/teste-final.md).

### emu/

#### Emulador
Por enquanto, só o que será testado. O passo a passo entra a cada etapa. Use jogos seus ou homebrew livre: o pacote não traz nenhum.

**Sistemas:** um jogo de cada, vendo se abre, se a imagem e o som estão certos, se os botões respondem e se a velocidade é boa.
- [ ] NES
- [ ] Game Boy
- [ ] Game Boy Color
- [ ] Master System
- [ ] Game Gear
- [ ] Mega Drive
- [ ] PC Engine (cartão HuCard, sem CD)
- [ ] Atari 2600
- [ ] SNES
- [ ] Game Boy Advance (no Old 3DS deve ficar lento; ali o caminho principal é o GBA nativo)

**Modelo do console**
- [ ] No Old 3DS, o log do emulador diz "Old 3DS" e 268 MHz.
- [ ] No New 3DS, se houver um, o log diz "New 3DS" e 804 MHz.

**Abertura pelo HOME Menu**
- [ ] O ícone de um jogo abre direto nele, sem passar por menu.
- [ ] Sair do jogo volta ao HOME Menu.
- [ ] O ícone de um jogo que foi apagado do microSD mostra "Jogo não encontrado", sem travar.
- [ ] Só o app de menu do emulador aparece no HOME Menu, sem um ícone para cada sistema.

**Saves**
- [ ] O save do jogo continua lá depois de desligar e ligar o console.

### scan/

### conquistas/

### pack/

## 3. Se algo der errado
Desligue o console, apague o que foi copiado para o microSD e copie o backup de volta para a raiz.
