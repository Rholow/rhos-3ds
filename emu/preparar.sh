#!/usr/bin/env bash
# Baixa os núcleos no commit fixado pelo repositório (submódulos em emu/nucleos/).
# Chamado pelo tools/instalar-pacotes.sh antes de compilar e pelos testes.
set -euo pipefail
cd "$(dirname "$0")/.."

for tentativa in 1 2 3 4; do
  if git submodule update --init --depth 1 -- emu/nucleos/fceumm; then
    git submodule status -- emu/nucleos/fceumm
    exit 0
  fi
  echo "núcleos: tentativa $tentativa falhou, tentando de novo"
  sleep $((tentativa * 5))
done
echo "ERRO: não consegui baixar os núcleos." >&2
exit 1
