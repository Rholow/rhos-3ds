#!/usr/bin/env bash
# Confere a estrutura do boot.firm compilado. Não substitui o teste no console.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 testes/conferir_firm.py saida/boot.firm
python3 testes/conferir_menu.py sysmodules/rosalina/rosalina.elf

# Com qualquer outro tamanho, o Luma3DS ignora a splash sem avisar.
for esperado in "288000 splash.bin" "230400 splashbottom.bin"; do
  read -r tamanho nome <<<"$esperado"
  [ "$(stat -c %s "saida/luma/$nome")" = "$tamanho" ] || { echo "FALHA: $nome não tem $tamanho bytes"; exit 1; }
done
echo "splash: as duas telas no tamanho certo"
