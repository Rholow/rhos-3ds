#!/usr/bin/env bash
# Chamado pelo tools/compilar.sh da raiz: gera o menu e um programa por núcleo, em .3dsx e .cia, em $SAIDA.
set -euo pipefail
cd "$(dirname "$0")"
VERSAO=0.6.0
REMASTER=6   # versão do .cia: aumenta a cada etapa, para o instalador aceitar a troca
LIBRETRO_H="$PWD/nucleos/fceumm/src/drivers/libretro/libretro-common/include"

programa() { # núcleo ("" para o menu), nome no HOME Menu, descrição, letras do ícone
  local nucleo="$1" titulo="$2" descricao="$3" sigla="$4"
  local app="rh-emu${1:+-$1}" b="$PWD/build/${1:-menu}" biblioteca="" id visivel=""
  id="$(build/tabela "$nucleo")"

  if [ -n "$nucleo" ]; then
    biblioteca="$(bash nucleos/compilar.sh "$nucleo" 3ds "$b/nucleo" | tail -n 1)"
  else
    visivel=visible,   # só o menu aparece no HOME Menu; os outros abrem por ele ou por um ícone de jogo
  fi

  python3 app/arte/gerar.py "$b/app" "$sigla"
  make -s -C app -j"$(nproc)" NUCLEO="$nucleo" VERSAO="$VERSAO" BIBLIOTECA="$biblioteca" \
    SAIDA="$b/app" LIBRETRO_H="$LIBRETRO_H" APP_TITLE="$titulo" \
    APP_DESCRIPTION="$descricao" APP_AUTHOR=Rholow APP_ICON="$b/app/icone.png"

  bannertool makebanner -i "$b/app/banner.png" -a "$b/app/banner.wav" -o "$b/app/banner.bnr" >/dev/null
  # O modelo decide o clock pelo .rsf, então o mesmo .cia serve ao Old e ao New.
  bannertool makesmdh -s "$titulo" -l "$descricao" -p Rholow -i "$b/app/icone.png" \
    -f "${visivel}allow3d,recordusage" -o "$b/app/cia.smdh" >/dev/null
  "$DEVKITARM/bin/arm-none-eabi-strip" -o "$b/app/cia.elf" "$b/app/$app.elf"
  makerom -f cia -o "$b/app/$app.cia" -elf "$b/app/cia.elf" -rsf app/cia.rsf \
    -icon "$b/app/cia.smdh" -banner "$b/app/banner.bnr" -exefslogo -target t \
    -DAPP_TITULO="$titulo" -DAPP_CODIGO="CTR-P-RHE${id: -1}" -DAPP_ID="$id" -DAPP_REMASTER="$REMASTER"

  install -D -m 644 "$b/app/$app.3dsx" "$SAIDA/3ds/$app/$app.3dsx"
  install -D -m 644 "$b/app/$app.cia" "$SAIDA/cias/$app.cia"
}

NUCLEOS=() # núcleo | nome do projeto | licença | arquivo da licença
nucleo() { NUCLEOS+=("$1|$2|$3|$4"); }
nucleo fceumm   "FCEUmm"           "GPLv2"                  Copying
nucleo gambatte "Gambatte"         "GPLv2"                  COPYING
nucleo gpgx     "Genesis Plus GX"  "própria, não comercial" LICENSE.txt
nucleo pce      "Beetle PCE Fast"  "GPLv2"                  COPYING
nucleo snes2002 "Snes9x 2002"      "própria, não comercial" src/copyright.h
nucleo snes2005 "Snes9x 2005"      "própria, não comercial, com partes GPLv2" copyright
nucleo stella   "Stella 2014"      "GPLv2"                  stella/license.txt

licencas() { # o pacote leva os programas, então leva também as licenças deles
  local linha id nome licenca texto
  echo "RH Emu $VERSAO"
  echo
  echo "O menu (rh-emu) e o programa em volta dos núcleos são nossos, sob a licença MIT."
  echo "Cada executável segue a licença do seu núcleo. O código dos núcleos é o original, menos as"
  echo "linhas trocadas antes de compilar, que estão no fim deste arquivo."
  echo "Este pacote é gratuito e não pode ser vendido: as licenças do Genesis Plus GX e dos Snes9x proíbem."
  for linha in "${NUCLEOS[@]}"; do
    IFS='|' read -r id nome licenca texto <<<"$linha"
    echo
    echo "rh-emu-$id: $nome, licença $licenca"
    echo "  código: $(git config -f ../.gitmodules "submodule.emu/nucleos/$id.url")"
    echo "  commit: $(git -C "nucleos/$id" rev-parse HEAD)"
  done
  echo
  echo "Também usa libctru, citro3d e citro2d (https://github.com/devkitPro), licença zlib."
  printf '\n%s\n\n' "======== RH Emu: MIT ========"
  cat app/LICENSE
  for linha in "${NUCLEOS[@]}"; do
    IFS='|' read -r id nome licenca texto <<<"$linha"
    printf '\n%s\n\n' "======== $nome ========"
    cat "nucleos/$id/$texto"
  done
  for texto in nucleos/ajustes/*.sed; do
    printf '\n%s\n\n' "======== Linhas trocadas (sed): $(basename "$texto" .sed) ========"
    cat "$texto"
  done
}

rm -rf build; mkdir -p build "$SAIDA/rhos-3ds/emu"
gcc -std=gnu11 -Wall -Wextra -Werror -Iapp/comum app/tabela.c app/comum/{sistemas,caminhos}.c -o build/tabela
build/tabela > "$SAIDA/rhos-3ds/emu/nucleos.txt"
licencas > "$SAIDA/rhos-3ds/emu/licencas.txt"

# Todos ao mesmo tempo; o registro de cada um sai inteiro, na ordem.
tarefas=() nomes=()
lancar() { programa "$@" >"build/${1:-menu}.log" 2>&1 & tarefas+=($!); nomes+=("${1:-menu}"); }
lancar ""       "RH Emu"                 "Emulador de consoles antigos"           MENU
lancar fceumm   "RH Emu: NES"            "Emulador de NES"                        NES
lancar gambatte "RH Emu: Game Boy"       "Emulador de Game Boy e Game Boy Color"  GB
lancar gpgx     "RH Emu: Mega Drive"     "Emulador de Mega Drive, Master System e Game Gear"  MD
lancar snes2002 "RH Emu: SNES (Old)"     "Emulador de SNES para o Old 3DS"        SNES
lancar snes2005 "RH Emu: SNES (New)"     "Emulador de SNES para o New 3DS"        SNES
lancar pce      "RH Emu: PC Engine"      "Emulador de PC Engine (HuCard)"         PCE
lancar stella   "RH Emu: Atari 2600"     "Emulador de Atari 2600"                 2600
falhou=0
for i in "${!tarefas[@]}"; do
  if wait "${tarefas[$i]}"; then echo "== ${nomes[$i]}: ok"
  else echo "== ${nomes[$i]}: FALHOU"; falhou=1; fi
  cat "build/${nomes[$i]}.log"
done
exit "$falhou"
