#!/usr/bin/env bash
# Confere a estrutura do boot.firm compilado. Não substitui o teste no console.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 testes/conferir_firm.py saida/boot.firm
