# Estudo: RetroArch no 3DS e núcleos libretro

Feito no Emu 1, em 22/12/2026. Os commits estudados estão em origem.md.

O que é **medido** foi compilado ou rodado nesta sessão, na imagem `devkitpro/devkitarm` (devkitARM r68, GCC 16.1, libctru 2.7.0) ou no Linux. O que é **relato** veio de outra pessoa. O que é **estimativa** é dedução nossa e só será confirmado no console.

## Resumo
- Os 7 núcleos pedidos compilam para 3DS. Seis compilam sem ajuste. O Genesis Plus GX precisa de um ajuste de compilação.
- No New 3DS, quase tudo deve chegar a 60 quadros por segundo. As dúvidas são GBA e SNES.
- **No Old 3DS, só o Gambatte tem relato de velocidade cheia entre os 7.** Por isso entram dois núcleos leves para o Old: QuickNES (NES) e PicoDrive (Mega Drive, Master System e Game Gear).
- Genesis Plus GX, PicoDrive e Snes9x proíbem uso comercial, e isso não combina com a GPL dos outros num executável só.

## Port do RetroArch para 3DS (ctr)

| Ponto | Como o RetroArch faz | O que aproveitamos |
|---|---|---|
| Montagem | cada núcleo vira uma biblioteca `libretro_ctr.a` ligada ao programa inteiro. Sai um `.3dsx` e um `.cia` por núcleo (`Makefile.ctr`, `pkg/ctr/Makefile.cores`) | a mesma ideia, com um programa bem menor |
| Tamanho (medido) | com o Gambatte: `.3dsx` de 10,3 MB, `.cia` de 10,5 MB e 10,9 MB de memória. O Gambatte sozinho ocupa 1,35 MB, então quase tudo é o RetroArch | motivo para escrever um programa próprio e enxuto |
| Troca de núcleo em `.cia` | "application jump" do sistema (`exec_cia.c`), com os argumentos num bloco de até 0x300 bytes | o pulo, sim. Os argumentos vão pelo arquivo de pedido |
| Instalação de núcleo | o próprio RetroArch instala o `.cia` do núcleo quando falta | não: os `.cia` vêm no pacote |
| Troca de núcleo em `.3dsx` | carregador do Homebrew Launcher, pelo serviço da Rosalina | sim, só para o uso em `.3dsx` |
| Memória | modo de 64 MB no Old e 124 MB no New. Pilha de 4 MB e 16 MB de memória linear | os mesmos modos: os maiores no Old fecham o HOME Menu |
| Vídeo | driver próprio na GPU (`ctr_gfx.c`) | citro3d, que já vem na imagem |
| Som | DSP (`ctr_dsp_audio.c`) e, sem ele, CSND (`ctr_csnd_audio.c`) | os dois caminhos |
| Clock | liga o modo rápido na abertura (`osSetSpeedupEnable(true)`) e pede 804 MHz e cache L2 no `.rsf` | sim, com detecção do modelo |
| Permissões | tenta liberar chamadas de sistema extras (`svchax`), necessárias para recompilador dinâmico | não: nenhum núcleo escolhido precisa |
| Licença | GPLv3 | nenhum código dele entra. Só o `libretro.h`, que é MIT |

O som pelo DSP precisa do arquivo `sdmc:/3ds/dspfirm.cdc`, que é da Nintendo e nunca vai no pacote. O dono gera o seu no próprio console, pelo menu da Rosalina (Ferramentas, Diversos, "Salvar o firmware do DSP"). Sem ele, o emulador usa o CSND.

## Núcleos pedidos

| Núcleo | Sistemas | Repositório libretro | Projeto original | Licença | Compila para 3DS (medido) |
|---|---|---|---|---|---|
| FCEUmm | NES | libretro/libretro-fceumm | FCEU, FCEUmm | GPLv2 | sim |
| Gambatte | GB, GBC | libretro/gambatte-libretro | Gambatte, de Sindre Aamås | GPLv2 | sim |
| Genesis Plus GX | Master System, Game Gear, Mega Drive | libretro/Genesis-Plus-GX | ekeeke/Genesis-Plus-GX | própria, não comercial | sim, com ajuste (abaixo) |
| Beetle PCE Fast | PC Engine HuCard | libretro/beetle-pce-fast-libretro | Mednafen | GPLv2 | sim |
| Stella 2014 | Atari 2600 | libretro/stella2014-libretro | Stella | GPLv2 | sim |
| Snes9x 2002 | SNES | libretro/snes9x2002 | Snes9x 1.39 | própria, não comercial | sim |
| Snes9x 2005 | SNES | libretro/snes9x2005 | Snes9x 1.43 | própria, não comercial, com partes GPLv2 | sim |
| mGBA | GBA | libretro/mgba | mgba-emu/mgba | MPL 2.0 | sim (CMake) |

Todos têm alvo `ctr` mantido pelos autores. O mGBA também tem uma versão própria para 3DS, fora do libretro.

### Alternativas mais leves

| Núcleo | Sistemas | Repositório | Licença | Compila para 3DS (medido) |
|---|---|---|---|---|
| QuickNES | NES | libretro/QuickNES_Core | GPLv2 | sim |
| PicoDrive | Mega Drive, Master System, Game Gear | libretro/picodrive | própria, não comercial | sim, com ajuste e submódulos |
| gpSP | GBA | libretro/gpsp | GPLv2 | sim, mas depende de recompilador dinâmico |
| Snes9x 2010 | SNES | libretro/snes9x2010 | própria, não comercial | sim, mas é mais pesado |

### Ajustes de compilação
O GCC 16 trata como erro o que antes era aviso, e no 3DS `int32_t` é `long`, não `int`.
- **Genesis Plus GX:** `core/sound/sound.c:242` passa `int *` onde se espera `int32_t *`. Os dois têm 32 bits, então basta rebaixar o erro: `CFLAGS="-Wno-error=incompatible-pointer-types"` no ambiente.
- **PicoDrive:** o mesmo, mais `-Wno-error=int-conversion` (`platform/libretro/libretro.c`). A opção vai no ambiente e nunca em `CC=` na linha do make, senão ela troca também o compilador das ferramentas que rodam no Linux.

## Tamanho dos núcleos (medido)
Biblioteca inteira, em bytes, antes de o ligador descartar o que não é usado. É o teto.

| Núcleo | Código e constantes | Dados | Zerados (bss) | Total |
|---|---|---|---|---|
| FCEUmm | 689.563 | 1.433.755 | 2.566.921 | 4,69 MB |
| QuickNES | 382.356 | 487.612 | 286.759 | 1,16 MB |
| Gambatte | 491.514 | 834.768 | 23.760 | 1,35 MB |
| Genesis Plus GX | 2.122.028 | 1.814.027 | 3.146.867 | 7,08 MB |
| PicoDrive | 1.184.751 | 308.125 | 5.086.940 | 6,58 MB |
| Beetle PCE Fast | 730.644 | 1.533.521 | 1.358.372 | 3,62 MB |
| Stella 2014 | 964.724 | 23.926 | 244.912 | 1,23 MB |
| Snes9x 2002 | 580.473 | 49.688 | 1.163.692 | 1,79 MB |
| Snes9x 2005 | 459.333 | 27.863 | 745.345 | 1,23 MB |
| mGBA | 1.235.029 | 799.240 | 13.352 | 2,05 MB |

A memória que o núcleo pede enquanto roda e a ROM não estão nessa conta.

## Desempenho

### Relato a 268 MHz e a 804 MHz
Quadros por segundo no RetroArch, por um usuário do fórum da libretro, em abril de 2018: https://forums.libretro.com/t/per-core-max-cpu-clock-speed-wasted-cycles-optimising-battery-life/15603

| Núcleo | 268 MHz | 804 MHz |
|---|---|---|
| FCEUmm | ~35 | 60 |
| QuickNES | 60 | 60 |
| Gambatte | 60 | 60 |
| Genesis Plus GX, Game Gear | ~50 | 60 |
| Genesis Plus GX, Master System | ~30 | 60 |
| Genesis Plus GX, Mega Drive | ~15 | 60 |
| PicoDrive | ~40 | 60 |
| Beetle PCE | ~25 | 60 |
| Stella | ~30 | 60 |
| Snes9x 2002 | ~30 | ~50 |

Cuidados com essa tabela: o autor pede para lê-la com reserva, ela é antiga e não diz o modelo do console nem se o cache L2 estava ligado. Como o ajuste de clock que ele usou só existe no New, os 268 MHz podem não valer igual para um Old. Snes9x 2005 e mGBA não aparecem.

### Custo por quadro (medido no Linux)
Milhões de instruções x86 por quadro, com ROM de teste. Serve para comparar núcleos do mesmo sistema. Não vira quadros por segundo no 3DS, e um jogo de verdade custa mais.

| Núcleo | ROM | Milhões por quadro |
|---|---|---|
| QuickNES | official_only.nes | 1,06 |
| FCEUmm | official_only.nes | 2,05 |
| Gambatte | cpu_instrs.gb | 1,67 |
| Snes9x 2002 | CPUADC.sfc | 1,53 |
| Snes9x 2005 | CPUADC.sfc | 1,63 |
| mGBA | arm.gba | 2,02 |

Para comparar: a 60 quadros por segundo, o Old tem 4,5 milhões de ciclos por quadro e o New tem 13,4 milhões. Em x86, o Snes9x 2002 não usa as rotinas em assembly ARM que usa no 3DS, então a vantagem dele no console tende a ser maior.

### O que esperar

| Sistema | Old 3DS | New 3DS |
|---|---|---|
| GB, GBC | velocidade cheia, com Gambatte | velocidade cheia |
| NES | velocidade cheia com QuickNES. Com FCEUmm, precisa pular quadros | velocidade cheia com FCEUmm |
| Master System, Game Gear | perto da cheia com PicoDrive, talvez pulando quadros | velocidade cheia |
| Mega Drive | jogável com PicoDrive, pulando quadros. Genesis Plus GX não serve | velocidade cheia com Genesis Plus GX |
| PC Engine | pulando quadros | velocidade cheia |
| Atari 2600 | pulando quadros | velocidade cheia |
| SNES | jogos simples pulando quadros. Chips especiais (Super FX, SA-1) não | boa parte cheia, com alguns pulando quadros |
| GBA | lento com mGBA. O melhor caminho é o GBA nativo do 3ds-scan | varia por jogo, sem número confiável |

As linhas de GBA e as de "pulando quadros" são estimativa.

O programa enxuto ajuda: som e vídeo podem ir para o segundo núcleo do processador, que o Old também tem (o sistema cede uma parte dele).
