#!/usr/bin/env bash
# Chamado pelo tools/compilar.sh da raiz: gera um .3dsx e um .cia por núcleo em $SAIDA.
set -euo pipefail
cd "$(dirname "$0")"
VERSAO=0.2.0
LIBRETRO_H="$PWD/nucleos/fceumm/src/drivers/libretro/libretro-common/include"

compilar() { # núcleo
  local nucleo="$1" app="rh-emu-$1" b="$PWD/build/$1" biblioteca
  echo "== $app: núcleo"
  biblioteca="$(bash nucleos/compilar.sh "$nucleo" 3ds "$b/nucleo" | tail -n 1)"
  mkdir -p "$b/app"
  echo "== $app: app"
  make -s -C app -j"$(nproc)" NUCLEO="$nucleo" VERSAO="$VERSAO" BIBLIOTECA="$biblioteca" \
    SAIDA="$b/app" LIBRETRO_H="$LIBRETRO_H" APP_TITLE="RH Emu: $2" \
    APP_DESCRIPTION="Emulador de $2" APP_AUTHOR=Rholow
  install -D -m 644 "$b/app/$app.3dsx" "$SAIDA/3ds/$app/$app.3dsx"
}

rm -rf build
compilar fceumm NES
