#!/usr/bin/env bash
# Publica o zip numa release, apagando antes os arquivos antigos dela.
# Uso: tools/publicar.sh <tag> <arquivo.zip>   (roda no Actions, com GH_TOKEN)
set -euo pipefail
. "$(dirname "$0")/comum.sh"

tag="${1:-}"; zip="${2:-}"
[ -n "$tag" ] && [ -f "$zip" ] || erro "uso: tools/publicar.sh <tag> <arquivo.zip>"
export GH_REPO="$GITHUB_REPOSITORY"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

# A imagem do devkitPro não traz o gh: baixa da release oficial, com SHA-256 fixo.
if ! command -v gh >/dev/null; then
  curl -fsSL --retry 4 --retry-all-errors --max-time 120 -o "$tmp/gh.tgz" \
    https://github.com/cli/cli/releases/download/v2.108.0/gh_2.108.0_linux_amd64.tar.gz
  echo "09e70fd99387e52be0194131aafbac111d3404970ccc0a936f77654bba5f691e  $tmp/gh.tgz" | sha256sum -c --quiet - || erro "gh: SHA-256 diferente do esperado"
  tar xzf "$tmp/gh.tgz" -C "$tmp"
  PATH="$tmp/gh_2.108.0_linux_amd64/bin:$PATH"
fi

# O token do Actions não pode mover a tag para um commit com workflow diferente do que está no main
# (403). Isso acontece com um build que esperou na fila enquanto o build.yml mudava: ele está
# ultrapassado, e o build do commit que mudou o workflow publica no lugar dele.
workflows() { gh api "repos/$GH_REPO/contents/.github/workflows?ref=$1" --jq '[.[] | .name + " " + .sha] | sort | join("\n")'; }
if [ "$tag" = rhos3ds-teste ]; then
  deste="$(workflows "$GITHUB_SHA")"; do_main="$(workflows main)"
  if [ "$deste" != "$do_main" ]; then
    echo "::warning::Build ultrapassado: o workflow mudou no main depois deste commit. Nada foi publicado."
    exit 0
  fi
fi

if [ "$tag" = rhos3ds-teste ]; then titulo="RH-3DS (teste)"; tipo=(--prerelease)
else titulo="RH-3DS $tag"; tipo=(--prerelease=false)
fi

notas="$tmp/notas.md"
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
  # Move a tag antes de apagar: se isso falhar, a release continua com o zip anterior.
  if [ "$tag" = rhos3ds-teste ]; then
    gh api -X PATCH "repos/$GH_REPO/git/refs/tags/$tag" -f sha="$GITHUB_SHA" -F force=true --silent
  fi
  while IFS= read -r antigo; do
    [ -n "$antigo" ] || continue
    echo "apagando $antigo"
    gh release delete-asset "$tag" "$antigo" --yes
  done < <(gh release view "$tag" --json assets --jq '.assets[].name')
  gh release upload "$tag" "$zip" --clobber
  gh release edit "$tag" --title "$titulo" --notes-file "$notas" "${tipo[@]}"
else
  gh release create "$tag" "$zip" --target "$GITHUB_SHA" --title "$titulo" --notes-file "$notas" "${tipo[@]}"
fi

# Artefatos de builds antigas do mesmo ramo: a release já substituiu todos eles.
gh api "repos/$GH_REPO/actions/artifacts?per_page=100" \
  --jq '.artifacts[] | select(.name | startswith("RH-3DS-")) | [.id, .workflow_run.id, .workflow_run.head_branch] | @tsv' |
while IFS=$'\t' read -r id run ramo; do
  if [ "$run" != "$GITHUB_RUN_ID" ] && [ "$ramo" = "$GITHUB_REF_NAME" ]; then
    echo "apagando o artefato $id"
    gh api -X DELETE "repos/$GH_REPO/actions/artifacts/$id" --silent
  fi
done
