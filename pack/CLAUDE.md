# pack/: montagem do pacote

Leia antes: o CLAUDE.md da raiz (regras do grupo) e a seção `pack/` do docs/PLANO.md.

## Foco
Junta a `saida/` de todas as pastas em `RH-3DS-<versão>.zip`, com a estrutura da raiz do microSD, e barra qualquer coisa da Nintendo ou `.cia` que não seja nosso.

- `montar.sh <versão>` monta o zip em `pack/saida/`.
- `checar.py` faz a checagem do pacote e dos arquivos versionados do repositório.
- `cias-nossas.txt` lista os `.cia` permitidos. Cada pasta cadastra os seus.
- `sd/` guarda arquivos fixos que vão para a raiz do microSD.

## Aqui dentro
- Mexa só nesta pasta e nas seções dela em docs/PLANO.md, docs/teste-final.md e docs/origem.md.
- Decisões desta pasta vão em pack/docs/decisoes.md.
