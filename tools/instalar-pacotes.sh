#!/usr/bin/env bash
# Instala o que o build precisa, dentro da imagem devkitpro/devkitarm.
# Uso: tools/instalar-pacotes.sh [pasta...]   (sem pasta: todas as que têm código)
#      tools/instalar-pacotes.sh --chave      (sincroniza e mostra a chave do cache)
set -euo pipefail
. "$(dirname "$0")/comum.sh"
cd "$RAIZ"

modo=instalar
[ "${1:-}" = "--chave" ] && { modo=chave; shift; }
pastas=("$@")
if [ ${#pastas[@]} -eq 0 ]; then
  for p in "${PASTAS_DE_CODIGO[@]}"; do if tem_codigo "$p"; then pastas+=("$p"); fi; done
fi

listas=(tools/pacotes-dkp.txt)
for p in "${pastas[@]}"; do
  [ ! -f "$p/pacotes-dkp.txt" ] || listas+=("$p/pacotes-dkp.txt")
done
mapfile -t pacotes < <(sed 's/#.*//' "${listas[@]}" | tr -s ' \t' '\n' | grep -v '^$' | sort -u)

tentar() {
  local i
  for i in 1 2 3; do
    "$@" && return 0
    echo "tentativa $i falhou: $*" >&2
    [ "$i" -eq 3 ] || sleep $((i * 5))
  done
  return 1
}

if [ "$modo" = chave ]; then
  # Vazio quer dizer que não há nada para baixar (a imagem já tem tudo em dia).
  tentar dkp-pacman -Sy >&2 || exit 0
  urls="$(dkp-pacman -Sp --needed "${pacotes[@]}" 2>/dev/null | grep -E '^(https?|file)://' | sort || true)"
  [ -z "$urls" ] || sha256sum <<<"$urls" | cut -c1-16
  exit 0
fi

if ! tentar dkp-pacman -Sy --needed --noconfirm "${pacotes[@]}"; then
  faltando="$(dkp-pacman -T "${pacotes[@]}" || true)"
  [ -z "$faltando" ] || erro "não consegui instalar: $(tr '\n' ' ' <<<"$faltando")"
  echo "AVISO: servidor do devkitPro fora do ar. Seguindo com as versões da imagem." >&2
fi

tools/instalar-ferramentas.sh
for p in "${pastas[@]}"; do
  [ ! -f "$p/preparar.sh" ] || { echo "== $p: preparar.sh"; bash "$p/preparar.sh"; }
done
