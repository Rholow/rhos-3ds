# Decisões do scan/

Data, escolha e motivo. O estudo completo está em [plano-scan.md](plano-scan.md).

## Scan 1 (23/12/2026)

### Caminhos do plano
- **Ícone em modo 3DS, montado no console a partir de um modelo.** DSiWare tem limite de 40 e vai para a memória interna. Montar no PC não serve: o dono não usa o PC.
- **O caminho do jogo fica dentro do ícone**, num bloco fixo do código, sem romfs. O ícone sai menor e não depende de nenhum outro arquivo do RH Scan.
- **Instalar pelo AM direto da memória**, sem `.cia` temporário no microSD.
- **Só mexe em título com Title ID na nossa faixa e com o código de produto `CTR-H-RHSC`**, as duas coisas juntas. Assim um erro nosso não apaga um jogo.
- **Unique IDs dos ícones: `0xFF130` a `0xFF31F`. Do app: `0xFF320`.** Fora das faixas oficiais e livres no Universal-DB. Antes de instalar, o app ainda confere se o número está livre no console.
- **DS: abridor nosso, `sdcard.nds` do NTR_Forwarder e nds-bootstrap.** Aproveita o que já funciona e não passa pelo TWiLight Menu++.
- **GBA: `autoboot.txt` do open_agb_firm e um gancho no RH Luma** para abrir o firm depois de reiniciar. Sem o gancho, o ícone pede para segurar Y. O open_agb_firm fica sem alteração.
- **Outros consoles: `pedido.txt`**, como o contrato do `emu/` pede para um `.cia`.
- **Sem varredura no boot.** Os três jeitos possíveis deixam o boot mais lento ou põem o console em risco.
- **Limite de 300**, descontando os aplicativos que já estão no microSD.
- **Sem criar pastas do HOME Menu.** O nome delas fica num save da memória interna que o HOME Menu mantém aberto.

### Base do app
- **Pasta do RH Scan no microSD: `sdmc:/rhos-3ds/scan/`**, com `rhscan.ini` e `log.txt`. O CLAUDE.md da raiz não define uma pasta, e o `emu/` já usa `sdmc:/rhos-3ds/emu/` e `sdmc:/rhos-3ds/roms/`.
- **Pastas de jogos: `sdmc:/rhos-3ds/roms/<sistema>/`**, as mesmas do `emu/`. Para DS e GBA, `nds` e `gba`.
- **`rhscan.ini`: uma seção por console e uma linha por pasta**, `ligada=<caminho>` ou `desligada=<caminho>`. Dá para ter várias pastas por console e desligar só uma, sem apagar da lista. Até 32 no total.
- **Console sem seção usa a pasta padrão.** Um `rhscan.ini` antigo ganha sozinho os consoles que entrarem depois. Seção vazia quer dizer nenhuma pasta.
- **O app só grava o `rhscan.ini` quando ele não existe.** Linha com erro é ignorada, com aviso na tela e o número da linha no log. O arquivo do dono nunca é reescrito.
- **Limite acima de 300 vale 300**: o HOME Menu não mostra mais que isso.
- **O log abre e fecha a cada linha**, para guardar o que aconteceu antes de um travamento. Acima de 256 KB, vira `log-anterior.txt`.
- **O app não cria as pastas de jogos.** Mostra "não existe", para o dono ver o que falta.
- **Só `.3dsx` por enquanto**, como o prompt pede. O `.cia` vem no Scan 2, com o acesso ao serviço AM no `.rsf`.
- **Console novo no emulador só gera aviso no teste daqui**, para não derrubar o build de quem está no `emu/`.
- **Conferido no emulador Azahar**, como Old e como New: tela, modelo, criação e leitura do `rhscan.ini`, avisos, rolagem, log e saída com START. No console, nada.
