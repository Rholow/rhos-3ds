# Decisões do 3ds-transfer

## T1: base

### Compilação
- **Makefile do template oficial do devkitPro**, sem as partes que o app não usa (C++, `data/`, listas de shaders). O executável também sai em `transfer/build/`, e não na raiz da pasta.
- **`build/` é apagada a cada compilação**, então nunca sobra build antiga.
- **`transfer/compilar.sh`** existe porque o script do grupo só recolhe sozinho o que sai na raiz da pasta. Ele copia o `.3dsx` para `saida/3ds/3ds-transfer/`.
- **Versão num lugar só**: `VERSAO` no Makefile. O código recebe como `APP_VERSAO`.
- **Ícone padrão da libctru** nesta base. O T5 trocou pelo nosso.
- **O `.cia` ficou para o T5.** O T1 só pedia o `.3dsx`.

### App
- **Telas em modo texto (console da libctru)** nesta base. O T2 trocou pelo citro2d.
- **Modelo**: o log diz "Old 3DS" ou "New 3DS", pela `APT_CheckNew3DS`. Old 2DS conta como Old, e New 2DS XL como New. Se o sistema não responder, vale Old.
- **Log acumulado**: cada abertura e cada fechamento acrescentam uma linha. Se o arquivo passar de 64 KB, recomeça do zero na abertura seguinte.
- **O log é aberto e fechado a cada linha**, para nada se perder se o app travar.
- **Sem acesso ao microSD**, o app abre mesmo assim e avisa na tela de baixo.

### Testes
- **`source/core/` é testado com gcc comum**, com os verificadores de memória e de comportamento indefinido ligados.
- **`transfer/testes/rodar.sh` só chama o `transfer/tools/testar-ci.sh`**, porque o teste do grupo procura esse nome. Por isso o Actions compila o app duas vezes, o que custa poucos segundos.

## T2: rede, QR Code e tela

### Rede
- **Buffer do soc de 1 MB, alinhado em 0x1000.** É o tamanho usual e cabe na memória do Old 3DS. É reservado uma vez, ao abrir o app.
- **O Wi-Fi é conferido pelo serviço `ac` antes do `socInit`**, e o IP vem da `gethostid()`. Os IPs 0.0.0.0, 255.255.255.255, 127.x e 169.254.x contam como sem rede.
- **Cada tentativa abre e fecha tudo** (soc, servidor e conexões). Com a rede no ar, o Wi-Fi e o IP são conferidos a cada 2 segundos. Se um deles mudar, o app fecha tudo e recomeça.
- **O app não pede a conexão ao sistema**: quem liga e religa o Wi-Fi é o próprio 3DS, com as redes salvas nas configurações.
- **O log ganha uma linha por mudança**, e não uma a cada tentativa.
- **O servidor (`source/core/servidor.c`) só usa sockets POSIX**, então roda de verdade no teste do CI. Atende várias conexões ao mesmo tempo (8, desde o T3), sem travar em nenhuma: o celular abre conexões de reserva que ficam paradas.

### Porta
- **8080, e depois 8081 a 8089, na ordem.** Qualquer erro ao abrir uma porta passa para a seguinte. A escolhida vai para o log, com aviso quando não for a 8080.
- **Com as dez ocupadas**, a tela avisa e o app tenta de novo a cada 2 segundos.

### Thread de rede
- **Prioridade um nível acima da tela.** Ela passa quase todo o tempo esperando a rede. Quando chega algo, passa na frente do desenho, que pode atrasar sem prejuízo.
- **Pilha de 32 KB.** Os blocos grandes ficam fora da pilha.
- **Old 3DS: mesmo núcleo da tela (0).** O núcleo do sistema (1) não é usado: exige reservar uma parte dele para o app, e é nele que o sistema cuida do próprio Wi-Fi.
- **New 3DS: núcleo 2**, que só existe nele e fica livre para o app. Se o sistema não deixar, vale o núcleo 0. O log diz qual ficou.
- **A saída espera a thread por até 5 segundos.** Ela nota o pedido em até 0,1 segundo.

### QR Code
- **qrcodegen de Nayuki, v1.8.0, em C e sem alteração**, em `source/third_party/qrcodegen/`.
- **Correção de erro mínima baixa, com reforço automático**: a biblioteca usa a correção mais forte que couber sem aumentar o QR Code. Todo endereço IP:porta dá 25 módulos por lado.
- **6 pixels por módulo na tela de cima**, com borda branca de 4 módulos, que é o mínimo do padrão. O quadro tem 198 pixels de altura, e o endereço fica embaixo.

### Tela
- **citro2d nas duas telas, com a fonte do próprio console**, lida na hora. Nenhuma fonte vai no pacote.
- **O texto diminui sozinho** se não couber na largura.
- **A tela só é redesenhada quando algo muda ou a cada meio segundo**, para sobrar processador no Old 3DS.
- **"Conectado" fica por mais 5 segundos** depois que a última conexão fecha, para dar tempo de ler.

### Console sem dormir
- **`aptSetSleepAllowed(false)` com o app aberto.** O 3DS não apaga a tela por tempo parado: quem apaga é o modo de espera, então bloquear esse modo basta.
- **A limpeza fica registrada com `atexit`** e roda em qualquer saída do programa, normal ou por erro: fecha a rede, devolve o modo de espera e fecha a tela. Se o app travar de vez, o sistema encerra o processo e o bloqueio acaba junto com ele.
- **No HOME Menu, com o app suspenso, fechar a tampa faz o console dormir.** É regra da libctru e do sistema. Ao acordar, o app procura a rede de novo sozinho.
- **Se a tampa estiver fechada na saída**, o console dorme em seguida.

### Teste do QR Code
- **O resultado esperado veio de outra biblioteca** (python-qrcode), com dois endereços, comparado módulo a módulo no CI.
- **O desenho da tela foi conferido na sessão**, fora do CI: o código de `source/tela.c`, com um citro2d de mentira, gerou imagens, e o leitor ZXing leu o endereço certo em três casos.

## T3: servidor, página de envio e progresso

### Servidor HTTP
- **Tudo na thread de rede, sem travar em ninguém.** O servidor pergunta quais conexões têm novidade e atende uma de cada vez.
- **Um envio por vez; os outros esperam na fila, por ordem de chegada**, até 4. O quinto recebe "tente de novo". O corpo de quem espera fica no navegador e não ocupa memória do 3DS.
- **A página e as consultas curtas são atendidas mesmo durante um envio.** Assim um segundo celular abre a página e vê que o 3DS está ocupado.
- **8 conexões ao mesmo tempo** (eram 4): 1 enviando, 4 na fila e 3 para a página.
- **Os parâmetros vão no endereço** (`/enviar?destino=...&tamanho=...&faltam=...&id=...`), e o corpo leva só o arquivo. Dá para recusar um envio antes de receber qualquer pedaço dele.
- **Um pedido novo por arquivo, sem reaproveitar a conexão.** Custa milésimos de segundo por arquivo e deixa o servidor bem mais simples.
- **Só a página do próprio app pode enviar** (conferência do `Origin`). Sem isso, qualquer site aberto no mesmo navegador poderia gravar arquivos no console.
- **Prazos**: 10 segundos para o pedido chegar, 30 segundos sem receber nada do arquivo. Quem está na fila não tem prazo.

### Parser
- **HTTP e multipart próprios, em `source/core/`**, pequenos e sem biblioteca. O multipart entrega o conteúdo conforme chega e nunca guarda o arquivo.
- **Pedidos gravados** do Chromium e do curl em `testes/pedidos/`. Cada um é lido em pedaços de todos os tamanhos e cortado em todas as posições. Os pedidos do Safari e do Firefox não foram gravados: não há esses navegadores na sessão.
- **Conferência extra na sessão**, fora do CI: 4,4 milhões de pedidos estragados de propósito, sem erro de memória e com o mesmo resultado em qualquer tamanho de pedaço.

### Página
- **Um arquivo só, `romfs/pagina.html`, com 15 KB**, sem nada de fora: o celular pode estar numa rede sem internet. O app lê a página uma vez e a deixa na memória.
- **Cada arquivo tem o seu destino**, já sugerido pela extensão. Com mais de um arquivo aparece também "Mandar todos para". Extensão desconhecida não ganha palpite: a página pede para escolher.
- **A página pergunta antes de cada arquivo se pode enviar.** É aí que saem os avisos de pasta inválida, falta de espaço e arquivo acima de 4 GB, sem mandar nada à toa. Se outro aparelho estiver enviando, ela espera a vez.
- **Se a conexão cair, a fila para** e o botão vira "Tentar de novo". O arquivo recomeça do zero.
- **Conferida na sessão num Chromium** com tela de celular e de PC, contra o mesmo servidor do app rodando no Linux (`tools/servir.c`). Ainda não foi aberta no Safari nem no Firefox.

### Destinos
- **`destinos.ini` com uma seção por destino** (nome, pasta e extensões), e comentários que explicam o formato. É lido uma vez, ao abrir o app.
- **"Outro" fica fora do arquivo**: aparece sempre na página.
- **Extensões dos padrões**: `.cia`, `.3dsx`, `.zip` para temas (o Anemone lê temas em zip) e `.sav` para saves.
- **O destino Saves grava direto em `saves/`.** O Checkpoint separa por jogo, em `saves/<jogo>/<backup>/`: para cair na pasta de um jogo, use "Outro", que já vem preenchido com a pasta do destino anterior.
- **Arquivo sem nenhum destino válido**: valem os padrões e o arquivo não é alterado. Para voltar ao padrão, basta apagar.
- **Só dentro do microSD**: a pasta digitada não aceita `..`, `.` nem outro dispositivo. No nome do arquivo, o que o FAT32 não aceita virava `_`; desde o T4, é recusado.
- **Arquivo com o mesmo nome era substituído**, com um aviso na página. O T4 trocou isso por uma pergunta.

### Gravação
- **Blocos de 128 KB, gravados sempre inteiros.** São 4 clusters de 32 KB (o tamanho do roteiro do teste final). Blocos menores custam mais chamadas ao sistema; maiores deixam a rede parada por mais tempo que a folga da janela. É uma escolha por conta: o log mede, e o tamanho é uma linha em `gravador.h`.
- **Memória do envio: cerca de 260 KB fixos** (bloco de 128 KB, leitura de 64 KB e as conexões), mais 1 MB do soc. Não cresce com o arquivo.
- **Nome provisório até o fim** (`3ds-transfer.parte`, na pasta de destino). Se o envio for cortado, o pedaço é apagado e o arquivo antigo de mesmo nome continua inteiro. Se o console desligar no meio, sobra esse arquivo, e o próximo envio para a pasta o reaproveita.
- **4 GB menos 1 byte é o limite**, conferido na página, no pedido e no que chega de fato.
- **O tamanho do arquivo não é reservado antes.** Não há como medir na nuvem quanto isso demora no console.
- **Só a thread de rede mexe no microSD** com o app aberto: a libctru monta os caminhos num espaço único para o app inteiro.

### Progresso
- **Na página**: barra, porcentagem, MB/s dos últimos 5 segundos e tempo que falta, do arquivo e da fila toda. O navegador conta o que entregou ao sistema dele, então pode ficar um pouco à frente do 3DS. "Concluído" só aparece quando o 3DS confirma que gravou.
- **No 3DS**: nome, barra, MB/s dos últimos 4 segundos e quantos faltam, na tela de baixo. O QR Code continua na de cima, para outro aparelho poder entrar.
- **"Faltam N na fila"** soma o que a página avisou que ainda vem com os envios de outros aparelhos que já estão esperando.
- **"Concluído" fica por 15 segundos**, com o total da leva. Entre um arquivo e o seguinte a tela não pisca: espera até 5 segundos pelo próximo.
- **START no meio de um envio** sai e cancela, e a tela avisa isso.
- **1 MB são 1.048.576 bytes** nos dois lados e no log.

### Velocidade
- **Duas linhas no log por arquivo**: tamanho, tempo e MB/s; e, embaixo, o tempo gasto no microSD, o bloco mais lento, a janela e o tamanho médio das leituras. Dá para saber se quem segura é o Wi-Fi ou o cartão.
- **Janela de 64 KB no socket do envio**, caindo para 32 e 16 se o sistema recusar. A 1 MB/s, ela cobre uns 60 ms de gravação sem a rede parar. O `ftpd` usa 32 KB no 3DS.
- **Leituras de até 64 KB**, e várias seguidas quando vêm cheias, para recuperar depois de uma pausa do cartão.
- **Wi-Fi reservado para o app** (NDM, estado de infraestrutura) com o servidor aberto: StreetPass e SpotPass não disputam a antena. O `ftpd` faz o mesmo. O bloqueio acaba quando o servidor fecha.
- **Sem uma thread só para o microSD.** Se o log mostrar que o tempo do cartão pesa no total, esse é o próximo passo.
- **A porta é reaberta na hora depois de uma queda** (`SO_REUSEADDR`), para o endereço e a página aberta no celular continuarem valendo.

### Conferência no Azahar
- **O `.3dsx` foi aberto na sessão no emulador Azahar**, como Old e como New 3DS, e recebeu arquivos do Chromium e do curl: página, destinos, acentos, progresso, cancelamento, saída com START e um arquivo de 610 MB, comparado byte a byte.
- **Um erro apareceu ali**: o servidor mandava vagas vazias ao `poll`, e o emulador recusava. Agora só vão conexões abertas.
- **A velocidade do emulador não vale para o console.** Ele não simula o Wi-Fi nem o microSD.
- **Como repetir**: a imagem `linuxserver/azahar` numa rede Docker isolada, com `8.8.8.8` apontado para ela mesma e algo escutando na porta 53. É assim que ele descobre o próprio IP.

## T4: segurança, erros e FTP

### Só rede local
- **Quem conecta de fora de 10.x, 172.16 a 172.31 e 192.168.x é desligado na hora, sem resposta.** O log ganha uma linha por IP a cada minuto, para quem insistir não encher o arquivo.
- **Se o próprio 3DS receber um IP de fora dessas faixas**, a tela mostra "Esta rede não é local" no lugar de um QR Code que não abriria. Acontece em algumas redes de faculdade e de empresa.

### Espaço no microSD
- **A conta é feita duas vezes**: quando a página pergunta se pode enviar e quando o envio começa. Se não couber, a página e o 3DS mostram quanto precisa e quanto há, e o log também.
- **Num arquivo repetido, o espaço do antigo não conta.** O novo é gravado inteiro antes de o antigo ser apagado. É mais seguro, mas com o cartão quase cheio é preciso apagar o antigo antes.
- **Quem não diz o tamanho, ou mente**, é parado ao chegar no espaço que havia no começo, e o pedaço é apagado.

### Arquivo repetido
- **Quem decide é o servidor, não só a página.** Um envio que não diz o que fazer com um arquivo repetido é recusado (código 409), venha de onde vier.
- **Substituir** grava o novo inteiro e só então apaga o antigo. **Renomear** usa o primeiro nome livre, como `jogo (2).cia`, e o botão já mostra qual é. **Pular** segue para o próximo e não conta como falha.
- **"Fazer o mesmo com os outros repetidos"** vale até o fim da leva, para quem manda muitos arquivos.
- **O nome é conferido de novo no fim do envio**: se outro programa ou o FTP criou o arquivo nesse meio tempo, ele não é substituído.
- **Uma pasta com o mesmo nome nunca é substituída.**

### Nomes e pastas
- **O servidor recusa, em vez de consertar**: nome ou pasta com `..` em qualquer lugar, barra no nome, outro dispositivo que não `sdmc:`, caractere que o FAT32 não aceita e UTF-8 inválido. Por isso `jogo..cia` também não passa.
- **A página troca o nome antes de enviar e mostra o novo na lista**, porque renomear um arquivo no celular é trabalhoso. O que o FAT32 não aceita vira `_`, e `..` vira `.`.
- **Espaços no começo e pontos ou espaços no fim** são tirados: o FAT32 já os ignora.

### Cancelar e cair
- **O botão B e o Cancelar da página param a fila toda daquela página**, e não só o arquivo atual. Senão os outros continuariam chegando logo depois de cancelar. O que falta fica na lista, com o botão "Tentar de novo". Envios de outros aparelhos seguem.
- **A página avisa o 3DS que foi de propósito** (`/cancelar`, só para o próprio envio). Assim o 3DS mostra "Cancelado na página", e não que a conexão caiu. Se o 3DS não responder em 1,5 segundo, ela corta assim mesmo.
- **Com o B, a página recebe o motivo.** Se a resposta se perder, ela pergunta em `/situacao`.
- **Se o Wi-Fi do 3DS cair no meio**, a tela de baixo mostra "Sem rede", o arquivo que não chegou e o motivo.
- **O pedaço é apagado em todos os casos**, menos se o console desligar ou travar no meio. Aí sobra `3ds-transfer.parte`, que o próximo envio para a pasta reaproveita.

### Testes no CI
- **Cada regra é testada no servidor de verdade**, com conexões locais e uma pasta temporária no lugar do microSD: rede de fora, cartão cheio (antes e no meio da gravação), arquivo repetido, nomes e pastas ruins, cancelamento e queda.
- **O teste só troca duas coisas**: quem é "da rede local" (no computador tudo é 127.x) e o espaço livre. O app usa as regras reais, que têm teste próprio.

### FTP
- **Servidor próprio, em `source/core/ftp.c`, e não o ftpd.** O ftpd é um programa inteiro em C++, com telas e rede próprias. Trazer só o miolo dele deixaria as regras de gravação em dois lugares. O nosso usa a mesma `recepcao.c` da página, roda na mesma thread e é testado no CI. Nada do ftpd foi copiado, então não há licença GPL a cumprir.
- **Desligado por padrão.** O X liga e desliga em qualquer tela, e a escolha fica em `config.ini` (`ftp=sim` ou `ftp=nao`). Desligar no meio de um envio cancela o envio.
- **Qualquer usuário e senha servem.** Quem está na mesma rede Wi-Fi pode ler, gravar e apagar no microSD enquanto o FTP estiver ligado. Por isso ele fica desligado até alguém pedir.
- **Porta 5000 fixa.** Se ela não abrir, a página continua no ar, a tela avisa e o app tenta de novo a cada 2 segundos.
- **Só modo passivo, nas portas 5001 a 5100**, uma depois da outra: o 3DS não escolhe porta livre sozinho. Só o aparelho que deu o comando pode abrir a conexão dos dados.
- **Arquivo repetido é recusado.** O FTP não tem como perguntar, e o servidor não sabe se o programa perguntou. No FileZilla, "Substituir" dá erro com o motivo; "Renomear" e "Pular" funcionam. Para trocar um arquivo, apague o antigo antes.
- **Renomear só trocando maiúsculas e minúsculas é recusado**: no FAT32 é o mesmo arquivo, e a libctru o apagaria.
- **O FTP não diz quando um envio foi cancelado**: o programa só fecha as conexões. No fim de cada arquivo, o servidor espera 50 ms para ver se a conexão de comandos também fechou. Se fechou, o arquivo é apagado.
- **Depois do botão B, o mesmo computador espera 10 segundos** para enviar de novo. Sem isso, o FileZilla recomeça sozinho na mesma hora.
- **Até 3 conexões ao mesmo tempo**, cada uma com o seu arquivo provisório (`3ds-transfer-1.parte` a `-3`). Esses nomes não podem ser enviados.
- **Espaço**: quase nenhum programa avisa o tamanho antes. Sem o aviso, o envio para quando chega no espaço que havia livre, e o pedaço é apagado.
- **Sem data nos arquivos do 3DS**: a libctru não informa a data junto com o tamanho, e perguntar à parte deixaria a lista mais lenta no Old.
- **Sem criptografia**: o FileZilla avisa disso na primeira conexão.
- **Conferido na sessão** com o FileZilla, o curl e o ftplib do Python, contra o mesmo servidor rodando no Linux.

### Conferência no Azahar (T4)
- **Conferido nos modos Old e New 3DS**: as telas novas, o X ligando e desligando o FTP, a escolha lembrada ao abrir de novo, envio e leitura por FTP, B no meio de um envio pela página e pelo FTP, e o aviso "Esta rede não é local" com um IP de fora.
- **Queda da rede no meio de um envio**: tirando o emulador da rede, o arquivo pela metade é apagado em 30 segundos, e o app volta a atender quando a rede volta. O emulador não avisa o app de que o Wi-Fi caiu; por isso a tela "Sem rede" no meio de um envio só sai no teste final.
- **Para repetir**: o Azahar descobre o próprio IP abrindo uma conexão com 8.8.8.8 na porta 53. Numa rede fechada, isso pede `ip route add local 8.8.8.8 dev lo src <ip>` e algo escutando na porta 53.

## T5: `.cia` e fechamento

### Ícone, banner e som
- **Um cartão microSD com uma seta entrando**, nas cores do app, com o nome 3ds-transfer. No ícone de 48x48 as letras são desenhadas ponto a ponto, porque uma fonte comum viraria borrão nesse tamanho.
- **Os arquivos prontos ficam em `gfx/`** (`icon.png`, `banner.png` e `banner.wav`), e o build só os lê. Quem desenha é o `tools/arte.py`, rodado na sessão quando a arte muda: a imagem do devkitPro não tem o Pillow nem a fonte.
- **Som do banner de 0,6 segundo**, com duas notas baixas geradas pelo mesmo script.

### Identidade do `.cia`
- **Unique ID `0xFF6A0`, title ID `000400000FF6A000`.** Conferido em 23/12/2026 na lista do Universal-DB (482 programas, 297 IDs): nenhum app usa de `0xFF600` a `0xFF6FF`. Os conhecidos ficam espalhados por `0xFF0xx`, `0xFF1xx`, `0xFF3xx`, `0xFF4BA` e `0xFF55C`, e o emulador do grupo usa de `0xFF3E0` a `0xFF3EF`.
- **O ID não muda mais.** Com outro ID, o app novo apareceria ao lado do antigo no HOME Menu, em vez de tomar o lugar dele.
- **Nome 3ds-transfer, autor rhos-3ds**, no `.cia` e no `.3dsx`. Código do produto `CTR-P-RHTR`.
- **Versão do `.cia` em `REMASTER`**, no Makefile. Aumente junto com a `VERSAO`.

### Permissões do `.cia`
- **`transfer/cia.rsf` pede só o que o app usa**: Wi-Fi, rede, microSD, tela, botões e o clock do New 3DS. Um `.cia` não herda as permissões do Homebrew Launcher, então um serviço novo no código precisa entrar nessa lista.
- **Modos de memória que não fecham o HOME Menu**: 64 MB no Old e 124 MB no New. O app usa poucos MB.
- **804 MHz, cache L2 e núcleo 2 liberados no New.** O Old ignora os três.
- **Logo livre do makerom** na abertura, e não o da Nintendo.

### Compilação
- **O Makefile gera os dois juntos** em `build/`, a partir do mesmo executável, e apaga a pasta antes. O `compilar.sh` copia para `saida/3ds/3ds-transfer/` e `saida/cias/`.
- **makerom e bannertool vêm do `tools/instalar-ferramentas.sh` do grupo**, que baixa da release com SHA-256 fixo, só na nuvem e no Actions.
- **O `testar-ci.sh` confere** que os arquivos antigos sumiram, que saiu só um de cada, que a página está dentro dos dois, e o title ID, o nome e o autor do `.cia`.

### Release
Arquivos do 3ds-transfer que a release deve levar, dentro do `RH-3DS-<versão>.zip`:

| Arquivo | Caminho no microSD | Para que serve |
|---|---|---|
| `3ds-transfer.3dsx` | `/3ds/3ds-transfer/3ds-transfer.3dsx` | abrir pelo Homebrew Launcher, sem instalar |
| `3ds-transfer.cia` | `/cias/3ds-transfer.cia` | instalar com o FBI e abrir pelo HOME Menu |

- **`/cias/` é a pasta do pacote**, com os `.cia` do grupo. Os que o dono envia pela página vão para `/cia/`, para não se misturar.
- **O app cria sozinho** o `log.txt`, o `config.ini` e o `destinos.ini`, em `/3ds/3ds-transfer/`. Nenhum deles vai no zip, senão uma atualização apagaria as escolhas do dono.
- **Na pré-release `rhos3ds-teste`, os dois também saem avulsos.** Na release final vai só o zip.
- **O artefato do Actions é o mesmo zip**, com os dois dentro. Com a cota da conta cheia, ele não é guardado, e o build avisa sem falhar.

### Conferência no Azahar (T5)
- **O `.cia` foi instalado e aberto no emulador**, como Old e como New 3DS: página lida de dentro dele, envio de 3 MB comparado byte a byte, FTP ligado e desligado pelo X, escolha lembrada ao abrir de novo, log e saída com START. No New, a rede usou o núcleo 2.
- **O que o emulador não mostra**: o ícone e o banner no HOME Menu, o som, a instalação pelo FBI, a volta ao HOME Menu e as permissões exigidas pelo sistema de verdade. Isso fica para o teste final.

## Fechamento da v0.1

Resumo para o fechamento, no canal projeto.

- **Versões**: a release do grupo é a v0.1. O 3ds-transfer tem número próprio, 0.5.0, um por etapa (T1 a T5), e é ele que aparece no log.
- **Pronto**: envio pela página com QR Code, fila, progresso, destinos editáveis, arquivo repetido, cancelamento, limite à rede local, FTP opcional, `.3dsx` e `.cia`.
- **O que a release deve levar**: a tabela "Release", acima.
- **Conferido só na nuvem**: testes do CI, Chromium, FileZilla e Azahar.
- **Só o teste final responde**: a velocidade real no Old e no New, o `.cia` no HOME Menu, a tampa fechada, o Wi-Fi caindo no meio do envio, o Safari e o Firefox.
- **Se a velocidade decepcionar**, o log diz quem segura. Tempo alto no microSD pede uma thread só para gravar; tempo baixo aponta para o Wi-Fi.
- **O FBI não vem no pacote.** O dono precisa tê-lo no console para instalar os `.cia` do grupo.
- **Depois da v0.1**: destinos para as pastas de jogos do emulador (`sdmc:/rhos-3ds/roms/<sistema>/`). Hoje dá para acrescentar à mão no `destinos.ini` ou usar "Outro".
