#!/usr/bin/env bash
# Mede quantas instruções ARM um núcleo gasta por quadro, sem console (emu/docs/desempenho.md).
# Não roda no Actions: é para comparar núcleos e opções antes e depois de uma mudança.
#
# Uso: custo.sh compilar <núcleo> <pasta>
#      custo.sh medir <núcleo> <pasta> <rom> <quadros> [opções do executor]
# Precisa de: qemu-user, gcc-arm-linux-gnueabihf e g++-arm-linux-gnueabihf (Ubuntu ou Debian).
# "medir" leva perto de 1 segundo por quadro e mostra a média, o melhor e o pior dos últimos 30 quadros.
# Com "--pular 3", o melhor é o custo de um quadro que roda sem desenhar.
set -euo pipefail
cd "$(dirname "$0")/../.."
modo="$1"; nucleo="$2"; pasta="$(mkdir -p "$3" && cd "$3" && pwd)"; shift 3
prefixo=arm-linux-gnueabihf
case "$modo" in
  compilar)
    # O mesmo processador do 3DS: ARMv6 com VFP, só instruções ARM.
    opcoes="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -marm -mtp=soft"
    bin="$pasta/bin-$nucleo"; mkdir -p "$bin"
    for c in gcc g++; do
      printf '#!/bin/sh\nexec %s-%s "$@" %s\n' "$prefixo" "$c" "$opcoes" > "$bin/$c"
      chmod +x "$bin/$c"
    done
    ln -sf gcc "$bin/cc"; ln -sf g++ "$bin/c++"; ln -sf "$(command -v $prefixo-ar)" "$bin/ar"
    export PATH="$bin:$PATH" CC=gcc CXX=g++ AR=ar
    bash testes/executor/compilar.sh "$nucleo" "$pasta/$nucleo"
    ;;
  medir)
    contar="$(mktemp)"; trap 'rm -f "$contar"' EXIT
    gcc -O2 -Wall -Wextra -o "$contar" testes/custo/contar.c
    qemu-arm -L "/usr/$prefixo" -d in_asm,exec,nochain -D /dev/stderr "$pasta/$nucleo/executor" "$@" 2>&1 >/dev/null |
      "$contar" | tail -n 30 |
      awk '{ i += $2; f += $3; if ($2 > p) p = $2; if (NR == 1 || $2 < m) m = $2 }
           END { printf "milhões de instruções por quadro: média %.2f, melhor %.2f, pior %.2f; falhas de cache: %d\n", i/NR/1e6, m/1e6, p/1e6, f/NR }'
    ;;
  *) echo "uso: custo.sh compilar|medir ..." >&2; exit 1 ;;
esac
