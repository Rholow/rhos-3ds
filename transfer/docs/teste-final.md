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
2026-12-22 14:03:05 3ds-transfer v0.4.0 aberto, modelo: Old 3DS
2026-12-22 14:03:20 3ds-transfer fechado
```

## Rede e QR (T2)

Repita no Old 3DS e, se houver um à mão, no New 3DS. O celular precisa estar na mesma rede Wi-Fi do 3DS. Se a rede tiver uma versão "convidados", não use: ela costuma impedir que os aparelhos se vejam.

**QR Code**
- [ ] Com o Wi-Fi ligado, abrir o app: em alguns segundos a tela de cima mostra o QR Code com borda branca e o endereço embaixo, como `http://192.168.0.10:8080`. A de baixo mostra "Aguardando".
- [ ] Ler o QR Code com a câmera do celular e abrir o endereço: aparece a página do 3ds-transfer, com o botão "Escolher arquivos".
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

## Envio pela página (T3)

Faça depois do teste "Rede e QR". Repita no Old 3DS e, se houver um à mão, no New 3DS. Use arquivos seus e tenha espaço livre no microSD.

**Arquivo pequeno**
- [ ] Abrir o app, ler o QR Code e tocar em "Escolher arquivos". Escolher um arquivo pequeno, de preferência com acento no nome, como `Ação.3dsx`. Ele aparece na lista com um destino já sugerido.
- [ ] Tocar em "Enviar": a página termina com "Concluído! 1 arquivo enviado." e mostra onde gravou. O 3DS mostra "Concluído" e "1 arquivo recebido".

**Arquivo de mais de 500 MB**
- [ ] Enviar um `.cia` com mais de 500 MB. A 1 MB/s, leva uns 9 minutos. Deixe a tela do celular ligada.
- [ ] Durante o envio, a página mostra barra, MB/s e tempo que falta. O 3DS mostra nome, barra, MB/s e "Último da fila".
- [ ] No meio do envio, fechar a tampa por 1 minuto e abrir: o envio continuou.
- [ ] No fim, instalar o `.cia` com o FBI, a partir de `sdmc:/cia/`: instala sem erro.

**Vários de uma vez**
- [ ] Escolher uns cinco arquivos de tipos diferentes e enviar. O 3DS mostra "Faltam 4 na fila", e o número vai caindo.
- [ ] No fim, os dois lados mostram o total certo de arquivos.
- [ ] Com um envio andando, abrir a página em outro aparelho e enviar um arquivo: ele mostra "Esperando a vez" e entra quando o outro termina.

**Cada destino**
- [ ] `.cia`: a página sugere "Jogos e apps", e o arquivo vai para `/cia/`.
- [ ] `.3dsx`: sugere "Homebrew", vai para `/3ds/`, e o app aparece no Homebrew Launcher.
- [ ] `.zip` de tema: sugere "Temas" e vai para `/Themes/`.
- [ ] `.sav`: sugere "Saves" e vai para `/3ds/Checkpoint/saves/`.
- [ ] "Outro", com a pasta `sdmc:/teste envio/`: a pasta é criada, e o arquivo está nela.
- [ ] "Outro", com `../teste`: a página recusa com "Pasta inválida".

**Cancelar e cair**
- [ ] Tocar em "Cancelar" no meio de um envio: o 3DS mostra "Envio cancelado", e não sobra o arquivo `3ds-transfer.parte` na pasta.
- [ ] Desligar o Wi-Fi do 3DS no meio de um envio: a página avisa que a conexão caiu. Ligar de novo, esperar o QR Code voltar e tocar em "Tentar de novo": o envio funciona.
- [ ] START no meio de um envio: o app fecha em poucos segundos, sem travar.

**Velocidade**, no arquivo `/3ds/3ds-transfer/log.txt`. Cada arquivo tem duas linhas, como nestes números inventados:

```
2026-12-22 14:20:11 Recebido: jogo.cia, 512,00 MB em 530,1 s, 0,96 MB/s
2026-12-22 14:20:11   microSD: 81000 ms no total, bloco mais lento 210 ms; rede: janela 64 KB, leitura média 9000 bytes
```

Anote as duas linhas do arquivo de mais de 500 MB em cada console:

| Console | MB/s | microSD: total | Bloco mais lento | Janela | Leitura média |
|---|---|---|---|---|---|
| Old 3DS | | | | | |
| New 3DS | | | | | |

- [ ] A velocidade fica perto de 1 MB/s. Se ficar bem abaixo, repita com o console perto do roteador e anote as duas medidas.
- [ ] Não há no log a linha "O Wi-Fi não ficou só para o app". Se houver, anote o código.

## Segurança e FTP (T4)

Faça depois do teste "Envio pela página". Repita no Old 3DS e, se houver um à mão, no New 3DS, marcando a coluna do console. O celular e o computador precisam estar na mesma rede Wi-Fi do 3DS.

**Arquivo repetido**

| O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|
| Enviar um arquivo pequeno e enviar o mesmo de novo | A página pergunta Substituir, Renomear ou Pular | | |
| Tocar em "Pular" | Nada muda no microSD | | |
| Enviar de novo e tocar em "Renomear" | Ficam os dois arquivos, o novo com um número no nome | | |
| Enviar outro arquivo com o mesmo nome e tocar em "Substituir" | Fica só o novo | | |
| Enviar três repetidos, marcar "Fazer o mesmo com os outros repetidos" e tocar em "Pular" | A página pergunta uma vez só | | |

**microSD cheio**

Pelo computador, copie arquivos grandes para o microSD até sobrarem uns 100 MB. Apague-os no fim.

| O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|
| Enviar pela página um arquivo maior que o espaço livre | A página recusa antes de enviar e diz que não cabe. O 3DS mostra o mesmo aviso | | |
| Enviar um arquivo pequeno em seguida | Funciona | | |
| Olhar a pasta de destino | Não sobrou `3ds-transfer.parte` nem o arquivo grande | | |

**Cancelar**

Use um arquivo de uns 100 MB, para dar tempo.

| O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|
| Apertar B no meio do envio | O 3DS mostra "Envio cancelado", e a página diz que foi cancelado no 3DS | | |
| Enviar de novo e tocar em "Cancelar" na página | O 3DS mostra "Envio cancelado", com "Cancelado na página", e a página mostra "Envio cancelado" | | |
| Enviar três arquivos e apertar B no primeiro | A fila toda para, e a página oferece "Tentar de novo" | | |
| Olhar a pasta de destino | Não sobrou `3ds-transfer.parte` nem arquivo pela metade | | |

**Desligar o Wi-Fi no meio**

| O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|
| Desligar o Wi-Fi do 3DS no meio de um envio | A tela de baixo mostra "Sem rede", o nome do arquivo e o motivo. A página avisa que a conexão caiu | | |
| Ligar o Wi-Fi e esperar o QR Code voltar | O app se recupera sem ser fechado, e um envio novo funciona | | |
| Desligar o Wi-Fi do celular no meio de um envio | Uns 30 segundos depois, o 3DS mostra "O envio falhou" e volta a aceitar outro | | |
| Olhar a pasta de destino | Não sobrou `3ds-transfer.parte` nem arquivo pela metade | | |

**FTP com o FileZilla**

Enquanto o FTP está ligado, quem estiver na mesma rede Wi-Fi pode ler, gravar e apagar no microSD. Use só em rede de confiança e desligue no fim.

| O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|
| Abrir o app pela primeira vez | A tela de baixo mostra "FTP desligado: X liga", e não há endereço `ftp://` na de cima | | |
| Apertar X | Aparece `ftp://IP:5000` embaixo do QR Code, sem cobrir o outro endereço | | |
| No FileZilla, pôr o IP em "Host" e 5000 em "Porta", deixar usuário e senha vazios e conectar. Ele avisa que a conexão não tem criptografia: clicar em OK | Aparecem as pastas do microSD | | |
| Enviar um arquivo com acento no nome para `/cia/` | O 3DS mostra o progresso, e o arquivo aparece na lista com o nome certo | | |
| Baixar esse arquivo para o computador | Fica igual ao original | | |
| Enviar o mesmo arquivo de novo e escolher "Substituir" | Dá erro, dizendo que o arquivo já existe. O FTP não troca arquivos: é preciso apagar o antigo antes | | |
| Apertar B no meio de um envio grande | O envio para, e o FileZilla não consegue recomeçar nos 10 segundos seguintes | | |
| Criar uma pasta, mudar o nome dela e apagar | Funciona | | |
| Fechar o app e abrir de novo | O FTP continua ligado | | |
| Apertar X | O endereço `ftp://` some, e o FileZilla não conecta mais | | |
| Olhar `/3ds/3ds-transfer/config.ini` no computador | Está `ftp=nao` | | |

**Velocidade do FTP**, no `/3ds/3ds-transfer/log.txt`, com o mesmo arquivo de mais de 500 MB do teste T3:

| Console | MB/s pela página | MB/s pelo FTP |
|---|---|---|
| Old 3DS | | |
| New 3DS | | |
