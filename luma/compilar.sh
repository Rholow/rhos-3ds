#!/usr/bin/env bash
# Compila o boot.firm. Chamado pelo tools/compilar.sh, que define $SAIDA.
set -euo pipefail

# Release do Luma3DS que está nesta pasta. O Makefile original lê isto das tags do git,
# que aqui são as do rhos-3ds, então os valores vão direto na linha de comando.
VERSAO_LUMA=13.5
COMMIT_LUMA=a50bf165

IFS=. read -r maior menor correcao <<<"$VERSAO_LUMA"
opcoes=(
  REVISION="v$VERSAO_LUMA" COMMIT="$COMMIT_LUMA" IS_RELEASE=1
  VERSION_MAJOR="$maior" VERSION_MINOR="$menor" VERSION_BUILD="${correcao:-0}"
)

make clean
make -j"$(nproc)" "${opcoes[@]}" boot.firm
firmtool parse boot.firm
cp boot.firm "$SAIDA/boot.firm"
