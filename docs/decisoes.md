# Decisões do grupo

Decisões que valem para todas as pastas. As de uma pasta só ficam em `<pasta>/docs/decisoes.md`.

## Prompt 0: base

### Ferramentas
- **Contrato por pasta** (docs/build.md): a pasta entra no build quando ganha um `Makefile` ou `compilar.sh`, sem mexer no build.yml. Assim três sessões trabalham juntas sem conflito no workflow.
- **Pacotes sempre em dia**: o build roda `dkp-pacman -Sy --needed`. Se o servidor do devkitPro falhar depois de três tentativas, segue com as versões da imagem, desde que nenhum pacote falte.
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
- **Permissão de escrita só no job que publica.** O job que compila só lê.

### Pacote e checagem
- **boot.firm**: enquanto `luma/` não tiver código, o pacote de teste sai sem ele, com aviso no zip e na pré-release. Release `v*` sem `boot.firm` falha.
- **O que é um .cia nosso**: nome e title ID cadastrados em `pack/cias-nossas.txt`, e o title ID lido de dentro do arquivo tem de bater.
- **Checagem por nome, extensão e conteúdo**, para pegar também arquivo renomeado ou dentro de zip. Compactado que não dá para abrir (7z, rar e outros) é barrado.
- **O repositório também é conferido** a cada build, não só o pacote.
- **Exceções** só em `pack/excecoes.txt`, por SHA-256 e caminho, para homebrew livre em formato de jogo. Nunca valem para `.cia`, chaves e BIOS.
