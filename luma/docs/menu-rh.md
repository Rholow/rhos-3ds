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
├── Desempenho       "Em breve" (Luma 4)
├── Jogo atual       "Em breve" (Luma 5)
├── Rede             "Em breve" (Luma 6)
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
- **"Em breve"** é um item sem função: A não faz nada e B volta.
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
