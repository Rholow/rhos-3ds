#!/usr/bin/env bash
# Testa o source/core/ com o gcc comum e compila o app na imagem devkitpro/devkitarm.
# Falha se algum teste falhar ou se o .3dsx ou o .cia não sair certo. Roda na sessão da nuvem e no Actions.
set -euo pipefail
cd "$(dirname "$0")/.."
erro() { echo "ERRO: $*" >&2; exit 1; }
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

echo "== transfer: testes do core com gcc"
# Aqui não existe o 3ds.h: se o core passar a depender do 3DS, esta compilação falha.
gcc -std=gnu11 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  -Isource/core -Isource/third_party/qrcodegen \
  source/core/*.c source/third_party/qrcodegen/*.c testes/*.c -o "$tmp/testes"
"$tmp/testes"
# Usado só no desenvolvimento, para ver a página num navegador: aqui basta compilar.
gcc -std=gnu11 -Wall -Wextra -Werror -Isource/core -Isource/third_party/qrcodegen \
  source/core/*.c source/third_party/qrcodegen/*.c tools/servir.c -o "$tmp/servir"

echo "== transfer: compilando o app"
mkdir -p build
touch build/antigo.cia build/antigo.3dsx   # a compilação tem de apagar os arquivos antigos
../tools/compilar.sh transfer

achados="$(find build saida -name '*.3dsx' -o -name '*.cia' | sort | tr '\n' ' ')"
[ "$achados" = "build/3ds-transfer.3dsx build/3ds-transfer.cia saida/3ds/3ds-transfer/3ds-transfer.3dsx saida/cias/3ds-transfer.cia " ] ||
  erro "deviam sair só um .3dsx e um .cia, em build/ e em saida/. Saiu: $achados"

app=saida/3ds/3ds-transfer/3ds-transfer.3dsx
cia=saida/cias/3ds-transfer.cia
[ "$(head -c 4 "$app")" = 3DSX ] || erro "o arquivo gerado não é um .3dsx"
for f in "$app" "$cia"; do
  grep -qa "Escolher arquivos" "$f" || erro "a página de envio não entrou em $f"
done
python3 - "$cia" <<'PY'
import sys
sys.path.insert(0, "../pack")
import checar

dados = open(sys.argv[1], "rb").read()
esperado = checar.carregar_listas()[0].get("3ds-transfer.cia")
achado = checar.title_id_do_cia(dados)
if not esperado or achado != esperado:
    sys.exit(f"ERRO: o .cia tem o title ID {achado}, e pack/cias-nossas.txt diz {esperado}")
# O ícone (SMDH) traz o nome e o autor que aparecem no HOME Menu.
smdh = dados.find(b"SMDH")
nome, autor = (dados[smdh + p:smdh + p + 0x80].decode("utf-16-le").rstrip("\0") for p in (0x8, 0x188))
if smdh < 0 or (nome, autor) != ("3ds-transfer", "rhos-3ds"):
    sys.exit(f"ERRO: o .cia traz o nome {nome!r} e o autor {autor!r}")
PY
echo "transfer: tudo certo (.3dsx com $(stat -c %s "$app") bytes, .cia com $(stat -c %s "$cia"))"
