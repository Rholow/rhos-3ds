# Menu do RH Luma

Plano da reorganização do menu da Rosalina (prompt Luma 3) e a lista de onde cada função original foi parar. Os caminhos são a partir de `luma/`. `R/` = `sysmodules/rosalina/source/`.

## Menu original
O menu principal é o `rosalinaMenu`, em `R/menus.c`: 15 itens numa lista só. O laço que desenha e navega é o `menuShow`, em `R/menu.c`. Cada item abre um submenu (`MENU`) ou chama uma função (`METHOD`).

```
Rosalina menu
├── Take screenshot
├── Screen filters...            13 itens   R/menus/screen_filters.c
├── Cheats...                    lista do jogo aberto
├── Plugin Loader: [Enabled]     liga e desliga
├── New 3DS menu...              5 itens    R/menus/n3ds.c (só no New 3DS)
├── Process list                 lista dos processos
├── Debugger options...          3 itens    R/menus/debugger.c
├── System configuration...      8 itens    R/menus/sysconfig.c
│   └── Set audio routing...     3 itens
├── Miscellaneous options...     7 itens    R/menus/miscellaneous.c
├── Save settings
├── Return To HOME Menu
├── Power off / reboot
├── System info
├── Sobre o RH Luma              era "Credits" até o Luma 2
└── Debug info                   só em build que não é release
```

Dois limites do original:
- Os itens que mudam de texto são achados pela posição: plugins (3 do menu principal), New 3DS (0 e 2), configuração do sistema (1), diversos (0, 2 e 6) e filtros (10 e 11).
- Todo `Menu` reserva espaço para 25 itens (404 bytes), mesmo com 3 usados.

## Árvore nova
```
Menu da Rosalina
├── Desempenho       Luma 4, em R/menus/desempenho.c
│   ├── Clock: [...]                       só no New 3DS
│   ├── Clock fixo em 268 MHz neste modelo só no Old 3DS, sem função
│   ├── Depurador (GDB): [...]
│   ├── InputRedirection: [...]
│   ├── Carregador de plugins: [...]       a mesma opção de Ferramentas
│   └── (embaixo) modelo, clock atual e memória livre
├── Jogo atual       Luma 5, em R/menus/jogo_atual.c
│   ├── Abra um jogo para ajustar          só sem jogo aberto, sem função
│   ├── Clock: [...]                       só no New 3DS
│   ├── Plugin .3gx: [...]
│   ├── Patch .ips: [...]
│   ├── Voltar ao padrão
│   └── (embaixo) nome, title ID, ajustes e patch no cartão
├── Rede             Luma 6, em R/menus/rede.c. É uma tela, não uma lista:
│   ├── situação, sinal, IP e nome         lidos a cada segundo
│   └── dicas para o roteador
├── Ferramentas      tudo o que era do menu principal, na mesma ordem
└── Sistema
    ├── Reiniciar
    ├── Desligar
    └── Sobre o RH Luma
```

Como fica:
- **Ferramentas** guarda a ordem original. O item dos plugins continua na posição 3, agora de `ferramentasMenu`.
- **Submenus** ficam onde estavam, com a mesma ordem. Só os textos das listas passam para o português.
- **"Power off / reboot"** vira dois itens, Reiniciar e Desligar. Cada um pede A para confirmar, como antes, e chama a mesma função do sistema.
- **Rede** abre a tela direto (`METHOD`), sem lista de itens. B volta ao menu principal.
- **Navegação:** A entra e B volta, como no original. A seção aberta por último fica numa variável da Rosalina: ao abrir o menu, o cursor já está nela. Desligar ou reiniciar apaga.
- **Memória:** cada `Menu` passa a ocupar só os itens que tem. Com isso as cinco seções novas cabem em menos espaço do que o menu original usava.

## Arquivos que mudam
| Arquivo | Mudança |
|---|---|
| `R/menus.c`, `include/menus.h` | seções novas; Reiniciar e Desligar separados |
| `R/menu.c` | lembrar a última seção |
| `include/menu.h` | `Menu` do tamanho dos itens que tem |
| `R/plugin/plgloader.c` | item dos plugins em `ferramentasMenu`, com texto em português |
| `R/menus/n3ds.c`, `screen_filters.c`, `sysconfig.c`, `debugger.c`, `miscellaneous.c`, `R/main.c` | textos das listas em português |
| `include/font.h`, `arm9/source/font.h` | letra õ, que faltava |
| `testes/conferir_menu.py`, `testes/rodar.sh` | conferência automática do menu e da memória |

## Onde ficou cada função original
A comparação foi feita entre o programa original (v13.5) e o novo, os dois compilados, função por função. Nenhuma sumiu. O `testes/conferir_menu.py` repete a conferência a cada build, e o build falha se uma função sair do menu.

Para ver a árvore do programa compilado: `python3 testes/conferir_menu.py sysmodules/rosalina/rosalina.elf --arvore`.

### Menu principal
| Original | Agora |
|---|---|
| Take screenshot | Ferramentas > Capturar a tela |
| Screen filters... | Ferramentas > Filtros de tela... |
| Cheats... | Ferramentas > Trapaças... |
| Plugin Loader: [Enabled/Disabled] | Ferramentas > Carregador de plugins: [Ligado/Desligado] |
| New 3DS menu... (só no New 3DS) | Ferramentas > Menu do New 3DS... (só no New 3DS) |
| Process list | Ferramentas > Lista de processos |
| Debugger options... | Ferramentas > Depurador... |
| System configuration... | Ferramentas > Configuração do sistema... |
| Miscellaneous options... | Ferramentas > Diversos... |
| Save settings | Ferramentas > Salvar as configurações |
| Return To HOME Menu | Ferramentas > Voltar ao HOME Menu |
| Power off / reboot | Sistema > Desligar e Sistema > Reiniciar |
| System info | Ferramentas > Informações do sistema |
| Credits | Sistema > Sobre o RH Luma, que traz os créditos inteiros |
| Debug info (escondido na release) | Ferramentas > Informações de depuração (escondido na release) |

### Filtros de tela
| Original | Agora |
|---|---|
| [6500K] Default temperature | [6500K] Temperatura padrão |
| [10000K] Aquarium | [10000K] Aquário |
| [7500K] Overcast Sky | [7500K] Céu nublado |
| [5500K] Daylight | [5500K] Luz do dia |
| [4200K] Fluorescent | [4200K] Fluorescente |
| [3400K] Halogen | [3400K] Halógena |
| [2700K] Incandescent | [2700K] Incandescente |
| [2300K] Warm Incandescent | [2300K] Incandescente quente |
| [1900K] Candle | [1900K] Vela |
| [1200K] Ember | [1200K] Brasa |
| [IPS recommended] Enhance top screen colors | [Para tela IPS] Realçar cores da tela de cima |
| [IPS recommended] Enhance bottom screen colors | [Para tela IPS] Realçar cores da tela de baixo |
| Restore top / bottom screen color curve | Restaurar as cores da tela de cima / de baixo |
| Advanced configuration... | Configuração avançada... |

### Menu do New 3DS
| Original | Agora |
|---|---|
| Enable / Disable L2 cache | Ligar / Desligar o cache L2 |
| Set clock rate to ...MHz | Mudar o clock para ... MHz |
| Temporarily disable / enable Super-Stable 3D | Desligar / Ligar o 3D superestável por enquanto |
| Test parallax barrier positions | Testar as posições da barreira de paralaxe |
| Super-Stable 3D calibration | Calibrar o 3D superestável |

Os três do 3D não aparecem no New 2DS XL, como no original.

### Depurador
| Original | Agora |
|---|---|
| Enable debugger | Ligar o depurador |
| Disable debugger | Desligar o depurador |
| Force-debug next application at launch | Depurar à força o próximo aplicativo aberto |

### Configuração do sistema
| Original | Agora |
|---|---|
| Set volume slider override... | Fixar o volume (ignora o controle)... |
| Control Wireless connection | Controlar a conexão sem fio |
| Disable forced wireless connection | Desligar a conexão sem fio forçada |
| Set LED master brightness override... | Fixar o brilho dos LEDs... |
| Set audio routing... | Saída de áudio... |
| Auto (default) | Saída de áudio... > Automática (padrão) |
| Force headphones | Saída de áudio... > Só fones |
| Force speakers | Saída de áudio... > Só alto-falantes |
| Toggle Wireless | Ligar ou desligar a rede sem fio |
| Toggle Power Button | Ligar ou desligar o botão POWER |
| Toggle power to card slot | Ligar ou desligar a energia do cartão de jogo |
| Change screen brightness | Mudar o brilho da tela |

### Diversos
| Original | Agora |
|---|---|
| Switch the hb. title to the current app. | Homebrews: abrir no lugar do app atual |
| Switch the hb. title to hblauncher_loader | Homebrews: voltar ao hblauncher_loader |
| Change the menu combo | Mudar o atalho do menu |
| Start / Stop InputRedirection | Ligar / Desligar o InputRedirection |
| Update time and date via NTP | Acertar data e hora pela internet (NTP) |
| Nullify user time offset | Zerar o ajuste de hora do usuário |
| Dump DSP firmware | Salvar o firmware do DSP no microSD |
| Show temperature in Fahrenheit / Celsius | Mostrar a temperatura em Fahrenheit / Celsius |

## Memória da Rosalina
Medida no programa compilado, com os mesmos pacotes nas três linhas. O sistema reserva a memória em páginas de 4 KB para código, constantes e dados. Os valores valem para o Old 3DS e o New 3DS: o programa é o mesmo.

| Versão | Código | Constantes | Dados | Soma | Reservado |
|---|---|---|---|---|---|
| Luma3DS v13.5 original | 127.240 | 33.772 | 172.680 | 333.692 bytes | 336 KB |
| Menu novo, antes de reduzir | 127.496 | 34.268 | 174.696 | 336.460 bytes | 336 KB |
| Menu novo, como ficou | 127.544 | 34.268 | 171.104 | 332.916 bytes | **332 KB** |

Com a seção Desempenho (Luma 4) continuou em 332 KB. Com a Jogo atual (Luma 5) foi a 336 KB, igual ao original. Com a Rede (Luma 6) foi a 340 KB, uma página de 4 KB a mais.

O menu novo liberou 4 KB em relação ao original. Cada `Menu` reservava 25 itens, usados ou não; agora ocupa só os que tem. As pilhas das threads e a cópia da tela, feita ao abrir o menu, não mudaram.

A memória livre de verdade só dá para ler com o console ligado. O que se compara aqui é o quanto a Rosalina ocupa, que é o que muda nela. O `testes/conferir_menu.py` mostra o valor em cada build e avisa se passar do original.
