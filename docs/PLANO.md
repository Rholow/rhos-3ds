# Plano do grupo rhos-3ds

Cada prompt marca aqui o que fez e qual é o próximo passo, na seção da sua pasta. Quem continuar uma sessão que parou no meio começa por este arquivo e pelo `git log`.

## Ordem

| # | Prompt | Pasta | Situação |
|---|---|---|---|
| 0 | Prompt 0 base | raiz e pack/ | feito |
| 1 | 3ds-luma (Luma 1 a 7) | luma/ | em andamento |
| 2 | 3ds-transfer | transfer/ | a fazer |
| 3 | 3ds-emu | emu/ | a fazer |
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

Onde parou: Luma 1 concluído. O código é o Luma3DS v13.5 original, ainda sem nenhuma mudança nossa.

Próximo passo: prompt Luma 2. Leia antes o luma/docs/NOTAS.md. O texto dos prompts 2 a 7 não está no repositório, e a lista de arquivos das notas supõe um tema por prompt.

Para o fechamento: o zip oficial do Luma3DS também traz `boot.3dsx` (Homebrew Launcher) e `config/ssl/cacert.pem`, que o nosso pacote ainda não tem.

## transfer/

Feito: nada ainda.
Próximo passo: prompt 3ds-transfer.

## emu/

Feito: nada ainda.
Próximo passo: prompt 3ds-emu.

## scan/

Feito: nada ainda.
Próximo passo: prompt 3ds-scan.

## conquistas/

Feito: nada ainda.
Próximo passo: prompt 3ds-conquistas.

## pack/

Feito: montar.sh, checar.py e os testes dos dois (prompt 0).
Próximo passo: prompt fechamento.
