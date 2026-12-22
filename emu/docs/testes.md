# Teste automático

Sem console. São duas partes, no mesmo job do GitHub Actions que já existe (imagem `devkitpro/devkitarm`):

1. **Build do 3DS:** cada executável tem de gerar `.3dsx` e `.cia` sem erro, com o title ID certo dentro do `.cia`. Nada é executado.
2. **Núcleos no Linux:** os mesmos núcleos, nos mesmos commits e com os mesmos ajustes, rodam ROMs de teste sem tela, e o resultado é conferido.

O que isso pega: núcleo quebrado por uma atualização, ajuste errado, leitura de ROM, save e state. O que não pega: velocidade, vídeo, som e controles no 3DS. Isso fica para o teste final.

## O executor
Um programa pequeno em C, `emu/testes/executor/`, que carrega o núcleo (`.so`), abre a ROM, roda N quadros, aperta botões em quadros marcados e no fim informa:
- o resumo (hash) da última imagem;
- um trecho da memória do console emulado, quando o teste pedir;
- o tamanho do state, e se salvar, carregar e continuar dá a mesma imagem.

Um protótipo rodou nesta sessão com 6 núcleos e 24 combinações de núcleo e ROM. Ele era descartável: a versão definitiva é do Emu 2.

Como a imagem é comparada por hash, uma falha guarda também um PNG do quadro na pasta temporária do job, para conferência no log. O PNG de referência não é versionado, só o hash.

## Resultado esperado
O arquivo `emu/testes/lista.txt` tem uma linha por teste: núcleo, ROM, quadros, botões, forma de conferir, valor esperado e situação.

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

Nas ROMs do blargg para NES, o código de resultado em `$6000` não aparece pela API libretro. Nelas a conferência é pela imagem.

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
- `emu/preparar.sh` instala os montadores e baixa os núcleos.
- `emu/compilar.sh` gera os executáveis do 3DS em `$SAIDA`.
- `emu/testes/rodar.sh` compila os núcleos para Linux e roda a lista. Já é chamado por `tools/testar-ci.sh`.
- Tempo: nesta sessão, em 4 processadores, os 9 núcleos levaram 2 min 30 s para Linux, e os do 3DS, tempo parecido. O job tem limite de 60 minutos para o grupo todo. O emulador deve ficar abaixo de 15, com os núcleos já compilados guardados no cache do Actions pela chave do commit e dos ajustes.
