#!/usr/bin/env bash
# Instala o que o build precisa, dentro da imagem devkitpro/devkitarm.
# Uso: tools/instalar-pacotes.sh [pasta...]   (sem pasta: todas as que têm código)
# No Actions, DKP_CACHE=true diz que o cache desta semana já tem tudo: nem fala com o servidor.
set -euo pipefail
. "$(dirname "$0")/comum.sh"
cd "$RAIZ"

pastas=("$@")
if [ ${#pastas[@]} -eq 0 ]; then
  for p in "${PASTAS_DE_CODIGO[@]}"; do if tem_codigo "$p"; then pastas+=("$p"); fi; done
fi

listas=(tools/pacotes-dkp.txt)
for p in "${pastas[@]}"; do
  [ ! -f "$p/pacotes-dkp.txt" ] || listas+=("$p/pacotes-dkp.txt")
done
mapfile -t pacotes < <(sed 's/#.*//' "${listas[@]}" | tr -s ' \t' '\n' | grep -v '^$' | sort -u)

sincronizar() { dkp-pacman -Sy || { sleep 5; dkp-pacman -Sy; }; }
instalar() { dkp-pacman -S --needed --noconfirm "${pacotes[@]}"; }

# O servidor do devkitPro recusa (403) parte das máquinas do Actions, então há dois planos B:
# o último cache e, sem ele, as versões que já vêm na imagem.
if [ "${DKP_CACHE:-}" = true ] && instalar; then
  echo "Pacotes: cache desta semana."
elif sincronizar && instalar; then
  echo "Pacotes: em dia com o servidor."
  [ -z "${GITHUB_OUTPUT:-}" ] || echo "sincronizado=sim" >> "$GITHUB_OUTPUT"
elif instalar; then
  echo "AVISO: servidor do devkitPro indisponível. Usei o último cache ou as versões da imagem."
else
  faltando="$(dkp-pacman -T "${pacotes[@]}" || true)"
  [ -z "$faltando" ] || erro "não consegui instalar: $(tr '\n' ' ' <<<"$faltando")"
  echo "AVISO: servidor do devkitPro indisponível. Usei as versões da imagem."
fi

tools/instalar-ferramentas.sh
for p in "${pastas[@]}"; do
  [ ! -f "$p/preparar.sh" ] || { echo "== $p: preparar.sh"; bash "$p/preparar.sh"; }
done
