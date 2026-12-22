# Decisões do grupo

Decisões que valem para todas as pastas. As de uma pasta só ficam em `<pasta>/docs/decisoes.md`.

## Prompt 0: base

### Ferramentas
- **Contrato por pasta** (docs/build.md): a pasta entra no build quando ganha um `Makefile` ou `compilar.sh`, sem mexer no build.yml. Assim três sessões trabalham juntas sem conflito no workflow.
- **Pacotes sempre em dia**: o build roda `dkp-pacman -Sy --needed`. Se o servidor do devkitPro falhar depois de três tentativas, segue com as versões da imagem, desde que nenhum pacote falte.
- **makerom e bannertool** entram na base porque todo `.cia` precisa deles e a imagem não traz. Versão e SHA-256 fixos.
- **bannertool da diasurgical**: o repositório original (Steveice10) saiu do ar. Usei a continuação que publica o programa pronto para Linux.
- **Limpeza segura**: `compilar.sh` nunca apaga arquivo versionado, para não estragar código de terceiros que tenha uma pasta `build/`.
- **Pasta com código e sem testes** só gera aviso. Teste que falha derruba o build.
