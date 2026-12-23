#!/usr/bin/env bash
# Testa o source/core/ com o gcc comum e compila o app na imagem devkitpro/devkitarm.
# Falha se algum teste falhar ou se o .3dsx não sair. Roda na sessão da nuvem e no Actions.
set -euo pipefail
cd "$(dirname "$0")/.."
erro() { echo "ERRO: $*" >&2; exit 1; }
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

echo "== transfer: testes do core com gcc"
# Aqui não existe o 3ds.h: se o core passar a depender do 3DS, esta compilação falha.
gcc -std=gnu11 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  -Isource/core -Isource/third_party/qrcodegen \
  source/core/*.c source/third_party/qrcodegen/*.c testes/*.c -o "$tmp/testes"
"$tmp/testes"
# Usado só no desenvolvimento, para ver a página num navegador: aqui basta compilar.
gcc -std=gnu11 -Wall -Wextra -Werror -Isource/core -Isource/third_party/qrcodegen \
  source/core/*.c source/third_party/qrcodegen/*.c tools/servir.c -o "$tmp/servir"

echo "== transfer: compilando o app"
../tools/compilar.sh transfer
app=saida/3ds/3ds-transfer/3ds-transfer.3dsx
[ -s "$app" ] || erro "o .3dsx não saiu"
[ "$(head -c 4 "$app")" = 3DSX ] || erro "o arquivo gerado não é um .3dsx"
grep -qa "Escolher arquivos" "$app" || erro "a página de envio não entrou no app"
echo "transfer: tudo certo ($(stat -c %s "$app") bytes)"
