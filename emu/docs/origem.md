# Origem do código de terceiros

Como quase nenhum núcleo libretro publica releases, a versão é o commit do ramo principal.

## Em uso

| Componente | Origem | Commit | Licença | Onde |
|---|---|---|---|---|
| FCEUmm | https://github.com/libretro/libretro-fceumm | fb919fb6fa881aaa6279b765d480220579e5c606 (22/11/2026) | GPLv2 (arquivo `Copying` do núcleo) | submódulo em `emu/nucleos/fceumm` |
| Gambatte 0.5.0 (GB, GBC) | https://github.com/libretro/gambatte-libretro | c0d68b5558324305da54bd5d1a31af66c4b0bf5a (18/12/2026) | GPLv2 (`COPYING`) | submódulo em `emu/nucleos/gambatte` |
| Genesis Plus GX (Mega Drive, Master System, Game Gear) | https://github.com/libretro/Genesis-Plus-GX | 51348f65738b0c75f4b8b4488fbc67645e3769af (25/11/2026) | própria, não comercial (`LICENSE.txt`) | submódulo em `emu/nucleos/gpgx` |
| Beetle PCE Fast 1.31 (PC Engine, só HuCard) | https://github.com/libretro/beetle-pce-fast-libretro | 2e08e70fdb558ad865b738d48ffab5b03c4716e7 (27/11/2026) | GPLv2 (`COPYING`) | submódulo em `emu/nucleos/pce` |
| Stella 2014 (Atari 2600) | https://github.com/libretro/stella2014-libretro | 7d1361e407e63f29e52892655069e5fb4096e691 (04/09/2026) | GPLv2 (`stella/license.txt`) | submódulo em `emu/nucleos/stella` |
| Snes9x 2002 7.2.0 (SNES no Old) | https://github.com/libretro/snes9x2002 | 42779d0fae5da7cb66a5fef21f504a079078d91a (13/12/2026) | própria, não comercial (`src/copyright.h`) | submódulo em `emu/nucleos/snes2002` |
| Snes9x 2005 1.36 (SNES no New) | https://github.com/libretro/snes9x2005 | a79dfe9047e7fec58808aefe48ad2bf499c7af11 (26/09/2026) | própria, não comercial, com partes GPLv2 (`copyright`) | submódulo em `emu/nucleos/snes2005` |

Os submódulos ficam iguais ao original. Dois núcleos têm poucas linhas trocadas numa cópia, na hora de compilar, pelos arquivos de `emu/nucleos/ajustes/`:
- **Genesis Plus GX:** som gerado a 32.000 Hz, e não a 44.100, com reamostragem linear.
- **Genesis Plus GX, de novo:** ao carregar um state, os blocos da tela são sempre redesenhados. Sem isso, o Game Gear e o Mark III voltavam sem os desenhos.
- **Snes9x 2002:** a conta do deslocamento do Mode 7 no desenho em ARM, que estava errada.

Se uma troca não achar o seu trecho, o build para. As opções de compilação estão em `emu/nucleos/compilar.sh`. O submódulo guarda só o endereço e o commit: o `emu/preparar.sh` baixa os arquivos direto do repositório original.

libctru, citro3d e citro2d (licença zlib) são ligadas no app. A versão é a mais nova no build: ver docs/origem.md da raiz.

O programa em `emu/app/` é nosso, sob a licença MIT (`emu/app/LICENSE`). O ícone, o banner e o som do banner também são nossos, desenhados no build por `emu/app/arte/gerar.py`.

O pacote leva as licenças, o commit de cada núcleo e as linhas trocadas em `rhos-3ds/emu/licencas.txt`.

O `libretro.h` usado pelo app e pelo executor é o que vem dentro do FCEUmm (`src/drivers/libretro/libretro-common/include/libretro.h`), sob licença MIT.

## Núcleos estudados no Emu 1
Os que ainda não estão em "Em uso" entram nas próximas etapas, a partir destes commits.

| Núcleo | Origem | Versão | Commit (22/12/2026) | Licença |
|---|---|---|---|---|
| FCEUmm | https://github.com/libretro/libretro-fceumm | sem número | fb919fb6fa881aaa6279b765d480220579e5c606 | GPLv2 |
| QuickNES | https://github.com/libretro/QuickNES_Core | 1.0-WIP | 26bb785c9deddb66a17717b21bb4e328f03ade32 | GPLv2 |
| Gambatte | https://github.com/libretro/gambatte-libretro | 0.5.0 | c0d68b5558324305da54bd5d1a31af66c4b0bf5a | GPLv2 |
| Genesis Plus GX | https://github.com/libretro/Genesis-Plus-GX | sem número | 51348f65738b0c75f4b8b4488fbc67645e3769af | própria, não comercial |
| PicoDrive | https://github.com/libretro/picodrive (com submódulos) | sem número | dbdec263599e9aed2a845899ee7e2c32ee74ef0c | própria, não comercial |
| Beetle PCE Fast | https://github.com/libretro/beetle-pce-fast-libretro | sem número | 2e08e70fdb558ad865b738d48ffab5b03c4716e7 | GPLv2 |
| Stella 2014 | https://github.com/libretro/stella2014-libretro | sem número | 7d1361e407e63f29e52892655069e5fb4096e691 | GPLv2 |
| Snes9x 2002 | https://github.com/libretro/snes9x2002 | 7.2.0 | 42779d0fae5da7cb66a5fef21f504a079078d91a | própria, não comercial |
| Snes9x 2005 | https://github.com/libretro/snes9x2005 | 1.36 | a79dfe9047e7fec58808aefe48ad2bf499c7af11 | própria, não comercial, com partes GPLv2 |
| mGBA | https://github.com/libretro/mgba | 0.11 | 0756cfb071bf1031b60777cfa02efa360a015c32 | MPL 2.0 |

## Só estudados, sem uso no app

| Projeto | Origem | Commit | Licença | Para quê |
|---|---|---|---|---|
| RetroArch | https://github.com/libretro/RetroArch | 3daff15d728e8e59d02b876f1f73510b7b2bf3d5 | GPLv3 | port do 3DS. O `libretro.h` que vem nele é MIT e será usado |
| gpSP | https://github.com/libretro/gpsp | 6d362f608b1ea758062c8a0720f921946229ecf6 | GPLv2 | alternativa descartada |
| Snes9x 2010 | https://github.com/libretro/snes9x2010 | 7ed573616f6d2048634d9408d73b201fe51c0cb7 | própria, não comercial | alternativa descartada |

## ROMs de teste
Baixadas na hora do teste e nunca guardadas. A lista de arquivos, com SHA-256, está em `emu/testes/lista.txt`.

**Em uso**

| Projeto | Origem | Versão ou commit | Licença |
|---|---|---|---|
| nes-test-roms | https://github.com/christopherpow/nes-test-roms | 95d8f621ae55cee0d09b91519a8989ae0e64753b | sem licença declarada: só baixar no teste, nunca redistribuir |
| game-boy-test-roms (blargg, mooneye, acid2) | https://github.com/c-sp/game-boy-test-roms | v7.0 | mooneye e acid2: MIT. blargg: sem licença declarada, só baixar no teste |
| 240p-test-mini (Game Boy) | https://github.com/pinobatch/240p-test-mini | v0.23 | GPLv2 ou mais nova |
| 240p Test Suite, SNES 1.03 | https://sourceforge.net/projects/testsuite240p/files/OldFiles/SNES_SFC/ | `240pSuite-SNES-1.03.zip` | GPLv2 |
| 240p Test Suite, Mega Drive 1.21 | https://sourceforge.net/projects/testsuite240p/files/OldFiles/Sega_Genesis-MegaDrive-SegaCD_MegaCD/ | `240pSuite-GenesisMD-1.21.zip` | GPLv2 |
| SMSTestSuite | https://github.com/sverx/SMSTestSuite | v0.38 | sem licença declarada: só baixar no teste, nunca redistribuir |
| Waternet (Master System, Game Gear) | https://github.com/joyrider3774/waternet | v1.0 | MIT |
| P.C.Engine (sample, sample2, sample3) | https://github.com/yhzmr442/P.C.Engine | 09f1eae5328b3bee82c20a3f43caebab0d1773c6 | GPLv3 |
| 2048 2600 | https://github.com/chesterbr/2048-2600 | 35de3c1b3b7bc4c3aadc8cf7fe630050a6984761 | MIT |
| DangerZone | https://github.com/a-dietrich/DangerZone | 25135e7c75481eec771273be7c3aaea498682969 | MIT |
| Tetris26 | https://github.com/udibr/tetris26 | 16c1fad53d5e9fcafd2e498f87e4f2300a3faa49 | MIT |

A 240p Test Suite de SNES e Mega Drive vem da página oficial no SourceForge porque o repositório dela no GitHub (`ArtemioUrbina/240pTestSuite`) só tem o código, sem release.

**Previstas**

| Projeto | Origem | Versão ou commit | Licença |
|---|---|---|---|
| gba-tests | https://github.com/jsmolka/gba-tests | a7113b67e63f83a9b321696ddd7042ccfad6c881 | MIT |
| SNES (CPUTest) | https://github.com/PeterLemon/SNES | 350b394e86ec5d62f600b5cbf64cdce3721bb6ef | sem licença declarada: só baixar no teste, nunca redistribuir |
