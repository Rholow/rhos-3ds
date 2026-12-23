# Origem dos componentes de terceiros

Tudo é baixado da release no GitHub ou do repositório oficial, na hora do build. Cada pasta acrescenta os seus na própria seção.

## Ferramentas de build (não vão no pacote)

| Componente | Versão | Origem | Licença |
|---|---|---|---|
| devkitARM, libctru, citro2d, citro3d e ferramentas | a mais nova no build | imagem `devkitpro/devkitarm` e dkp-pacman (https://devkitpro.org) | GPL (compilador), zlib (bibliotecas) |
| makerom | 0.18.4 | https://github.com/3DSGuy/Project_CTR/releases/tag/makerom-v0.18.4 | MIT |
| bannertool | 1.2.0 | https://github.com/diasurgical/bannertool/releases/tag/1.2.0 | MIT |
| firmtool | tag `v1.4`, commit `fdc7085c2394d87ce5dbdfecdf51423e1e7b00a1` | https://github.com/TuxSH/firmtool | BSD-3-Clause |
| pycryptodome (usado pelo firmtool) | 3.23.0 | https://pypi.org/project/pycryptodome/3.23.0/ (https://github.com/Legrandin/pycryptodome) | BSD-2-Clause e domínio público |
| GitHub CLI (gh) | 2.108.0 | https://github.com/cli/cli/releases/tag/v2.108.0 | MIT |

libctru, citro2d e citro3d são ligadas nos nossos apps, então entram no pacote dentro deles.

## luma/

| Componente | Versão | Origem | Licença |
|---|---|---|---|
| Luma3DS (código-fonte, em `luma/`) | tag `v13.5`, commit `a50bf165f04f91c1bcf8a9384f773d4855cf50e1`, de 01/11/2026 | https://github.com/LumaTeam/Luma3DS/releases/tag/v13.5 | GPL-3.0; `sm`, `pm` e `pxi` em MIT; o depurador GDB em MIT ou GPL-2.0+ |

Os 380 arquivos entraram sem alteração, conferidos um a um pelo hash do git contra a tag, no commit "Luma 1, item 1". As nossas mudanças neles vêm depois desse commit. O que é só nosso em `luma/`: `CLAUDE.md`, `compilar.sh`, `preparar.sh`, `assets/`, `docs/`, `include/` e `testes/`.

## transfer/
Lista completa em [transfer/docs/origem.md](../transfer/docs/origem.md).

## emu/

| Componente | Versão | Origem | Licença |
|---|---|---|---|
| FCEUmm (núcleo de NES, submódulo em `emu/nucleos/fceumm`) | commit `fb919fb6fa881aaa6279b765d480220579e5c606` | https://github.com/libretro/libretro-fceumm | GPLv2 |
| Gambatte 0.5.0 (Game Boy e Game Boy Color, submódulo em `emu/nucleos/gambatte`) | commit `c0d68b5558324305da54bd5d1a31af66c4b0bf5a` | https://github.com/libretro/gambatte-libretro | GPLv2 |
| Genesis Plus GX (Mega Drive, Master System e Game Gear, submódulo em `emu/nucleos/gpgx`) | commit `51348f65738b0c75f4b8b4488fbc67645e3769af` | https://github.com/libretro/Genesis-Plus-GX | própria, proíbe uso comercial |
| Beetle PCE Fast 1.31 (PC Engine, só HuCard, submódulo em `emu/nucleos/pce`) | commit `2e08e70fdb558ad865b738d48ffab5b03c4716e7` | https://github.com/libretro/beetle-pce-fast-libretro | GPLv2 |
| Stella 2014 (Atari 2600, submódulo em `emu/nucleos/stella`) | commit `7d1361e407e63f29e52892655069e5fb4096e691` | https://github.com/libretro/stella2014-libretro | GPLv2 |
| Snes9x 2002 7.2.0 (SNES no Old, submódulo em `emu/nucleos/snes2002`) | commit `42779d0fae5da7cb66a5fef21f504a079078d91a` | https://github.com/libretro/snes9x2002 | própria, proíbe uso comercial |
| Snes9x 2005 1.36 (SNES no New, submódulo em `emu/nucleos/snes2005`) | commit `a79dfe9047e7fec58808aefe48ad2bf499c7af11` | https://github.com/libretro/snes9x2005 | própria, proíbe uso comercial, com partes GPLv2 |

Genesis Plus GX e Snes9x 2002 têm poucas linhas trocadas ao compilar (`emu/nucleos/ajustes/`). Lista completa, com os núcleos planejados e as ROMs de teste: [emu/docs/origem.md](../emu/docs/origem.md).

## scan/
Nenhum componente de terceiros no app ainda, além das bibliotecas do devkitPro listadas no começo. Os planejados para DS e GBA, com versão, origem e licença, estão em [scan/docs/plano-scan.md](../scan/docs/plano-scan.md), seções 4 e 5. Eles entram aqui quando entrarem no pacote.

## conquistas/

## pack/
