#!/usr/bin/env bash
# Compila um núcleo para Linux e o executor ligado nele.
# Uso: executor/compilar.sh <núcleo> <pasta>   (o executor sai em <pasta>/executor)
set -euo pipefail
cd "$(dirname "$0")/../.."
nucleo="$1"; pasta="$2"
so="$(bash nucleos/compilar.sh "$nucleo" linux "$pasta/nucleo" | tail -n 1)"
gcc -std=gnu11 -O2 -g -Wall -Wextra -Werror -Iapp/comum \
  -isystem nucleos/fceumm/src/drivers/libretro/libretro-common/include \
  testes/executor/executor.c app/comum/nucleo.c app/comum/caminhos.c "app/nucleos/$nucleo.c" \
  "$so" -Wl,-rpath,"$(dirname "$so")" -o "$pasta/executor"
