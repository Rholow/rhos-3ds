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

# Os poucos ajustes no código ficam em ajustes/<núcleo>.sed e valem só para esta cópia. Cada troca tem
# de achar o seu texto: uma versão nova do núcleo que o mude derruba o build em vez de perder o ajuste.
ajustar() { # arquivos...
  local troca arquivos=() f
  for f in "$@"; do arquivos+=("$trabalho/$f"); done
  while IFS= read -r troca; do
    [[ "$troca" == s/* ]] || continue
    sed -i "$troca w $trabalho/trocas.txt" "${arquivos[@]}"
    [ -s "$trabalho/trocas.txt" ] || { echo "ERRO: $nucleo: ajuste sem efeito: $troca" >&2; exit 1; }
  done < "ajustes/$nucleo.sed"
}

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
    ajustar libretro/libretro.c core/vdp_ctrl.c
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
  snes2005)
    # O som simples do Snes9x 1.43, e não o outro (USE_BLARGG_APU), exato e bem mais pesado.
    # O cabeçalho das opções não compila com HAVE_NO_LANGEXTRA: falta um #endif no original.
    nome=snes9x2005
    CFLAGS="${CFLAGS/-DHAVE_NO_LANGEXTRA /}"
    comum=; lista=
    ;;
  snes2002)
    # No 3DS o desenho usa outro código, com trechos em assembly ARM (o Makefile liga sozinho). O
    # custo.sh liga também aqui, para medir e comparar as imagens com as do Linux comum.
    nome=snes9x2002
    comum=; lista=
    ajustar src/mode7{,new}.c
    case "$("${CC:-gcc}" -dumpmachine)" in arm*) opcoes+=(ARM_ASM=1 ASM_CPU=0 ASM_SPC700=0) ;; esac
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
