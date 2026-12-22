# Decisões do RH Luma

## Luma 1: base
- **Luma3DS v13.5**: a release estável mais recente em 22/12/2026. O branch principal deles já tem commits depois dela, que ficaram de fora.
- **firmtool instalado pelo `preparar.sh`**: é a única ferramenta que falta na imagem `devkitpro/devkitarm` (o makerom a base já instala). Versão v1.4, com o pycryptodome 3.23.0, que ele exige. Os dois com SHA-256 fixo, sem apt nem pip.
- **`compilar.sh` em vez do Makefile direto**: o Makefile original lê a versão das tags do git, e aqui elas são do rhos-3ds. O script passa versão e commit na linha de comando, sem mudar o código deles.
- **Conferido com o oficial**: o nosso `boot.firm` tem o mesmo tamanho do que está na release v13.5 (307.712 bytes). As seções do arm9, do arm11 e da extensão do kernel, e os módulos `loader`, `sm` e `pm`, são idênticos byte a byte. `pxi` e `rosalina` têm o mesmo tamanho descompactados e mudam só na ordem em que as funções foram ligadas.
- **Arquivos que o zip oficial traz e nós ainda não**: `boot.3dsx` (Homebrew Launcher, do 3ds-hbmenu) e `config/ssl/cacert.pem` (certificados que homebrews usam na internet). Este prompt pede só o `boot.firm`; os dois ficam para o fechamento do pacote.
- **Sem um segundo passo de compilação no build.yml**: o passo "Compilar as pastas que têm código", do Prompt 0, já compila `luma/` na imagem `devkitpro/devkitarm`. O passo novo só anexa o `boot.firm` avulso à pré-release `rhos3ds-teste`, com o `tools/anexar.sh`. A release final leva só o zip.
- **`boot.firm` avulso sempre do mesmo commit do zip**: o `tools/anexar.sh` só anexa se a tag da pré-release estiver no commit do build. Um build ultrapassado na fila não troca o arquivo pelo antigo.
