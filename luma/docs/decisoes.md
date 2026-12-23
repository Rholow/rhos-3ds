# Decisões do RH Luma

## Luma 1: base
- **Luma3DS v13.5**: a release estável mais recente em 22/12/2026. O branch principal deles já tem commits depois dela, que ficaram de fora.
- **firmtool instalado pelo `preparar.sh`**: é a única ferramenta que falta na imagem `devkitpro/devkitarm` (o makerom a base já instala). Versão v1.4, com o pycryptodome 3.23.0, que ele exige. Os dois com SHA-256 fixo, sem apt nem pip.
- **`compilar.sh` em vez do Makefile direto**: o Makefile original lê a versão das tags do git, e aqui elas são do rhos-3ds. O script passa versão e commit na linha de comando, sem mudar o código deles.
- **Conferido com o oficial**: o nosso `boot.firm` tem o mesmo tamanho do que está na release v13.5 (307.712 bytes). As seções do arm9, do arm11 e da extensão do kernel, e os módulos `loader`, `sm` e `pm`, são idênticos byte a byte. `pxi` e `rosalina` têm o mesmo tamanho descompactados e mudam só na ordem em que as funções foram ligadas.
- **Arquivos que o zip oficial traz e nós ainda não**: `boot.3dsx` (Homebrew Launcher, do 3ds-hbmenu) e `config/ssl/cacert.pem` (certificados que homebrews usam na internet). Este prompt pede só o `boot.firm`; os dois ficam para o fechamento do pacote.
- **Sem um segundo passo de compilação no build.yml**: o passo "Compilar as pastas que têm código", do Prompt 0, já compila `luma/` na imagem `devkitpro/devkitarm`. O passo novo só anexa o `boot.firm` avulso à pré-release `rhos3ds-teste`, com o `tools/anexar.sh`. A release final leva só o zip.
- **`boot.firm` avulso sempre do mesmo commit do zip**: o `tools/anexar.sh` só anexa se a tag da pré-release estiver no commit do build. Um build ultrapassado na fila não troca o arquivo pelo antigo.

## Luma 2: identidade
- **A versão 0.1 é só a que aparece na tela.** A do Luma3DS (13.5) continua no `compilar.sh` e vai para dentro do sistema como antes. O arm9 apaga as opções guardadas no MCU se achar ali uma versão menor que 10.3, e os homebrews consultam esse número para saber o que o Luma sabe fazer. Com 0.1 ali, as duas coisas quebrariam.
- **O que mudou de nome:** rodapé da Rosalina, título e descrições da tela de configuração do boot, e título do chainloader, que abre a partir dela. O menu continua "Rosalina menu", que é o nome da ferramenta.
- **O que ficou como Luma3DS:** avisos de erro, o comentário do topo do `config.ini` e a resposta ao depurador GDB. Falam do código de origem e podem ser lidos por outros programas.
- **Letra ã nas duas fontes**, na posição 0xC6, a mesma da página de código CP850. Era um traço de moldura que nenhum texto usa.
- **"Sobre o RH Luma" ocupa o lugar do item "Credits"** e traz os créditos do Luma3DS com o texto original, sem tradução. Assim não há duas telas parecidas.
- **O modelo vem do MCU** (registrador 0x7F, byte 9), que a Rosalina já lia. O valor só é aceito se combinar com o Old/New informado pelo kernel. Consoles com o firmware do MCU 1.x não têm esse byte: neles aparece só "família Old 3DS" ou "família New 3DS".
- **A splash não precisou de mudança no código que a lê.** O Luma3DS já mostra `/luma/splash.bin` (cima) e `/luma/splashbottom.bin` (baixo). A arte fica em `assets/` como PNG, e o `compilar.sh` converte a cada build.
- **Splash ligada por padrão, depois dos payloads.** No original ela nasce desligada, então o arquivo no cartão não apareceria. O padrão só vale quando o `config.ini` é criado: quem já tem um do Luma3DS 13.5 continua com a escolha dele e liga a splash na tela de configuração.
- **3 segundos**, a duração original. Muda em `splash_duration_ms`, no `config.ini`.
- **Quando ela não aparece:** ao reiniciar pelo sistema (só aparece ao ligar) e ao ligar pela memória interna, onde o pacote não grava nada.
- **Sem a versão na arte**, para o 0.1 continuar num lugar só. A letra é a Inter, de licença livre (OFL), usada só para desenhar.
- **Só os textos novos estão em português:** o título da configuração, o item e a tela "Sobre" e a splash. Os do Luma3DS continuam em inglês, com o nome trocado onde aparecia, porque o prompt não pede a tradução. Por isso as duas telas misturam os idiomas.

## Luma 3: menu da Rosalina
A árvore nova e o lugar de cada função estão em [menu-rh.md](menu-rh.md).
- **As listas do menu estão em português; as telas que as funções abrem continuam em inglês.** O prompt pede o menu em pt-BR. Traduzir também as telas mexeria no código de cada função, com risco de quebrar o que funciona, e aumentaria a memória. As de Reiniciar e Desligar são novas e já estão em português.
- **Submenus no mesmo lugar e na mesma ordem**, dentro de Ferramentas. O código acha vários itens pela posição.
- **"Power off / reboot" virou dois itens**, cada um com confirmação por A. As chamadas ao sistema são as mesmas.
- **"Voltar ao HOME Menu" e "Informações do sistema" ficam em Ferramentas.** O prompt põe em Sistema só reiniciar, desligar e Sobre, e manda as opções originais para Ferramentas.
- **O menu principal se chama "Menu da Rosalina"**: continua com o nome da ferramenta.
- **õ nas duas fontes**, em 0xE4, no lugar de um Σ que nenhum texto usava.
- **Seção lembrada = cursor nela.** Ao abrir o menu, o cursor já está na última seção em que se entrou, e um A abre. O menu não abre direto dentro da seção: assim B no menu principal continua fechando, e as outras seções ficam à vista.
- **A lembrança fica só na memória da Rosalina**, sem gravar nada no cartão. Some ao desligar e ao reiniciar.
- **Navegação testada na sessão, fora do console:** o `menuShow` e os menus reais, com botões simulados, em 496 roteiros. Todas as funções visíveis no Old 3DS (43) e no New 3DS (48) abrem pelos botões, e B sempre volta.
- **`Menu` do tamanho dos itens que tem**, em vez de 25 fixos. O menu novo ocupa 4 KB a menos que o original, em vez de mais.
- **Passar da memória original só avisa, não derruba o build.** As próximas funções vão precisar de espaço, e uma libctru nova também muda o tamanho.

## Luma 4: desempenho
- **Detecção Old/New numa função só**, `rhIsN3DS()`, em `include/rh_modelo.h`. O arm9 lê o hardware uma vez, e as outras partes recebem esse resultado. Antes eram cinco testes diferentes.
- **Config própria em `/luma/rh/config.ini`**, lida pelo arm9 em todo boot, antes de o sistema carregar: é lá que a escolha do clock precisa estar pronta. Falta do arquivo, versão diferente, linha sem sentido ou valor inválido voltam tudo ao padrão e recriam o arquivo. Se só faltar uma opção, vale o padrão dela, e as outras escolhas ficam. O arquivo não vai no pacote, então atualizar o pacote não apaga as escolhas.
- **O `config.ini` do Luma3DS continua no mesmo formato (3.16)**, só com um comentário a mais. Mudar o formato zeraria as opções do usuário.
- **804 MHz + L2 pela opção `app_launch_new_3ds_cpu`**, que o Luma3DS já tem. O valor da nossa config entra no lugar do que estiver no `config.ini`, senão quem já tem um Luma3DS instalado ficaria com a opção desligada. Mudar "New 3DS CPU" na tela de configuração do boot grava nos dois arquivos.
- **A troca do clock vale ao reiniciar**, e o menu avisa. O Luma3DS aplica essa opção num patch feito uma vez por boot. Para mudar na hora, sem gravar, existe Ferramentas > Menu do New 3DS.
- **O clock sobe ao abrir um aplicativo.** É assim que a opção funciona: no HOME Menu, logo depois de ligar, o "Clock atual" pode mostrar 268 MHz. Jogos feitos para o New 3DS continuam pedindo o próprio clock.
- **Risco conhecido:** o próprio Luma3DS avisa que clock + L2 pode revelar defeitos em alguns jogos. Se um jogo travar no New 3DS, a volta ao padrão de fábrica está na seção.
- **No Old 3DS nada mexe no clock.** O valor fica guardado no arquivo, mas o arm9 e o loader só o usam no New 3DS.
- **A escolha é gravada antes de valer.** Se o cartão falhar, aparece um aviso e nada muda.
- **Chaves na seção: depurador, InputRedirection e carregador de plugins.** Todos desligados por padrão. Chave ligada = liga na hora e em todo boot, quando o Wi-Fi conectar. Os itens antigos, em Ferramentas, continuam valendo só até desligar.
- **Serviços do NOTAS.md que ficaram sem chave, e por quê:**
  - Menu, fila de tarefas, tela de erro, porta dos plugins e avisos do sistema: sem eles o menu não abre, ou o console trava ao abrir um aplicativo ou ao desligar.
  - Trapaças: não gastam nada enquanto o usuário não carrega uma. Uma chave desligada só faria a tela de trapaças parecer quebrada.
  - Hora pela internet (NTP): não fica rodando. Roda uma vez, quando pedida no menu.
- **A chave dos plugins é a mesma opção de Ferramentas** e continua no `config.ini` do Luma3DS (`plugin_loader_enabled`), porque homebrews também mudam esse valor. Duas cópias poderiam discordar.
- **O serviço liga uma vez por boot.** Se a rede cair depois, a chave mostra "Ligado, mas parado agora", e o RH Luma não fica tentando de novo com um jogo aberto.
- **Correção no InputRedirection:** no original, se a rede caía, os patches dos botões ficavam aplicados, e ligar de novo os tirava. Agora eles são desfeitos antes.
- **Testado na sessão, fora do console:** a leitura da config com o arquivo cortado em cada ponto possível, e a seção com o sistema simulado (Old e New, Wi-Fi que cai, cartão que não grava).

## Luma 5: ajustes por jogo
O formato do arquivo e o caminho de cada ajuste estão em [por-jogo.md](por-jogo.md).
- **As mudanças valem quando o jogo é aberto de novo**, e a seção avisa. Plugin e patch só entram na abertura, e uma regra só para tudo é mais fácil de entender. Para mudar o clock na hora, sem gravar, existe Ferramentas > Menu do New 3DS.
- **Cada opção tem "Padrão", além das escolhas.** Assim dá para mudar só o patch de um jogo e deixar o resto seguindo a opção geral. "Padrão" mostra ao lado o valor geral de agora.
- **O clock por jogo fica na extensão do kernel**, e não no patch do NS que o Luma 4 usa. Aquele patch só soma clock ao que o jogo pede e não consegue desligar o clock alto para um jogo só. Ele continua igual, para o padrão.
- **"de fábrica" num jogo é o que o próprio jogo pede.** Um jogo feito para o New 3DS continua em 804 MHz.
- **"Patch .ips" mexe só no `code.ips`.** Os outros arquivos de `luma/titles/<title ID>/` seguem "Enable game patching". Ligado num jogo, o patch vale mesmo com essa opção geral desligada, que é como ela nasce.
- **O patch do dono fica por conta dele.** Um `code.ips` que não encaixa derruba o jogo ao abrir, como no Luma3DS original. Nesse caso o menu não ajuda, porque o jogo não fica aberto: apague o arquivo dele em `luma/rh/jogos/`, ou o próprio `code.ips`, no computador.
- **Jogo é title ID `00040000` ou `00040002`.** Aplicativos do sistema, como as Configurações, ficam de fora, para um ajuste não atrapalhar o próprio console. Homebrew `.3dsx` também: ele roda com o title ID de outro aplicativo.
- **A linha `versao` fica no fim do arquivo.** Arquivo cortado por falta de bateria perde essa linha e é tratado como corrompido, em vez de valer pela metade.
- **Só o loader renomeia para `.bak`**, ao abrir o jogo. Um cartão que não deu para ler não conta como arquivo corrompido.
- **Nome do jogo lido na hora do próprio título**, em português ou em inglês. O ícone inteiro (14 KB) fica na memória só durante a leitura.
- **Correção na seção Desempenho:** no Old 3DS, o cursor começava no item do clock, que ali fica escondido. A tela aparecia sem cursor, e um A mudava a escolha do New 3DS sem mostrar. Agora o cursor começa no primeiro item visível de qualquer seção.
- **Testado na sessão, fora do console:** o menu, o loader e a parte do clock da extensão, com o código real e o sistema simulado (Old e New): salvar, reabrir, outro jogo, voltar ao padrão, arquivos estragados, cartão que falha e o NS pedindo o clock antes ou depois do loader. O carregamento de verdade do plugin e do patch só o console mostra.

## Luma 6: rede
- **O sinal vai de 0 a 3**, com três barras e o número. É tudo o que o sistema informa de forma documentada, e é o mesmo valor das barras do HOME Menu. A resposta do comando `GetCurrentAPInfo` tem campos sem descrição no 3dbrew que talvez sejam o sinal em dBm. Não usei: um número errado na tela é pior que um número simples.
- **"Wi-Fi desligado" sai antes de qualquer serviço de rede.** A tela olha o estado que o HOME Menu mostra e o registrador do rádio, o mesmo de "Ligar ou desligar a rede sem fio". Desligado, não pergunta mais nada, e assim não tem onde travar.
- **O IP vem de uma sessão de rede só para consulta.** Ligar a rede da Rosalina inteira, como o depurador faz, prenderia o estado do Wi-Fi e impediria o console de dormir só para mostrar um número. Se faltar memória, a linha diz "não foi possível ler", e o resto da tela continua.
- **Rede é uma tela, não uma lista.** Não há nada para escolher nela. O menu lembra a seção do mesmo jeito.
- **Uma leitura por segundo, contada no relógio.** Apertar botões não adianta a próxima. Sair com B, fechar a tampa ou desligar encerra a leitura e fecha a sessão.
- **Nome da rede na fonte do menu:** acentos do português aparecem. Emoji, japonês e outras letras viram `?`.
- **"Em jogo local, sem internet"** aparece quando o rádio está em uso entre consoles. É um dos estados que o HOME Menu também mostra.
- **A Rosalina passou a 340 KB**, 4 KB a mais que a original. O código novo tem menos de 3 KB, mas passou do fim de uma página de memória. O build avisa e não falha, como decidido no Luma 3.
- **Testado na sessão, fora do console:** a tela com o sistema simulado (ligado, desligado, desligando com a tela aberta, sem conexão, jogo local, cada leitura falhando, tampa fechada e nomes estranhos), a cada build. O valor real do sinal, do IP e do nome só o console mostra.
