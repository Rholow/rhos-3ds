# luma/: RH Luma, fork do Luma3DS

Leia antes: o CLAUDE.md da raiz (regras do grupo), a seção `luma/` do docs/PLANO.md e o luma/docs/NOTAS.md, que diz onde cada coisa fica no código.

## O que é
O RH Luma é o custom firmware do sistema, feito a partir do Luma3DS v13.5 (GPL-3.0). Gera o `boot.firm` da raiz do microSD e o que for para a pasta `luma/` do cartão. Ele roda em toda a família: Old 3DS, New 3DS, 2DS e New 2DS XL.

## Regras fixas
- Não peça permissão nem confirmação. Quando houver escolha, use o padrão mais seguro, anote em luma/docs/decisoes.md e siga.
- Nada roda no PC do dono. Compile na sessão da nuvem com a imagem `devkitpro/devkitarm` (`tools/compilar.sh luma`) e confira no GitHub Actions.
- Ao fim de cada item numerado: commit e push direto no `main`, e marque o item em docs/PLANO.md.
- Nada da Nintendo no repositório nem no pacote: firmware, chaves, HOME Menu, arquivos do sistema, jogos.
- Builds antigas sempre apagadas; só fica a mais recente.
- Código de terceiros vem da release original, com origem (repo, tag, commit) em docs/origem.md.
- Nenhum teste no 3DS durante os prompts: acrescente a sua seção em docs/teste-final.md.
- Tudo tem de funcionar no Old 3DS e no New 3DS. O Old 3DS é o piso de memória e de desempenho.
- Mexa só nesta pasta e nas seções dela nos arquivos de docs/ da raiz.

## Mapa das pastas
| Pasta | O que é |
|---|---|
| `arm9/` | primeira parte a rodar: tela de configuração, leitura do `config.ini`, PIN, EmuNAND, chainloader e patches do firmware |
| `arm11/` | pedaço pequeno do boot no ARM11: telas e brilho enquanto o arm9 trabalha |
| `k11_extension/` | extensão do kernel do ARM11: chamadas de sistema extras e ganchos, clock e cache L2 do New 3DS |
| `sysmodules/rosalina/` | menu da Rosalina (L+↓+Select), serviços de fundo, depurador, cheats e plugins `.3gx` |
| `sysmodules/loader/` | carrega os títulos e aplica os patches por title ID (`luma/titles`); carrega os `.3dsx` |
| `sysmodules/pm/` | abre e fecha processos, limites de memória e de CPU |
| `sysmodules/sm/` | registro dos serviços do sistema |
| `sysmodules/pxi/` | conversa entre ARM11 e ARM9 |
| `docs/` | NOTAS.md (guia do código), menu-rh.md (menu), por-jogo.md (ajustes por jogo) e decisoes.md |
| `testes/` | conferência do `boot.firm`, do menu da Rosalina, das configs, da tela Rede e da splash |

## Nossos arquivos
O resto veio da release. Para ver o que já mudamos no código do Luma3DS, compare com o commit "Luma 1, item 1".
- `compilar.sh`: compila com a versão do Luma3DS fixada e põe o `boot.firm` e a splash em `saida/`.
- `preparar.sh`: instala o firmtool no container.
- `assets/`: arte da splash em PNG, o script que a desenha e o conversor usado no build.
- `include/rh_luma.h`: nome e versão do RH Luma, num lugar só.
- `include/rh_modelo.h`: `rhIsN3DS()`, a única detecção de Old/New.
- `include/rh_config.h`: config própria, `/luma/rh/config.ini` no microSD.
- `include/rh_jogo.h`: ajustes por jogo, `/luma/rh/jogos/<title ID>.ini`. Plano em `docs/por-jogo.md`.
- `sysmodules/loader/source/jogo.c`: lê e aplica os ajustes ao abrir o jogo.
- `sysmodules/rosalina/source/menus/desempenho.c`: seção Desempenho do menu.
- `sysmodules/rosalina/source/menus/jogo_atual.c`: seção Jogo atual do menu.
- `sysmodules/rosalina/source/menus/rede.c`: seção Rede do menu.
- `sysmodules/rosalina/source/rh_arquivos.c`: grava os arquivos de `/luma/rh`.
