#!/usr/bin/env bash
# Ponto de entrada do tools/testar-ci.sh da raiz: testa o source/core/ com o gcc comum e confere o .3dsx.
set -euo pipefail
cd "$(dirname "$0")/.."
erro() { echo "ERRO: $*" >&2; exit 1; }
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

# Aqui não existe o 3ds.h: se o core passar a depender do 3DS, esta compilação falha.
gcc -std=gnu11 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  -Isource/core source/core/*.c testes/testes.c -o "$tmp/testes"
(cd "$tmp" && ./testes)

# Console novo no emulador: só avisa, para não derrubar o build de quem está no emu/.
while read -r id; do
  grep -q "{\"$id\"," source/core/sistemas.c ||
    echo "::warning::O emulador tem o console \"$id\", e o RH Scan ainda não (scan/source/core/sistemas.c)."
done < <(sed -n 's/^    { "\([a-z0-9]*\)", *"[^"]*", *"[a-z|0-9]*", *"[a-z0-9]*".*/\1/p' ../emu/app/comum/sistemas.c)

app=saida/3ds/rhscan/rhscan.3dsx
[ -f "$app" ] || erro "falta $app: rode antes tools/compilar.sh scan"
[ "$(find build saida -name '*.3dsx' | wc -l)" = 2 ] || erro "sobrou .3dsx de um build antigo"
[ "$(head -c 4 "$app")" = 3DSX ] || erro "o arquivo gerado não é um .3dsx"
python3 - "$app" <<'PY'
import sys
dados = open(sys.argv[1], "rb").read()
smdh = dados.find(b"SMDH")
nome, autor = (dados[smdh + p:smdh + p + 0x80].decode("utf-16-le").rstrip("\0") for p in (0x8, 0x188))
if smdh < 0 or (nome, autor) != ("RH Scan", "rhos-3ds"):
    sys.exit(f"ERRO: o .3dsx traz o nome {nome!r} e o autor {autor!r}")
PY
echo "scan: tudo certo (.3dsx com $(stat -c %s "$app") bytes)"
