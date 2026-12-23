# Teste automático

Sem console. São duas partes, no mesmo job do GitHub Actions que já existe (imagem `devkitpro/devkitarm`):

1. **Build do 3DS:** cada executável tem de gerar `.3dsx` e `.cia` sem erro, com o title ID certo dentro do `.cia`. Nada é executado.
2. **Núcleos no Linux:** os mesmos núcleos, nos mesmos commits e com os mesmos ajustes, rodam ROMs de teste sem tela, e o resultado é conferido.

O que isso pega: núcleo quebrado por uma atualização, ajuste errado, leitura de ROM, save e state. O que não pega: velocidade, vídeo, som e controles no 3DS. Isso fica para o teste final.

## O executor
Um programa pequeno em C, `emu/testes/executor/`, ligado ao núcleo (`.so`) pela mesma ponte que o app do 3DS usa (`emu/app/comum/nucleo.c`). Ele abre a ROM, roda N quadros, aperta botões em quadros marcados e no fim informa:
- o resumo (hash) da última imagem;
- o texto na tela, lido da memória de vídeo do NES e do Game Boy;
- quantas amostras de som saíram;
- quantos quadros por segundo o núcleo faria sem esperar a tela (`velocidade`), usado em desempenho.md;
- se salvar o estado, continuar e voltar dá a mesma imagem (`--state`). Além disso, o state é gravado num arquivo, como no app, e carregado por outro processo, no primeiro quadro do jogo: 60 quadros depois, a imagem tem de ser a mesma;
- se fechar e abrir de novo no mesmo processo dá a mesma imagem (`--reabrir`);
- em quantos quadros a imagem mudou, e qual foi o último (`--mudar N`). O teste falha se mudar menos que N vezes ou se a imagem parar nos últimos 120 quadros.

`--pular N` roda N quadros sem desenhar para cada um desenhado, como o pulo automático: a última imagem tem de ser a mesma de quando não pula. `--som N` cobra que o som passe de um volume mínimo. `--opcao CHAVE=VALOR` troca uma opção do núcleo só naquele teste.

**Avanço rápido (`--avanco 2`, `3` ou `max`):** usa a mesma regra do app para esconder quadros e juntar o som. O `rodar.py` repete **todos** os testes em 3x, e os que têm `--state` também em 2x e no máximo. O texto, a imagem do fim e a quantidade de som têm de ser os esperados, inclusive nas falhas conhecidas.

O `emu/testes/rodar.py` baixa as ROMs, roda tudo em paralelo e compara. Uma falha mostra no log o texto da tela e os valores. Para ver as imagens: `rodar.sh --fotos <pasta>`.

`emu/testes/unidade/` confere, com AddressSanitizer, o que não depende do 3DS: contrato de abertura, saves (também a gravação com o jogo rodando), arquivos de state (inclusive cortados e estragados), miniatura, atalhos, avanço e câmera lenta (velocidade e som simulados), lista, ritmo dos quadros e a fila do som (simulada de 60 a 34 quadros por segundo), o pulo de quadros (simulado em três níveis de lentidão) os ajustes gravados por jogo, o tamanho da imagem em cada filtro e proporção, as opções da imagem e a cor da borda.

Para rodar tudo na sessão: `emu/testes/rodar.sh`. Leva perto de 1 min 20 s em 4 processadores: quase tudo é compilar os sete núcleos, em paralelo. As 161 linhas da lista, com as repetições em avanço, rodam em 20 segundos.

**O Snes9x 2002 roda na versão ARM, com o qemu.** No 3DS ele desenha com outro código, em parte em assembly ARM, e na versão de PC várias telas saem diferentes. Testar a de PC não diria nada sobre o console. O `preparar.sh` instala o qemu e o compilador ARM; se não conseguir, só esses testes são pulados, com um aviso.

## Resultado esperado
O arquivo `emu/testes/lista.txt` tem uma linha por teste: nome, núcleo, ROM, SHA-256, quadros, opções, texto esperado, hash da imagem e situação. Uma linha `base=` diz de onde vêm as ROMs seguintes; `zip=URL | SHA-256` diz que elas estão dentro de um zip. `jogo.bin > jogo.a26` troca a extensão, para o núcleo reconhecer.

A situação é `passa` ou `falha conhecida`. Núcleos rápidos falham de verdade em testes de precisão, então exigir tudo verde seria falso. O job falha se:
- um teste `passa` deixar de passar;
- uma `falha conhecida` mudar de resultado, para melhor ou para pior (aí alguém confere e atualiza a lista);
- uma ROM vier com SHA-256 diferente.

Se uma ROM não baixar depois de várias tentativas, o teste dela é pulado com um aviso bem visível, para um site fora do ar não travar o pacote do grupo.

O hash só entra na lista depois de alguém olhar a imagem.

## O que o protótipo mostrou

| Núcleo | ROM | Resultado |
|---|---|---|
| FCEUmm, QuickNES | nestest | todos OK |
| FCEUmm, QuickNES | instr_test-v5, official_only | 16 de 16 |
| FCEUmm, QuickNES | apu_test | falha no teste 4 de 8 |
| FCEUmm | ppu_vbl_nmi | falha no teste 1 de 10 |
| QuickNES | ppu_vbl_nmi | falha no teste 3 de 10 |
| Gambatte | cpu_instrs, instr_timing, mem_timing | todos passam |
| mGBA | jsmolka memory | passa |
| mGBA | jsmolka arm, thumb | falham nos testes 522 e 230: entender o motivo no Emu 8 |
| Snes9x 2002, 2005 | PeterLemon BRA, MOV, RET e SPC700 ADC | passam |
| Snes9x 2002, 2005 | PeterLemon ADC | falha na conta decimal de 8 bits: motivo ainda não estudado |

Correção do Emu 2: o código de resultado em `$6000` aparece, sim, pelo mapa de memória que o FCEUmm informa ao abrir o jogo. O executor mostra o código quando existe, mas a conferência usa o texto e a imagem, que valem para todas as ROMs.

## Resultado do Emu 3

| Sistema | Núcleo | Testes | Resultado |
|---|---|---|---|
| NES | FCEUmm | nestest e blargg, 22 | 18 passam, 4 falhas conhecidas |
| Game Boy, Color | Gambatte | blargg, 9 | 7 passam (processador, tempo e som, todos). `halt_bug` e `oam_bug` são falhas conhecidas |
| Game Boy | Gambatte | mooneye, 94 | 58 passam, 36 falhas conhecidas |
| Game Boy, Color | Gambatte | dmg-acid2, cgb-acid2 e 240p | todos corretos |
| Master System | Genesis Plus GX | SMSTestSuite (a 240p deste sistema), 3 telas | todas corretas |
| Master System, Game Gear | Genesis Plus GX | jogo Waternet | entra no jogo e responde |
| PC Engine | Beetle PCE Fast | 3 jogos de yhzmr442 | mudam e não travam |
| Atari 2600 | Stella 2014 | 2048, DangerZone e Tetris26 | mudam e não travam |

As falhas do mooneye são de tempo exato (tela, timer, `push` e `rst`) e de troca de banco em cartuchos MBC1 grandes e MBC2. Não houve falha de instrução.

**Defeito do save state, corrigido no Emu 6.** No Genesis Plus GX, carregar um state no Game Gear ou no Mark III deixa a tela sem os desenhos que já estavam na memória. O jogo volta certo: a memória inteira confere. O erro está em `vdp_context_load` (`core/vdp_ctrl.c`): restaurar os registradores marca todos os blocos para redesenhar, e logo depois a função devolve a lista de blocos ao tamanho de antes, vazia. A correção, em `nucleos/ajustes/gpgx.sed`, é usar sempre o segundo caminho do último `if` da função, que copia a memória e marca todos os blocos: com ela o state volta certo no Game Gear, no Mark III e no Master System. No Master System o defeito não aparece.

## Resultado do Emu 4

| Sistema | Núcleo | Testes | Resultado |
|---|---|---|---|
| SNES, Old | Snes9x 2002, versão ARM | 240p Test Suite, 7 | todos corretos: abertura, barras, grade, Mode 7, rolagem, rolagem pulando quadros e som |
| SNES, New | Snes9x 2005 | os mesmos 7 | todos corretos, e as imagens são idênticas às do 2002 |
| Mega Drive | Genesis Plus GX | 240p Test Suite, 6 | todos corretos: abertura, barras, PLUGE, rolagem, rolagem pulando quadros e som FM |

**Erro achado e corrigido:** a tela de Mode 7 saía deslocada no Snes9x 2002 em ARM. Muitos jogos usam esse modo em pistas e mapas. A correção está em `emu/nucleos/ajustes/snes2002.sed`. Também foram comparadas, uma vez, 12 opções do menu e os 15 padrões da 240p nos dois núcleos: todas iguais depois da correção.

## Resultado do Emu 6
- **Todos os 161 testes dão o mesmo resultado em avanço rápido.** São 161 rodadas em 3x e mais uma em 2x e uma no máximo para cada teste com state.
- **O state gravado em arquivo volta igual em outro processo nos sete núcleos.** Contraprova: sem o ajuste do Genesis Plus GX, os quatro testes de Game Gear e Mark III falham.

## ROMs
Baixadas na hora, no commit ou na versão fixa, com SHA-256 conferido, numa pasta temporária fora do repositório. Nunca vão para commit, artefato, release ou cache do Actions.

| Sistema | ROMs | Origem |
|---|---|---|
| NES | nestest, blargg (instr_test-v5, apu_test, ppu_vbl_nmi) | christopherpow/nes-test-roms |
| GB, GBC | blargg, mooneye-test-suite, dmg-acid2, cgb-acid2 | c-sp/game-boy-test-roms, release |
| GB (e depois NES, GBA) | 240p Test Suite | pinobatch/240p-test-mini, release |
| Master System | SMSTestSuite | sverx/SMSTestSuite, release |
| Master System, Game Gear | Waternet | joyrider3774/waternet, release |
| PC Engine | sample, sample2, sample3 | yhzmr442/P.C.Engine |
| Atari 2600 | 2048, DangerZone, Tetris26 | chesterbr/2048-2600, a-dietrich/DangerZone, udibr/tetris26 |
| GBA (previsto) | arm, thumb, memory, save | jsmolka/gba-tests |
| SNES, Mega Drive | 240p Test Suite | testsuite240p, página oficial no SourceForge |
| SNES (previsto) | CPUTest | PeterLemon/SNES, só a pasta CPUTest |

- **O zip de Game Boy é baixado inteiro**, mas só os arquivos da lista são tirados dele. Dos outros, só os arquivos da lista são baixados. Esses repositórios juntam muita coisa.
- **Jogos livres no lugar de programas nossos**, que era o plano do Emu 1: achei jogos prontos, com licença e versão fixa, e eles exercitam muito mais o núcleo.
- **240p Test Suite de PC Engine:** no GitHub só há o código, que pede um compilador próprio (HuC). O binário fica num site sem endereço fixo por versão. Ficou de fora.

## Encaixe no build do grupo
- `emu/preparar.sh` baixa os núcleos (submódulos).
- `emu/compilar.sh` gera os executáveis do 3DS em `$SAIDA`.
- `emu/testes/rodar.sh` compila os núcleos para Linux e roda a lista. É chamado por `tools/testar-ci.sh`, no job `build`: núcleo quebrado não entra no zip.
- O job `emu` compila e testa de novo, depois do `build`, e anexa o `.3dsx` e o `.cia` avulsos à pré-release.

## Conferência num emulador de 3DS
O app também abre no Azahar, um emulador de 3DS livre, sem nada da Nintendo. Dá para rodar na sessão da nuvem com a imagem `linuxserver/azahar` do Docker Hub, o Xvfb na máquina e o `/opt/azahar/AppRun <arquivo>`. As teclas vão pelo `xdotool` (A, S, Z, X: botões A, B, X, Y; Q e W: L e R; M: START; N: SELECT; T, G, F, H: direcional). Para ter som, basta um `3ds/dspfirm.cdc` com zeros, porque o Azahar não usa o conteúdo.

Não entra no Actions: é conferência manual, para tela, menus, `.cia` e log. Velocidade, clock, HOME Menu e tampa continuam só no console.

**O salto de um programa para outro não funciona no Azahar.** Ele não tem o HOME Menu, que é da Nintendo, e sem ele a libctru usa um recurso do Luma3DS que o Azahar também não tem: a tela fica preta. Para conferir, instale os `.cia` com `-i`, grave um `pedido.txt` e abra o `.app` do núcleo.

Conferido no Emu 3: o menu com os 7 sistemas e a lista de jogos, o pedido que ele grava, cada núcleo abrindo por um pedido com a proporção certa, o save de Master System gravado ao sair, a tentativa de voltar ao menu e o modo Old.

Conferido no Emu 4: o aviso no Old com "Continuar" e "Voltar", a escolha gravada (não pergunta de novo), SNES nos dois núcleos, Mega Drive em ponto a ponto, o botão do pulo de quadros e, com o processador do Azahar reduzido a 20%, o pulo chegando ao limite de 3 em cada 4 quadros sem o som falhar.

Conferido no Emu 5: os filtros, as proporções e as bordas em NES, SNES e Game Boy, a troca pelos botões, a gravação no `.ini` e o aviso de falta de som com os quatro botões na tela. Dois cuidados com o Azahar:
- O desenho por software (`graphics_api=0`) ignora o filtro linear: a imagem do Suave sai sem suavização. Para olhar os filtros, use OpenGL (`graphics_api=1`) com `LIBGL_ALWAYS_SOFTWARE=1`.
- O tempo da GPU que ele informa não vale nada. O do processador vale como contagem: perto de um ciclo por instrução.

Conferido no Emu 6: avanço em 2x (2,0 vezes) e 3x (3,0 vezes) no SNES do Old, 2x no Mega Drive do Old (só 1,3 vez, pelo limite do processador), o Máximo no Game Boy, câmera lenta, state salvo e carregado em outra abertura, miniaturas, troca de atalho e o save a cada 60 segundos com o jogo rodando. O Azahar não acelera o processador no modo New, então o Máximo dele não diz nada sobre o New. No teclado, ZL e ZR são as teclas 1 e 2.

- Tempo: nesta sessão, em 4 processadores, os 9 núcleos levaram 2 min 30 s para Linux, e os do 3DS, tempo parecido. O job tem limite de 60 minutos para o grupo todo. O emulador deve ficar abaixo de 15, com os núcleos já compilados guardados no cache do Actions pela chave do commit e dos ajustes.
