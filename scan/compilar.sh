#!/usr/bin/env bash
# Chamado pelo tools/compilar.sh da raiz: compila e põe o app em $SAIDA,
# na estrutura da raiz do microSD.
set -euo pipefail
make -j"$(nproc)"
install -D -m 644 build/rhscan.3dsx "$SAIDA/3ds/rhscan/rhscan.3dsx"
