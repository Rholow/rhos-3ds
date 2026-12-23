# Teste final do 3ds-transfer

Uma lista só, do T1 ao T5, feita uma vez no fim, junto com o teste do sistema todo ([docs/teste-final.md](../../docs/teste-final.md), na raiz). Nada aqui precisa ser feito antes do fechamento.

## O que ter à mão
- O pacote já copiado para o microSD, como diz o teste do grupo. O app vem em `/3ds/3ds-transfer/3ds-transfer.3dsx` e em `/cias/3ds-transfer.cia`.
- O FBI no console. Ele não vem no pacote.
- Um celular e um computador com o FileZilla, os dois na mesma rede Wi-Fi do 3DS. Não use a rede "convidados": ela costuma impedir que os aparelhos se vejam.
- Arquivos seus: um pequeno com acento no nome, um `.cia` de mais de 500 MB, três de uns 100 MB, um `.zip` de tema e um `.sav`.

## Lista
Siga na ordem. Marque a coluna do console: **Old** vale para Old 3DS, Old 3DS XL e 2DS; **New**, para New 3DS, New 3DS XL e New 2DS XL. Se não houver um New à mão, deixe a coluna em branco. Se algo sair diferente, anote o número do passo e siga em frente.

### Homebrew Launcher

Só para conferir o `.3dsx`. O resto do teste usa o app instalado.

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 1 | Abrir o Homebrew Launcher | O **3ds-transfer** está na lista, com o ícone azul do cartão com uma seta e o autor rhos-3ds | [ ] | [ ] |
| 2 | Abrir o app | As duas telas acendem. A de baixo mostra o modelo certo, "FTP desligado: X liga" e "START para sair", e **não** mostra "Sem acesso ao log no microSD" | [ ] | [ ] |
| 3 | Apertar START | Volta ao Homebrew Launcher sem travar | [ ] | [ ] |

### Instalar o `.cia`

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 4 | Abrir o FBI, entrar em "SD", depois na pasta `cias`, escolher `3ds-transfer.cia` e "Install CIA" | Instala sem erro. Não escolha a opção que apaga o `.cia` depois, para poder repetir | [ ] | [ ] |
| 5 | Voltar ao HOME Menu | Aparece um ícone novo, talvez como um presente embrulhado. Tocar nele abre o embrulho | [ ] | [ ] |
| 6 | Deixar o ícone selecionado, sem abrir | O nome é "3ds-transfer". A tela de cima mostra o banner com o cartão, "3ds-transfer" e "rhos-3ds", e toca um som curto | [ ] | [ ] |
| 7 | Abrir pelo ícone | Aparece o QR Code em alguns segundos, igual ao app do Homebrew Launcher | [ ] | [ ] |
| 8 | Apertar HOME e voltar ao app | Volta à mesma tela, e o endereço continua funcionando | [ ] | [ ] |
| 9 | Apertar HOME e fechar o app pelo HOME Menu | Fecha sem travar | [ ] | [ ] |
| 10 | Abrir de novo e sair com START | Volta ao HOME Menu sem travar | [ ] | [ ] |

### Pasta de utilitários

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 11 | No HOME Menu, tocar num espaço vazio, criar uma pasta e dar a ela o nome "Utilitários". Se já houver uma, use a que existe | A pasta aparece no HOME Menu | [ ] | [ ] |
| 12 | Segurar o ícone do 3ds-transfer com a caneta, arrastar até a pasta e soltar | O ícone fica dentro da pasta | [ ] | [ ] |
| 13 | Abrir a pasta e abrir o app por ela | Abre normalmente | [ ] | [ ] |
| 14 | Sair, desligar o console e ligar de novo | O ícone continua na pasta | [ ] | [ ] |

### Rede e QR Code

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 15 | Com o Wi-Fi ligado, abrir o app | A tela de cima mostra o QR Code com borda branca e o endereço embaixo, como `http://192.168.0.10:8080`. A de baixo mostra "Aguardando" | [ ] | [ ] |
| 16 | Ler o QR Code com a câmera do celular e abrir o endereço | Abre a página do 3ds-transfer, com o botão "Escolher arquivos". O 3DS mostra "Conectado" e depois volta para "Aguardando" | [ ] | [ ] |
| 17 | Digitar o mesmo endereço no navegador do computador | Abre a mesma página | [ ] | [ ] |
| 18 | Fechar a tampa por 1 minuto e, com ela fechada, abrir o endereço no celular. No 2DS original, use a chave do modo de espera | A página abre. Ao abrir a tampa, o app continua na tela com o mesmo endereço | [ ] | [ ] |
| 19 | Desligar o Wi-Fi do 3DS: chave na lateral no Old 3DS; ajustes do HOME Menu no New 3DS e nos 2DS | Aparecem "Ligue o Wi-Fi do 3DS" em cima e "Sem rede" embaixo | [ ] | [ ] |
| 20 | Sair com START e abrir de novo, ainda sem Wi-Fi | Fecha e abre sem travar, com o mesmo aviso | [ ] | [ ] |
| 21 | Ligar o Wi-Fi sem fechar o app | O QR Code volta sozinho | [ ] | [ ] |
| 22 | Sair com START e fechar a tampa no HOME Menu | O console dorme normalmente | [ ] | [ ] |

### Envio pela página

Abra o app e leia o QR Code. Deixe a tela do celular ligada durante os envios.

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 23 | Tocar em "Escolher arquivos" e escolher um arquivo pequeno com acento no nome, como `Ação.3dsx` | Ele aparece na lista com o destino "Homebrew" já sugerido | [ ] | [ ] |
| 24 | Tocar em "Enviar" | A página termina com "Concluído! 1 arquivo enviado." e diz onde gravou. O 3DS mostra "Concluído" e "1 arquivo recebido" | [ ] | [ ] |
| 25 | Enviar um `.cia` de mais de 500 MB. A 1 MB/s, leva uns 9 minutos | O destino sugerido é "Jogos e apps". A página mostra barra, MB/s e tempo que falta. O 3DS mostra nome, barra, MB/s e "Último da fila" | [ ] | [ ] |
| 26 | No meio desse envio, fechar a tampa por 1 minuto e abrir | O envio continuou | [ ] | [ ] |
| 27 | No fim, instalar esse `.cia` com o FBI, a partir da pasta `cia` | Instala sem erro | [ ] | [ ] |
| 28 | Enviar uns cinco arquivos de uma vez, entre eles um `.zip` de tema e um `.sav` | O destino sugerido é "Temas" para o `.zip` e "Saves" para o `.sav`. O 3DS mostra "Faltam 4 na fila", e o número vai caindo. No fim, os dois lados mostram o total certo | [ ] | [ ] |
| 29 | Com um envio andando, abrir a página em outro aparelho e enviar um arquivo | Ele mostra "Esperando a vez" e entra quando o outro termina | [ ] | [ ] |
| 30 | Enviar um arquivo para "Outro", com a pasta `sdmc:/teste envio/` | A página diz que gravou nessa pasta | [ ] | [ ] |
| 31 | Enviar para "Outro", com `../teste` | A página recusa com "Pasta inválida" | [ ] | [ ] |

### Arquivo repetido

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 32 | Enviar um arquivo pequeno, enviar o mesmo de novo e tocar em "Pular" | Na segunda vez a página pergunta Substituir, Renomear ou Pular. Com "Pular", nada muda no microSD | [ ] | [ ] |
| 33 | Enviar de novo e tocar em "Renomear" | Ficam os dois arquivos, o novo com um número no nome | [ ] | [ ] |
| 34 | Enviar outro arquivo com o mesmo nome e tocar em "Substituir" | Fica só o novo | [ ] | [ ] |
| 35 | Enviar três repetidos, marcar "Fazer o mesmo com os outros repetidos" e tocar em "Pular" | A página pergunta uma vez só | [ ] | [ ] |

### Cancelar e cair

Use arquivos de uns 100 MB, para dar tempo.

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 36 | Enviar três arquivos e apertar B no primeiro | O 3DS mostra "Envio cancelado". A página diz que foi cancelado no 3DS, para a fila toda e oferece "Tentar de novo" | [ ] | [ ] |
| 37 | Enviar de novo e tocar em "Cancelar" na página | O 3DS mostra "Envio cancelado", com "Cancelado na página", e a página mostra "Envio cancelado" | [ ] | [ ] |
| 38 | Desligar o Wi-Fi do 3DS no meio de um envio | A tela de baixo mostra "Sem rede", o nome do arquivo e o motivo. A página avisa que a conexão caiu | [ ] | [ ] |
| 39 | Ligar o Wi-Fi, esperar o QR Code voltar e tocar em "Tentar de novo" | O envio funciona, sem precisar fechar o app | [ ] | [ ] |
| 40 | Desligar o Wi-Fi do celular no meio de um envio | Uns 30 segundos depois, o 3DS mostra "O envio falhou" e volta a aceitar outro | [ ] | [ ] |
| 41 | Apertar START no meio de um envio | O app fecha em poucos segundos, sem travar | [ ] | [ ] |

### FTP com o FileZilla

Com o FTP ligado, quem estiver na mesma rede Wi-Fi pode ler, gravar e apagar no microSD. Use só em rede de confiança.

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 42 | Abrir o app e apertar X | Aparece `ftp://IP:5000` embaixo do QR Code, sem cobrir o outro endereço | [ ] | [ ] |
| 43 | No FileZilla, pôr o IP em "Host" e 5000 em "Porta", deixar usuário e senha vazios e conectar. Ele avisa que a conexão não tem criptografia: clicar em OK | Aparecem as pastas do microSD | [ ] | [ ] |
| 44 | Enviar um arquivo com acento no nome para `/cia/` e baixar de volta | O 3DS mostra o progresso, o nome aparece certo na lista, e o arquivo baixado é igual ao original | [ ] | [ ] |
| 45 | Enviar o mesmo arquivo de novo e escolher "Substituir" | Dá erro, dizendo que o arquivo já existe. É assim mesmo: pelo FTP é preciso apagar o antigo antes | [ ] | [ ] |
| 46 | Apagar do microSD o `.cia` de mais de 500 MB e enviá-lo de novo, agora pelo FTP | Chega inteiro. Serve para comparar a velocidade | [ ] | [ ] |
| 47 | Apertar B no meio de outro envio grande | O envio para, e o FileZilla não consegue recomeçar nos 10 segundos seguintes | [ ] | [ ] |
| 48 | Criar uma pasta, mudar o nome dela e apagar | Funciona | [ ] | [ ] |
| 49 | Fechar o app e abrir de novo | O FTP continua ligado | [ ] | [ ] |
| 50 | Apertar X | O endereço `ftp://` some, e o FileZilla não conecta mais | [ ] | [ ] |

### microSD cheio

Pelo computador, copie arquivos grandes para o microSD até sobrarem uns 100 MB. Apague-os no fim.

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 51 | Enviar pela página um arquivo maior que o espaço livre | A página recusa antes de enviar e diz que não cabe. O 3DS mostra o mesmo aviso | [ ] | [ ] |
| 52 | Enviar um arquivo pequeno em seguida | Funciona | [ ] | [ ] |

### Conferir no computador

Saia do app com START, desligue o console e coloque o microSD no computador.

| # | O que fazer | O que deve acontecer | Old | New |
|---|---|---|---|---|
| 53 | Olhar as pastas `cia`, `3ds`, `Themes`, `3ds/Checkpoint/saves` e `teste envio` | Os arquivos enviados estão nas pastas certas. Não sobrou nenhum `3ds-transfer.parte` nem arquivo pela metade | [ ] | [ ] |
| 54 | Abrir `/3ds/3ds-transfer/config.ini` | Está `ftp=nao` | [ ] | [ ] |
| 55 | Abrir `/3ds/3ds-transfer/log.txt` | Cada abertura tem uma linha com data, hora, versão e modelo certo, e cada saída tem outra | [ ] | [ ] |
| 56 | No log, procurar a linha "Servidor em" | Mostra o endereço que apareceu na tela | [ ] | [ ] |
| 57 | No log, procurar a linha "Thread de rede" | Diz `núcleo 0` no Old e `núcleo 2` no New. Se disser `núcleo 0` no New, funciona do mesmo jeito, mas anote | [ ] | [ ] |
| 58 | No log, procurar "O Wi-Fi não ficou só para o app" | Essa linha não existe. Se existir, anote o código | [ ] | [ ] |

## O que anotar

Guarde uma cópia do `/3ds/3ds-transfer/log.txt` de cada console (no microSD, `sdmc:/3ds/3ds-transfer/log.txt`). Ele recomeça do zero quando passa de 64 KB, então copie logo depois do teste.

**Velocidade.** Cada arquivo recebido tem duas linhas no log, como nestes números inventados:

```
2026-12-22 14:20:11 Recebido: jogo.cia, 512,00 MB em 530,1 s, 0,96 MB/s
2026-12-22 14:20:11   microSD: 81000 ms no total, bloco mais lento 210 ms; rede: janela 64 KB, leitura média 9000 bytes
```

Copie as do arquivo de mais de 500 MB:

| Console | Envio | MB/s | microSD: total | Bloco mais lento | Janela | Leitura média |
|---|---|---|---|---|---|---|
| Old 3DS | página | | | | | |
| Old 3DS | FTP | | | | | |
| New 3DS | página | | | | | |
| New 3DS | FTP | | | | | |

O esperado é perto de 1 MB/s. Se ficar bem abaixo, repita com o console perto do roteador e anote as duas medidas.

**Se algo falhou**, anote também:
- o número do passo e o modelo do console;
- o que apareceu nas duas telas e na página;
- a hora, para achar a linha no log.
