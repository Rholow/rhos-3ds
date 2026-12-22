# emu/: emulador de consoles antigos

Leia antes: o CLAUDE.md da raiz (regras do grupo) e a seção `emu/` do docs/PLANO.md.

## Foco
Um app só que roda jogos de consoles antigos a partir do microSD. Jogos e BIOS são sempre colocados pelo usuário, nunca por nós. Precisa ser leve no Old 3DS e aproveitar o processador extra do New 3DS quando ele existir.

## Aqui dentro
- Mexa só nesta pasta e nas seções dela em docs/PLANO.md, docs/teste-final.md e docs/origem.md.
- Decisões desta pasta vão em emu/docs/decisoes.md.
- O código só entra no build quando existir um `Makefile` ou um `compilar.sh` aqui. O contrato completo está em docs/build.md.
