#!/usr/bin/env bash
# Roda os testes de todas as pastas que já têm código. Sem código, só passa.
# O teste de cada pasta é o <pasta>/testes/rodar.sh.
set -uo pipefail
. "$(dirname "$0")/comum.sh"
cd "$RAIZ" || exit 1

falhas=()
rodar() {
  echo "== testes: $1"
  if bash "$1/testes/rodar.sh"; then echo "== $1: passou"; else echo "== $1: FALHOU"; falhas+=("$1"); fi
}

for p in "${PASTAS_DE_CODIGO[@]}"; do
  if ! tem_codigo "$p"; then echo "$p: ainda sem código, passa."
  elif [ -f "$p/testes/rodar.sh" ]; then rodar "$p"
  else echo "AVISO: $p tem código, mas não tem testes/rodar.sh."
  fi
done
for p in pack tools; do [ ! -f "$p/testes/rodar.sh" ] || rodar "$p"; done

[ ${#falhas[@]} -eq 0 ] || erro "testes com falha: ${falhas[*]}"
echo "Todos os testes passaram."
