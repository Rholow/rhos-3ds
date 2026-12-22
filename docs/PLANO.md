# Plano do grupo rhos-3ds

Cada prompt marca aqui o que fez e qual é o próximo passo, na seção da sua pasta. Quem continuar uma sessão que parou no meio começa por este arquivo e pelo `git log`.

## Ordem

| # | Prompt | Pasta | Situação |
|---|---|---|---|
| 0 | Prompt 0 base | raiz e pack/ | feito |
| 1 | 3ds-luma (Luma 1 a 7) | luma/ | em andamento |
| 2 | 3ds-transfer | transfer/ | em andamento: T1 e T2 feitos, falta do T3 em diante |
| 3 | 3ds-emu | emu/ | em andamento: Emu 1 e 2 de 9 feitos |
| 4 | 3ds-scan | scan/ | a fazer |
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

Onde parou: Luma 3 concluído. Nada foi testado no console: compilado, conferido no Actions e com a navegação e as telas do menu simuladas na sessão a partir do código.

Próximo passo: prompt Luma 4, que preenche a seção Desempenho: troque o item "Em breve" de `desempenhoMenu`, em `luma/sysmodules/rosalina/source/menus.c`. O Luma 5 faz o mesmo em `jogoAtualMenu`, e o Luma 6 em `redeMenu`. O texto dos prompts 4 a 7 não está no repositório. Leia antes o luma/docs/NOTAS.md e o luma/docs/menu-rh.md.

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

Onde parou: T2 concluído. O app acha o Wi-Fi, abre o servidor na porta 8080 (ou até a 8089), mostra o QR Code e o status, e não dorme com a tampa fechada. O navegador recebe só uma página provisória: ainda não há envio de arquivos nem `.cia`. Nada foi testado no console, só compilado e testado no que roda sem ele.

Para o T3: o servidor está em `transfer/source/core/servidor.c`, testado com conexões de verdade em `transfer/testes/testes.c`. A página provisória e a leitura do pedido são trocadas ali. O estado "Recebendo" já existe em `transfer/include/rede.h` e na tela, e falta alguém usar.

O `.cia` precisa de title ID, ícone e banner, e do cadastro em pack/cias-nossas.txt. Ver transfer/docs/decisoes.md.

Próximo passo: Prompt T3.

## emu/

Feito: Emu 1 (estudo, regras, decisões, contrato de abertura e plano) e Emu 2 (app base com o FCEUmm, `.3dsx` e `.cia`, testes sem tela e job `emu` no workflow).
Onde parou: nada pela metade. Conferido num emulador de 3DS, ainda não no console.
Próximo passo: Emu 3, com o Gambatte, o `nucleos.txt` e o app de menu. Etapas e riscos em [emu/docs/PLANO.md](../emu/docs/PLANO.md).

Para o `scan/`: o ícone de cada jogo segue [emu/docs/contrato-abertura.md](../emu/docs/contrato-abertura.md). Os unique IDs de `0xFF3E0` a `0xFF3EF` são do emulador; os ícones precisam de outra faixa.
Para o `transfer/` e o `scan/`: a pasta de ROMs mudou para `sdmc:/rhos-3ds/roms/<sistema>/`, com os nomes da tabela do contrato (`nes`, `gb`...).

## scan/

Feito: nada ainda.
Próximo passo: prompt 3ds-scan.

## conquistas/

Feito: nada ainda.
Próximo passo: prompt 3ds-conquistas.

## pack/

Feito: montar.sh, checar.py e os testes dos dois (prompt 0).
Próximo passo: prompt fechamento.
