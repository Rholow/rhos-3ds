#!/usr/bin/env bash
# Anexa um arquivo avulso a uma release que já existe, trocando o anterior de mesmo nome.
# Uso: tools/anexar.sh <tag> <arquivo>   (roda no Actions, com GH_TOKEN, depois do publicar.sh)
set -euo pipefail
. "$(dirname "$0")/comum.sh"

tag="${1:-}"; arquivo="${2:-}"
[ -n "$tag" ] && [ -f "$arquivo" ] || erro "uso: tools/anexar.sh <tag> <arquivo>"
nome="$(basename "$arquivo")"
repo="repos/$GITHUB_REPOSITORY"

# A imagem do devkitPro não traz o gh, e aqui bastam poucas chamadas da API.
chamar() { curl -fsS --max-time 300 -H "Authorization: Bearer $GH_TOKEN" -H "Accept: application/vnd.github+json" "$@"; }

# Build ultrapassado: o publicar.sh não moveu a tag, então o arquivo daqui não é o da release.
da_tag="$(chamar --retry 4 --retry-all-errors "https://api.github.com/$repo/git/ref/tags/$tag" |
  python3 -c 'import json, sys; print(json.load(sys.stdin)["object"]["sha"])')"
if [ "$da_tag" != "$GITHUB_SHA" ]; then
  echo "::warning::A $tag está em outro commit ($da_tag). $nome não foi anexado."
  exit 0
fi

ids="$(chamar --retry 4 --retry-all-errors "https://api.github.com/$repo/releases/tags/$tag" | python3 -c '
import json, sys
release = json.load(sys.stdin)
print(release["id"], *[a["id"] for a in release["assets"] if a["name"] == sys.argv[1]])' "$nome")"
read -r release antigo <<<"$ids"

if [ -n "$antigo" ]; then
  echo "apagando o $nome anterior"
  chamar -X DELETE "https://api.github.com/$repo/releases/assets/$antigo"
fi
chamar -X POST -H "Content-Type: application/octet-stream" --data-binary "@$arquivo" -o /dev/null \
  "https://uploads.github.com/$repo/releases/$release/assets?name=$nome"
echo "$nome anexado à $tag"
