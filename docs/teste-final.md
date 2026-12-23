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
2. Entre com A em Rede. As seções Desempenho, Jogo atual e Rede têm roteiros próprios, mais abaixo.
   - [ ] A tela abre, e B volta.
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

#### RH Luma: desempenho
Faça depois do teste "RH Luma: menu". O menu abre com **L + ↓ (direcional) + Select**, e a seção é a primeira da lista. As escolhas ficam em `luma/rh/config.ini`, no microSD. O console cria esse arquivo sozinho ao ligar.

**No Old 3DS, Old 3DS XL ou 2DS**
1. Abra Desempenho.
   - [ ] A primeira linha é "Clock fixo em 268 MHz neste modelo", e o cursor já começa nela. Apertar A não faz nada.
   - [ ] Não aparece nenhuma opção para mudar o clock.
   - [ ] "Modelo:" mostra o seu console.
   - [ ] "Clock atual:" mostra 268 MHz.
   - [ ] "Memória livre:" mostra três valores em MB: jogos e apps, sistema e base.
2. Abra um jogo e entre de novo na seção.
   - [ ] O valor de "jogos e apps" mudou.
3. Faça "Chaves dos serviços" e "Depois de desligar", abaixo.

**No New 3DS, New 3DS XL ou New 2DS XL**
1. Abra Desempenho.
   - [ ] A primeira linha é "Clock: [804 MHz + cache L2]", sem você ter mexido em nada.
   - [ ] "Modelo:" mostra o seu console, e "Memória livre:" mostra três valores em MB.
2. Abra um jogo comum de 3DS, que não seja exclusivo do New 3DS, e entre na seção.
   - [ ] "Clock atual:" mostra "804 MHz, cache L2 ligado". Antes de abrir o primeiro jogo pode aparecer 268 MHz, e isso é normal.
3. Aperte A na linha do clock.
   - [ ] Muda para "Clock: [Padrão de fábrica, ao reiniciar]".
4. Volte, entre em Sistema e escolha Reiniciar. Abra o mesmo jogo e entre na seção.
   - [ ] A linha mostra "Clock: [Padrão de fábrica]", e "Clock atual:" mostra "268 MHz, cache L2 desligado".
5. Aperte A na linha do clock e reinicie de novo. Abra o jogo.
   - [ ] Voltou a "804 MHz, cache L2 ligado".
   - [ ] O jogo roda por uns 10 minutos sem travar. Se travar, anote qual é: alguns jogos não aceitam o clock mais alto.
6. Faça "Chaves dos serviços" e "Depois de desligar", abaixo.

**Chaves dos serviços** (nos dois modelos, com o Wi-Fi ligado e conectado)
1. Entre em Desempenho.
   - [ ] "Depurador (GDB)" e "InputRedirection" começam em [Desligado]. "Carregador de plugins" também, se você nunca o ligou.
2. Aperte A em "Depurador (GDB)".
   - [ ] Muda para [Ligado], e o canto de cima, à direita, troca a hora por um endereço de rede.
3. Aperte A de novo.
   - [ ] Volta para [Desligado], e a hora reaparece.
4. Repita os passos 2 e 3 com "InputRedirection".
   - [ ] Liga e desliga do mesmo jeito. Com ele desligado, os botões do console funcionam normalmente. No New 3DS, se um botão ficar repetindo no HOME Menu, aperte ZL ou ZR.
5. Aperte A em "Carregador de plugins".
   - [ ] Troca entre [Ligado] e [Desligado], e Ferramentas mostra o mesmo estado. Deixe em [Desligado].
6. Desligue o Wi-Fi e ligue a chave do depurador.
   - [ ] Mostra "[Ligado, esperando o Wi-Fi]". Feche o menu, ligue o Wi-Fi e espere uns 15 segundos: a chave passa a [Ligado].

Com um desses serviços de rede ligado, o console não dorme ao fechar a tampa e gasta mais bateria. É assim no Luma3DS original.

**Depois de desligar** (nos dois modelos)
1. Deixe o depurador em [Ligado] e o InputRedirection em [Desligado]. No New 3DS, deixe também o clock no padrão de fábrica. Feche o menu, desligue o console e ligue de novo.
2. Espere o Wi-Fi conectar e mais uns 15 segundos. Entre em Desempenho.
   - [ ] O depurador está em [Ligado] e o InputRedirection em [Desligado].
   - [ ] No New 3DS, o clock está em [Padrão de fábrica].
3. Desligue, coloque o microSD no computador e apague o arquivo `luma/rh/config.ini`. Ligue o console de novo.
   - [ ] Tudo volta ao padrão: serviços em [Desligado] e, no New 3DS, 804 MHz + cache L2.
   - [ ] O arquivo `luma/rh/config.ini` existe outra vez.
   - [ ] As outras opções do Luma, como a splash, continuam como estavam.

#### RH Luma: ajustes por jogo
Faça depois do teste "RH Luma: desempenho". Você precisa de dois jogos de 3DS, o jogo 1 e o jogo 2. O menu abre com **L + ↓ (direcional) + Select**, e a seção é a segunda da lista. Os ajustes ficam em `luma/rh/jogos/`, no microSD, um arquivo por jogo.

"Fechar o jogo" é apertar HOME e depois X, e confirmar se ele perguntar. Só voltar ao HOME Menu não fecha.

**Fora de um jogo**
1. No HOME Menu, sem jogo aberto, entre em Jogo atual.
   - [ ] Mostra só "Abra um jogo para ajustar". A não faz nada e B volta.

**Salvar num jogo**
1. Abra o jogo 1 e entre em Jogo atual.
   - [ ] Mostra o nome do jogo e o title ID. Um nome em japonês aparece com `?`, e isso é normal.
   - [ ] "Plugin .3gx" e "Patch .ips" começam com "Padrão:", e embaixo aparece "Ajustes: os do padrão".
   - [ ] No Old 3DS, Old 3DS XL e 2DS, **não aparece** nenhuma opção de clock.
   - [ ] No New 3DS e New 2DS XL, a primeira linha é "Clock: [Padrão: 804 MHz + cache L2]".
2. Aperte A em "Plugin .3gx".
   - [ ] Muda para "[ligado]", e embaixo aparece "Ajustes: salvos só para este jogo".
3. Só no New 3DS: aperte A em "Clock" até aparecer "[de fábrica]".
4. Feche o menu, feche o jogo e abra o mesmo jogo de novo. Entre em Jogo atual.
   - [ ] O jogo abre normalmente, e as escolhas continuam lá.
   - [ ] No New 3DS, Desempenho mostra "Clock atual: 268 MHz, cache L2 desligado". Se o jogo for feito para o New 3DS, pode mostrar 804 MHz: "de fábrica" é o que o jogo pede.

**Outro jogo continua no padrão**
1. Feche o jogo 1, abra o jogo 2 e entre em Jogo atual.
   - [ ] Tudo está em "Padrão:", com "Ajustes: os do padrão".
   - [ ] No New 3DS, Desempenho mostra "Clock atual: 804 MHz, cache L2 ligado".

**Voltar ao padrão**
1. Feche o jogo 2, abra o jogo 1, entre em Jogo atual e aperte A em "Voltar ao padrão".
   - [ ] As linhas voltam para "Padrão:", e embaixo aparece "Ajustes: os do padrão".
2. Feche o jogo 1 e abra de novo.
   - [ ] Continua no padrão. No New 3DS, "Clock atual:" volta a 804 MHz com o cache L2 ligado.

**Arquivo estragado**
1. Com o jogo 1 aberto, mude "Plugin .3gx" para "[ligado]" e anote o title ID. Desligue o console e coloque o microSD no computador.
2. Em `luma/rh/jogos/`, abra o arquivo com esse title ID no Bloco de Notas, apague tudo, escreva `teste` e salve. Devolva o microSD e abra o jogo 1.
   - [ ] O jogo abre normalmente, e Jogo atual mostra tudo no padrão.
   - [ ] No computador, o arquivo agora termina em `.bak`.

**Plugin e patch** (só se você tiver um plugin `.3gx` ou um patch `code.ips` para o jogo)
1. Com o plugin em `luma/plugins/<title ID>/`, deixe "Carregador de plugins" em [Desligado] na seção Desempenho e "Plugin .3gx" em [ligado] no jogo. Feche e abra o jogo.
   - [ ] O plugin carrega nele e não carrega em outro jogo.
2. Com o patch em `luma/titles/<title ID>/code.ips`, entre em Jogo atual.
   - [ ] Embaixo aparece "Patch no cartão: code.ips".
3. Mude "Patch .ips" para "[ligado]", feche e abra o jogo. Depois mude para "[desligado]" e repita.
   - [ ] Ligado, o patch funciona. Desligado, o jogo fica como o original.

#### RH Luma: rede
Faça depois do teste "RH Luma: menu", com o Wi-Fi ligado e uma internet já configurada nas Configurações do console. O menu abre com **L + ↓ (direcional) + Select**, e a seção é a terceira da lista. O roteiro é o mesmo no Old 3DS e no New 3DS.

**Conectado**
1. Perto do roteador, no HOME Menu, espere o ícone de internet aparecer no alto da tela. Abra o menu e entre em Rede.
   - [ ] "Situação:" mostra "Conectado".
   - [ ] "Sinal:" mostra três barras e um número de 0 a 3. O número combina com as barras do HOME Menu.
   - [ ] "IP:" mostra o endereço do console, como 192.168.0.10. Se der, confira com o que aparece no roteador.
   - [ ] "Nome:" mostra o nome da sua rede.
   - [ ] As dicas para o roteador aparecem inteiras embaixo.

**Andar pela casa**
1. Com a tela Rede aberta, ande devagar até o cômodo mais longe do roteador. Pare uns 10 segundos em cada lugar.
   - [ ] As barras e o número caem ao se afastar e sobem ao voltar, sem apertar nada. O console só informa de 0 a 3, então a mudança é em degraus.
2. Fique a uns 2 metros do roteador.
   - [ ] Mostra 3 de 3. Se ficar em 0 ou 1 aqui, anote: pode ser o cabo da antena.

**Desligar o Wi-Fi**
1. Com a tela Rede aberta, desligue o Wi-Fi. No Old 3DS e no Old 3DS XL, é a chave na lateral direita. Nos outros modelos, volte com B, vá em Ferramentas > Configuração do sistema > "Ligar ou desligar a rede sem fio", aperte A e entre de novo em Rede.
   - [ ] Mostra "Wi-Fi desligado" em até uns 2 segundos, e sinal, IP e nome viram "-".
   - [ ] O menu não trava: B volta e as outras seções abrem.
2. Ligue o Wi-Fi do mesmo jeito e entre em Rede.
   - [ ] Pode aparecer "Wi-Fi ligado, sem conexão" até o console achar a rede. Se não conectar, feche o menu e espere no HOME Menu. Depois, volta a "Conectado", com sinal, IP e nome.

**Com um jogo aberto**
1. Abra um jogo, entre em Rede, espere uns 10 segundos, saia com B e feche o menu.
   - [ ] O jogo continua normalmente.
   - [ ] No Old 3DS, o IP aparece. Se aparecer "não foi possível ler", anote o jogo: faltou memória para essa leitura, e o resto da tela vale.
2. Com a tela Rede aberta, feche a tampa por uns 10 segundos e abra. No 2DS, use a chave de dormir.
   - [ ] O console dorme e acorda normalmente, e o menu abre de novo.

### transfer/
Siga a lista única em [transfer/docs/teste-final.md](../transfer/docs/teste-final.md): 58 passos, do Homebrew Launcher ao `.cia` instalado com o FBI, na pasta de utilitários, e o que anotar.

### emu/

#### Emulador
Use jogos seus ou homebrew livre: o pacote não traz nenhum. Faça no Old 3DS. Se houver um New 3DS à mão, repita nele com o mesmo microSD: há uma coluna para cada um.

**Preparar**, com o microSD no computador:
1. Crie as pastas abaixo dentro de `rhos-3ds/roms/` e copie um jogo para cada uma. Escolha ao menos um jogo que salva sozinho no cartucho, sem senha, para o teste do save.

   | Pasta | Sistema | Arquivo |
   |---|---|---|
   | `nes` | NES | `.nes` |
   | `gb` | Game Boy | `.gb` |
   | `gbc` | Game Boy Color | `.gbc` |
   | `sms` | Master System | `.sms` |
   | `gg` | Game Gear | `.gg` |
   | `pce` | PC Engine, só cartão HuCard | `.pce` |
   | `a26` | Atari 2600 | `.a26` ou `.bin` |
   | `snes` | SNES: 3 jogos | `.sfc` ou `.smc` |
   | `md` | Mega Drive: 3 jogos | `.md`, `.gen`, `.smd` ou `.bin` |
2. O som precisa do arquivo `3ds/dspfirm.cdc`. Se ele não existir, gere no console: abra o menu da Rosalina (L + ↓ + SELECT), entre em "Ferramentas", depois em "Diversos", e escolha "Salvar o firmware do DSP".
3. No console, abra o FBI e instale todos os arquivos `rh-emu` da pasta `cias`: são oito.
   - [ ] No HOME Menu aparece só o ícone "RH Emu", sem um para cada sistema.

**Um jogo de cada sistema**

Abra "RH Emu" no HOME Menu.
- [ ] A lista mostra os nove sistemas, cada um com o número de jogos. Direcional escolhe, A abre, B volta.

Para cada linha da tabela, abra o jogo, jogue uns 2 minutos e feche com **L + R + START**. Marque o que estiver certo:
- **Abre:** o jogo aparece, com cores e proporção normais e sem partes cortadas.
- **Botões:** respondem como diz a tela de baixo.
- **Som:** toca sem estalos. Se o jogo ficar lento, o som fica mais grave, e isso é esperado.
- **Velocidade:** parece normal. A coluna "Esperado" vale para o Old; no New, todos devem ir na velocidade normal.

| Sistema | Esperado no Old | Old: abre | botões | som | velocidade | New: abre | botões | som | velocidade |
|---|---|---|---|---|---|---|---|---|---|
| NES | um pouco lento em parte dos jogos | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Game Boy | normal | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Game Boy Color | normal, talvez lento em jogos pesados | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Master System | lento em parte dos jogos | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Game Gear | um pouco lento em parte dos jogos | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| PC Engine | lento | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Atari 2600 | lento em parte dos jogos | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |

- [ ] Ao fechar um jogo, volta para o "RH Emu", com o cursor no sistema do jogo que estava aberto.
- [ ] No Atari 2600, START é o RESET do console: é ele que começa o jogo.

**SNES e Mega Drive no New 3DS**, 3 jogos de cada. Se não houver um New à mão, pule esta parte. Marque como na tabela acima. Aqui não aparece aviso nenhum antes do jogo.

| Jogo | abre | botões | som | velocidade |
|---|---|---|---|---|
| SNES 1 | [ ] | [ ] | [ ] | [ ] |
| SNES 2 | [ ] | [ ] | [ ] | [ ] |
| SNES 3 | [ ] | [ ] | [ ] | [ ] |
| Mega Drive 1 | [ ] | [ ] | [ ] | [ ] |
| Mega Drive 2 | [ ] | [ ] | [ ] | [ ] |
| Mega Drive 3 | [ ] | [ ] | [ ] | [ ] |

- [ ] Na tela de baixo, toque em "Mais": o botão "Pular quadros" mostra "Desligado".

**SNES e Mega Drive no Old 3DS**, 1 jogo de cada. Podem ficar lentos, e o Mega Drive deve ficar bem lento: o teste aqui é o aviso e se dá para jogar.

| Passo | SNES | Mega Drive |
|---|---|---|
| Ao abrir o jogo, aparece "Este jogo pode ficar lento neste modelo", com Continuar e Voltar | [ ] | [ ] |
| "Voltar" volta para a lista de sistemas | [ ] | [ ] |
| Abra de novo: o aviso aparece outra vez, com "Voltar" já marcado. Escolha "Continuar": o jogo abre, com imagem e som certos | [ ] | [ ] |
| Feche e abra de novo: agora abre direto, sem o aviso | [ ] | [ ] |
| Na tela de baixo, toque em "Mais": o botão "Pular quadros" mostra "Ligado". Toque nele: passa a "Desligado", e o jogo fica mais lento ou igual. Toque de novo para ligar | [ ] | [ ] |

- [ ] Anote o que achou da velocidade com o pulo ligado: dá para jogar, ou não?

**Filtros de tela**, com um jogo de NES e um de SNES. Os botões ficam na tela de baixo, durante o jogo, dentro de "Mais": cada toque passa para a opção seguinte. Deixe a proporção em "Original" e a borda em "Preta", e toque em "Filtro" para passar por todos.

| Filtro | O que se vê | NES | SNES |
|---|---|---|---|
| Nítido (é o que vem ligado) | imagem menor, com borda em volta e pixels bem definidos | [ ] | [ ] |
| Suave | imagem na altura toda da tela, com pixels levemente borrados | [ ] | [ ] |
| CRT: Fraca | como o Suave, com linhas escuras finas, quase apagadas | [ ] | [ ] |
| CRT: Média | as mesmas linhas, mais fortes | [ ] | [ ] |
| CRT: Forte | linhas bem escuras, e a imagem fica mais escura | [ ] | [ ] |

| Passo | NES | SNES |
|---|---|---|
| Em cada filtro, jogue uns 20 segundos: a velocidade é a mesma em todos | [ ] | [ ] |
| Toque em "Proporção": passa a "Esticada", e a imagem enche a tela toda. Toque de novo para voltar | [ ] | [ ] |
| Toque em "Borda": passa a "Cor do jogo", e as laterais ficam com a cor média da imagem. Em outra cena, a cor muda aos poucos, sem piscar | [ ] | [ ] |
| Deixe em "CRT: Média", feche o jogo e abra de novo: continua em "CRT: Média" | [ ] | [ ] |

- [ ] Abra outro jogo de NES: ele está em "Nítido". A escolha vale só para o jogo em que foi feita.
- [ ] Um jogo de Game Boy abre em "Suave", com a imagem na altura toda da tela.
- [ ] Anote qual intensidade do CRT ficou melhor e se alguma está forte ou fraca demais.

**Avanço rápido e câmera lenta**, com um jogo de Game Boy ou de NES. No Old, o avanço rende pouco ou nada nos sistemas marcados como lentos.
- [ ] Na tela de baixo, segure o dedo em "Avançar (segure)": o botão fica laranja, o jogo acelera e o som fica baixo e abafado. Solte: tudo volta ao normal.
- [ ] Segure o **R** no Old, ou o **ZR** no New: faz o mesmo.
- [ ] Toque em "Mais" e em "Velocidade do avanço" até "3x", e depois até "Máximo". Volte e avance em cada um: o jogo não trava, e a imagem continua andando.
- [ ] Em "Mais", toque em "Botão do avanço": passa a "Alternar". Agora um toque em "Avançar" liga, e outro desliga.
- [ ] Toque em "Câmera lenta": 75%, depois 50%, depois "Desligada". O jogo fica mais lento em cada um, e o som, mais grave. No New, o **ZL** faz o mesmo.
- [ ] Anote se o som do avanço está baixo demais, alto demais ou bom.

**Save states**, com um jogo de SNES, um de Mega Drive e um de Game Gear, se houver:

| Passo | SNES | Mega Drive | Game Gear |
|---|---|---|---|
| Toque em "Save states": o jogo para, e aparecem 4 espaços vazios | [ ] | [ ] | [ ] |
| Aperte A: aparece a miniatura da cena no espaço 1, com o dia e a hora certos | [ ] | [ ] | [ ] |
| Aperte B, jogue até outra cena, abra a tela de novo e aperte X: o jogo volta à cena salva, com imagem e som certos | [ ] | [ ] | [ ] |
| Abra a tela, escolha o espaço 2 e salve. Aperte A de novo: ele pergunta "substituir?" antes de gravar por cima | [ ] | [ ] | [ ] |
| Feche o jogo, abra de novo e carregue o espaço 1: volta à cena salva | [ ] | [ ] | [ ] |

**Atalhos**, com um jogo de SNES:
- [ ] Em "Mais", toque em "Atalhos". Com "Avançar" marcado, aperte A e depois SELECT + R juntos: aparece "SELECT + R" e "Gravado".
- [ ] Aperte B e volte ao jogo: SELECT + R avança.
- [ ] Abra outro jogo de SNES: o atalho continua valendo.

**Save**, com o jogo que salva no cartucho:
- [ ] Salve dentro do jogo, feche com L + R + START e abra de novo: o progresso está lá.
- [ ] Salve, aperte HOME, feche o app pelo HOME Menu e abra de novo: o progresso está lá.
- [ ] Salve, feche a tampa por alguns segundos e abra: o jogo continua, com som. Desligue o console pelo botão POWER e abra o jogo de novo: o progresso está lá.
- [ ] Salve dentro do jogo, espere **pouco mais de 1 minuto** jogando e desligue o console segurando o POWER, sem fechar nada: ao abrir de novo, o progresso está lá. Durante a espera, o jogo não engasgou.
- [ ] No `log.txt`, cada um desses casos tem uma linha "save gravado": "ao sair", "HOME Menu", "tampa fechada" e "a cada 60 s".
- [ ] Se houver um New 3DS: com o mesmo microSD, o progresso feito no Old aparece nele.

**Homebrew Launcher**
1. Abra o Homebrew Launcher e escolha "RH Emu".
   - [ ] A lista aparece, um jogo de Game Boy abre, e ao fechá-lo volta ao "RH Emu".

**Velocidade medida:** no fim, abra `rhos-3ds/emu/log.txt` no computador. Cada jogo tem uma linha "FPS médio".
- [ ] No Old 3DS, o log diz "Old 3DS" e 268 MHz. No New, "New 3DS" e 804 MHz, e a linha "processador acelerado" mostra perto de 3,0.
- [ ] **Guarde uma cópia do `log.txt`**: é a primeira medição de verdade no Old, e ela decide o que acelerar depois. Os AVISOS de FPS abaixo de 55 no Old são esperados nos sistemas marcados como lentos.
- [ ] As linhas "imagem (...)" trazem o tempo de cada filtro. O do processador fica abaixo de 1 ms, e o da GPU, abaixo de 8 ms.
- [ ] As linhas "avanço 2x", "avanço 3x" e "avanço Máximo" mostram quantas vezes o jogo ficou mais rápido de verdade.
- [ ] Nos jogos que foram na velocidade normal, "som falhou" traz 0 ou um número bem pequeno.

**Sistemas que ainda não existem:** o passo a passo entra quando ficarem prontos.
- [ ] Game Boy Advance (no Old 3DS deve ficar lento; ali o caminho principal é o GBA nativo)

**Ícone próprio de cada jogo** (depende do `scan/`)
- [ ] O ícone de um jogo abre direto nele, sem passar por menu.
- [ ] Sair do jogo volta ao HOME Menu.
- [ ] O ícone de um jogo que foi apagado do microSD mostra "Jogo não encontrado", sem travar.

### scan/

#### RH Scan: base
O app ainda não cria ícones: aqui o teste é só abrir, ver os dados e fechar.
1. Abra o Homebrew Launcher e escolha "RH Scan".
   - [ ] A tela de cima mostra "RH Scan" e a versão.
   - [ ] "Modelo" mostra a família certa, "Old 3DS" ou "New 3DS", e o nome do console entre parênteses. O 2DS é da família Old, e o New 2DS XL, da New.
   - [ ] "Ajustes" mostra "rhscan.ini criado agora", e "Log" mostra "log.txt".
2. Veja a lista da tela de baixo.
   - [ ] São 11 consoles, de DS a Atari 2600, cada um com a sua pasta.
   - [ ] As pastas que já estão no microSD aparecem como "ligada", em verde. As outras aparecem como "não existe", em amarelo, e isso não é erro.
3. Aperte START.
   - [ ] Volta ao Homebrew Launcher ou ao HOME Menu.
4. Desligue o console, coloque o microSD no computador e abra a pasta `rhos-3ds/scan`.
   - [ ] O `log.txt` diz o mesmo modelo que a tela, traz uma linha para cada pasta e termina com "RH Scan fechado".
5. Abra o `rhscan.ini`. Na seção `[nes]`, troque `ligada=` por `desligada=`. Em `[geral]`, troque 300 por 100. Salve, devolva o microSD e abra o app de novo.
   - [ ] O NES aparece como "desligada", "Ícones" mostra "até 100" e "Ajustes" mostra só "rhscan.ini".
6. Desfaça as duas trocas do passo 5, ou apague o `rhscan.ini`: o app cria outro com o padrão.

### conquistas/

### pack/

## 3. Se algo der errado
Desligue o console, apague o que foi copiado para o microSD e copie o backup de volta para a raiz.
