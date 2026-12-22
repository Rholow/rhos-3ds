#!/usr/bin/env bash
# Publica o zip numa release, apagando antes os arquivos antigos dela.
# Uso: tools/publicar.sh <tag> <arquivo.zip>   (precisa de GH_TOKEN, GITHUB_REPOSITORY e GITHUB_SHA)
set -euo pipefail
. "$(dirname "$0")/comum.sh"

tag="${1:-}"; zip="${2:-}"
[ -n "$tag" ] && [ -f "$zip" ] || erro "uso: tools/publicar.sh <tag> <arquivo.zip>"
export GH_REPO="$GITHUB_REPOSITORY"

if [ "$tag" = rhos3ds-teste ]; then titulo="RH-3DS (teste)"; tipo=(--prerelease)
else titulo="RH-3DS $tag"; tipo=(--prerelease=false)
fi

notas="$(mktemp)"; trap 'rm -f "$notas"' EXIT
{
  echo "Arquivo: \`$(basename "$zip")\`"
  echo "Commit: $GITHUB_SHA"
  if ! grep -qx boot.firm <<<"$(unzip -Z1 "$zip")"; then
    echo
    echo "**Pacote incompleto:** ainda sem \`boot.firm\`. Não copie para o microSD."
  fi
  echo
  echo "Sem firmware, chaves, arquivos do sistema, BIOS nem jogos."
} > "$notas"

if gh release view "$tag" >/dev/null 2>&1; then
  while IFS= read -r antigo; do
    [ -n "$antigo" ] || continue
    echo "apagando $antigo"
    gh release delete-asset "$tag" "$antigo" --yes
  done < <(gh release view "$tag" --json assets --jq '.assets[].name')
  if [ "$tag" = rhos3ds-teste ]; then
    gh api -X PATCH "repos/$GH_REPO/git/refs/tags/$tag" -f sha="$GITHUB_SHA" -F force=true --silent
  fi
  gh release upload "$tag" "$zip" --clobber
  gh release edit "$tag" --title "$titulo" --notes-file "$notas" "${tipo[@]}"
else
  gh release create "$tag" "$zip" --target "$GITHUB_SHA" --title "$titulo" --notes-file "$notas" "${tipo[@]}"
fi
