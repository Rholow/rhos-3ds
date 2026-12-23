#!/usr/bin/env bash
# Confere a estrutura do boot.firm compilado. Não substitui o teste no console.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 testes/conferir_firm.py saida/boot.firm
python3 testes/conferir_menu.py sysmodules/rosalina/rosalina.elf

# Leitura e escrita do luma/rh/config.ini e dos ajustes por jogo, no gcc do próprio build.
teste="$(mktemp)"; trap 'rm -f "$teste"' EXIT
for t in config jogo; do
  gcc -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -o "$teste" "testes/$t.c"
  "$teste"
done
# A seção Rede com o sistema simulado. Os includes do 3DS saem: quem faz o papel deles é o testes/rede.c.
R=sysmodules/rosalina/source/menus
{ cat testes/rede.c; sed -n '/^char letraDoMenu/,/^}/p' $R/jogo_atual.c; sed '/^#include/d' $R/rede.c; } |
  gcc -std=gnu11 -Wall -Wextra -Werror -funsigned-char -fsanitize=address,undefined -o "$teste" -x c -
"$teste"
cmp arm9/data/config_template.ini sysmodules/rosalina/data/config_template.ini

# Old ou New 3DS: só o rhIsN3DS(), de include/rh_modelo.h, decide. O hbldr.c converte o tipo de memória, não detecta.
if grep -rnE '10140FFC|SOCINFO|0x10001, *0\) *[=!]=|0x10000, *0x201|getNumberOfCores\(\) *==|app_memtype *>= *6' \
    --include='*.c' --include='*.cpp' --include='*.h' --include='*.s' arm9 arm11 k11_extension sysmodules; then
  echo "FALHA: detecção de Old/New fora do include/rh_modelo.h"; exit 1
fi
echo "modelo: uma detecção só"

# Com qualquer outro tamanho, o Luma3DS ignora a splash sem avisar.
for esperado in "288000 splash.bin" "230400 splashbottom.bin"; do
  read -r tamanho nome <<<"$esperado"
  [ "$(stat -c %s "saida/luma/$nome")" = "$tamanho" ] || { echo "FALHA: $nome não tem $tamanho bytes"; exit 1; }
done
echo "splash: as duas telas no tamanho certo"
