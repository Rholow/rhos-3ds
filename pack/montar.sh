#!/usr/bin/env bash
# Junta a saida/ de cada pasta em pack/saida/RH-3DS-<versão>.zip e confere o resultado.
# Uso: pack/montar.sh <versão>
set -euo pipefail
. "$(dirname "$0")/../tools/comum.sh"
cd "$RAIZ"

versao="${1:-}"
[[ "$versao" =~ ^[A-Za-z0-9][A-Za-z0-9._-]*$ ]] || erro "uso: pack/montar.sh <versão> (letras, números, ponto, - e _)"

echo "== apagando o pacote antigo"
rm -rf pack/build pack/saida
sd="$RAIZ/pack/build/sd"
mkdir -p "$sd"/{luma,3ds,cias} pack/saida

copiar() { # origem: copia tudo, sem deixar uma pasta sobrescrever a outra
  local f
  while IFS= read -r -d '' f; do
    f="${f#./}"
    [ ! -e "$sd/$f" ] || erro "$1/$f já veio de outra pasta"
    mkdir -p "$sd/$(dirname "$f")"
    cp "$1/$f" "$sd/$f"
  done < <(cd "$1" && find . -type f ! -name .gitkeep -print0)
}

copiar pack/sd
for p in "${PASTAS_DE_CODIGO[@]}"; do
  if [ -d "$p/saida" ]; then echo "== juntando $p"; copiar "$p/saida"
  elif tem_codigo "$p"; then erro "$p tem código, mas não foi compilada"
  else echo "== $p: ainda sem código"
  fi
done

if [ ! -f "$sd/boot.firm" ]; then
  # Uma release final sem boot.firm não ligaria o console.
  if [[ "$versao" =~ ^v[0-9] ]]; then erro "release $versao sem boot.firm"; fi
  echo "AVISO: pacote de teste sem boot.firm."
fi

{
  echo "RH-3DS $versao"
  echo
  if [ -f "$sd/boot.firm" ]; then
    echo "Copie tudo o que está neste zip para a raiz do microSD."
  else
    echo "PACOTE INCOMPLETO: ainda sem boot.firm. Não copie para o microSD."
  fi
  echo "Este pacote não traz firmware, chaves, BIOS nem jogos."
} > "$sd/LEIA-ME-RH-3DS.txt"

zip="$RAIZ/pack/saida/RH-3DS-$versao.zip"
(cd "$sd" && zip -qrX "$zip" .)

echo "== conferindo"
python3 pack/checar.py repo
python3 pack/checar.py pacote "$zip"
unzip -l "$zip"
