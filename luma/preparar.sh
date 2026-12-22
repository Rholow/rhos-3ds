#!/usr/bin/env bash
# Instala o que o Luma3DS precisa e a imagem devkitpro/devkitarm não traz: firmtool.
# Chamado pelo tools/instalar-pacotes.sh, dentro do container. Origem em docs/origem.md.
# (O makerom, que o Luma3DS também usa, já vem do tools/instalar-ferramentas.sh.)
set -euo pipefail

destino=/opt/firmtool
baixar() { # url, sha256, arquivo
  curl -fsSL --retry 4 --retry-all-errors --max-time 120 -o "$3" "$1"
  echo "$2  $3" | sha256sum -c --quiet - || { echo "ERRO: $3: SHA-256 diferente do esperado" >&2; exit 1; }
}

if command -v firmtool >/dev/null; then echo "firmtool: já instalado"; exit 0; fi
mkdir -p "$destino"

# firmtool v1.4: um arquivo só, no commit da tag.
baixar https://raw.githubusercontent.com/TuxSH/firmtool/fdc7085c2394d87ce5dbdfecdf51423e1e7b00a1/firmtool/__main__.py \
  074397662c5a0169fbbc80c2c2aeeada13d6a83832e9933fb535ea06974985e6 "$destino/firmtool.py"

# pycryptodome 3.23.0, a única dependência dele. O .whl é um zip comum.
baixar https://files.pythonhosted.org/packages/5f/e9/a09476d436d0ff1402ac3867d933c61805ec2326c6ea557aeeac3825604e/pycryptodome-3.23.0-cp37-abi3-manylinux_2_17_x86_64.manylinux2014_x86_64.whl \
  c8987bd3307a39bc03df5c8e0e3d8be0c4c3518b7f044b0f4c15d1aa78f52575 "$destino/pycryptodome.whl"
unzip -qo "$destino/pycryptodome.whl" -d "$destino/lib"
rm "$destino/pycryptodome.whl"

cat > /usr/local/bin/firmtool <<FIM
#!/bin/sh
PYTHONPATH="$destino/lib" exec python3 "$destino/firmtool.py" "\$@"
FIM
chmod 755 /usr/local/bin/firmtool
firmtool --help >/dev/null
echo "firmtool: instalado"
