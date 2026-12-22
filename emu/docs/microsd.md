# Pastas no microSD

Tudo do emulador fica em `sdmc:/rhos-3ds/emu/`. O pacote traz `licencas.txt` e, a partir do Emu 3, `nucleos.txt`. O resto é criado pelo emulador na primeira abertura, porque o zip não leva pasta vazia.

```
sdmc:/rhos-3ds/emu/
├── config.ini                     configuração geral
├── nucleos.txt                    tabela de sistemas (vem no pacote)
├── licencas.txt                   licenças dos núcleos (vem no pacote)
├── pedido.txt                     pedido de abertura (existe só por um instante)
├── jogos/<sistema>/<rom>.ini      ajustes de um jogo
├── saves/<sistema>/<rom>.srm      save do próprio jogo
├── states/<núcleo>/<rom>.<n>.st   save state, n de 0 a 9
├── log.txt                        log atual
├── log-anterior.txt               log anterior
└── bios/                          BIOS do próprio dono
```

- `<sistema>` é o nome da tabela em contrato-abertura.md (`nes`, `gb`, `md`...).
- `<rom>` é o nome do arquivo **com a extensão**: `Meu Jogo.sfc` vira `saves/snes/Meu Jogo.sfc.srm`. Assim dois arquivos com o mesmo nome e extensões diferentes não se misturam. Duas ROMs do mesmo sistema com nome igual em pastas diferentes dividem o mesmo save.
- `<núcleo>` é o nome do executável sem `rh-emu-` (`fceumm`, `gambatte`...).

## Regras
- **config.ini e jogos/:** texto `chave=valor`. Vale o ajuste do jogo; o que faltar nele vem do geral, e o que faltar no geral vem do padrão. Chave desconhecida é mantida.
- **saves/:** gravado ao sair do jogo, ao ir para o HOME Menu e ao fechar a tampa, e só se mudou. A gravação alguns segundos depois de cada mudança fica para o Emu 3. Primeiro em `.tmp`, depois troca o nome, para a falta de bateria não estragar o save antigo.
- **states/:** separados por núcleo, porque um núcleo não lê o state do outro. Podem deixar de funcionar quando o núcleo for atualizado; o save normal, não.
- **log.txt:** passa a `log-anterior.txt` ao chegar a 256 KB. Só modelo, versão, pedido, avisos e erros. Nunca senha ou token.
- **bios/:** nasce vazia e o projeto nunca põe nada nela. É opcional para tudo o que está planejado: o GBA usa a BIOS livre embutida no mGBA, e PC Engine em CD está fora.

## Jogos
O emulador abre uma ROM de qualquer pasta. A lista de jogos usa `sdmc:/rhos-3ds/roms/<sistema>/` (`nes`, `gb`...), que é a pasta para o `transfer/` e o `scan/` usarem também. A pasta pode ser mudada no `config.ini`.

## Limites
- Caminho com até 512 bytes em UTF-8.
- Atualizar o pacote não apaga nada daqui, porque ele só substitui `nucleos.txt`.
