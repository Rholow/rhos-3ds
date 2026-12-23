#!/usr/bin/env bash
# Testes do emulador sem console. Chamado pelo tools/testar-ci.sh da raiz e pelo job emu.
set -euo pipefail
cd "$(dirname "$0")"
emu="$(cd .. && pwd)"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

echo "== emu: contrato, saves, states, lista, velocidade, som, atalhos, ajustes e imagem"
gcc -std=gnu11 -g -O1 -Wall -Wextra -Werror -Wno-unused-result \
  -fsanitize=address,undefined -fno-sanitize-recover=all -I"$emu/app/comum" \
  unidade/unidade.c "$emu"/app/comum/{ajustes,arquivos,atalhos,borda,caminhos,escala,estados,imagem,lista,miniatura,pedido,ritmo,saves,sistemas,velocidade}.c -lm -o "$tmp/unidade"
mkdir "$tmp/pasta"
"$tmp/unidade" "$tmp/pasta"

echo "== emu: núcleos no Linux"
pids=()
for nucleo in fceumm gambatte gpgx pce stella snes2005; do
  bash executor/compilar.sh "$nucleo" "$tmp/exec/$nucleo" & pids+=($!)
done
# O Snes9x 2002 desenha com outro código em ARM, que é o do 3DS: roda essa versão, com o qemu. Sem as
# ferramentas (preparar.sh), os testes dele são pulados com um aviso.
if command -v qemu-arm >/dev/null && command -v arm-linux-gnueabihf-g++ >/dev/null; then
  bash custo/custo.sh compilar snes2002 "$tmp/arm" & pids+=($!)
  mkdir -p "$tmp/exec/snes2002"
  printf '#!/bin/sh\nexec qemu-arm -L /usr/arm-linux-gnueabihf %s/arm/snes2002/executor "$@"\n' "$tmp" > "$tmp/exec/snes2002/executor"
  chmod +x "$tmp/exec/snes2002/executor"
fi
for pid in "${pids[@]}"; do wait "$pid"; done
python3 rodar.py "$tmp/exec" "$@"
