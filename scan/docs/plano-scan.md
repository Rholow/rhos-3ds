# Plano do RH Scan

Estudo feito no Scan 1 (23/12/2026), lendo o código dos projetos originais. Nada aqui foi testado no console. O que ainda depende de prova está marcado com **a confirmar**, com o lugar onde confirmar.

## Resumo dos caminhos

| Ponto | Caminho escolhido |
|---|---|
| Ícone | Um `.cia` modelo, compilado por nós, que o app copia e altera: nome, imagem, Title ID e alvo |
| Instalar e remover | Serviço AM, direto da memória, sem gravar `.cia` no microSD |
| Title ID | `00040000 0FFxxx00`, com Unique ID de `0xFF130` a `0xFF31F` (496 ícones) |
| DS | ícone → abridor em modo DSi nosso → `sdcard.nds` do NTR_Forwarder → nds-bootstrap |
| GBA | ícone → `autoboot.txt` → reinício → open_agb_firm. O reinício direto depende de um gancho no RH Luma |
| Outros consoles | `pedido.txt` e `nucleos.txt`, no contrato de `emu/docs/contrato-abertura.md` |
| Varredura no boot | Não. Só com o app aberto |
| Limite | 300 por padrão, descontando o que já está instalado no microSD |
| Pastas do HOME Menu | Não por programa. O dono cria à mão |

## 1. Como montar o ícone (forwarder)

**O que os outros fazem**
- YANBF: um programa em modo 3DS com o caminho em `romfs:/path.txt`. O `.cia` é montado num PC, com makerom.
- ndsForwarder: monta tudo no próprio console, a partir de um modelo na romfs, trocando bytes em posições conhecidas. Mas o ícone dele é DSiWare: vai para a memória interna e tem limite de 40.

**Caminho: juntar os dois.** Modo 3DS, como o YANBF, e montagem no console, como o ndsForwarder. O build gera um `modelo.cia` só, sem compressão e sem criptografia, embutido na romfs do RH Scan. Para cada jogo, o app copia o modelo na memória e troca:

| Parte | O que muda |
|---|---|
| Código (ExeFS `.code`) | um bloco fixo de 1 KB, achado por uma marca, com a versão, o tipo (`nds`, `gba`, `emu`), o sistema e o caminho do jogo |
| SMDH (ExeFS `icon`) | nome e imagem de 48x48 e 24x24 |
| Banner (ExeFS `banner`) | só a textura com a capa. O modelo sai com a textura sem compressão, em posição fixa |
| Title ID | ticket, TMD, NCCH e exheader |
| SHA-256 | seções do ExeFS, cabeçalho do ExeFS, exheader, conteúdo no TMD e registros do TMD |

As assinaturas RSA ficam inválidas, como em todo homebrew: o Luma3DS as ignora. Os SHA-256 têm de estar certos.

- O caminho fica dentro do ícone, e não num arquivo à parte: o ícone continua valendo se a pasta do RH Scan for apagada.
- Sem romfs no ícone: sai menor e não há árvore de hashes para refazer.
- O programa do ícone não desenha nada quando dá certo. Se o jogo ou o emulador faltar, mostra o motivo e espera um botão.
- **A confirmar no Scan 2:** tamanho final (meta: até 100 KB) e instalação no emulador Azahar, como o `transfer/` fez com o `.cia` dele.

**Nome e imagem**
- DS: nome e ícone de 32x32 do banner do próprio `.nds`.
- GBA: o cabeçalho traz só 12 letras. Vale o nome do arquivo, sem a extensão e sem o que estiver entre parênteses ou colchetes.
- Outros: nome do arquivo, do mesmo jeito.
- Capa: imagem que o dono puser em `sdmc:/rhos-3ds/scan/capas/<sistema>/<nome do jogo>.png`. Sem ela, uma imagem nossa com a cor e a sigla do console. O pacote nunca traz capas.

## 2. Instalar e remover pelo serviço AM

Visto na libctru (`am.h`), no FBI e no ndsForwarder.

**Instalar**
1. `amInit()`, que tenta `am:net`, `am:u` e `am:app`, nesta ordem.
2. `AM_QueryAvailableExternalTitleDatabase`: o microSD tem o banco de títulos?
3. `AM_StartCiaInstall(MEDIATYPE_SD, &h)`, `FSFILE_Write` em blocos e `AM_FinishCiaInstall(h)`. Qualquer erro no meio: `AM_CancelCIAInstall(h)`.

**Remover**
1. `AM_DeleteUserTitle(MEDIATYPE_SD, id)`, que recusa título do sistema.
2. `AM_DeleteTicket(id)`.
3. `AM_QueryAvailableExternalTitleDatabase(NULL)` para o sistema reler o banco, como o FBI faz.

**Regras**
- Uma função só, `titulo_nosso(id)`, decide se um título pode ser criado ou removido: Title ID na nossa faixa **e** código de produto `CTR-H-RHSC`, lido com `AM_GetTitleProductCode`. Sem as duas coisas, o RH Scan não toca nele.
- A lista do que instalamos fica em `sdmc:/rhos-3ds/scan/icones.txt`, mas quem manda é o console: a cada varredura, vale o `AM_GetTitleList`. Se o arquivo sumir, o alvo é relido de dentro do ícone.
- A tampa e o botão HOME ficam bloqueados durante cada instalação, e não durante a varredura toda.
- Como `.3dsx`, o acesso ao AM depende do Luma3DS, como já acontece com o FBI em `.3dsx`. O `.cia` do RH Scan precisa pedir `am:net` no `.rsf`.

## 3. Title ID próprio

O Title ID de um aplicativo é `00040000` + Unique ID (5 dígitos) + variação (2 dígitos).

**Faixas** (3dbrew, páginas Titles e Title list, lidas pelo buscador porque o site recusa leitura automática):

| Unique ID | Uso |
|---|---|
| `0x00000` a `0x002FF` | sistema |
| `0x00300` a `0xF7FFF` | jogos e aplicativos oficiais |
| `0xF8000` a `0xFEFFF` | avaliação, nunca vendidos |
| `0xFF000` a `0xFF3FF` | protótipo |
| `0xFF400` a `0xFF7FF` | desenvolvimento |

**Homebrew conhecido:** conferi os 297 Unique IDs do Universal-DB (`Universal-Team/db`, commit `56f7124413ed2fb29e923f8a571391a2e5a8480c`). O YANBF usa de `0xFF401` a `0xFF7FF`.

**Faixa escolhida: `0xFF130` a `0xFF31F`**, com variação `00`. São 496 lugares.
- Fora das faixas oficiais e livre no Universal-DB: os vizinhos são o Xash3DS (`0xFF128`) e o ScummVM (`0xFF321`).
- Longe do emulador do grupo (`0xFF3E0` a `0xFF3EF`), do 3ds-transfer (`0xFF6A0`) e do YANBF.
- Passa dos 360 lugares do HOME Menu, então nunca falta número.
- Segundo o 3dbrew, títulos da faixa de protótipo entram no HOME Menu sem o embrulho de presente. Com 300 ícones, isso conta muito. **A confirmar no teste final.**

**App RH Scan:** Unique ID `0xFF320`, Title ID `000400000FF32000`, também livre.

**Nunca colidir, mesmo com o que não está no banco:** antes de instalar, o app lista os títulos do microSD. Se o número já for de outro programa, pula para o próximo.

**Qual número cada jogo recebe:** começa em `SHA-256 do caminho mod 496` e, se estiver ocupado, anda para o próximo livre. Assim o mesmo jogo quase sempre volta com o mesmo número, e o HOME Menu mantém o lugar dele depois de refazer o ícone.

Cada ícone tem um Unique ID só dele. Usar um Unique ID com várias variações daria mais lugares, mas o sistema agrupa save e extdata por Unique ID, e quase nada usa variação em aplicativo.

## 4. DS pelo nds-bootstrap, sem o TWiLight Menu++

**Por que não dá para abrir direto:** um programa em modo 3DS não abre um `.nds`. Ele só salta para um título DSi instalado. Por isso o YANBF usa um título DSi pequeno, e nós também.

**Caminho**
1. O ícone grava `sdmc:/_nds/ntr-forwarder/path.txt` com o caminho em formato DS (`sd:/rhos-3ds/roms/nds/Jogo.nds`), sem quebra de linha no fim.
2. Confere se o abridor está instalado (`AM_GetTitleInfo`) e salta para ele, com `aptSetChainloader`.
3. O abridor, em modo DSi, lê o `path.txt` e roda `sd:/_nds/ntr-forwarder/sdcard.nds` com o jogo como argumento.
4. O `sdcard.nds` do NTR_Forwarder cria o save, aplica os ajustes daquele jogo, grava o `nds-bootstrap.ini` e roda `sd:/_nds/nds-bootstrap-release.nds`.

Nenhuma dessas etapas mostra o TWiLight Menu++. Segurar Y ao abrir mostra os ajustes do jogo, que são do NTR_Forwarder.

**Peças**

| Peça | De onde | Licença |
|---|---|---|
| nds-bootstrap | release `v2.17.0` de `DS-Homebrew/nds-bootstrap` | GPL-3.0 |
| `sdcard.nds` e pasta `_nds/ntr-forwarder` | release `SD-30` de `RocketRobz/NTR_Forwarder` | GPL-2.0 |
| Abridor | compilado por nós, a partir do `bootstrap/` do YANBF `v1.6.3` | GPL-2.0-or-later |

- O abridor tem Title ID próprio, `00048005` + `RHDS` (`0004800552484453`). O pacote só aceita `.cia` nosso, e assim ele convive com o do YANBF. A categoria `00048005` é a que o YANBF usa: não aparece no HOME Menu.
- Ele é instalado na memória interna, uma vez só, pelo próprio RH Scan. É a única coisa nossa na memória interna.
- Os `.nds` do pacote entram em `pack/excecoes.txt`, com o SHA-256.
- O save fica em `saves/`, dentro da pasta do jogo (padrão do NTR_Forwarder). A varredura ignora pastas chamadas `saves`.
- Funciona igual no Old e no New: o nds-bootstrap usa o hardware de DSi que os dois têm.

**Por que não gravar o `nds-bootstrap.ini` direto e pular o NTR_Forwarder:** é ele que sabe criar o save do tamanho certo e aplicar os ajustes por jogo. Refazer isso seria copiar um programa que já funciona.

## 5. GBA pelo open_agb_firm

**Como ele recebe o jogo:** ao iniciar, lê `sdmc:/3ds/open_agb_firm/autoboot.txt`. Se existir, abre o caminho que está ali, sem mostrar a lista de arquivos. O código está na release `beta_2024-12-24`, a mais nova. O caminho tem até 511 bytes, a extensão tem 3 letras e o jogo tem até 32 MB.

**Como chegar nele:** o open_agb_firm não é um app, é um firm: só roda no lugar do sistema, depois de reiniciar. O Luma3DS original só abre outro firm com um botão segurado ao ligar. Os atalhos prontos que existem (Open AGB Launcher, That-Shortcut-Thingy) deixam o firm na memória e reiniciam, mas exigem fastboot3DS ou GodMode9 no lugar do boot9strap. Não servem.

**Caminho: um gancho pequeno no RH Luma** (pasta `luma/`), que é nosso:
1. O ícone confere se o jogo e o firm existem e grava o `autoboot.txt`.
2. Grava `sdmc:/luma/rh/abrir-firm.txt`, com uma linha: `payloads/y_open_agb_firm.firm`.
3. Reinicia (`APT_HardwareResetAsync`).
4. O RH Luma, no arm9, antes de decidir o boot: se o arquivo existir, **apaga** e, só se for um reinício (`CFG_BOOTENV` igual a 1), abre aquele firm com o mesmo código do chainloader dele (`loadHomebrewFirm`).

O que o gancho precisa garantir:
- Apagar antes de abrir. Se o firm travar, o próximo boot é normal.
- Ligar o console do zero nunca abre o firm, mesmo com um pedido esquecido.
- Só aceita um nome dentro de `luma/payloads/`, terminado em `.firm`, sem `..`.
- Sem arquivo, o boot é idêntico ao de hoje.

**Enquanto o gancho não existir:** o firm vai no pacote como `luma/payloads/y_open_agb_firm.firm`. O ícone grava o `autoboot.txt` e avisa: "Segure Y até o jogo aparecer". O Luma3DS atual já abre firms assim, pelo começo do nome. O ícone sabe se o gancho existe perguntando ao RH Luma. **A definir com a pasta `luma/`:** qual consulta usar.

**O que o dono vai notar**
- Abrir um GBA reinicia o console, e leva alguns segundos.
- Para sair do jogo, segure o POWER: o open_agb_firm desliga o console. Ele não volta ao HOME Menu.
- O `autoboot.txt` não é apagado por ele. O RH Scan apaga ao abrir, para o Y ao ligar voltar a mostrar a lista de arquivos.
- Funciona no Old e no New, com o hardware de GBA que os dois têm.

**Por que não injetar o jogo num `.cia` de Virtual Console:** voltaria ao HOME Menu, mas o ícone carregaria o jogo inteiro (até 32 MB cada), o que duplica o espaço, e não usaria o open_agb_firm.

## 6. Outros consoles pelo emulador do grupo

Lido em `emu/docs/contrato-abertura.md` (versão 1) e conferido no código: `emu/app/comum/pedido.c`, `emu/app/comum/sistemas.c` e `emu/app/ctr/abrir.c`.

1. O ícone grava `sdmc:/rhos-3ds/emu/pedido.tmp` com `pedido=1`, `sistema`, `rom`, `criado`, `origem=scan` e `fim=1`, e troca o nome para `pedido.txt`.
2. Lê `sdmc:/rhos-3ds/emu/nucleos.txt` e pega o Title ID da coluna Old ou New, conforme `APT_CheckNew3DS`. Sem arquivo ou sem a linha, vale o menu (`000400000FF3E000`).
3. Confere se ele está instalado e salta com `aptSetChainloader`. Se não estiver: "Emulador não instalado. Instale os arquivos da pasta cias."

- O pedido vale 60 segundos, e o emulador o apaga antes de abrir o jogo.
- Sistemas prontos: `nes`, `snes`, `gb`, `gbc`, `md`, `sms`, `gg`, `pce`, `a26`.
- O contrato também aceita o jogo como argumento, mas só entre `.3dsx`. Um ícone é `.cia`, então usa o arquivo.
- O programa do ícone reusa `pedido.c` e `caminhos.c` do `emu/`, sem copiar: o build aponta para lá.

## 7. Varredura sozinha a cada boot

Dá, de três jeitos, e nenhum compensa:

| Jeito | Problema |
|---|---|
| `autoboot_mode` do Luma3DS, abrindo o RH Scan antes de tudo | todo boot passa pelo app e fica mais lento. Se ele travar, o console não chega ao HOME Menu até desligar a opção na tela de configuração. Ocupa a única vaga de autoboot |
| Módulo de sistema próprio | gasta memória do sistema o tempo todo, escassa no Old. Um erro nele impede o console de ligar. Usa o AM ao mesmo tempo que o HOME Menu e a eShop |
| Dentro da Rosalina | os mesmos riscos, e ela já está no limite de memória (docs/PLANO.md, seção `luma/`) |

**Caminho: só com o app aberto.** O RH Scan compara as pastas com os ícones, mostra o que vai criar e remover, e faz tudo de uma vez. Se nada mudou, diz isso em poucos segundos. A opção de rodar no boot fica fora, sem data.

## 8. Limite de ícones do HOME Menu

- **300 no microSD.** É o número do manual da Nintendo e o que os projetos de ícones usam. Relatos dizem que, acima disso, os títulos mais antigos somem do menu, embora continuem instalados.
- **360 lugares** nos arquivos do HOME Menu (`SaveData.dat`, `Cache.dat` e `CacheD.dat`). Vi esse número no código do Cthulhu e do 3DSort. Inclui os títulos da memória interna.
- **40 de DSiWare**, à parte, na memória interna. Nossos ícones não contam aí.
- **60 pastas.**

**Caminho:** `limite_icones=300` no `rhscan.ini`. Na hora de criar, vale o menor entre esse limite e 300 menos os aplicativos que já estão no microSD (categoria `00040000`; atualização e DLC não contam). Se não couber tudo, o app diz quantos ficaram de fora e não remove nada de ninguém.

## 9. Pastas do HOME Menu por programa

O 3DSort, que edita isso pelo PC e foi testado em console, documenta o formato:

| Dado | Onde fica |
|---|---|
| Em qual pasta está cada ícone, e a posição | `SaveData.dat`, no extdata do microSD |
| Nome, posição e existência da pasta | `Launcher.dat`, num save de sistema na **memória interna** |

- O número de cada pasta está nos dois arquivos. Se não baterem, o HOME Menu tira os ícones da pasta no próximo boot.
- O HOME Menu mantém esse save aberto enquanto roda: um app não consegue gravar nele. O Cthulhu, que mexe ali, só consegue com o Test Menu no lugar do HOME Menu. O 3DSort usa o GodMode9, fora do sistema.

**Caminho: não criar pastas por programa.** Exigiria mexer na memória interna fora do sistema, com risco de perder a organização do menu inteiro. O dono cria a pasta uma vez, à mão, e o ícone fica onde ele puser. Como o Title ID de cada jogo quase nunca muda, refazer um ícone não desfaz a organização.

A pasta de utilitários segue a mesma regra: o app mostra quais ícones são utilitários e como juntá-los.

## 10. Etapas

| Prompt | O que faz |
|---|---|
| Scan 1 | este estudo e a base do app |
| Scan 2 | modelo do ícone, montagem do `.cia` no console, instalar e remover pelo AM, `.cia` do RH Scan. Alvo: jogos do emulador |
| Depois | DS (abridor, NTR_Forwarder, nds-bootstrap); GBA (open_agb_firm e o gancho no `luma/`); capas; pasta de utilitários |

O conteúdo dos prompts seguintes é do dono: esta ordem é a sugerida pelo que cada parte precisa da anterior.

## Fontes

| Projeto | Commit ou versão lida |
|---|---|
| YANBForwarder/YANBF | `bcd13c73469fab5777b60b94bd46ece5dba6ce7a` |
| MechanicalDragon0687/ndsForwarder | `ad56edf6202dd49497d65e7275c76c5c7e11c536` |
| RocketRobz/NTR_Forwarder | `722da5cf839ed19b784135d0ed88a805ceff316a` |
| DS-Homebrew/nds-bootstrap | `2995cf49d785f2843253c2737dd5e3bcd3a6923a` |
| DS-Homebrew/TWiLightMenu | `f40a056d1af930adbda52850f41ef9fd3f16a059` |
| profi200/open_agb_firm | `401c3dff900f658d3edf77ababcfaf5dca54a0a8` e a tag `beta_2024-12-24` |
| Ordim3n/That-Shortcut-Thingy | `202c4068a1cd798ce40119823471eabd983dd53d` |
| Steveice10/FBI | `ec259153e25fc77ee999b8caadac7e73d2e5e41a` |
| devkitPro/libctru | `b6a148795aa173d5708ddf8352bc6411c1671fad` |
| Ryuzaki-MrL/Cthulhu | `6d539dcad9d67df3c0aaa10e61e4aaabd591de79` |
| SalustLab/3DSort | `5fa7632a9de1f569cc1a0db0420f84ed127d684a` |
| Universal-Team/db | `56f7124413ed2fb29e923f8a571391a2e5a8480c` |
| Luma3DS | a cópia em `luma/`, v13.5 |

Pela busca, sem ler a página inteira: 3dbrew (faixas de Unique ID), o manual da Nintendo (300 itens) e o GBAtemp (o que acontece acima de 300).
