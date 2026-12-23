# scan/: RH Scan, ícones automáticos no HOME Menu

Leia antes, nesta ordem: o CLAUDE.md da raiz (regras do grupo), a seção `scan/` do docs/PLANO.md, scan/docs/plano-scan.md, scan/docs/decisoes.md e o `git log`. Se uma sessão parou no meio, continue dali.

## Foco
O RH Scan varre pastas escolhidas do microSD e cria ou remove ícones leves (forwarders) no HOME Menu, com capa e nome.

- **DS** abre nativo pelo nds-bootstrap, sem a tela do TWiLight Menu++.
- **GBA** abre nativo pelo open_agb_firm, sem a tela do TWiLight Menu++.
- **NES, SNES, GB, GBC e os outros consoles** abrem no emulador do grupo (`emu/`), que abre um jogo por argumento ou por arquivo de pedido (emu/docs/contrato-abertura.md).
- A pasta de utilitários do HOME Menu também é daqui.

## Regras
- Não peça permissão nem confirmação: escolha o padrão razoável, anote em scan/docs/decisoes.md e siga.
- Commit e push direto no `main` ao fim de cada item numerado do prompt. Antes de cada push, `git pull --rebase origin main`; em conflito nos arquivos compartilhados, mantenha as duas partes.
- O dono não roda nada no PC. Compile na nuvem com a imagem `devkitpro/devkitarm` (`tools/compilar.sh scan`) e deixe o `.github/workflows/build.yml` passando.
- Não peça teste no console. Cada prompt acrescenta a sua parte na seção `scan/` do docs/teste-final.md, e o dono faz um teste só, no fim.
- Tudo funciona no Old e no New 3DS, com o modelo detectado ao rodar. O Old é o piso de desempenho.
- Nada da Nintendo no repositório, no artefato ou na release: sem firmware, chaves, BIOS, jogos, capas ou arquivos do sistema.
- Programas de terceiros vêm da release original no GitHub, com versão, origem e licença em docs/origem.md.
- Só o build mais novo fica guardado.
- Textos para o usuário em pt-BR.

## Segurança dos ícones
- O RH Scan só instala e só remove títulos da faixa própria dele (scan/docs/plano-scan.md, "Title ID"). A conferência fica numa função só, chamada antes de toda instalação e de toda remoção.
- Nunca apaga jogo, save nem título de outro programa.

## Aqui dentro
- Mexa só nesta pasta e nas seções dela em docs/PLANO.md, docs/teste-final.md e docs/origem.md.
- No microSD, tudo do RH Scan fica em `sdmc:/rhos-3ds/scan/`.
- A cada versão nova, aumente `VERSAO` no Makefile.

| Arquivo | O que é |
|---|---|
| `source/` | o app no 3DS: `main.c`, `tela.c`, `modelo.c`, `log.c` |
| `source/core/` | o que não depende do 3DS (`rhscan.ini`, consoles, textos): não inclui `3ds.h` e também compila com gcc comum |
| `testes/` | testes do `source/core/` e conferência do `.3dsx`, chamados pelo teste do grupo |
| `gfx/` e `tools/arte.py` | o ícone do app e quem o desenha |
| `docs/plano-scan.md` | o estudo: como cada parte vai funcionar |
| `docs/decisoes.md` | decisões desta pasta |
