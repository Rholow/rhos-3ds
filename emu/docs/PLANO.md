# Plano do emulador

## Onde parou
Emu 1 concluído em 22/12/2026: estudo, decisões e contrato. Ainda não há código do app, então o build do grupo pula esta pasta.

**Próximo passo: Emu 2.** Leia antes decisoes.md, contrato-abertura.md e testes.md.

## Documentos

| Arquivo | O que tem |
|---|---|
| estudo.md | RetroArch no 3DS, núcleos, licenças, tamanhos e desempenho |
| decisoes.md | um executável por núcleo, programa próprio, núcleos por modelo, clock |
| contrato-abertura.md | como um ícone do HOME Menu abre um jogo |
| microsd.md | pastas e regras de gravação |
| testes.md | teste automático sem console |
| origem.md | código de terceiros |

## Etapas

| Etapa | O que entrega | Pronto quando |
|---|---|---|
| **Emu 1** (feito) | estudo, regras, decisões e contrato | documentos no `main` |
| **Emu 2: base** | download dos núcleos em commit fixo, `preparar.sh`, `compilar.sh`, executor sem tela com a lista de testes, e o programa base (vídeo, som, controles, clock por modelo, log) com o Gambatte | `rh-emu-gambatte` sai em `.3dsx` e `.cia` no Actions, e os testes de GB passam |
| **Emu 3: abertura e saves** | contrato inteiro (argv, `pedido.txt`, `nucleos.txt`), mensagens de erro, criação das pastas, saves e o app de menu com a lista de jogos | leitura do pedido testada no Linux com casos bons e ruins, e o `scan/` já pode integrar |
| **Emu 4: NES e Sega** | FCEUmm, QuickNES, Genesis Plus GX e PicoDrive, com a escolha por modelo, e os programas de teste nossos de Mega Drive, Master System e Game Gear | os quatro executáveis no pacote, com testes |
| **Emu 5: PC Engine, Atari 2600 e SNES** | Beetle PCE Fast (só HuCard), Stella 2014, Snes9x 2002 e 2005, e os programas de teste nossos de PC Engine e Atari 2600 | idem |
| **Emu 6: GBA** | mGBA, com jogos de até 32 MB cabendo no modo de 64 MB | idem, e a conta de memória anotada |
| **Emu 7: menu do jogo** | menu na tela de baixo: save state, ajustes gerais e por jogo, tamanho da imagem, botões, troca de núcleo. Também a ligação que o `conquistas/` usa para ler a memória do jogo e mostrar avisos | ajustes e states testados no Linux |
| **Emu 8: desempenho** | som e vídeo no segundo processador, pulo de quadros automático, opções leves de cada núcleo no Old, e medição de velocidade gravada no log | custo por quadro medido no Linux antes e depois |
| **Emu 9: fechamento** | integração conferida com `scan/`, `conquistas/` e `pack/`, licenças no pacote, roteiro final e limpeza | pacote completo no Actions, sem pendência aberta |

Cada etapa também cadastra os `.cia` novos em `pack/cias-nossas.txt` e completa a seção `emu/` do teste final.

## Riscos

| Risco | Efeito | O que fazer |
|---|---|---|
| **Velocidade no Old.** Só Gambatte e QuickNES têm relato de velocidade cheia, e nada é medido em console antes do teste único do fim | SNES, Mega Drive, PC Engine e Atari 2600 podem ficar lentos no console do dono | núcleos leves no Old, etapa Emu 8, e a medição no log para corrigir depois do teste |
| **GBA no Old** | lento demais | GBA nativo do `scan/` como caminho principal |
| **Teste único no fim** | um erro na base aparece em todos os sistemas de uma vez | base pequena, testes no Linux, log detalhado, e `.3dsx` junto do `.cia` para separar problema de abertura de problema de emulação |
| **Executáveis escondidos no HOME Menu** podem não funcionar como esperado | dez ícones a mais | deixar visíveis e pôr numa pasta |
| **Pulo do ícone para o emulador** falha se o HOME Menu tiver sido fechado | o jogo não abre pelo ícone | modo de 64 MB no Old, em todos os executáveis |
| **Falta do `dspfirm.cdc`** | sem som pelo DSP | usar o CSND, e o roteiro ensina a gerar o arquivo pelo Rosalina |
| **Save entre núcleos.** O formato pode mudar entre PicoDrive e Genesis Plus GX | save perdido ao trocar de modelo ou de núcleo | comparar os dois no Emu 4 e converter, ou separar as pastas se forem diferentes |
| **Versão nova do compilador ou de um núcleo** quebra o build, como já aconteceu com dois | build vermelho | commits fixos, ajustes guardados em `emu/`, atualização só de propósito |
| **ROMs de teste fora do ar** | build vermelho sem culpa nossa | tentar de novo e, se for só o download, avisar em vez de reprovar no build do pacote |
| **Memória com ROM de 32 MB no Old** | jogo de GBA não abre | reservar pouca memória linear e medir no Emu 6 |
| **Licenças não comerciais** | o pacote não pode ser vendido | pacote sempre gratuito, com licenças e ajustes incluídos |
