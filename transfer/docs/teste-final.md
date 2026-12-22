# Teste final do 3ds-transfer

Faz parte do teste único do grupo (docs/teste-final.md, na raiz). Nada aqui precisa ser feito antes do fechamento.

## 3ds-transfer: base (T1)

Repita no Old 3DS e, se houver um à mão, no New 3DS. O app já vem no pacote, em `/3ds/3ds-transfer/3ds-transfer.3dsx`.

- [ ] Abrir o Homebrew Launcher: o **3ds-transfer** aparece na lista.
- [ ] Abrir o app: as duas telas acendem, e a de baixo mostra "START para sair".
- [ ] A tela de baixo **não** mostra "Sem acesso ao log no microSD".
- [ ] Apertar START: volta ao Homebrew Launcher sem travar.
- [ ] Abrir de novo, apertar HOME, voltar ao app e sair com START: funciona do mesmo jeito.
- [ ] No computador, abrir `/3ds/3ds-transfer/log.txt` no microSD. Entre elas ficam as linhas da rede. Cada abertura tem uma linha com data, hora, versão e modelo certo (`Old 3DS` ou `New 3DS`), e cada saída tem outra:

```
2026-12-22 14:03:05 3ds-transfer v0.2.0 aberto, modelo: Old 3DS
2026-12-22 14:03:20 3ds-transfer fechado
```

## Rede e QR (T2)

Repita no Old 3DS e, se houver um à mão, no New 3DS. O celular precisa estar na mesma rede Wi-Fi do 3DS. Se a rede tiver uma versão "convidados", não use: ela costuma impedir que os aparelhos se vejam.

**QR Code**
- [ ] Com o Wi-Fi ligado, abrir o app: em alguns segundos a tela de cima mostra o QR Code com borda branca e o endereço embaixo, como `http://192.168.0.10:8080`. A de baixo mostra "Aguardando".
- [ ] Ler o QR Code com a câmera do celular e abrir o endereço: aparece uma página com "3ds-transfer" e "Conectado ao 3DS". Se o T3 já estiver pronto, aparece a página dele.
- [ ] Nesse momento a tela de baixo mostra "Conectado" e, alguns segundos depois, volta para "Aguardando".
- [ ] Digitar o mesmo endereço no navegador do computador: abre a mesma página.

**Sem Wi-Fi**
- [ ] Com o app aberto, desligar o Wi-Fi do 3DS (chave na lateral no Old 3DS; menu de ajustes do HOME Menu no New 3DS e nos 2DS): em alguns segundos aparecem "Ligue o Wi-Fi do 3DS" na tela de cima e "Sem rede" na de baixo.
- [ ] START continua funcionando com esse aviso na tela.
- [ ] Ligar o Wi-Fi de novo, sem fechar o app: o QR Code volta sozinho.
- [ ] Abrir o app já com o Wi-Fi desligado: aparece o mesmo aviso, sem travar.

**Tampa** (no 2DS original, use a chave de modo de espera)
- [ ] Com o app aberto, fechar a tampa por 1 minuto. Com ela fechada, abrir o endereço no celular: a página abre.
- [ ] Abrir a tampa: o app continua na tela, com o mesmo endereço.
- [ ] Sair com START e fechar a tampa no Homebrew Launcher ou no HOME Menu: o console dorme normalmente.

**Modelo**
- [ ] A tela de baixo mostra o modelo certo: "Old 3DS" (também no 2DS original) ou "New 3DS" (também no New 2DS XL).
- [ ] No log, a linha "Thread de rede" diz `núcleo 0` no Old 3DS. No New 3DS, diz `núcleo 2`; se disser `núcleo 0`, o app funciona do mesmo jeito, mas anote.
- [ ] No log, a linha "Servidor em" mostra o endereço que apareceu na tela.
