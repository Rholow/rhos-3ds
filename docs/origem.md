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

Lista completa, com os núcleos planejados e as ROMs de teste: [emu/docs/origem.md](../emu/docs/origem.md).

## scan/

## conquistas/

## pack/
