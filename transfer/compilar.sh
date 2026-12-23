#!/usr/bin/env bash
# Chamado pelo tools/compilar.sh da raiz: compila e põe o app em $SAIDA,
# na estrutura da raiz do microSD.
set -euo pipefail
make -j"$(nproc)"
install -D -m 644 build/3ds-transfer.3dsx "$SAIDA/3ds/3ds-transfer/3ds-transfer.3dsx"
install -D -m 644 build/3ds-transfer.cia "$SAIDA/cias/3ds-transfer.cia"
