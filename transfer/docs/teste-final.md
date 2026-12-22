# Teste final do 3ds-transfer

Faz parte do teste único do grupo (docs/teste-final.md, na raiz). Nada aqui precisa ser feito antes do fechamento.

## 3ds-transfer: base (T1)

Repita no Old 3DS e, se houver um à mão, no New 3DS. O app já vem no pacote, em `/3ds/3ds-transfer/3ds-transfer.3dsx`.

- [ ] Abrir o Homebrew Launcher: o **3ds-transfer** aparece na lista.
- [ ] Abrir o app: a tela de cima mostra "3ds-transfer" e a versão, e a de baixo mostra "START para sair".
- [ ] A tela de baixo **não** mostra "Sem acesso ao log no microSD".
- [ ] Apertar START: volta ao Homebrew Launcher sem travar.
- [ ] Abrir de novo, apertar HOME, voltar ao app e sair com START: funciona do mesmo jeito.
- [ ] No computador, abrir `/3ds/3ds-transfer/log.txt` no microSD. Cada abertura tem uma linha com data, hora, versão e modelo certo (`Old 3DS` ou `New 3DS`), e cada saída tem outra:

```
2026-12-22 14:03:05 3ds-transfer v0.1.0 aberto, modelo: Old 3DS
2026-12-22 14:03:20 3ds-transfer fechado
```
