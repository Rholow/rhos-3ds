#!/usr/bin/env bash
# Compila um núcleo libretro a partir do commit fixado, sem sujar o submódulo.
# Uso: nucleos/compilar.sh <núcleo> <3ds|linux> <pasta de trabalho>
# Escreve o caminho da biblioteca na última linha.
#
# As opções são iguais nos dois alvos, para o teste no Linux valer pelo que roda no console.
set -euo pipefail
cd "$(dirname "$0")"

nucleo="$1"; alvo="$2"; trabalho="$3"
[ -e "$nucleo/.git" ] || bash ../preparar.sh >&2
commit="$(git -C "$nucleo" rev-parse --short=7 HEAD)"

rm -rf "$trabalho"; mkdir -p "$trabalho"
trabalho="$(cd "$trabalho" && pwd)"
git -C "$nucleo" archive HEAD | tar x -C "$trabalho"

# nome: prefixo da biblioteca. comum: pasta da libretro-common. lista: onde o núcleo diz quais
# arquivos dela usa (vazio: ele já os inclui sozinho).
makefile=Makefile; lista=Makefile.common
opcoes=(GIT_VERSION="\" $commit\"")
export CFLAGS="-DHAVE_NO_LANGEXTRA -ffunction-sections -fdata-sections" CXXFLAGS=""
case "$nucleo" in
  fceumm)
    # Sem filtro NTSC, sem pacotes HD e imagem em RGB565.
    nome=fceumm; makefile=Makefile.libretro
    comum=src/drivers/libretro/libretro-common
    opcoes+=(HAVE_NTSC=0 HAVE_HDPACK=0 WANT_32BPP=0)
    ;;
  gambatte)
    # Sem cabo de conexão pela rede.
    nome=gambatte; makefile=Makefile.libretro
    comum=libgambatte/libretro-common
    opcoes+=(HAVE_NETWORK=0)
    ;;
  gpgx)
    # Sem CD. O padrão do alvo 3DS reserva 32 MB para a ROM, que não cabem no Old: 10 MB é o limite
    # do projeto original. O aviso vira erro no GCC 14 ou mais novo (docs/estudo.md).
    nome=genesis_plus_gx; makefile=Makefile.libretro
    comum=libretro/libretro-common; lista=libretro/Makefile.common
    opcoes+=(HAVE_CHD=0 HAVE_CDROM=0 MAX_ROM_SIZE=10485760)
    CFLAGS+=" -Wno-error=incompatible-pointer-types"
    ;;
  pce)
    # Só HuCard: sem CD.
    nome=mednafen_pce_fast
    comum=libretro-common
    opcoes+=(HAVE_CHD=0 HAVE_CDROM=0)
    ;;
  stella)
    nome=stella2014
    comum=; lista=
    CXXFLAGS="$CFLAGS"
    ;;
  *) echo "ERRO: núcleo desconhecido: $nucleo" >&2; exit 1 ;;
esac
case "$alvo" in
  3ds)   opcoes+=(platform=ctr); saida="${nome}_libretro_ctr.a" ;;
  linux) opcoes+=(platform=unix); saida="${nome}_libretro.so" ;;
esac

montar() {
  make -C "$trabalho" -f "$makefile" -j"$(nproc)" "${opcoes[@]}" "$@" >>"$trabalho/make.log" 2>&1 ||
    { grep -E 'error|Error|undefined' "$trabalho/make.log" | head -n 20 >&2; tail -n 20 "$trabalho/make.log" >&2; exit 1; }
}

montar
if [ "$alvo" = 3ds ] && [ -n "$lista" ]; then
  # Na versão estática, o núcleo espera achar a libretro-common no RetroArch. Aqui ela entra na
  # biblioteca: os mesmos arquivos que o núcleo usa na versão .so.
  mapfile -t comuns < <(sed -n '/^ifneq (\$(STATIC_LINKING), 1)/,/^endif/s|.*\$(LIBRETRO_COMM_DIR)/\([^ ]*\)\.c\([ \\].*\)\?$|'"$comum"'/\1.o|p' "$trabalho/$lista")
  [ ${#comuns[@]} -gt 0 ] || { echo "ERRO: não achei a lista da libretro-common" >&2; exit 1; }
  montar "${comuns[@]}"
  (cd "$trabalho" && "$DEVKITARM/bin/arm-none-eabi-ar" rs "$saida" "${comuns[@]}" 2>/dev/null)
fi
[ -s "$trabalho/$saida" ] || { echo "ERRO: $nucleo não gerou $saida" >&2; exit 1; }
echo "$trabalho/$saida"
