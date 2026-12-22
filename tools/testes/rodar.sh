#!/usr/bin/env bash
# Testa o compilar.sh e o testar-ci.sh num repositório temporário, sem devkitARM.
set -euo pipefail
origem="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
export DEVKITARM="$tmp"   # basta existir: o build falso não usa o compilador
falha() { echo "FALHA: $*" >&2; exit 1; }

r="$tmp/repo"; mkdir -p "$r/tools" "$r/luma" "$r/emu"
cp "$origem"/*.sh "$r/tools/"
cd "$r"; git init -q .

grep -q 'sem código' <<<"$(tools/compilar.sh luma)" || falha "pasta sem código deveria só passar"
tools/testar-ci.sh >/dev/null || falha "testar-ci sem código deveria passar"
if tools/compilar.sh ../fora >/dev/null 2>&1; then falha "pasta inválida foi aceita"; fi
if tools/compilar.sh >/dev/null 2>&1; then falha "sem argumento foi aceito"; fi

# Build com Makefile: apaga o antigo, preserva o versionado e coleta os produtos.
printf 'all:\n\tmkdir -p build; echo x > app.3dsx; echo x > app.cia; echo x > boot.firm\n' > emu/Makefile
mkdir -p emu/build emu/saida emu/terceiros/build
touch emu/build/velho emu/saida/velho emu/velho.3dsx emu/terceiros/build/fonte.c
git add emu/Makefile emu/terceiros
tools/compilar.sh emu >/dev/null || falha "build com Makefile"
for f in emu/build/velho emu/saida/velho emu/velho.3dsx; do [ ! -e "$f" ] || falha "$f não foi apagado"; done
[ -f emu/terceiros/build/fonte.c ] || falha "apagou arquivo versionado"
for f in 3ds/app/app.3dsx cias/app.cia boot.firm; do [ -f "emu/saida/$f" ] || falha "faltou $f"; done

# Build com compilar.sh próprio, e saida/ vazia tem de falhar.
# shellcheck disable=SC2016
echo 'mkdir -p "$SAIDA/luma"; echo x > "$SAIDA/luma/a.txt"' > luma/compilar.sh
tools/compilar.sh luma >/dev/null || falha "build com compilar.sh"
echo 'true' > luma/compilar.sh
if tools/compilar.sh luma >/dev/null 2>&1; then falha "saida vazia passou"; fi

mkdir -p emu/testes; echo 'exit 1' > emu/testes/rodar.sh
if tools/testar-ci.sh >/dev/null 2>&1; then falha "teste com falha passou"; fi
echo "tools: tudo certo"
