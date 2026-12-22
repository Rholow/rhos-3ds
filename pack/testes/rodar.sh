#!/usr/bin/env bash
# Testa a checagem e a montagem com arquivos falsos, criados na hora.
set -euo pipefail
aqui="$(cd "$(dirname "$0")" && pwd)"
python3 "$aqui/testar_checar.py"

falha() { echo "FALHA: $*" >&2; exit 1; }
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/r/tools" "$tmp/r/pack/sd" "$tmp/r/luma" "$tmp/r/emu"
cp "$aqui/../../tools/comum.sh" "$tmp/r/tools/"
cp "$aqui"/../{montar.sh,checar.py,cias-nossas.txt,excecoes.txt} "$tmp/r/pack/"
cd "$tmp/r"; git init -q .

mkdir -p pack/saida; touch pack/saida/RH-3DS-antigo.zip
pack/montar.sh teste-1 >/dev/null || falha "pacote vazio deveria montar"
[ ! -e pack/saida/RH-3DS-antigo.zip ] || falha "não apagou o pacote antigo"
lista="$(unzip -Z1 pack/saida/RH-3DS-teste-1.zip)"
for d in luma/ 3ds/ cias/; do grep -qx "$d" <<<"$lista" || falha "faltou $d no zip"; done
if pack/montar.sh v0.1 >/dev/null 2>&1; then falha "release sem boot.firm passou"; fi
for v in '' '../x' 'a b' '-x'; do
  if pack/montar.sh "$v" >/dev/null 2>&1; then falha "versão inválida passou: '$v'"; fi
done

mkdir -p luma/saida emu/saida; printf 'FIRM\0' > luma/saida/boot.firm
pack/montar.sh v0.1 >/dev/null || falha "release com boot.firm deveria montar"
grep -qx boot.firm <<<"$(unzip -Z1 pack/saida/RH-3DS-v0.1.zip)" || falha "faltou boot.firm no zip"
printf 'FIRM\0' > emu/saida/boot.firm
if pack/montar.sh teste-2 >/dev/null 2>&1; then falha "conflito entre pastas passou"; fi
rm emu/saida/boot.firm; mkdir emu/saida/roms; echo x > emu/saida/roms/jogo.sfc
if pack/montar.sh teste-3 >/dev/null 2>&1; then falha "jogo no pacote passou"; fi
echo "pack: tudo certo"
