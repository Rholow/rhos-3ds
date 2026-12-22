#!/usr/bin/env bash
# Compila um núcleo libretro a partir do commit fixado, sem sujar o submódulo.
# Uso: nucleos/compilar.sh <núcleo> <3ds|linux> <pasta de trabalho>
# Escreve o caminho da biblioteca na última linha.
set -euo pipefail
cd "$(dirname "$0")"

nucleo="$1"; alvo="$2"; trabalho="$3"
[ -e "$nucleo/.git" ] || bash ../preparar.sh >&2
commit="$(git -C "$nucleo" rev-parse --short=7 HEAD)"

rm -rf "$trabalho"; mkdir -p "$trabalho"
trabalho="$(cd "$trabalho" && pwd)"
git -C "$nucleo" archive HEAD | tar x -C "$trabalho"

case "$nucleo" in
  fceumm)
    # Iguais nos dois alvos, para o teste valer pelo que roda no console: sem filtro NTSC, sem
    # pacotes HD, sem traduções do menu do RetroArch e imagem em RGB565.
    export CFLAGS="-DHAVE_NO_LANGEXTRA -ffunction-sections -fdata-sections"
    opcoes=(HAVE_NTSC=0 HAVE_HDPACK=0 WANT_32BPP=0 GIT_VERSION="\" $commit\"")
    case "$alvo" in
      3ds)   opcoes+=(platform=ctr); saida=fceumm_libretro_ctr.a ;;
      linux) opcoes+=(platform=unix); saida=fceumm_libretro.so ;;
    esac
    make -C "$trabalho" -f Makefile.libretro -j"$(nproc)" "${opcoes[@]}" >"$trabalho/make.log" 2>&1 ||
      { tail -n 40 "$trabalho/make.log" >&2; exit 1; }
    if [ "$alvo" = 3ds ]; then
      # Na versão estática, o núcleo espera achar a libretro-common no RetroArch. Aqui ela entra na
      # biblioteca: os mesmos arquivos que o Makefile.common usa na versão .so.
      mapfile -t comuns < <(sed -n '/^ifneq (\$(STATIC_LINKING), 1)/,/^endif/s|.*\$(LIBRETRO_COMM_DIR)/\([^ ]*\)\.c.*|src/drivers/libretro/libretro-common/\1.o|p' "$trabalho/Makefile.common")
      [ ${#comuns[@]} -gt 0 ] || { echo "ERRO: não achei a lista da libretro-common" >&2; exit 1; }
      make -C "$trabalho" -f Makefile.libretro -j"$(nproc)" "${opcoes[@]}" "${comuns[@]}" >>"$trabalho/make.log" 2>&1 ||
        { tail -n 40 "$trabalho/make.log" >&2; exit 1; }
      (cd "$trabalho" && "$DEVKITARM/bin/arm-none-eabi-ar" rs "$saida" "${comuns[@]}" 2>/dev/null)
    fi
    ;;
  *) echo "ERRO: núcleo desconhecido: $nucleo" >&2; exit 1 ;;
esac
[ -s "$trabalho/$saida" ] || { echo "ERRO: $nucleo não gerou $saida" >&2; exit 1; }
echo "$trabalho/$saida"
