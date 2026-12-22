# shellcheck shell=bash
# Funções usadas pelos scripts do grupo. Use com: . tools/comum.sh
RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PASTAS_DE_CODIGO=(luma transfer emu scan conquistas)

erro() { echo "ERRO: $*" >&2; exit 1; }

# A pasta tem código quando existe um Makefile ou um compilar.sh nela.
tem_codigo() { [ -f "$RAIZ/$1/Makefile" ] || [ -f "$RAIZ/$1/compilar.sh" ]; }

pasta_valida() {
  local p
  for p in "${PASTAS_DE_CODIGO[@]}"; do [ "$p" = "$1" ] && return 0; done
  return 1
}
