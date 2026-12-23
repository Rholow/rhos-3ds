# Desempenho

Medido em 23/12/2026, com os commits de origem.md. **Nada aqui foi medido num 3DS.** Os números do Old são estimativa. A medição de verdade vem do `log.txt` do teste final.

## Resumo

| Sistema | Núcleo | FPS no executor (servidor) | Estimativa no Old 3DS | Estimativa no New 3DS |
|---|---|---|---|---|
| Game Boy | Gambatte | 11.278 a 14.093 | **45 a 60**: velocidade cheia ou quase | 60 |
| Game Boy Color | Gambatte | 14.751 | **58 a 60**, e menos em jogos pesados | 60 |
| NES | FCEUmm | 7.111 a 8.066 | **35 a 60** | 60 |
| Game Gear | Genesis Plus GX | 6.180 | **27 a 45** | 60 |
| Atari 2600 | Stella 2014 | 5.748 a 9.566 | **25 a 59**, conforme o jogo | 60 |
| Master System | Genesis Plus GX | 5.786 (13.948 em tela parada) | **25 a 42** | 60 |
| PC Engine | Beetle PCE Fast | 3.850 a 4.486 | **19 a 37** | 60, com pouca folga nas cenas pesadas |
| SNES | Snes9x 2002 no Old, 2005 no New | 8.469 a 9.259 (2005) | **perto de 30** desenhando tudo, mais com o pulo de quadros | **40 a 60**, e menos nos jogos com chip especial |
| Mega Drive | Genesis Plus GX | 4.353 a 4.505 | **18 a 31** desenhando tudo; o jogo anda a **25 a 43** pulando 3 de cada 4 quadros | 55 a 60 |

**Conclusão:** no Old, só Game Boy e Game Boy Color devem ir bem do jeito que está. NES fica no limite. Master System, Game Gear, Atari 2600 e PC Engine devem ficar lentos em parte dos jogos. **O Mega Drive no Old fica em câmera lenta mesmo pulando quadros:** o desenho é só um terço do trabalho. A saída é o PicoDrive, no Emu 7.

SNES e Mega Drive pulam quadros sozinhos no Old. Nos outros sistemas, ou quando nem o pulo resolve, o jogo inteiro anda devagar e o som fica mais grave.

**A estimativa do SNES vem dos relatos de 2018, e não da contagem:** ~30 FPS a 268 MHz e ~50 a 804 MHz, os dois com o Snes9x 2002. A 240p Test Suite é bem mais leve que um jogo de verdade: quase não usa o processador nem o som do SNES. Pela contagem dela daria 60 no Old, o que não é realista. No New o núcleo é o 2005, mais pesado: se o teste final mostrar lentidão ali, dá para usar o 2002 também no New ou ligar o pulo de quadros.

## Como foi medido

### FPS no executor
O executor sem tela roda o núcleo o mais rápido que dá, sem esperar a tela, e informa `velocidade`. É o melhor de três rodadas de 2.400 quadros (1.200 no nestest), um teste por vez, num processador Intel Xeon de 2,3 GHz.

| Núcleo | ROM | FPS |
|---|---|---|
| FCEUmm | official_only.nes | 8.066 |
| FCEUmm | nestest.nes | 7.111 |
| Gambatte | gb240p.gb | 14.093 |
| Gambatte | cpu_instrs.gb | 11.278 |
| Gambatte | dmg_sound.gb | 12.188 |
| Gambatte | cgb-acid2.gbc | 14.751 |
| Genesis Plus GX | SMSTestSuite.sms, tela parada | 13.948 |
| Genesis Plus GX | waternet.sms | 5.786 |
| Genesis Plus GX | waternet.gg | 6.180 |
| Snes9x 2005 | 240p, abertura | 8.469 |
| Snes9x 2005 | 240p, rolagem | 9.259 |
| Snes9x 2005 | 240p, rolagem pulando 3 de 4 | 18.852 |
| Genesis Plus GX | 240p de Mega Drive, abertura | 4.505 |
| Genesis Plus GX | 240p de Mega Drive, rolagem | 4.353 |
| Genesis Plus GX | 240p de Mega Drive, rolagem pulando 3 de 4 | 5.960 |
| Beetle PCE Fast | sample.pce | 3.850 |
| Beetle PCE Fast | sample2.pce | 4.329 |
| Beetle PCE Fast | sample3.pce | 4.486 |
| Stella 2014 | 2048.a26 | 7.518 |
| Stella 2014 | DangerZone.a26 | 9.566 |
| Stella 2014 | tetris.a26 | 5.748 |

O Snes9x 2002 fica fora desta tabela: ele só é testado na versão ARM, dentro do qemu, e o FPS dali mede o qemu. A comparação com o 2005 está na contagem abaixo. O log do Actions mostra o FPS de cada teste, mas com vários ao mesmo tempo, então varia muito.

Esse número serve para comparar núcleos e perceber uma piora. Não dá para dividir pelo clock e chegar no 3DS, porque os processadores são muito diferentes. Por isso existe a segunda medida.

### Instruções ARM por quadro
Os mesmos núcleos, compilados para o processador do 3DS (ARMv6 com VFP), rodam no qemu, e cada instrução é contada. A ferramenta é `emu/testes/custo/custo.sh`.

| Núcleo | ROM | Milhões por quadro: média | Pior quadro | Falhas do cache de instruções |
|---|---|---|---|---|
| Gambatte | cgb-acid2.gbc | 1,37 | 1,37 | 1.697 |
| Gambatte | cpu_instrs.gb | 1,59 | 1,59 | 723 |
| Gambatte | dmg_sound.gb | 1,60 | 2,15 | 477 |
| Gambatte | gb240p.gb | 1,75 | 1,75 | 1.093 |
| FCEUmm | official_only.nes | 2,23 | 2,46 | 354 |
| FCEUmm | nestest.nes | 2,25 | 2,25 | 407 |
| Stella 2014 | DangerZone.a26 | 2,26 | 2,51 | 288 |
| Stella 2014 | 2048.a26 | 2,64 | 2,64 | 417 |
| Stella 2014 | tetris.a26 | 3,10 | 3,10 | 369 |
| Genesis Plus GX | SMSTestSuite.sms, tela parada | 1,39 | 1,39 | 325 |
| Genesis Plus GX | waternet.gg | 2,95 | 3,54 | 307 |
| Genesis Plus GX | waternet.sms | 3,17 | 3,68 | 298 |
| Beetle PCE Fast | sample3.pce | 3,61 | 4,75 | 4.448 |
| Beetle PCE Fast | sample2.pce | 4,18 | 5,37 | 4.866 |
| Beetle PCE Fast | sample.pce | 4,20 | 5,28 | 4.493 |

**SNES e Mega Drive, na rolagem da 240p Test Suite**

| Núcleo | Quadro desenhado | Quadro pulado | O pulo economiza |
|---|---|---|---|
| Snes9x 2002 (Old) | 1,14 | 0,30 | 74% |
| Snes9x 2005 (New) | 1,96 | 0,32 | 84% |
| Genesis Plus GX, Mega Drive | 4,29 | 2,71 | 37% |

- **O 2002 gasta 42% menos que o 2005** num quadro desenhado: é o ganho do desenho em ARM. Por isso ele fica no Old.
- **No Mega Drive, o que pesa é o processador e o chip de som**, que não podem ser pulados.
- **O som mais leve do Mega Drive economiza 4%** quando há som (4,52 para 4,35 milhões, na tela de som FM) e nada em silêncio.

São os últimos 30 quadros de cada rodada, de 60 a 160 quadros. Como é o começo da ROM, algumas ainda estão na abertura. A cena do Waternet é a do menu.

## Da contagem à estimativa
O Old tem 268 milhões de ciclos por segundo, ou 4,5 milhões por quadro a 60 FPS. Falta saber quantos ciclos cada instrução gasta em média, contando as esperas pela memória. Os relatos de FPS a 268 MHz (estudo.md) permitem calcular isso:

| Núcleo | Relato a 268 MHz | Ciclos por quadro | Ciclos por instrução |
|---|---|---|---|
| FCEUmm | ~35 | 7,7 milhões | 3,4 |
| Stella | ~30 | 8,9 milhões | 3,4 |
| Genesis Plus GX, Master System | ~30 | 8,9 milhões | 2,8 |
| Beetle PCE | ~25 | 10,7 milhões | 2,7 |
| Genesis Plus GX, Game Gear | ~50 | 5,4 milhões | 1,8 |
| Gambatte | 60 | até 4,5 milhões | até 2,8 |

Os núcleos caem quase todos entre 2 e 3,4 ciclos por instrução. A estimativa usa essas duas pontas: `268 ÷ (milhões por quadro × ciclos por instrução)`, com teto de 60.

**O que pode mudar o resultado**
- Os relatos são de 2018, feitos no RetroArch, e não dizem o modelo do console. Se eram de um New em 268 MHz com cache L2, o Old fica pior que isso.
- O nosso programa é mais leve que o RetroArch, o que ajuda.
- Jogos de verdade mudam a conta. Os de Game Boy Color que usam o dobro da velocidade gastam mais, e não há um deles aqui.
- A conta não inclui o som, o envio da imagem e o sistema do console, que tiram uma pequena parte.
- O New tem o triplo do clock e cache L2: a mesma conta, sem contar o L2, dá mais de 60 em todos na média, menos o PC Engine na pior ponta (56).

## Filtros de tela (Emu 5)
Tempo para montar um quadro na tela, sem contar o núcleo. É o tempo do processador que o próprio programa grava no log, rodando no Azahar em modo Old, com a média de uns 400 quadros. O Azahar conta perto de um ciclo por instrução, então a coluna "Old, no pior caso" multiplica por 3,4, a pior ponta da conta acima.

| Jogo | Imagem | Processador, no Azahar | Old, no pior caso | Pontos que a GPU pinta |
|---|---|---|---|---|
| NES | Emu 4 | 0,08 ms | 0,27 ms | 57 mil |
| NES | **Nítido** (padrão) | 0,09 ms | 0,31 ms | 57 mil |
| NES | Suave, com a borda na cor do jogo | 0,09 ms | 0,31 ms | 75 mil |
| NES | CRT | 0,13 ms | 0,44 ms | 150 mil |
| NES | Nítido, Esticada | 0,11 ms | 0,37 ms | 325 mil |
| Game Boy | Emu 4 | 0,11 ms | 0,37 ms | 156 mil |
| Game Boy | **Suave** (padrão) | 0,09 ms | 0,31 ms | 64 mil |
| Game Boy | Nítido, Esticada, com a cor do jogo | 0,11 ms | 0,37 ms | 234 mil |
| SNES | Emu 4 | 0,11 ms | 0,37 ms | 180 mil |
| SNES | **Nítido** (padrão), com a cor do jogo | 0,09 ms | 0,31 ms | 57 mil |
| SNES | CRT, com a cor do jogo | 0,14 ms | 0,48 ms | 150 mil |

- **Nenhum filtro deve tirar FPS no Old.** Um quadro a 60 FPS dura 16,7 ms. O CRT, o mais caro, soma até 0,17 ms ao que o NES gastava no Emu 4: 1% de um quadro, ou meio FPS num jogo que já esteja no limite.
- **Nos sistemas do Emu 3, o padrão novo custa o mesmo ou menos.** O Suave é desenhado direto. No Emu 4, a imagem que precisava crescer passava duas vezes pela GPU.
- **Quem trabalha é a GPU, ao mesmo tempo que o processador.** O pior caso, 325 mil pontos, levaria 1,2 ms mesmo se ela pintasse só um ponto por ciclo. É uma conta, não uma medida: o Azahar não mede a GPU.
- **O tempo do núcleo não mudou:** 9,2 ms no NES, 5,9 no Game Boy e 4,1 no SNES, antes e depois, em todos os filtros.
- **A cor da borda sai de graça.** São 192 pontos lidos da imagem a cada 8 quadros, e a borda é só a cor de fundo da tela.
- **O log do console traz a medida de verdade:** uma linha "imagem (filtro, proporção, borda)" por combinação usada, com o tempo do processador e o da GPU.

## Avanço rápido e saves (Emu 6)
- **O avanço só rende o que sobra do processador.** Pela estimativa acima, no Old quase não há sobra: só os jogos mais leves devem passar da velocidade normal, e o Mega Drive não passa. No New há sobra em quase todos. O log traz o ganho real: "avanço 2x: 1,3 vezes a velocidade normal".
- **O save a cada 60 s custa uma conferência por minuto**, de até 128 KB de memória: alguns milissegundos. A gravação corre em paralelo.

## O que fazer com isso

| Sistema | Caminho | Etapa |
|---|---|---|
| NES | QuickNES no Old: metade das instruções do FCEUmm na medição do Emu 1, com relato de 60 | Emu 7 |
| Mega Drive | PicoDrive no Old: relato de ~40, contra ~15 do Genesis Plus GX | Emu 7 |
| Master System, Game Gear | medir o PicoDrive com esta mesma ferramenta e trocar no Old se compensar | Emu 7 |
| PC Engine | o custo está espalhado: tem de 3 a 15 vezes mais falhas de cache que os outros. Testar otimização por tamanho e opções do núcleo | Emu 10 |
| Atari 2600 | opções do núcleo e do som | Emu 10 |
| Todos | som e vídeo no segundo processador, e o pulo de quadros automático nos outros sistemas | Emu 10 |

Cada mudança de velocidade traz a contagem de antes e de depois, com as mesmas ROMs.
