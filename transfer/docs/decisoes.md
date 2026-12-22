# Decisões do 3ds-transfer

## T1: base

### Compilação
- **Makefile do template oficial do devkitPro**, sem as partes que o app não usa (C++, `data/`, listas de shaders). O executável também sai em `transfer/build/`, e não na raiz da pasta.
- **`build/` é apagada a cada compilação**, então nunca sobra build antiga.
- **`transfer/compilar.sh`** existe porque o script do grupo só recolhe sozinho o que sai na raiz da pasta. Ele copia o `.3dsx` para `saida/3ds/3ds-transfer/`.
- **Versão num lugar só**: `VERSAO` no Makefile. O código recebe como `APP_VERSAO`.
- **Ícone padrão da libctru** até existir um `gfx/icon.png`.
- **`.cia` fica para um prompt seguinte.** O T1 só pede o `.3dsx`. O `.cia` precisa de title ID, ícone e banner, e do cadastro em `pack/cias-nossas.txt`.

### App
- **Telas em modo texto (console da libctru)** nesta base. citro2d e citro3d já entram na ligação, prontas para o QR Code.
- **Modelo**: o log diz "Old 3DS" ou "New 3DS", pela `APT_CheckNew3DS`. Old 2DS conta como Old, e New 2DS XL como New. Se o sistema não responder, vale Old.
- **Log acumulado**: cada abertura e cada fechamento acrescentam uma linha. Se o arquivo passar de 64 KB, recomeça do zero na abertura seguinte.
- **O log é aberto e fechado a cada linha**, para nada se perder se o app travar.
- **Sem acesso ao microSD**, o app abre mesmo assim e avisa na tela de baixo.

### Testes
- **`source/core/` é testado com gcc comum**, com os verificadores de memória e de comportamento indefinido ligados. O parser HTTP entra ali depois.
- **`transfer/testes/rodar.sh` só chama o `transfer/tools/testar-ci.sh`**, porque o teste do grupo procura esse nome. Por isso o Actions compila o app duas vezes, o que custa poucos segundos.
