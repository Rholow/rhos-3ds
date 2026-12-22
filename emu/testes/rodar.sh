#!/usr/bin/env bash
# Testes do emulador sem console. Chamado pelo tools/testar-ci.sh da raiz e pelo job emu.
set -euo pipefail
cd "$(dirname "$0")"
emu="$(cd .. && pwd)"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

echo "== emu: contrato, saves, lista, ritmo e som"
gcc -std=gnu11 -g -O1 -Wall -Wextra -Werror -Wno-unused-result \
  -fsanitize=address,undefined -fno-sanitize-recover=all -I"$emu/app/comum" \
  unidade/unidade.c "$emu"/app/comum/{caminhos,lista,pedido,ritmo,saves}.c -lm -o "$tmp/unidade"
mkdir "$tmp/pasta"
"$tmp/unidade" "$tmp/pasta"

echo "== emu: núcleos no Linux"
for nucleo in fceumm; do
  bash executor/compilar.sh "$nucleo" "$tmp/exec/$nucleo"
done
python3 rodar.py "$tmp/exec" "$@"
