# Plano do grupo rhos-3ds

Cada prompt marca aqui o que fez e qual é o próximo passo, na seção da sua pasta. Quem continuar uma sessão que parou no meio começa por este arquivo e pelo `git log`.

## Ordem

| # | Prompt | Pasta | Situação |
|---|---|---|---|
| 0 | Prompt 0 base | raiz e pack/ | feito |
| 1 | 3ds-luma (Luma 1 a 7) | luma/ | em andamento |
| 2 | 3ds-transfer | transfer/ | pronto: T1 a T5 feitos |
| 3 | 3ds-emu | emu/ | em andamento: Emu 1 a 6 de 11 feitos, falta o build no Actions |
| 4 | 3ds-scan | scan/ | em andamento: Scan 1 feito, falta o build no Actions |
| 5 | 3ds-conquistas | conquistas/ | a fazer |
| 6 | fechamento com a release v0.1 | todas | a fazer |

## Base (raiz, tools/ e .github/)

Prompt 0:
- [x] 1. Estrutura de pastas
- [x] 2. CLAUDE.md da raiz
- [x] 3. docs/PLANO.md
- [x] 4. tools/compilar.sh e tools/testar-ci.sh
- [x] 5. build.yml e pack/montar.sh
- [x] 6. .gitignore
- [x] 7. docs/teste-final.md
- [x] 8. Workflow verde e pré-release rhos3ds-teste

Onde parou: prompt 0 concluído, workflow verde e pré-release rhos3ds-teste publicada.

Pendência do dono: a cota de artefatos da conta no GitHub está cheia, e o espaço está ocupado fora deste repositório. Enquanto isso, o zip sai só na release e o passo do artefato apenas avisa.

Próximo passo: prompt 3ds-luma. Leia antes o docs/build.md.

## luma/

Prompt Luma 1 (base):
- [x] 1. Código-fonte do Luma3DS v13.5
- [x] 2. luma/CLAUDE.md
- [x] 3. Compilar o original e gerar o boot.firm
- [x] 4. boot.firm avulso na pré-release rhos3ds-teste
- [x] 5. luma/docs/NOTAS.md
- [x] 6. Seção "RH Luma: base" em docs/teste-final.md

Prompt Luma 2 (identidade):
- [x] 1. Nome "RH Luma" e versão 0.1 num header só (`luma/include/rh_luma.h`)
- [x] 2. Tela "Sobre o RH Luma" na Rosalina
- [x] 3. Splash de boot, que vai no pacote em `luma/splash.bin` e `luma/splashbottom.bin`
- [x] 4. Textos novos em pt-BR
- [x] 5. Actions verde (build 20). O `boot.firm` avulso e o do zip da rhos3ds-teste são iguais ao compilado na sessão, e a splash está no zip
- [x] 6. Seção "RH Luma: identidade" em docs/teste-final.md

Prompt Luma 3 (menu da Rosalina), plano em luma/docs/menu-rh.md:
- [x] 1. Plano do menu novo
- [x] 2. Seções Desempenho, Jogo atual, Rede, Ferramentas e Sistema, em pt-BR
- [x] 3. Conferência item a item com o menu original
- [x] 4. Navegação e última seção lembrada
- [x] 5. Memória da Rosalina
- [x] 6. Actions verde (build 28). O `boot.firm` avulso e o do zip da rhos3ds-teste são iguais ao compilado na sessão
- [x] 7. Seção "RH Luma: menu" em docs/teste-final.md

Prompt Luma 4 (desempenho):
- [x] 1. Uma função só de detecção Old/New: `rhIsN3DS()`, em `luma/include/rh_modelo.h`
- [x] 2. New 3DS: 804 MHz + L2 por padrão, com volta ao padrão de fábrica
- [x] 3. Old 3DS: "Clock fixo em 268 MHz neste modelo"
- [x] 4. Serviços de fundo desligados por padrão, com uma chave para cada um
- [x] 5. Modelo, clock atual e memória livre na seção
- [x] 6. Escolhas em `luma/rh/config.ini`, no microSD
- [x] 7. Actions verde (build 31). O `boot.firm` avulso e o do zip da rhos3ds-teste são iguais ao compilado na sessão
- [x] 8. Seção "RH Luma: desempenho" em docs/teste-final.md

Prompt Luma 5 (ajustes por jogo), plano em luma/docs/por-jogo.md:
- [x] 1. Plano: arquivo por title ID, formato e como o loader aplica
- [x] 2. Seção Jogo atual
- [x] 3. Aplicar ao abrir o jogo
- [x] 4. Arquivo corrompido vira `.bak`
- [x] 5. "Abra um jogo para ajustar" fora de um jogo
- [x] 6. Actions verde (build 36). O `boot.firm` avulso e o do zip da rhos3ds-teste são iguais ao compilado na sessão
- [x] 7. Seção "RH Luma: ajustes por jogo" em docs/teste-final.md

Prompt Luma 6 (rede):
- [x] 1. Seção Rede: situação, sinal, IP e nome, a cada segundo e só com a tela aberta
- [x] 2. Dicas para o roteador
- [x] 3. "Wi-Fi desligado", sem chamar nenhum serviço de rede
- [ ] 4. Actions e pré-release: **bloqueado pela cobrança da conta no GitHub**. Compilado e testado na sessão, e o pacote inteiro monta
- [x] 5. Seção "RH Luma: rede" em docs/teste-final.md

Onde parou: Luma 6 pronto no código, falta só o item 4. O build 38 falhou duas vezes sem começar: "recent account payments have failed or your spending limit needs to be increased". A pré-release rhos3ds-teste continua com o build 37, sem a seção Rede. Nada foi testado no console.

Pendência do dono: acertar o pagamento ou o limite de gasto do GitHub, em Settings > Billing & plans. Vale para todas as pastas.

Próximo passo: com a cobrança resolvida, disparar o build (comando em docs/build.md), conferir se ele fica verde e se o `boot.firm` avulso é igual ao do zip e ao compilado na sessão, e marcar o item 4. O SHA-256 do compilado no commit f2946a8 é `3269ffa7dfed79fa6021077dbd00376b7782f360afc48c0d0ce77e9c2ab2b370`. Depois, o prompt Luma 7, cujo texto não está no repositório. Leia antes o luma/docs/NOTAS.md e o luma/docs/menu-rh.md. Escolha geral nova vai em `luma/include/rh_config.h`, e ajuste por jogo em `luma/include/rh_jogo.h`. A Rosalina está em 340 KB, 4 KB a mais que a original, e o build só avisa.

Para o `emu/`: "Miscellaneous options" > "Dump DSP firmware" agora é Ferramentas > Diversos > "Salvar o firmware do DSP no microSD". O caminho antigo ainda aparece em `emu/app/ctr/main.c`, em `emu/docs/estudo.md` e na seção do emulador em docs/teste-final.md.

Para o fechamento: o zip oficial do Luma3DS também traz `boot.3dsx` (Homebrew Launcher) e `config/ssl/cacert.pem`, que o nosso pacote ainda não tem.

## transfer/

Prompt T1 (base):
- [x] 1. CLAUDE.md, pastas e documentos
- [x] 2. Makefile, com saída em transfer/build/
- [x] 3. Telas, saída com START e velocidade alta no New 3DS
- [x] 4. Log em sdmc:/3ds/3ds-transfer/log.txt
- [x] 5. transfer/tools/testar-ci.sh, com testes do source/core/ em gcc comum
- [x] 6. Workflow verde (build 18), com o .3dsx no zip da pré-release rhos3ds-teste. A cópia em artefato não coube na cota da conta
- [x] 7. Roteiro em transfer/docs/teste-final.md
- [x] 8. Plano em dia

Prompt T2 (rede, QR Code e tela):
- [x] 1. Rede, com nova tentativa a cada 2 segundos
- [x] 2. Porta 8080, ou 8081 a 8089
- [x] 3. QR Code
- [x] 4. Console sem dormir
- [x] 5. Tela de baixo
- [x] 6. Thread de rede separada
- [x] 7. Teste do QR Code no CI
- [x] 8. Seção "Rede e QR (T2)" em transfer/docs/teste-final.md
- [x] 9. Plano em dia

Prompt T3 (servidor, página de envio e progresso):
- [x] 1. Servidor HTTP com fila, e parser testado com pedidos gravados
- [x] 2. Página de envio na romfs
- [x] 3. Destinos em `sdmc:/3ds/3ds-transfer/destinos.ini`
- [x] 4. Gravação em blocos de 128 KB, com recusa acima de 4 GB
- [x] 5. Progresso na página e no 3DS
- [x] 6. Vários arquivos na fila e velocidade no log
- [x] 7. Seção "Envio pela página (T3)" em transfer/docs/teste-final.md
- [x] 8. Plano em dia

Prompt T4 (segurança, erros e FTP opcional):
- [x] 1. Só rede local
- [x] 2. Espaço livre conferido antes de gravar
- [x] 3. Arquivo repetido: Substituir, Renomear ou Pular
- [x] 4. Caminhos e nomes ruins recusados
- [x] 5. Cancelar pelo B e pela página, e motivo quando a conexão cai
- [x] 6. Testes dos itens 1 a 5 no CI
- [x] 7. FTP opcional na porta 5000, ligado pelo X
- [x] 8. Seção "Segurança e FTP (T4)" em transfer/docs/teste-final.md
- [x] 9. Plano em dia

Prompt T5 (`.cia` e fechamento):
- [x] 1. Ícone, banner e som próprios, em transfer/gfx/
- [x] 2. `.cia` com bannertool e makerom, title ID `000400000FF6A000`
- [x] 3. `.3dsx` e `.cia` no Makefile e no testar-ci.sh, que confere se os antigos sumiram
- [x] 4. Os dois no zip e avulsos na pré-release rhos3ds-teste
- [x] 5. transfer/docs/teste-final.md numa lista única, de 58 passos
- [x] 6. transfer/CLAUDE.md e transfer/docs/decisoes.md revistos para o fechamento da v0.1
- [x] 7. Plano em dia

Onde parou: 3ds-transfer pronto, na versão 0.5.0. Builds 35 e 36 verdes: na rhos3ds-teste, o `.3dsx` e o `.cia` avulsos são iguais aos do zip. Nada foi testado no console: o `.cia` foi instalado e usado no emulador Azahar, como Old e como New. O artefato do Actions depende da cota da conta (veja a pendência na seção Base).

Próximo passo: nenhum aqui até o fechamento. O resumo para a v0.1 está no fim de [transfer/docs/decisoes.md](../transfer/docs/decisoes.md).

Para o `scan/`: o unique ID `0xFF6A0` é do 3ds-transfer. Ele aparece no HOME Menu como um app comum, e o lugar dele é a pasta de utilitários.
Para o `emu/`: o `destinos.ini` do 3ds-transfer ainda não tem as pastas de `sdmc:/rhos-3ds/roms/`. Dá para acrescentar uma seção por sistema em `transfer/source/core/destinos.c`.
Para o fechamento: o pacote não traz o FBI, e sem ele os `.cia` do grupo não são instalados.

## emu/

Prompt Emu 6 (velocidade, saves e states):
- [x] 1. Avanço rápido em 2x, 3x ou Máximo, segurando ou alternando, com som abafado
- [x] 2. Câmera lenta em 75% e 50%
- [x] 3. Save states: 4 espaços por jogo, com miniatura
- [x] 4. Save do cartucho ao sair, no HOME Menu, na tampa e a cada 60 s
- [x] 5. Atalhos configuráveis, com o padrão em emu/docs/decisoes.md
- [x] 6. Testes de state e de avanço rápido em todos os núcleos
- [x] 7. Seção Emulador em docs/teste-final.md
- [x] 8. Plano em dia

Feito antes: Emu 1 (estudo e contrato de abertura), Emu 2 (app base com o NES), Emu 3 (sistemas leves e o menu `rh-emu`), Emu 4 (SNES e Mega Drive, com detecção de Old e New) e Emu 5 (filtros de tela).
Onde parou: código pronto. Na sessão, os oito `.cia` compilaram e os 161 testes de ROM e os de unidade passaram. **Falta o build no Actions**, que o GitHub recusa desde o build 38 por cobrança da conta: a pré-release continua a do build 37, sem o Emu 6. Com a cobrança resolvida, rode o workflow `build` no `main` e confira os oito `.cia` na rhos3ds-teste. As telas foram conferidas num emulador de 3DS, e não no console. No Old, o Mega Drive deve ficar em câmera lenta até o PicoDrive entrar, e o avanço rápido rende só o que sobrar do processador. Ver [emu/docs/desempenho.md](../emu/docs/desempenho.md).
Próximo passo: Emu 7, com QuickNES e PicoDrive para o Old. Etapas e riscos em [emu/docs/PLANO.md](../emu/docs/PLANO.md).

Para o `scan/`: o ícone de cada jogo segue [emu/docs/contrato-abertura.md](../emu/docs/contrato-abertura.md), e o `nucleos.txt` já vem no pacote. O SNES tem um title ID para o Old e outro para o New, nas duas colunas do `nucleos.txt`. Os unique IDs de `0xFF3E0` a `0xFF3EF` são do emulador; os ícones precisam de outra faixa.
Para o `transfer/` e o `scan/`: os jogos ficam em `sdmc:/rhos-3ds/roms/<sistema>/`, com `nes`, `gb`, `gbc`, `sms`, `gg`, `pce`, `a26`, `snes` e `md`. O Atari 2600 é `a26`, e não mais `a2600`.

## scan/

Prompt Scan 1 (estudo, plano e base):
- [x] 1. scan/CLAUDE.md
- [x] 2. Estudo e plano em [scan/docs/plano-scan.md](../scan/docs/plano-scan.md)
- [x] 3. App `.3dsx` "RH Scan", com modelo, pastas e versão
- [x] 4. `rhscan.ini` em `sdmc:/rhos-3ds/scan/`
- [x] 5. Log ao lado do `rhscan.ini`
- [ ] 6. scan/ no build, com o `.3dsx` avulso na pré-release: escrito e enviado, mas ainda sem um build verde no Actions
- [x] 7. Seção "RH Scan: base" em docs/teste-final.md

Onde parou: Scan 1 escrito, na versão 0.1.0; falta só o build verde do item 6. O app só mostra os dados: ainda não procura jogos nem cria ícones. Conferido no emulador Azahar, como Old e como New, e não no console.

Actions parado: o build 39, o primeiro com o RH Scan, não começou. O GitHub recusou por cobrança da conta (pagamento ou limite de gastos em "Billing & plans"), como no build 38. A pré-release continua a do build 37, sem o RH Scan. No lugar dele, na sessão, com o commit 91225e4: as quatro pastas compilaram, os testes de luma, transfer, emu, scan, pack e tools passaram, e o `pack/montar.sh` montou o zip com `3ds/rhscan/rhscan.3dsx`. Os passos que publicam na pré-release não foram exercitados. Com a cobrança resolvida, rode o workflow `build` no `main` pela aba Actions; se passar e o `rhscan.3dsx` aparecer na pré-release, marque o item 6.

Próximo passo: prompt Scan 2. Pelo plano, ele faz o modelo do ícone, a montagem do `.cia` no console, instalar e remover pelo serviço AM e o `.cia` do RH Scan, começando pelos jogos do emulador. Leia antes o plano (seções 1, 2, 3 e 6). Duas coisas a confirmar logo no começo, no Azahar: o tamanho do ícone e se um `.cia` alterado pelo app instala.

Para o `luma/`: abrir um GBA pelo ícone depende de um gancho pequeno no arm9 do RH Luma, que abre um firm uma vez só depois de reiniciar. O que ele precisa fazer está na seção 5 do plano. Sem ele, funciona segurando Y ao reiniciar.
Para o `luma/`, o `emu/` e o `transfer/`: os unique IDs de `0xFF130` a `0xFF320` são do RH Scan.
Para o `transfer/`: DS e GBA ficam em `sdmc:/rhos-3ds/roms/nds/` e `sdmc:/rhos-3ds/roms/gba/`.

## conquistas/

Feito: nada ainda.
Próximo passo: prompt 3ds-conquistas.

## pack/

Feito: montar.sh, checar.py e os testes dos dois (prompt 0).
Próximo passo: prompt fechamento.
