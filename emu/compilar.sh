#!/usr/bin/env bash
# Chamado pelo tools/compilar.sh da raiz: gera um .3dsx e um .cia por núcleo em $SAIDA.
set -euo pipefail
cd "$(dirname "$0")"
VERSAO=0.2.0
REMASTER=2   # versão do .cia: aumenta a cada etapa, para o instalador aceitar a troca
LIBRETRO_H="$PWD/nucleos/fceumm/src/drivers/libretro/libretro-common/include"

compilar() { # núcleo, console, unique ID (tabela em docs/contrato-abertura.md)
  local nucleo="$1" console="$2" id="$3" app="rh-emu-$1" b="$PWD/build/$1" biblioteca
  local titulo="RH Emu: $console" descricao="Emulador de $console"

  echo "== $app: núcleo"
  biblioteca="$(bash nucleos/compilar.sh "$nucleo" 3ds "$b/nucleo" | tail -n 1)"

  echo "== $app: app e .3dsx"
  python3 app/arte/gerar.py "$b/app" "$console"
  make -s -C app -j"$(nproc)" NUCLEO="$nucleo" VERSAO="$VERSAO" BIBLIOTECA="$biblioteca" \
    SAIDA="$b/app" LIBRETRO_H="$LIBRETRO_H" APP_TITLE="$titulo" \
    APP_DESCRIPTION="$descricao" APP_AUTHOR=Rholow APP_ICON="$b/app/icone.png"

  echo "== $app: .cia"
  bannertool makebanner -i "$b/app/banner.png" -a "$b/app/banner.wav" -o "$b/app/banner.bnr" >/dev/null
  # O modelo decide o clock pelo .rsf, então o mesmo .cia serve ao Old e ao New.
  bannertool makesmdh -s "$titulo" -l "$descricao" -p Rholow -i "$b/app/icone.png" \
    -f visible,allow3d,recordusage -o "$b/app/cia.smdh" >/dev/null
  "$DEVKITARM/bin/arm-none-eabi-strip" -o "$b/app/cia.elf" "$b/app/$app.elf"
  makerom -f cia -o "$b/app/$app.cia" -elf "$b/app/cia.elf" -rsf app/cia.rsf \
    -icon "$b/app/cia.smdh" -banner "$b/app/banner.bnr" -exefslogo -target t \
    -DAPP_TITULO="$titulo" -DAPP_CODIGO="CTR-P-RHE${id: -1}" -DAPP_ID="$id" -DAPP_REMASTER="$REMASTER"

  install -D -m 644 "$b/app/$app.3dsx" "$SAIDA/3ds/$app/$app.3dsx"
  install -D -m 644 "$b/app/$app.cia" "$SAIDA/cias/$app.cia"
}

licencas() { # o pacote leva os programas, então leva também as licenças deles
  local arquivo="$SAIDA/rhos-3ds/emu/licencas.txt"
  mkdir -p "$(dirname "$arquivo")"
  {
    echo "RH Emu $VERSAO"
    echo
    echo "O programa em volta dos núcleos é nosso, sob a licença MIT (texto abaixo)."
    echo "Cada executável segue a licença do seu núcleo:"
    echo
    echo "rh-emu-fceumm: FCEUmm, GPLv2, sem alterações"
    echo "  código: https://github.com/libretro/libretro-fceumm"
    echo "  commit: $(git -C nucleos/fceumm rev-parse HEAD)"
    echo
    echo "Também usa libctru, citro3d e citro2d (https://github.com/devkitPro), licença zlib."
    printf '\n%s\n\n' "======== RH Emu: MIT ========"
    cat app/LICENSE
    printf '\n%s\n\n' "======== FCEUmm: GPLv2 ========"
    cat nucleos/fceumm/Copying
  } > "$arquivo"
}

rm -rf build
compilar fceumm NES 0xFF3E2
licencas
