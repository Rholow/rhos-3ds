#!/usr/bin/env bash
# Testes do emulador sem console. Chamado pelo tools/testar-ci.sh da raiz e pelo job emu.
set -euo pipefail
cd "$(dirname "$0")"
emu="$(cd .. && pwd)"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

echo "== emu: contrato, saves, lista, ritmo e som"
gcc -std=gnu11 -g -O1 -Wall -Wextra -Werror -Wno-unused-result \
  -fsanitize=address,undefined -fno-sanitize-recover=all -I"$emu/app/comum" \
  unidade/unidade.c "$emu"/app/comum/{caminhos,escala,lista,pedido,ritmo,saves,sistemas}.c -lm -o "$tmp/unidade"
mkdir "$tmp/pasta"
"$tmp/unidade" "$tmp/pasta"

echo "== emu: núcleos no Linux"
pids=()
for nucleo in fceumm gambatte gpgx pce stella; do
  bash executor/compilar.sh "$nucleo" "$tmp/exec/$nucleo" & pids+=($!)
done
for pid in "${pids[@]}"; do wait "$pid"; done
python3 rodar.py "$tmp/exec" "$@"
