# rhos-3ds

Nada roda no PC do Rholow: tudo no GitHub (Claude Code na nuvem e GitHub Actions).

Sistema para a família Nintendo 3DS, montado como um pacote para copiar na raiz do microSD. Responda sempre em português do Brasil.

## Antes de começar
1. Leia docs/PLANO.md inteiro e o `git log`. Se uma sessão parou no meio, continue dali.
2. Leia o CLAUDE.md da pasta em que vai trabalhar e o docs/build.md.

## Regras do grupo
- O grupo é separado de qualquer outro projeto: não use nomes, código nem decisões de outros repositórios.
- Não peça permissão nem confirmação e não pare para aprovação. Escolha o padrão razoável, anote e siga. Só pare se não houver nenhum jeito de continuar, e aí diga o que falta.
- Commit e push direto no `main` ao fim de cada item numerado do prompt, sem branch nem PR.
- Instalação, compilação, montagem e publicação só na nuvem e no GitHub Actions.
- Não teste no 3DS e não peça teste no console. Cada prompt preenche a sua seção em docs/teste-final.md, e o dono faz um teste só, no fim.
- Nada da Nintendo no repositório, no Actions, nos artefatos ou na release: firmware, chaves, HOME Menu, arquivos do sistema, BIOS e jogos.
- Componentes de terceiros sempre baixados da release original no GitHub, com versão, origem e licença em docs/origem.md.
- Builds antigas são apagadas a cada build.
- O sistema é universal: Old 3DS, New 3DS, 2DS e New 2DS XL, detectando o modelo onde isso importar. O console do dono é um Old 3DS, então ele é o piso de desempenho.

## Pastas
| Pasta | O que é |
|---|---|
| `luma/` | fork do Luma3DS |
| `transfer/` | app de envio de arquivos por QR Code |
| `emu/` | emulador de consoles antigos |
| `scan/` | ícones automáticos no HOME Menu, DS e GBA nativos, pasta de utilitários |
| `conquistas/` | RetroAchievements |
| `pack/` | montagem do pacote |
| `tools/` | scripts de build e de teste, usados por todas |
| `docs/` | plano, decisões, origem dos componentes, build e teste final |

## Sessões ao mesmo tempo
- Até três sessões podem rodar juntas, cada uma na sua pasta.
- Nos arquivos de docs/ da raiz, mexa só na seção da sua pasta.
- Antes de cada push: `git pull --rebase origin main`. Nunca force push no `main`.
- Se precisar mudar algo comum (`tools/`, `.github/`, `pack/`), faça um commit pequeno só disso e dê push na hora.

## Onde anotar
- Decisão do grupo: docs/decisoes.md. Decisão de uma pasta: `<pasta>/docs/decisoes.md`.
- O que foi feito e o próximo passo: docs/PLANO.md, na seção da pasta.
