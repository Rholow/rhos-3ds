# transfer/: 3ds-transfer, envio de arquivos por QR Code

Leia antes: o CLAUDE.md da raiz (regras do grupo), a seção `transfer/` do docs/PLANO.md e o docs/build.md.

## O que é o app
- Ao abrir, mostra um QR Code e o endereço IP:porta na tela de cima.
- O celular ou o computador abre a página no navegador e envia jogos, homebrew, temas e saves direto para a pasta certa no microSD.
- FTP só como extra, desligado por padrão: o botão X liga e desliga. As regras de gravação são as mesmas da página, em `source/core/recepcao.c`.
- O envio por QR Code é só deste app. Não existe no 3ds-luma.
- Sai como `.3dsx` (Homebrew Launcher) e `.cia` (instalado com o FBI, o dono põe o ícone numa pasta de utilitários no HOME Menu). Os dois saem do mesmo executável, no mesmo `make`.

## Regras
- Tudo precisa funcionar no Old e no New 3DS. O Old é o piso de desempenho.
- Não peça permissão nem confirmação: escolha o padrão razoável, anote em transfer/docs/decisoes.md e siga.
- Commit e push direto no `main` ao fim de cada item numerado do prompt. Antes de cada push, `git pull --rebase origin main`; em conflito nos arquivos compartilhados, mantenha as duas partes.
- Compile na nuvem com a imagem `devkitpro/devkitarm`. O `transfer/tools/testar-ci.sh` e o workflow do GitHub Actions têm de passar.
- Não peça teste no console nem use 3dslink. O que só dá para ver no console vai em transfer/docs/teste-final.md.
- Nada da Nintendo (arquivos, chaves, firmware, jogos) no repositório, no artefato ou na release.
- Só o build mais novo fica guardado.
- O Unique ID `0xFF6A0` não muda mais. A cada versão nova, aumente `VERSAO` e `REMASTER` no Makefile.
- Serviço novo do sistema no código também entra na lista do `cia.rsf`: sem isso, funciona no `.3dsx` e falha no `.cia`.
- Programas de terceiros vêm da release original, com versão, origem e licença em transfer/docs/origem.md.
- Mexa só nesta pasta e na seção dela nos arquivos compartilhados.

## Pastas
| Pasta | O que é |
|---|---|
| `source/` | código do app no 3DS |
| `source/core/` | código que não depende do 3DS: não inclui `3ds.h` e também compila com gcc comum |
| `source/third_party/` | código de terceiros, sem alteração |
| `include/` | cabeçalhos |
| `cia.rsf` | descrição do `.cia` para o makerom: permissões, memória e romfs |
| `romfs/` | a página de envio, embutida no app |
| `gfx/` | ícone, banner e som do banner, prontos para o build |
| `tools/` | `testar-ci.sh` (teste do CI), `servir.c` (a página num navegador da sessão) e `arte.py` (desenha o `gfx/`) |
| `testes/` | testes do `source/core/`, com pedidos gravados de navegadores em `pedidos/`, e o `rodar.sh`, chamado pelo teste do grupo |
| `docs/` | decisões, origem dos componentes e teste final |
| `build/` | saída da compilação, nunca versionada: `3ds-transfer.3dsx` e `3ds-transfer.cia` |

## Fechamento da v0.1
O app está pronto para a release v0.1 do grupo. Quem fizer o fechamento, no canal projeto, encontra o resumo e as pendências no fim de transfer/docs/decisoes.md, e o teste no console em transfer/docs/teste-final.md. Resultado ruim no teste final volta para esta pasta.
