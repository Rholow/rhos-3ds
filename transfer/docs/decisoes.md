# Decisões do 3ds-transfer

## T1: base

### Compilação
- **Makefile do template oficial do devkitPro**, sem as partes que o app não usa (C++, `data/`, listas de shaders). O executável também sai em `transfer/build/`, e não na raiz da pasta.
- **`build/` é apagada a cada compilação**, então nunca sobra build antiga.
- **`transfer/compilar.sh`** existe porque o script do grupo só recolhe sozinho o que sai na raiz da pasta. Ele copia o `.3dsx` para `saida/3ds/3ds-transfer/`.
- **Versão num lugar só**: `VERSAO` no Makefile. O código recebe como `APP_VERSAO`.
- **Ícone padrão da libctru** até existir um `gfx/icon.png`.
- **`.cia` fica para um prompt seguinte.** O T1 só pede o `.3dsx`. O `.cia` precisa de title ID, ícone e banner, e do cadastro em `pack/cias-nossas.txt`.
