# luma/: fork do Luma3DS

Leia antes: o CLAUDE.md da raiz (regras do grupo) e a seção `luma/` do docs/PLANO.md.

## Foco
O custom firmware do sistema: gera o `boot.firm` da raiz do microSD e o que for para `luma/`. Parte da release original do Luma3DS (GPL-3.0), sem nenhum arquivo da Nintendo.

## Aqui dentro
- Mexa só nesta pasta e nas seções dela em docs/PLANO.md, docs/teste-final.md e docs/origem.md.
- Decisões desta pasta vão em luma/docs/decisoes.md.
- O código só entra no build quando existir um `Makefile` ou um `compilar.sh` aqui. O contrato completo está em docs/build.md.
