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
  if ldd "$tmp/$1/$4" 2>&1 | grep 'not found'; then erro "$1: esta versão não roda nesta imagem"; fi
  install -m 755 "$tmp/$1/$4" "$destino/$1"
  echo "$1: instalado"
}

baixar makerom \
  https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.18.4/makerom-v0.18.4-ubuntu_x86_64.zip \
  dd596854718c195c6e3229286be485b122921715555af8ae5cf8e9a465d9f970 makerom
baixar bannertool \
  https://github.com/diasurgical/bannertool/releases/download/1.2.0/bannertool.zip \
  69768596f836acb3e3aeaa66e47c6ba560dde813c6dfcd33c8afc25fe29b7524 linux-x86_64/bannertool
