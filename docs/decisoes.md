# Decisões do grupo

Decisões que valem para todas as pastas. As de uma pasta só ficam em `<pasta>/docs/decisoes.md`.

## Prompt 0: base

### Ferramentas
- **Contrato por pasta** (docs/build.md): a pasta entra no build quando ganha um `Makefile` ou `compilar.sh`, sem mexer no build.yml. Assim três sessões trabalham juntas sem conflito no workflow.
- **Pacotes renovados uma vez por semana**, ou quando a lista de alguma pasta muda. No resto do tempo o build usa o cache e nem fala com o servidor do devkitPro. Se ele recusar, vale o último cache e, sem cache, as versões da imagem. Só falha se faltar algum pacote.
- **makerom e bannertool** entram na base porque todo `.cia` precisa deles e a imagem não traz. Versão e SHA-256 fixos.
- **makerom 0.18.4, e não 0.19.0**: a 0.19.0 pede glibc 2.38 e a imagem do devkitPro tem uma mais antiga. O instalador agora acusa esse problema na hora.
- **bannertool da diasurgical**: o repositório original (Steveice10) saiu do ar. Usei a continuação que publica o programa pronto para Linux.
- **Limpeza segura**: `compilar.sh` nunca apaga arquivo versionado, para não estragar código de terceiros que tenha uma pasta `build/`.
- **Pasta com código e sem testes** só gera aviso. Teste que falha derruba o build.

### Workflow e release
- **Fila de verdade**: `concurrency` com `queue: max`. Sem isso, o GitHub guarda só um build em espera e cancela os outros.
- **Nome da versão**: push no main gera `teste-<número do build>`; tag usa o nome da tag; no disparo manual, vale a entrada `versao`.
- **Release final por dois caminhos**: tag `v*` ou disparo manual no main com `versao` começando em `v` e número (ex.: `v0.1`). Qualquer outro caso atualiza a `rhos3ds-teste`.
- **Artefatos**: 3 dias de retenção, e cada publicação apaga os artefatos anteriores do mesmo ramo.
- **Token só no passo que publica.** O checkout não guarda a credencial, então o código compilado não tem acesso a ela.

### Pacote e checagem
- **boot.firm**: enquanto `luma/` não tiver código, o pacote de teste sai sem ele, com aviso no zip e na pré-release. Release `v*` sem `boot.firm` falha.
- **O que é um .cia nosso**: nome e title ID cadastrados em `pack/cias-nossas.txt`, e o title ID lido de dentro do arquivo tem de bater.
- **Checagem por nome, extensão e conteúdo**, para pegar também arquivo renomeado ou dentro de zip. Compactado que não dá para abrir (7z, rar e outros) é barrado.
- **O repositório também é conferido** a cada build, não só o pacote.
- **Exceções** só em `pack/excecoes.txt`, por SHA-256 e caminho, para homebrew livre em formato de jogo. Nunca valem para `.cia`, chaves e BIOS.

### Correções até o workflow ficar verde
- **makerom 0.19.0 não rodava na imagem** (pede glibc 2.38). Troquei pela 0.18.4 antes do primeiro build.
- **Build 1: "Artifact storage quota has been hit".** A cota de artefatos da conta estava cheia, com zero artefatos neste repositório. A publicação passava o zip de um job para outro por artefato, então parou junto. Agora compilar e publicar são um job só, a release sai direto do zip montado e o artefato é uma cópia extra que apenas avisa quando não cabe. Arquivos de release não contam nessa cota.
- **Build 4 (verde): o servidor do devkitPro devolveu 403** para a máquina do Actions, e o build seguiu com as versões da imagem. Como isso varia de máquina para máquina, passei o cache a guardar os pacotes e o índice da semana.

## Correção no publicar.sh (prompt T1)
- **Builds 11 a 13: 403 ao mover a tag `rhos3ds-teste`.** O build.yml mudou no main enquanto eles esperavam na fila, e o token do Actions não pode apontar a tag para um commit com workflow diferente do que está no main. Agora esse build ultrapassado compila e testa, avisa e não publica: quem publica é o build do commit que mudou o workflow.
- **A tag é movida antes de apagar o zip anterior.** Antes, uma falha nesse ponto deixava a pré-release sem arquivo.
- **Por causa disso, quem mudar o build.yml não deve usar `[skip ci]` nesse commit.**
