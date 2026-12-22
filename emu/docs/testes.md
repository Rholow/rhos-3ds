# Teste automático

Sem console. São duas partes, no mesmo job do GitHub Actions que já existe (imagem `devkitpro/devkitarm`):

1. **Build do 3DS:** cada executável tem de gerar `.3dsx` e `.cia` sem erro, com o title ID certo dentro do `.cia`. Nada é executado.
2. **Núcleos no Linux:** os mesmos núcleos, nos mesmos commits e com os mesmos ajustes, rodam ROMs de teste sem tela, e o resultado é conferido.

O que isso pega: núcleo quebrado por uma atualização, ajuste errado, leitura de ROM, save e state. O que não pega: velocidade, vídeo, som e controles no 3DS. Isso fica para o teste final.

## O executor
Um programa pequeno em C, `emu/testes/executor/`, ligado ao núcleo (`.so`) pela mesma ponte que o app do 3DS usa (`emu/app/comum/nucleo.c`). Ele abre a ROM, roda N quadros, aperta botões em quadros marcados e no fim informa:
- o resumo (hash) da última imagem;
- o texto na tela, lido da memória de vídeo do NES;
- quantas amostras de som saíram;
- se salvar o estado, continuar e voltar dá a mesma imagem (`--state`);
- se fechar e abrir de novo no mesmo processo dá a mesma imagem (`--reabrir`).

O `emu/testes/rodar.py` baixa as ROMs, roda tudo em paralelo e compara. Uma falha mostra no log o texto da tela e os valores. Para ver as imagens: `rodar.sh --fotos <pasta>`.

`emu/testes/unidade/` confere, com AddressSanitizer, o que não depende do 3DS: contrato de abertura, saves, lista, ritmo dos quadros e a fila do som (simulada de 60 a 34 quadros por segundo).

Para rodar tudo na sessão: `emu/testes/rodar.sh`. Leva uns 15 segundos.

## Resultado esperado
O arquivo `emu/testes/lista.txt` tem uma linha por teste: nome, núcleo, ROM, SHA-256, quadros, opções, texto esperado, hash da imagem e situação.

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
| mGBA | jsmolka arm, thumb | falham nos testes 522 e 230: entender o motivo no Emu 6 |
| Snes9x 2002, 2005 | PeterLemon BRA, MOV, RET e SPC700 ADC | passam |
| Snes9x 2002, 2005 | PeterLemon ADC | falha na conta decimal de 8 bits: entender o motivo no Emu 5 |

Correção do Emu 2: o código de resultado em `$6000` aparece, sim, pelo mapa de memória que o FCEUmm informa ao abrir o jogo. O executor mostra o código quando existe, mas a conferência usa o texto e a imagem, que valem para todas as ROMs.

## ROMs
Baixadas na hora, no commit ou na versão fixa, com SHA-256 conferido, numa pasta temporária fora do repositório. Nunca vão para commit, artefato, release ou cache do Actions.

| Sistema | ROMs | Origem |
|---|---|---|
| NES | nestest, blargg (instr_test-v5, apu_test, ppu_vbl_nmi) | christopherpow/nes-test-roms |
| NES, GB, GBA | 240p Test Suite | pinobatch/240p-test-mini, release |
| GB, GBC | blargg | retrio/gb-test-roms |
| GB, GBC | mooneye-test-suite, dmg-acid2, cgb-acid2 | c-sp/game-boy-test-roms, release |
| GBA | arm, thumb, memory, save | jsmolka/gba-tests |
| SNES | CPUTest | PeterLemon/SNES, só a pasta CPUTest |
| Mega Drive, Master System, Game Gear, PC Engine, Atari 2600 | programas nossos | código em `emu/testes/roms/`, montado na hora |

- **Só arquivos da lista são baixados**, um por um. Esses repositórios juntam muita coisa, e alguns têm material derivado de jogos comerciais.
- **Programas nossos** porque não achei ROM de teste livre já pronta e versionada para esses sistemas. São pequenos: exercitam o processador, desenham o resultado e tocam um tom. Os montadores existem no Debian 12 da imagem: `binutils-m68k-linux-gnu` (Mega Drive), `z80asm` (Master System e Game Gear), `cc65` (PC Engine) e `dasm` (Atari 2600).
- Nesta sessão não deu para baixar as releases de 240p e mooneye (o acesso da nuvem é restrito). No Actions não deve haver esse bloqueio. O Emu 2 confirma e, se preciso, compila do código.

## Encaixe no build do grupo
- `emu/preparar.sh` baixa os núcleos (submódulos) e, quando houver programas nossos, instala os montadores.
- `emu/compilar.sh` gera os executáveis do 3DS em `$SAIDA`.
- `emu/testes/rodar.sh` compila os núcleos para Linux e roda a lista. É chamado por `tools/testar-ci.sh`, no job `build`: núcleo quebrado não entra no zip.
- O job `emu` compila e testa de novo, depois do `build`, e anexa o `.3dsx` e o `.cia` avulsos à pré-release.

## Conferência num emulador de 3DS
O app também abre no Azahar, um emulador de 3DS livre, sem nada da Nintendo. Dá para rodar na sessão da nuvem com a imagem `linuxserver/azahar` do Docker Hub, o Xvfb na máquina e o `/opt/azahar/AppRun <arquivo>`. As teclas vão pelo `xdotool` (A, S, Z, X: botões A, B, X, Y; Q e W: L e R; M: START; N: SELECT; T, G, F, H: direcional). Para ter som, basta um `3ds/dspfirm.cdc` com zeros, porque o Azahar não usa o conteúdo.

Não entra no Actions: é conferência manual, para tela, menus, `.cia` e log. Velocidade, clock, HOME Menu e tampa continuam só no console.
- Tempo: nesta sessão, em 4 processadores, os 9 núcleos levaram 2 min 30 s para Linux, e os do 3DS, tempo parecido. O job tem limite de 60 minutos para o grupo todo. O emulador deve ficar abaixo de 15, com os núcleos já compilados guardados no cache do Actions pela chave do commit e dos ajustes.
