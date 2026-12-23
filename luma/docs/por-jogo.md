# Ajustes por jogo

Plano da seção Jogo atual (prompt Luma 5). Os caminhos são a partir de `luma/`. `R/` = `sysmodules/rosalina/source/`, `L/` = `sysmodules/loader/source/`, `K/` = `k11_extension/source/`.

## O arquivo
Um por jogo, no microSD: `/luma/rh/jogos/<title ID>.ini`, com os 16 dígitos do title ID em maiúsculas, como em `/luma/titles`. No boot pela memória interna, `/rw/luma/rh/jogos/`.

```ini
[jogo]
; So no New 3DS: padrao, off (o que o jogo pede), clock, l2 ou clock+l2.
cpu_new_3ds = clock+l2
; padrao, 0 (desligado) ou 1 (ligado).
plugin = padrao
patch_ips = 1
; Nao mude esta linha. Ela fica no fim: se faltar, o arquivo foi cortado.
versao = 1
```

- **`padrao`, ou a opção faltando**, segue o padrão geral.
- **Sem arquivo**, tudo segue o padrão geral. Quando todas as opções voltam a `padrao`, o menu apaga o arquivo.
- **Corrompido** é o arquivo sem a linha `versao`, com outra versão, com um valor inválido, com uma linha sem `=`, vazio ou grande demais. Opção de nome desconhecido é ignorada: pode ser de uma versão mais nova.
- O formato fica todo em `include/rh_jogo.h`, usado pelo loader e pela Rosalina, e testado por `testes/jogo.c` a cada build.

O padrão geral de cada opção:

| Opção | De onde vem |
|---|---|
| `cpu_new_3ds` | seção Desempenho (`cpu_new_3ds`, em `/luma/rh/config.ini`) |
| `plugin` | "Carregador de plugins", em Desempenho e em Ferramentas |
| `patch_ips` | "Enable game patching", na tela de configuração do boot (Select ao ligar) |

## Como o loader aplica
Todo título passa por `LoadProcess`, em `L/loader.c`. É ele que sabe o title ID e já lê o microSD antes de o jogo começar.

1. Se for jogo, lê o arquivo uma vez, em `L/jogo.c`. Jogo é o title ID que começa com `00040000` (jogos e aplicativos) ou `00040002` (demonstrações). Aplicativos do sistema e homebrews `.3dsx` ficam sempre no padrão.
2. Se o arquivo estiver corrompido, renomeia para `<title ID>.bak`, no lugar de um `.bak` antigo, e segue com o padrão. Nenhuma falha aqui para o jogo: sem cartão, sem arquivo ou sem conseguir renomear, vale o padrão.
3. Aplica cada escolha:

| Escolha | Como |
|---|---|
| Patch `.ips` | em `patchCode`, em `L/patcher.c`: pula ou aplica o `code.ips` de `/luma/titles/<title ID>/`. Os outros arquivos da pasta (`code.bin`, `.bps`, `.ups`, `romfs/`, `locale.txt`) seguem a opção geral |
| Plugin | o pedido que o loader já faz à Rosalina (`plg:ldr`, comando 1) leva a escolha junto, em `R/plugin/plgloader.c`. A opção geral não muda |
| Clock e L2 | chamada nova, `svcKernelSetState(RH_CPU_JOGO, ...)`, em `K/svc/KernelSetState.c` |

## O clock
O padrão geral é um patch no módulo NS, feito uma vez por boot, que só sabe **somar** clock e L2 ao que o jogo pede. Ele não serve para desligar o clock alto em um jogo só. Por isso a escolha por jogo fica na extensão do kernel, por onde passam todos os pedidos de clock:

1. Ao carregar o jogo, o loader informa a escolha, somada ao que o próprio jogo pede no cabeçalho. A extensão aplica na hora.
2. Enquanto o jogo estiver aberto, um pedido do sistema é anotado, e a escolha do jogo continua valendo. Assim não importa se o NS pede o clock antes ou depois de o loader carregar o jogo.
3. Quando o jogo fecha, o pm (`sysmodules/pm/source/process_monitor.c`) encerra a escolha, e volta a valer o último pedido do sistema.
4. Ferramentas > Menu do New 3DS continua mandando: mudar o clock ali encerra a escolha do jogo até ele ser aberto de novo.

No Old 3DS, o loader não faz a chamada, a extensão a ignora, e o menu não mostra a opção. O valor que estiver no arquivo fica guardado, para o mesmo cartão funcionar num New 3DS.

## A seção Jogo atual
Em `R/menus/jogo_atual.c`. Os dados são lidos ao entrar na seção.

```
Jogo atual
├── Clock: [Padrão: 804 MHz + cache L2]   só no New 3DS
├── Plugin .3gx: [Padrão: desligado]
├── Patch .ips: [Ligado]
├── Voltar ao padrão
└── (embaixo) nome, title ID, se há ajuste salvo e se o code.ips existe
```

- Cada A passa para a próxima escolha e grava na hora. Vale quando o jogo for aberto de novo.
- "Voltar ao padrão" apaga o arquivo.
- Sem jogo aberto, ou com um homebrew `.3dsx`, a seção mostra só "Abra um jogo para ajustar".
- **Nome:** lido na hora do ícone (SMDH) do próprio título, no cartão de jogo ou no microSD. Nada é copiado para o repositório nem para o pacote. Ordem: português, inglês e o primeiro idioma que tiver nome. Letra que a fonte do menu não tem (japonês, por exemplo) vira `?`, e o title ID identifica o jogo.

## Conferência
- `testes/jogo.c`: ida e volta de todas as combinações, arquivo cortado em cada ponto e arquivos estragados.
- `testes/conferir_menu.py`: a seção nova no menu compilado.
- Actions e pré-release `rhos3ds-teste`.
- No console: só no teste final, seção "RH Luma: ajustes por jogo".
