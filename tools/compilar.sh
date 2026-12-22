#!/usr/bin/env bash
# Apaga a build antiga e compila uma pasta com devkitARM.
# Uso: tools/compilar.sh <pasta>
# O resultado fica em <pasta>/saida/, já na estrutura da raiz do microSD.
set -euo pipefail
. "$(dirname "$0")/comum.sh"

pasta="${1:-}"; pasta="${pasta%/}"
pasta_valida "$pasta" || erro "uso: tools/compilar.sh <${PASTAS_DE_CODIGO[*]}>"
cd "$RAIZ"

if ! tem_codigo "$pasta"; then
  echo "$pasta: ainda sem código, nada a compilar."
  exit 0
fi

# Fora da imagem do devkitPro (sessão na nuvem), repete tudo dentro dela.
if [ ! -d "${DEVKITARM:-/nao-existe}" ]; then
  command -v docker >/dev/null || erro "sem devkitARM e sem docker."
  docker info >/dev/null 2>&1 || erro "o docker está parado. Inicie com: dockerd &"
  opcoes=()
  if [ -f /root/.ccr/ca-bundle.crt ]; then
    opcoes+=(-v /root/.ccr/ca-bundle.crt:/etc/ssl/certs/ca-certificates.crt:ro)
  fi
  exec docker run --rm --network host -e HTTPS_PROXY -e https_proxy="${HTTPS_PROXY:-}" \
    "${opcoes[@]}" -v "$RAIZ:$RAIZ" -w "$RAIZ" devkitpro/devkitarm:latest \
    bash -c 'git config --global --add safe.directory "*"
             tools/instalar-pacotes.sh "$1" && tools/compilar.sh "$1"' _ "$pasta"
fi

echo "== $pasta: apagando a build antiga"
rm -rf "${pasta:?}/saida"
# Só apaga o que não está versionado, para não tocar em código de terceiros.
while IFS= read -r -d '' d; do
  [ -n "$(git ls-files -- "$d" | head -n 1)" ] || rm -rf "$d"
done < <(find "$pasta" -type d -name build -prune -print0)
while IFS= read -r -d '' f; do
  git ls-files --error-unmatch -- "$f" >/dev/null 2>&1 || rm -f "$f"
done < <(find "$pasta" -type f \( -name '*.3dsx' -o -name '*.cia' -o -name '*.firm' \
           -o -name '*.elf' -o -name '*.smdh' \) -print0)

echo "== $pasta: compilando"
mkdir -p "$pasta/saida"
if [ -f "$pasta/compilar.sh" ]; then
  # A própria pasta compila e preenche a saida/.
  (cd "$pasta" && SAIDA="$RAIZ/$pasta/saida" bash ./compilar.sh)
else
  make -C "$pasta" -j"$(nproc)"
  for f in "$pasta"/*.3dsx; do
    [ -e "$f" ] || continue
    nome="$(basename "$f" .3dsx)"
    mkdir -p "$pasta/saida/3ds/$nome"
    cp "$f" "$pasta/saida/3ds/$nome/"
  done
  for f in "$pasta"/*.cia; do
    [ -e "$f" ] || continue
    mkdir -p "$pasta/saida/cias"
    cp "$f" "$pasta/saida/cias/"
  done
  [ ! -f "$pasta/boot.firm" ] || cp "$pasta/boot.firm" "$pasta/saida/"
fi

[ -n "$(find "$pasta/saida" -type f -print -quit)" ] || erro "$pasta compilou, mas a saida/ ficou vazia."
echo "== $pasta: pronto"
find "$pasta/saida" -type f | sort
