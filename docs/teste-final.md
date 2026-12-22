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
   - [ ] A Rosalina abre na tela de baixo ("Menu da Rosalina"). B fecha.
5. Com a Rosalina aberta, entre em "Ferramentas" e veja se o item "Menu do New 3DS..." aparece.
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
5. Entre em "Sistema" e depois em "Sobre o RH Luma".
   - [ ] Mostra "RH Luma 0.1" e "Versão modificada do Luma3DS v13.5".
   - [ ] "Modelo:" mostra o console certo: Old 3DS, Old 3DS XL, 2DS, New 3DS, New 3DS XL ou New 2DS XL. Se aparecer "família Old 3DS" ou "família New 3DS", o console não informou o modelo exato: anote.
   - [ ] Os créditos do Luma3DS aparecem inteiros. B volta.

#### RH Luma: menu
As listas do menu estão em português. As telas que cada função abre ainda estão em inglês. Onde o roteiro não disser outra coisa, só abra a tela e volte com B.

Seções:
1. No HOME Menu, aperte **L + ↓ (direcional) + Select**.
   - [ ] Aparecem cinco seções: Desempenho, Jogo atual, Rede, Ferramentas e Sistema.
2. Entre com A em Desempenho, Jogo atual e Rede, uma de cada vez.
   - [ ] As três mostram "Em breve". A não faz nada e B volta.
3. Entre em Ferramentas, volte com B, feche o menu com B e abra de novo pelo atalho.
   - [ ] O cursor já está em Ferramentas.
4. Entre em Sistema.
   - [ ] Reiniciar e Desligar pedem confirmação, e B cancela.

Ferramentas, na ordem da lista:
- [ ] **Capturar a tela:** mostra "Operation succeeded." e cria imagens em `luma/screenshots/` no microSD.
- [ ] **Filtros de tela:** escolha "[2700K] Incandescente". As cores esquentam. Escolha "[6500K] Temperatura padrão" para voltar. "Configuração avançada..." abre.
- [ ] **Trapaças:** abre. Sem jogo aberto, mostra "No suitable title found" ou que não há trapaças.
- [ ] **Carregador de plugins:** A troca entre [Ligado] e [Desligado]. Deixe como estava.
- [ ] **Menu do New 3DS** (só no New 3DS): A em "Ligar o cache L2" e em "Mudar o clock" troca o texto. Repita para voltar. No calibrador do 3D, não aperte A: ele grava.
- [ ] **Lista de processos:** mostra os processos.
- [ ] **Depurador:** "Depurar à força..." abre um aviso de que o depurador está desligado. Depois "Ligar o depurador" e "Desligar o depurador" mostram que deu certo.
- [ ] **Configuração do sistema:** abra cada item e volte com B, sem apertar A dentro deles. Em "Saída de áudio...", escolha "Automática (padrão)".
- [ ] **Diversos > Mudar o atalho do menu:** aqui B não cancela. Aperte e solte L + ↓ + Select juntos, para continuar com o mesmo atalho.
- [ ] **Diversos > Ligar o InputRedirection:** mostra "OK". Abra de novo o item, agora "Desligar o InputRedirection", para desligar.
- [ ] **Diversos > Acertar data e hora (NTP):** abre a escolha do fuso, e B cancela.
- [ ] **Diversos > Salvar o firmware do DSP:** cria `3ds/dspfirm.cdc` no microSD. O emulador precisa dele.
- [ ] **Diversos > Mostrar a temperatura:** o canto de baixo passa a °F. Repita para voltar a °C.
- [ ] **Diversos > Homebrews: abrir no lugar do app atual**, com um aplicativo aberto: mostra "Operation succeeded.". Repita para voltar ao padrão.
- [ ] **Diversos > Zerar o ajuste de hora do usuário:** age na hora, sem perguntar, e pode mudar o relógio. Deixe por último e, depois, confira a data e a hora nas Configurações do console.
- [ ] **Salvar as configurações:** mostra "Operation succeeded.".
- [ ] **Informações do sistema:** mostra o tipo das telas e a versão do kernel.
- [ ] **Voltar ao HOME Menu**, com um jogo aberto: A confirma, e o console vai ao HOME Menu.

Por último, em Sistema:
- [ ] **Reiniciar**, com A: o console reinicia. Ao abrir o menu de novo, o cursor volta para Desempenho.
- [ ] **Desligar**, com A: o console desliga.

### transfer/
Siga o roteiro em [transfer/docs/teste-final.md](../transfer/docs/teste-final.md).

### emu/

#### Emulador
O passo a passo entra a cada etapa: o de NES está pronto, o resto ainda é só a lista do que será testado. Use jogos seus ou homebrew livre: o pacote não traz nenhum.

**NES (Emu 2)**

Preparar, com o microSD no computador:
1. Copie dois ou três jogos de NES (`.nes`) para `rhos-3ds/roms/nes/` no microSD, criando as pastas que faltarem. Um deles deve ser um jogo que salva sozinho no cartucho, sem senha.
2. Para o teste por argumento, crie com o Bloco de Notas o arquivo `3ds/teste-nes.xml` no microSD, trocando `Meu Jogo.nes` pelo nome de um dos jogos:
   ```
   <shortcut>
     <executable>/3ds/rh-emu-fceumm/rh-emu-fceumm.3dsx</executable>
     <name>Teste NES</name>
     <arg>"sdmc:/rhos-3ds/roms/nes/Meu Jogo.nes"</arg>
   </shortcut>
   ```
3. O som precisa do arquivo `3ds/dspfirm.cdc`. Se ele não existir, gere no console: abra o menu Rosalina (L + ↓ + SELECT), entre em "Miscellaneous options..." e escolha "Dump DSP firmware".

Abrir pela lista:
1. Instale `cias/rh-emu-fceumm.cia` com o FBI e abra "RH Emu: NES" no HOME Menu.
   - [ ] A lista mostra os jogos da pasta. Direcional escolhe, A abre.
   - [ ] O jogo aparece na tela de cima, nítido e sem cortes estranhos.
   - [ ] **Som:** toca sem estalos por alguns minutos. Se aparecer "Sem som" na tela de baixo, faça o passo 3 acima.
   - [ ] **Controles:** direcional e Circle Pad movem; A ou X é o A do NES; B ou Y é o B; START e SELECT são iguais.
   - [ ] L + R + START juntos fecham o jogo e voltam à lista. START na lista fecha o app.

Abrir pelo argumento (pelo Homebrew Launcher):
1. Abra o Homebrew Launcher e escolha "Teste NES".
   - [ ] O jogo abre direto, sem passar pela lista.
   - [ ] L + R + START fecha e volta ao Homebrew Launcher.

Save, com o jogo que salva no cartucho:
- [ ] Salve dentro do jogo, feche com L + R + START e abra de novo: o progresso está lá.
- [ ] Salve, aperte HOME, feche o app pelo HOME Menu e abra de novo: o progresso está lá.
- [ ] Salve, feche a tampa por alguns segundos e abra: o jogo continua, com som. Desligue o console pelo botão POWER e abra o jogo de novo: o progresso está lá.

Velocidade: jogue uns 2 minutos, feche com L + R + START e abra `rhos-3ds/emu/log.txt` no computador.
- [ ] **Old 3DS:** anote o "FPS médio" e os "ms por quadro" (para 60 FPS, têm de ficar abaixo de 16). Abaixo de 55 FPS o log traz um AVISO, e o som fica mais grave em vez de estalar. É esperado que o FCEUmm não chegue a 60 aqui: o núcleo do Old será outro.
- [ ] **New 3DS**, se houver um: "FPS médio" perto de 59,8.
- [ ] A linha do FPS diz "som falhou 0 vezes", ou um número bem pequeno.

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
