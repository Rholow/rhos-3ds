# Plano do emulador

## Onde parou
Emu 5 concluído em 23/12/2026: filtros de tela, proporção e borda, escolhidos por jogo.

- [x] 1. Filtros Nítido, Suave e CRT (Fraca, Média, Forte), com um padrão por sistema
- [x] 2. Proporção Original ou Esticada, e borda Preta ou Cor do jogo
- [x] 3. Custo medido no headless e anotado em desempenho.md
- [x] 4. Seção Emulador do teste final: cada filtro em NES e SNES
- [x] 5. Planos em dia

As escolhas ficam em botões na tela de baixo, durante o jogo, e são gravadas no `.ini` do jogo.

**Conferido no emulador Azahar** (não no console): os cinco filtros, as duas proporções, as duas bordas, os botões, a gravação e a leitura das escolhas, em NES, SNES e Game Boy.

**Só o console vai dizer:** o tempo real da GPU, se as três intensidades do CRT ficam boas na tela de verdade, e tudo o que já estava pendente do Emu 4 (salto entre programas, velocidade, som, clock no New, save no HOME Menu e na tampa).

**Próximo passo: Emu 6**, com QuickNES e PicoDrive para o Old. O prompt do Emu 5 trouxe os filtros, então as etapas seguintes andaram um número. O PicoDrive é o que falta para o Mega Drive andar bem no Old: com o Genesis Plus GX, a estimativa é de câmera lenta mesmo pulando quadros. Leia antes desempenho.md, decisoes.md e testes.md.

## Mapa do código

| Pasta | O que tem |
|---|---|
| `app/comum/` | o que não depende do 3DS: tabela de sistemas, contrato, saves, ajustes, lista, opções e tamanho da imagem, cor da borda, ritmo, pulo de quadros, taxa do som e a ponte com o núcleo |
| `app/ctr/` | o que é do 3DS: vídeo, shader do CRT, som, telas, log, salto entre programas e o programa principal dos núcleos |
| `app/menu/` | o programa do menu |
| `app/nucleos/` | um arquivo por núcleo: nome, opções e botões |
| `nucleos/` | submódulos, o `compilar.sh`, para 3DS e Linux, e as correções de cada núcleo (`ajustes/`) |
| `testes/` | executor, lista de ROMs, testes de unidade e a conta de instruções por quadro (`custo/`) |

Para acrescentar um núcleo: submódulo e `preparar.sh`, um `case` em `nucleos/compilar.sh`, um arquivo em `app/nucleos/`, os sistemas e o unique ID em `app/comum/sistemas.c`, uma linha `lancar` e a licença em `compilar.sh`, o `.cia` em `pack/cias-nossas.txt`, o núcleo no laço do `testes/rodar.sh` e as ROMs em `testes/lista.txt`.

## Documentos

| Arquivo | O que tem |
|---|---|
| estudo.md | RetroArch no 3DS, núcleos, licenças, tamanhos e desempenho |
| decisoes.md | um executável por núcleo, programa próprio, núcleos por modelo, clock |
| contrato-abertura.md | como um ícone do HOME Menu abre um jogo |
| microsd.md | pastas e regras de gravação |
| testes.md | teste automático sem console |
| desempenho.md | velocidade medida e estimativa para o Old |
| origem.md | código de terceiros |

## Etapas

| Etapa | O que entrega | Pronto quando |
|---|---|---|
| **Emu 1** (feito) | estudo, regras, decisões e contrato | documentos no `main` |
| **Emu 2: base** (feito) | núcleo em commit fixo, `preparar.sh`, `compilar.sh`, executor sem tela com a lista de testes, e o programa base com o FCEUmm | `rh-emu-fceumm` sai em `.3dsx` e `.cia` no Actions, e os testes de NES passam |
| **Emu 3: sistemas leves** (feito) | Gambatte, Genesis Plus GX (Master System e Game Gear), Beetle PCE Fast e Stella 2014, o app de menu, `nucleos.txt` e a gravação do pedido | os testes passam no Actions, e o `scan/` já pode integrar |
| **Emu 4: SNES e Mega Drive** (feito) | Snes9x 2002 e 2005, Mega Drive no Genesis Plus GX, aviso no Old e pulo de quadros automático | os testes passam no Actions |
| **Emu 5: filtros de tela** (feito) | Nítido, Suave e CRT, proporção e borda, por jogo | custo medido e filtros conferidos no Azahar |
| **Emu 6: velocidade no Old** | QuickNES e PicoDrive no Old: NES, Mega Drive, e o PicoDrive em Master System e Game Gear se a conta de instruções mostrar ganho | os executáveis no pacote, com testes e com o custo comparado em desempenho.md |
| **Emu 7: GBA** | mGBA, com jogos de até 32 MB cabendo no modo de 64 MB | idem, e a conta de memória anotada |
| **Emu 8: menu do jogo** | save alguns segundos depois de mudar. Menu na tela de baixo: save state (corrigindo antes o defeito do Game Gear, em testes.md), ajustes gerais e por jogo, botões, troca de núcleo. Também a ligação que o `conquistas/` usa para ler a memória do jogo e mostrar avisos | ajustes e states testados no Linux |
| **Emu 9: desempenho** | som pelo CSND quando falta o `dspfirm.cdc`, som e vídeo no segundo processador, pulo de quadros automático também nos outros sistemas, opções leves de cada núcleo no Old, e medição de velocidade gravada no log | custo por quadro medido no Linux antes e depois |
| **Emu 10: fechamento** | integração conferida com `scan/`, `conquistas/` e `pack/`, licenças no pacote, roteiro final e limpeza | pacote completo no Actions, sem pendência aberta |

Cada etapa também cadastra os `.cia` novos em `pack/cias-nossas.txt` e completa a seção `emu/` do teste final.

## Riscos

| Risco | Efeito | O que fazer |
|---|---|---|
| **Velocidade no Old.** Só Gambatte e QuickNES têm relato de velocidade cheia, desempenho.md é estimativa, e nada é medido em console antes do teste único do fim | SNES, Mega Drive, PC Engine e Atari 2600 podem ficar lentos no console do dono | núcleos leves no Old, etapa Emu 9, e a medição no log para corrigir depois do teste |
| **GBA no Old** | lento demais | GBA nativo do `scan/` como caminho principal |
| **Teste único no fim** | um erro na base aparece em todos os sistemas de uma vez | base pequena, testes no Linux, log detalhado, e `.3dsx` junto do `.cia` para separar problema de abertura de problema de emulação |
| **Executáveis escondidos no HOME Menu** podem não funcionar como esperado | até dez ícones a mais | deixar visíveis e pôr numa pasta |
| **Pulo do ícone para o emulador** falha se o HOME Menu tiver sido fechado | o jogo não abre pelo ícone | modo de 64 MB no Old, em todos os executáveis |
| **Falta do `dspfirm.cdc`** | sem som | por enquanto o app avisa na tela e o roteiro ensina a gerar o arquivo pelo Rosalina. O CSND entra no Emu 9 |
| **Save entre núcleos.** O formato pode mudar entre PicoDrive e Genesis Plus GX | save perdido ao trocar de modelo ou de núcleo | comparar os dois no Emu 6 e converter, ou separar as pastas se forem diferentes |
| **Versão nova do compilador ou de um núcleo** quebra o build, como já aconteceu com dois | build vermelho | commits fixos, ajustes guardados em `emu/`, atualização só de propósito |
| **ROMs de teste fora do ar** | build vermelho sem culpa nossa | tentar de novo e, se for só o download, avisar em vez de reprovar no build do pacote |
| **Memória com ROM de 32 MB no Old** | jogo de GBA não abre | reservar pouca memória linear e medir no Emu 7 |
| **Licenças não comerciais** | o pacote não pode ser vendido | pacote sempre gratuito, com licenças e ajustes incluídos |
