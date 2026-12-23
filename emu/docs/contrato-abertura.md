# Contrato de abertura

Como outro app abre um jogo direto no emulador. Quem usa: os ícones do HOME Menu criados pelo `scan/` e o app de menu do próprio emulador (`rh-emu`).

Versão do contrato: **1**. O Emu 3 fechou os nomes de sistema, a tabela `nucleos.txt` e o `--origem`, antes de alguém usar. Quem mudar algo aqui atualiza a versão e avisa em docs/PLANO.md da raiz.

## Resumo
1. O ícone grava `sdmc:/rhos-3ds/emu/pedido.txt` com o sistema e o caminho da ROM.
2. O ícone consulta `sdmc:/rhos-3ds/emu/nucleos.txt`, escolhe o executável para o modelo do console e pula para ele.
3. O executável lê o pedido, apaga o arquivo e abre o jogo.
4. Ao sair do jogo, volta para o HOME Menu. Se o jogo foi aberto pelo app de menu (`origem=menu`), volta para ele.

## Duas entradas

| Forma | Quem usa | Como o caminho chega |
|---|---|---|
| Argumento (argv) | `.3dsx`, pelo Homebrew Launcher ou por outro `.3dsx` | `argv[1]` é a ROM |
| Arquivo de pedido | `.cia` aberto por um ícone | `pedido.txt` no microSD |

Ordem de procura: argv, depois `pedido.txt`. O `pedido.txt` é lido e apagado mesmo quando há argumento, para não sobrar um pedido velho. Sem nenhum dos dois, o app de menu mostra os sistemas e os jogos de `sdmc:/rhos-3ds/roms/<sistema>/`, e o executável de um núcleo mostra só os jogos dos sistemas dele.

### Argumentos

```
argv[0]  caminho do próprio .3dsx (ignorado)
argv[1]  caminho da ROM
argv[2]  --sistema=<sistema> (opcional)
argv[3]  --origem=<quem pediu> (opcional)
```

Exemplo:

```
sdmc:/3ds/rh-emu-gambatte/rh-emu-gambatte.3dsx  "sdmc:/rhos-3ds/roms/gb/Meu Jogo.gb"  --sistema=gb
```

Sem `--sistema`, vale a pasta da ROM: em `roms/gbc/`, um `.gb` conta como `gbc`. Fora das pastas de sistema, vale a extensão.

Um `.3dsx` pula para outro pela porta `hb:ldr` do Luma3DS, que recebe o próximo programa e os argumentos dele. Por isso, com `.3dsx`, o `pedido.txt` não é usado.

## Arquivo de pedido

Caminho: `sdmc:/rhos-3ds/emu/pedido.txt`

Texto UTF-8 sem BOM, uma chave por linha no formato `chave=valor`, linhas terminadas em LF, no máximo 2.048 bytes. Tudo depois do primeiro `=` é o valor, sem aspas e sem escapes.

| Chave | Obrigatória | Valor |
|---|---|---|
| `pedido` | sim, na primeira linha | versão do contrato: `1` |
| `sistema` | sim | um dos nomes da tabela de sistemas |
| `rom` | sim | caminho completo, começando por `sdmc:/`, com até 512 bytes, sem `..` e sem quebra de linha |
| `criado` | sim | valor de `osGetTime()` na hora da gravação (milissegundos desde 1900) |
| `origem` | não | quem pediu: `scan`, `menu` ou `nucleo`. Vai para o log, e com `menu` a saída do jogo volta para o app de menu |
| `fim` | sim, na última linha | `1`. Sem ela, o arquivo está incompleto |

Exemplo:

```
pedido=1
sistema=gb
rom=sdmc:/rhos-3ds/roms/gb/Meu Jogo (Homebrew).gb
criado=4007059200000
origem=scan
fim=1
```

Chave desconhecida é ignorada. Chave repetida: vale a última.

### Quem grava
1. Crie a pasta `sdmc:/rhos-3ds/emu/` se ela não existir.
2. Grave tudo em `pedido.tmp` e feche o arquivo.
3. Apague o `pedido.txt` antigo e renomeie `pedido.tmp` para `pedido.txt`.
4. Pule para o executável, com `aptSetChainloader(titleId, MEDIATYPE_SD)` e saindo do app.

Se a gravação falhar, não pule: mostre o erro.

### Quem lê
1. Lê o arquivo inteiro e o **apaga antes de carregar a ROM**. Assim, se o jogo travar, a próxima abertura não repete o travamento.
2. Ignora o pedido se faltar chave obrigatória, se a versão for desconhecida, se `criado` tiver mais de 60 segundos ou se estiver no futuro. O limite evita que um pedido esquecido abra um jogo sem querer.
3. Anota no log o que recebeu e, se ignorou, o motivo.

## Qual executável abrir

O pacote instala `sdmc:/rhos-3ds/emu/nucleos.txt`, gerado no build a partir da mesma tabela que o programa usa (`emu/app/comum/sistemas.c`). Só traz os sistemas prontos. O ícone lê o arquivo na hora de abrir, então continua valendo se um núcleo mudar ou se o microSD for para outro modelo.

Uma linha por sistema, campos separados por `|`, extensões separadas por vírgula, `#` para comentário:

```
# sistema|extensões|title ID no Old|title ID no New
nes|nes|000400000FF3E200|000400000FF3E200
gb|gb,gbc|000400000FF3E300|000400000FF3E300
```

O modelo vem de `APT_CheckNew3DS`. Se a chamada falhar, vale Old. Se o arquivo ou a linha do sistema faltar, o ícone pula para o app de menu (`000400000FF3E000`), que lê o mesmo pedido.

### Sistemas

Prontos. A primeira extensão é a principal; as outras só valem dentro da pasta do sistema ou quando nenhum outro as tem como principal.

| `sistema` | Console | Extensões | Old | New |
|---|---|---|---|---|
| `nes` | NES | nes | FCEUmm | FCEUmm |
| `gb` | Game Boy | gb, gbc | Gambatte | Gambatte |
| `gbc` | Game Boy Color | gbc, gb | Gambatte | Gambatte |
| `sms` | Master System | sms | Genesis Plus GX | Genesis Plus GX |
| `gg` | Game Gear | gg | Genesis Plus GX | Genesis Plus GX |
| `pce` | PC Engine (HuCard) | pce | Beetle PCE Fast | Beetle PCE Fast |
| `a26` | Atari 2600 | a26, bin | Stella 2014 | Stella 2014 |
| `md` | Mega Drive | md, gen, smd, bin | Genesis Plus GX | Genesis Plus GX |
| `snes` | SNES | sfc, smc | Snes9x 2002 | Snes9x 2005 |

Previstos, com nomes que ainda podem mudar:

| `sistema` | Console | Extensões | Old | New |
|---|---|---|---|---|
| `gba` | Game Boy Advance | gba | mGBA | mGBA |

- A pasta e o sistema do Atari 2600 se chamam `a26` (no Emu 1, eram `a2600`).
- `.bin` serve a Atari 2600 e a Mega Drive. Quem decide é a pasta da ROM. Fora das duas pastas, conta como Mega Drive.
- **SNES tem um executável para cada modelo.** Quem cria o ícone pega o title ID na coluna certa do `nucleos.txt`. Se o microSD mudar de console e o ícone abrir o "errado", o jogo funciona do mesmo jeito e o save é o mesmo.
- **No Old, SNES e Mega Drive perguntam antes de abrir** ("Este jogo pode ficar lento neste modelo"). O ícone não precisa fazer nada: quem pergunta é o emulador, até o dono escolher "Continuar" naquele jogo.
- ROM compactada (`.zip`, `.7z`) não é aceita nesta versão.

### Executáveis

| Executável | Unique ID | Title ID |
|---|---|---|
| `rh-emu` (app de menu) | 0xFF3E0 | 000400000FF3E000 |
| `rh-emu-quicknes` (previsto) | 0xFF3E1 | 000400000FF3E100 |
| `rh-emu-fceumm` | 0xFF3E2 | 000400000FF3E200 |
| `rh-emu-gambatte` | 0xFF3E3 | 000400000FF3E300 |
| `rh-emu-picodrive` (previsto) | 0xFF3E4 | 000400000FF3E400 |
| `rh-emu-gpgx` | 0xFF3E5 | 000400000FF3E500 |
| `rh-emu-pce` | 0xFF3E6 | 000400000FF3E600 |
| `rh-emu-stella` | 0xFF3E7 | 000400000FF3E700 |
| `rh-emu-snes2002` | 0xFF3E8 | 000400000FF3E800 |
| `rh-emu-snes2005` | 0xFF3E9 | 000400000FF3E900 |
| `rh-emu-mgba` (previsto) | 0xFF3EA | 000400000FF3EA00 |

`0xFF3EB` a `0xFF3EF` ficam reservados. Os ícones criados pelo `scan/` usam uma faixa própria, fora desta.

Os arquivos são `cias/<executável>.cia` e `3ds/<executável>/<executável>.3dsx`.

### Núcleo trocado pelo dono (previsto)
Se o ajuste geral ou o do jogo pedir outro núcleo, o executável que abriu grava um novo pedido com `origem=nucleo` e pula para o certo. Um pedido com `origem=nucleo` nunca gera outro pulo, então não há laço.

## Quando algo dá errado
O emulador nunca fecha sem explicar. Ele mostra a mensagem, grava uma linha em `sdmc:/rhos-3ds/emu/log.txt` e oferece **A: escolher outro jogo** (abre o app de menu) e **B: voltar ao HOME Menu**. Nenhum save é criado ou alterado.

| Situação | Mensagem |
|---|---|
| ROM não existe | Jogo não encontrado. O arquivo foi movido, renomeado ou apagado. |
| ROM não abre ou está vazia | Não consegui ler o jogo. Confira o microSD. |
| Núcleo recusou a ROM | Este arquivo não parece ser um jogo de <console>. |
| ROM não cabe na memória | Este jogo é grande demais para este console. |
| Sistema desconhecido no pedido | Pedido de abertura inválido. Crie o ícone de novo. |
| O save existe, mas não dá para ler | Não consegui ler o save deste jogo. Para não perder o seu progresso, ele não foi aberto. Confira o microSD. |
| Falta uma BIOS obrigatória | Este jogo precisa da BIOS <arquivo> em rhos-3ds/emu/bios. |

Nas mensagens sobre o jogo, o caminho aparece embaixo, cortado no meio se não couber.

Pedido ausente, incompleto ou vencido não é erro: o app de menu abre normalmente.

Se o executável não estiver instalado, quem fica na tela é o ícone. Por isso ele confere antes de pular, com `AM_GetTitleInfo`, e avisa: "Emulador não instalado. Instale os arquivos da pasta cias."

## Para o app do scan/
- O ícone não precisa conhecer núcleos: só grava o pedido e consulta `nucleos.txt`.
- O caminho da ROM fica dentro do ícone. Se a ROM mudar de lugar, o ícone mostra o erro acima até ser refeito.
- GBA e DS nativos não passam por este contrato.
