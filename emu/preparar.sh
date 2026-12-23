#!/usr/bin/env bash
# Baixa os núcleos no commit fixado pelo repositório (submódulos em emu/nucleos/) e instala o que os testes
# usam para rodar código ARM (emu/docs/testes.md).
# Chamado pelo tools/instalar-pacotes.sh antes de compilar e pelos testes.
set -euo pipefail
cd "$(dirname "$0")/.."

ferramentas=(qemu-user gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf)
if ! command -v qemu-arm >/dev/null || ! command -v arm-linux-gnueabihf-g++ >/dev/null; then
  # Só os testes usam: sem elas o build segue, e o rodar.py avisa.
  { apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends "${ferramentas[@]}"; } \
    >/dev/null || echo "::warning::Emulador: não consegui instalar ${ferramentas[*]}. Os testes do SNES no Old serão pulados."
fi

for tentativa in 1 2 3 4; do
  if git submodule update --init --depth 1 --jobs 5 -- emu/nucleos; then
    git submodule status -- emu/nucleos
    exit 0
  fi
  echo "núcleos: tentativa $tentativa falhou, tentando de novo"
  sleep $((tentativa * 5))
done
echo "ERRO: não consegui baixar os núcleos." >&2
exit 1
