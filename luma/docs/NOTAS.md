# Notas do código do Luma3DS v13.5

Guia para os prompts Luma 2 a 7. Os caminhos são a partir de `luma/`. Feito lendo o código; nada aqui foi testado no console.

`R/` = `sysmodules/rosalina/source/`, `L/` = `sysmodules/loader/source/`, `K/` = `k11_extension/source/`.

## Como as partes conversam
1. O `arm9/` lê a configuração, aplica os patches no firmware e copia os valores para a extensão do kernel: struct `KExtParameters`, em `arm9/source/patches.c`.
2. A extensão guarda tudo em `cfwInfo` e responde pela chamada `svcGetSystemInfo(&saida, 0x10000, N)`, em `K/svc/GetSystemInfo.c`.
3. Rosalina, loader e pm leem por essa chamada. Não leem o `config.ini` direto.
4. Para mandar algo ao kernel, usam `svcKernelSetState`, tratado em `K/svc/KernelSetState.c`.

## 1. Menu da Rosalina
| O quê | Onde |
|---|---|
| Menu principal (`rosalinaMenu`), as seções (`ferramentasMenu` e outras) e telas simples (energia, info, créditos, captura) | `R/menus.c` |
| Laço que espera o atalho, abre, desenha e navega | `R/menu.c` (`menuThreadMain`, `menuShow`) |
| Tipos `Menu` e `MenuItem` (quantos itens precisar, terminando com um `{}` vazio) e atalho padrão L+↓+Select | `sysmodules/rosalina/include/menu.h` |
| Submenus | `R/menus/`: `n3ds.c`, `sysconfig.c`, `screen_filters.c`, `miscellaneous.c`, `debugger.c`, `cheats.c`, `process_list.c` |
| Texto, cores e framebuffer | `R/draw.c`, `include/draw.h`, `include/font.h` |

Cuidados:
- **Itens achados pela posição.** O plugin loader troca o texto de `ferramentasMenu.items[3]` (`R/plugin/plgloader.c`). `n3ds.c`, `screen_filters.c` e `miscellaneous.c` fazem o mesmo nos seus menus. Pôr um item antes desses exige acertar o número.
- **Item só do New 3DS**: campo `.visibility = &menuCheckN3ds`.
- **Com o menu aberto, os jogos e a tela ficam parados** (`svcKernelSetState(0x10000, 2 | 1)`). Código lento no menu trava o console aos olhos do usuário.
- **Texto do menu**: a fonte é própria, de um byte por letra, na página de código CP437. Tem á, à, â, é, ê, í, ó, ô, ú e ç. O ã (0xC6) e o õ (0xE4) nós desenhamos, nas posições da CP850. Escreva os textos com o código da letra, não em UTF-8 (ex.: `"configura\x87\xC6o"`), e feche as aspas antes de uma letra de A a F (`"\xA0" "bc"`). O `arm9/source/font.h` é outra fonte: letra nova entra nas duas.
- **Defeito do original:** em `R/menus/screen_filters.c:545`, o item "Enhance bottom screen colors" nasce apontando para a função da tela de cima. A função certa entra na linha 507, quando a Rosalina carrega os filtros no início, então o defeito não deve aparecer no uso. Não mexi.

## 2. Configuração
Em dois lugares:

**`/luma/config.ini`** (no microSD; quando o boot é pela memória interna, `/rw/luma/config.ini`)
- Lido, validado e escrito pelo arm9: `arm9/source/config.c`. Opções em `arm9/source/config.h`.
- Escrito de novo pela Rosalina ("Save settings"): `R/luma_config.c`.
- Modelo com os comentários, **em duas cópias que têm de ficar iguais**: `arm9/data/config_template.ini` e `sysmodules/rosalina/data/config_template.ini`.
- Tela de configuração do boot (segurar Select ao ligar): `configMenu`, em `arm9/source/config.c`.

**Memória do MCU** (o chip que cuida da bateria e dos botões): volume, saída de áudio, balanço, brilho do LED, realce de cores e unidade de temperatura. Leitura em `arm9/source/config.c` (`readConfigMcu`), gravação em `R/luma_config.c` (`LumaConfig_SaveMcuConfig`). São 8 bytes no fim da área livre.

Para criar uma opção nova no `config.ini`, mexa em todos estes:
1. As duas cópias do `config_template.ini`.
2. `arm9/source/config.h` e `config.c`: opção, leitura, escrita e, se for o caso, tela do boot.
3. Os `enum` repetidos: `k11_extension/include/config.h`, `sysmodules/rosalina/include/luma_config.h`, `L/patcher.h`, `sysmodules/pm/source/luma.h`.
4. Se não couber nos bits de `config` ou `multiConfig`: a struct em `arm9/source/patches.c`, a igual em `k11_extension/include/globals.h` e um número novo em `K/svc/GetSystemInfo.c`.
5. `R/luma_config.c`, senão a Rosalina apaga a opção ao salvar.

Cuidados:
- **Versão do formato: 3.16.** Se a do arquivo for diferente, o arm9 volta tudo ao padrão e abre a tela de configuração. Mudar esse número zera as opções do usuário.
- **Ao subir de versão, o arm9 também copia o `boot.firm` para a memória interna** (CTRNAND) e faz backup de arquivos do console em `/luma/backups`: `doLumaUpgradeProcess`, em `arm9/source/fs.c`. O arquivo vazio `/luma/.i_am_fine_with_outdated_luma_on_nand` desliga a parte da memória interna. A pasta de backups tem dados únicos do console e nunca pode ir para o repositório nem para o pacote.

**`/luma/rh/config.ini`**: a config própria do RH Luma
- Tudo sobre o formato fica em `include/rh_config.h`: ler, escrever e padrão. O `testes/config.c` testa a cada build.
- O arm9 lê em todo boot e recria se faltar ou estiver corrompida (`readRhConfig`, em `arm9/source/config.c`). As escolhas vão num número de 32 bits: `rhConfig` no `CfwInfo`, lido por `svcGetSystemInfo(&x, 0x10000, RH_CFG_INFO)`.
- A Rosalina guarda as atuais em `rhEscolhas` e grava em `R/menus/desempenho.c` (`mudarEscolhas`).
- Opção nova: um bit e um nome em `include/rh_config.h`, um caso em `testes/config.c`, e pronto. Quem tem um arquivo antigo ganha o padrão da opção nova e mantém o resto. Só mude `RH_CFG_VERSAO` se quiser zerar as escolhas de todos.

**`/luma/rh/jogos/<title ID>.ini`**: ajustes de um jogo só
- O formato fica em `include/rh_jogo.h`, e o `testes/jogo.c` testa a cada build. A Rosalina grava (`R/menus/jogo_atual.c`), e o loader lê e aplica (`L/jogo.c`).
- Opção nova: um campo em `RhJogo`, um caso em `rhJogoLer`, outro em `rhJogoEscrever`, a linha no menu e o lugar no loader que a aplica. Arquivo antigo fica com o padrão nela.
- Para gravar outros arquivos em `/luma/rh` pela Rosalina, use `R/rh_arquivos.c`.

## 3. Clock e cache L2 do New 3DS
| O quê | Onde |
|---|---|
| Ligar e desligar na hora, pelo menu | `R/menus/n3ds.c`: `svcKernelSetState(10, bits)`, com bit 0 = 804 MHz e bit 1 = L2 |
| Leitura do estado | `svcGetSystemInfo(&x, 0x10001, N)`: 0 = clock atual, 1 = clock alto, 2 = L2 (`K/svc/GetSystemInfo.c`) |
| Escolha para todo aplicativo aberto | `app_launch_new_3ds_cpu` no `config.ini` (`off`, `clock`, `l2`, `clock+l2`), aplicada por um patch no módulo NS: `L/patcher.c`, em `patchCode` |
| Travar no máximo | bits 2 (trava) e 3 (solta) da mesma chamada, em `K/svc/KernelSetState.c` |
| Usar o núcleo 2 para threads de aplicativo | `app_syscore_threads_on_core_2`: `K/svc/CreateThread.c` e `sysmodules/pm/source/reslimit.c` |

- No RH Luma, o padrão é `clock+l2`. O valor vem de `/luma/rh/config.ini` (`cpu_new_3ds`), que entra no lugar do `config.ini` em todo boot, e se muda na seção Desempenho. Vale ao reiniciar, porque o patch no NS é feito uma vez por boot.
- O ajuste do Menu do New 3DS não é salvo. O NS aplica a configuração de cada aplicativo ao abri-lo.
- A escolha global não vale para jogos feitos para o New 3DS, que já pedem o seu clock.
- **Ajuste por jogo:** o loader lê `/luma/rh/jogos/<title ID>.ini` ao abrir o título e manda o clock à extensão do kernel por `svcKernelSetState(RH_CPU_JOGO, ...)`. O pm encerra quando o jogo fecha. Plano em [por-jogo.md](por-jogo.md).
- No Old 3DS a chamada `0x10001` devolve erro, e nada disso aparece.

## 4. Detecção Old/New
Uma função só, `rhIsN3DS()`, em `include/rh_modelo.h`. O `testes/rodar.sh` falha se aparecer outra detecção no código.

| Parte | De onde a função tira a resposta | Onde o resultado fica |
|---|---|---|
| `arm9/` | registrador `0x10140FFC`, bit 1: é a leitura do hardware | `ISN3DS` (`arm9/source/types.h`) |
| `k11_extension/` | `cfwInfo.flags`, que o arm9 preencheu | `isN3DS` (`K/main.c`) |
| `rosalina` e `loader` | `svcGetSystemInfo(&x, 0x10000, 0x201)`, que devolve o mesmo bit | `isN3DS` (`R/main.c`, `L/main.c`) |
| `pm` | igual | `IS_N3DS` (`sysmodules/pm/source/util.h`) |

Em código novo, use a variável da parte em que estiver. O New 2DS XL é um New 3DS sem 3D: `N3DSMenu_CheckNotN2dsXl`, em `R/menus/n3ds.c`. O 2DS conta como Old 3DS. Homebrews continuam vendo a chamada `0x10001`, que só responde no New 3DS.

## 5. Serviços em segundo plano da Rosalina
Todos começam no `main` de `R/main.c`.

| Serviço | Onde | Quando roda |
|---|---|---|
| Menu e cheats: confere o atalho e aplica os cheats a cada 50 ms | `R/menu.c`, `R/menus/cheats.c` | sempre |
| Fila de tarefas, uma por vez | `R/task_runner.c` | sempre |
| Tela de erro (`err:f`), com registro em `/luma/errdisp.txt` | `R/errdisp.c` | sempre |
| Porta `plg:ldr`, dos plugins | `R/plugin/plgloader.c` | sempre |
| Avisos do sistema: dormir, abrir a tampa, desligar | `R/main.c`, `R/sleep.c`, `R/shell.c` | sempre |
| Controle pela rede (InputRedirection, UDP 4950) | `R/input_redirection.c` | desligado; chave na seção Desempenho ou, só até desligar, em Diversos |
| Depurador GDB pela rede | `R/gdb.c`, `R/gdb/`, `R/menus/debugger.c` | desligado; chave na seção Desempenho ou, só até desligar, em Depurador |
| Hora pela internet (NTP) | `R/ntp.c` | só quando pedido no menu |
| Rede usada pelos três acima | `R/minisoc.c`, `R/sock_util.c` | junto com eles |

**Serviço com chave** (`Servico`, em `R/menus/desempenho.c`): a escolha é um bit da config do RH Luma. Com a chave ligada, `Desempenho_LigarServicosPendentes`, chamada pela thread do menu, liga o serviço uma vez por boot, quando o Wi-Fi fica de pé. Para dar chave a outro serviço, crie mais um `Servico` com as funções de ligar, desligar e dizer se está ligado.

**Seção Rede** (`R/menus/rede.c`): não é serviço de fundo. Lê uma vez por segundo, só com a tela aberta.
- Ligado ou desligado, e o sinal: memória compartilhada do sistema (`OS_SharedConfig`), a mesma do HOME Menu. Não chama serviço.
- Conexão e nome: serviço `ac`, aberto e fechado a cada leitura.
- IP: `miniSocInitConsulta`, em `R/minisoc.c`. É o `miniSocInit` sem prender o `ndm` nem impedir o console de dormir. Usa 384 KB da memória do sistema enquanto a tela está aberta e conectada, e devolve ao sair.
- O `testes/rede.c` testa a tela a cada build, com o sistema simulado.

Cuidados para um serviço novo:
- As threads usam pilhas pequenas e fixas (0xD00 a 0x5000 bytes). Nada de vetor grande dentro de função.
- A memória vem da região BASE do sistema, que no Old 3DS é apertada.
- Não abra no início um serviço que não vem embutido no firmware: espere com `isServiceUsable`, como faz `menuThreadMain`.
- Encerre no desligamento (`handlePreTermNotification`) e pare quando a tampa fechar.
- Com a rede da Rosalina ligada, o console não dorme.

## 6. Plugins .3gx
| O quê | Onde |
|---|---|
| Estado, comandos da porta `plg:ldr` e item do menu | `R/plugin/plgloader.c` |
| Procura e abertura do arquivo | `R/plugin/file_loader.c` |
| Formato .3gx | `R/plugin/3gx.c`, `include/plugin/3gx.h` |
| Memória do plugin e troca com o microSD | `R/plugin/memoryblock.c` |
| Quem chama, ao abrir um aplicativo | `L/loader.c` (`PLGLDR_LoadPlugin`) |

- Ordem de busca: o que um homebrew pediu pela porta (`/luma/plugins/user_param.bin` quando é permanente), depois o primeiro `.3gx` em `/luma/plugins/<title ID>/`, depois `/luma/plugins/default.3gx`. O nome precisa de pelo menos 2 letras antes de `.3gx`.
- Liga e desliga no menu ou em `plugin_loader_enabled`.
- O plugin ocupa 2, 5 ou 10 MB. No New 3DS, sai da memória do aplicativo. No Old 3DS, sai da memória do sistema e, por padrão, ao ir para o HOME é gravado em `/luma/plugins/.swap` e volta depois.
- No Old 3DS, um jogo de memória estendida pode impedir o plugin e pedir para reiniciar.

## 7. Patches por title ID (`/luma/titles`)
Tudo em `L/patcher.c`, chamado por `loadCode`, em `L/loader.c`. Só vale com `enable_game_patching = 1`. O title ID tem 16 dígitos hexadecimais, em maiúsculas.

| Arquivo em `/luma/titles/<title ID>/` | Efeito |
|---|---|
| `code.bin` | substitui o código inteiro |
| `code.bps`, `code.ips`, `code.ups` | patches do código, nesta ordem |
| `exheader.bin` | substitui o cabeçalho estendido |
| `locale.txt` | região e idioma (ex.: `USA PT`) |
| `romfs/` | troca arquivos do jogo (LayeredFS) |
| `cheats.txt` | cheats, lidos pela Rosalina (`R/menus/cheats.c`); a outra opção é `/cheats/<title ID>.txt` |

- Módulos do sistema usam `/luma/sysmodules/<title ID>.ips`, `.bps`, `.ups` ou `.cxi`, com `enable_external_firm_and_modules = 1`.
- Patch que não encaixa derruba o jogo ao abrir (`svcBreak` no fim de `patchCode`).
- `code.bin`, `exheader.bin` e `.cxi` são conteúdo da Nintendo: nunca no repositório nem no pacote. O `pack/checar.py` barra.

## Arquivos que os prompts Luma 2 a 7 vão mexer
Os textos dos prompts não estão no repositório, e a lista supõe um tema por prompt, na ordem deste arquivo. A ordem real é outra: o Luma 2 foi a identidade, o Luma 3 foi o menu, e o Luma 4 (Desempenho), o Luma 5 (Jogo atual) e o Luma 6 (Rede) preencheram as seções do menu. Use a coluna do tema.

| Prompt (suposto) | Tema | Arquivos |
|---|---|---|
| Luma 2 | Menu | `R/menus.c`, `R/menu.c`, `R/menus/*.c`, `R/draw.c`, `sysmodules/rosalina/include/menu.h`, `menus.h`, `draw.h`, `font.h` |
| Luma 3 | Configuração | `arm9/source/config.c`, `config.h`, `patches.c`, os dois `config_template.ini`, `R/luma_config.c`, `sysmodules/rosalina/include/luma_config.h`, `k11_extension/include/config.h`, `globals.h`, `K/svc/GetSystemInfo.c`, `L/patcher.h`, `sysmodules/pm/source/luma.h` |
| Luma 4 | Clock e L2 | `R/menus/n3ds.c`, `K/svc/KernelSetState.c`, `L/patcher.c`, `L/loader.c`, `sysmodules/pm/source/launch.c`, `reslimit.c` |
| Luma 5 | Old/New | `R/main.c`, `L/main.c`, `K/main.c`, `sysmodules/pm/source/util.h`, `arm9/source/types.h` |
| Luma 6 | Serviços de fundo | `R/main.c`, `R/menu.c`, `R/task_runner.c`, `R/minisoc.c`, `R/sock_util.c`, `R/sleep.c`, `R/shell.c` e um arquivo novo por serviço |
| Luma 7 | Plugins e patches | `R/plugin/*.c`, `sysmodules/rosalina/include/plugin/*.h`, `L/patcher.c`, `L/loader.c`, `R/menus/cheats.c` |

Mais de um prompt mexe em `R/main.c`, `R/menus.c`, `L/loader.c` e `L/patcher.c`: faça um de cada vez.
O nome e a versão do RH Luma vêm de `include/rh_luma.h`. A versão do Luma3DS de base vem do `compilar.sh`.
