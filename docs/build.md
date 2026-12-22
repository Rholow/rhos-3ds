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

## Publicação
- Push no main ou disparo manual sem versão: atualiza a pré-release `rhos3ds-teste`.
- Tag `v*`, ou disparo manual no main com `versao=v0.1`: cria a release final. Exige `boot.firm`.
- Disparar pela sessão: `gh api -X POST repos/Rholow/rhos-3ds/actions/workflows/build.yml/dispatches -f ref=main` (para dar a versão: `-f 'inputs[versao]=v0.1'`).

## Se a checagem barrar algo nosso
- `.cia` nosso: cadastre o nome e o title ID em `pack/cias-nossas.txt`.
- Homebrew livre em formato de jogo (ex.: `.nds`): cadastre em `pack/excecoes.txt`, com o SHA-256.
