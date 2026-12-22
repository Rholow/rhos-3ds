#!/usr/bin/env bash
# Baixa makerom e bannertool (que não vêm na imagem) da release no GitHub,
# conferindo o SHA-256. Origem e licença em docs/origem.md.
set -euo pipefail
. "$(dirname "$0")/comum.sh"

destino="${DEVKITPRO:-/opt/devkitpro}/tools/bin"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

baixar() { # nome, url, sha256 do zip, caminho do programa dentro do zip
  if [ -x "$destino/$1" ]; then echo "$1: já instalado"; return 0; fi
  curl -fsSL --retry 4 --retry-all-errors --max-time 120 -o "$tmp/$1.zip" "$2"
  echo "$3  $tmp/$1.zip" | sha256sum -c --quiet - || erro "$1: SHA-256 diferente do esperado"
  unzip -qo "$tmp/$1.zip" -d "$tmp/$1"
  install -m 755 "$tmp/$1/$4" "$destino/$1"
  echo "$1: instalado"
}

baixar makerom \
  https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.19.0/makerom-v0.19.0-ubuntu_x86_64.zip \
  287b809dec064e0ad597e3d272c49ecb7eed41693d5ee6fef9d8a8aa24c2497e makerom
baixar bannertool \
  https://github.com/diasurgical/bannertool/releases/download/1.2.0/bannertool.zip \
  69768596f836acb3e3aeaa66e47c6ba560dde813c6dfcd33c8afc25fe29b7524 linux-x86_64/bannertool
