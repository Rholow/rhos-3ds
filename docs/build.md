# Build

Tudo roda no GitHub Actions (`.github/workflows/build.yml`), dentro da imagem `devkitpro/devkitarm`. Na sessão da nuvem, `tools/compilar.sh <pasta>` usa a mesma imagem pelo Docker (se o Docker estiver parado: `dockerd &`).

## Como uma pasta entra no build
Basta existir um destes arquivos na pasta. Não é preciso mexer no build.yml.

| Arquivo | Para que serve |
|---|---|
| `Makefile` | build simples: os `.3dsx`, `.cia` e o `boot.firm` gerados na pasta são recolhidos sozinhos |
| `compilar.sh` | build com mais passos: recebe `$SAIDA` e preenche essa pasta por conta própria. Tem prioridade sobre o Makefile |
| `pacotes-dkp.txt` | pacotes extras do dkp-pacman, um por linha (opcional) |
| `preparar.sh` | outras ferramentas que a pasta precisa instalar antes de compilar (opcional) |
| `testes/rodar.sh` | testes da pasta, chamados pelo `tools/testar-ci.sh` |

## Resultado
`<pasta>/saida/` tem a estrutura da raiz do microSD, e o `pack/montar.sh` junta todas:

```
boot.firm
luma/
3ds/<app>/<app>.3dsx
cias/<app>.cia
```

Duas pastas não podem gerar o mesmo arquivo: a montagem falha.

## Limpeza
A cada build, `compilar.sh` apaga `saida/`, as pastas `build/` e os `.3dsx`, `.cia`, `.firm`, `.elf` e `.smdh` da pasta, menos o que estiver versionado.

## Já instalado
- Pacotes de `tools/pacotes-dkp.txt`.
- `makerom` e `bannertool`, por `tools/instalar-ferramentas.sh`.
