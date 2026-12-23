# emu/: emulador de consoles antigos

Leia antes, nesta ordem: o CLAUDE.md da raiz (regras do grupo), a seção `emu/` do docs/PLANO.md, emu/docs/PLANO.md e o `git log`. Se uma sessão parou no meio, continue dali.

## Foco
Roda jogos de consoles antigos a partir do microSD, abertos por um ícone do HOME Menu ou pelo menu do próprio emulador. Usa núcleos libretro. Jogos e BIOS são sempre colocados pelo dono, nunca por nós. Precisa ser leve no Old 3DS e aproveitar o processador extra do New 3DS.

## Regras
- Não peça permissão nem confirmação. Na dúvida, use o padrão mais seguro, anote em emu/docs/decisoes.md (data, escolha, motivo) e siga.
- Nada roda no PC do dono: instalar, compilar, testar e publicar só na nuvem e no GitHub Actions, com a imagem `devkitpro/devkitarm`.
- Commit e push direto no `main` ao fim de cada item numerado do prompt. Antes de cada push, `git pull --rebase origin main`; em conflito nos arquivos compartilhados, mantenha as duas partes.
- Nada da Nintendo, nenhum jogo e nenhuma BIOS no repositório, nos artefatos ou na release.
- Programas e ROMs de teste só livres, baixados na hora do teste, nunca commitados.
- Código de terceiros sempre do repositório ou da release original. Origem, versão, commit e licença em emu/docs/origem.md.
- Builds antigas são apagadas a cada build.
- Não peça teste no 3DS. Cada prompt acrescenta a sua parte na seção `emu/` do docs/teste-final.md da raiz, e o dono faz um teste só, no fim.
- Tudo funciona no Old e no New 3DS, com o modelo detectado em tempo de execução. O Old é o piso de desempenho.
- Textos para o usuário em pt-BR.

## Aqui dentro
- Mexa só nesta pasta e nas seções dela em docs/PLANO.md, docs/teste-final.md e docs/origem.md.
- O código só entra no build quando existir um `Makefile` ou um `compilar.sh` aqui. O contrato completo está em docs/build.md.

| Arquivo | O que tem |
|---|---|
| `docs/PLANO.md` | etapas, onde parou, riscos |
| `docs/estudo.md` | RetroArch no 3DS e núcleos: licença, tamanho, desempenho |
| `docs/contrato-abertura.md` | como um ícone do HOME Menu abre um jogo |
| `docs/microsd.md` | pastas em `sdmc:/rhos-3ds/emu/` |
| `docs/testes.md` | teste automático sem console |
| `docs/desempenho.md` | velocidade medida e estimativa para o Old |
| `docs/decisoes.md` | decisões desta pasta |
| `docs/origem.md` | código de terceiros: origem, versão, commit, licença |
