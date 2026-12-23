# Decisões do emulador

Cada uma com data, escolha e motivo.

## Emu 1 (22/12/2026)

### Um executável por núcleo
**Escolha:** um executável por núcleo, com o mesmo programa em volta de todos, mais um app de menu. Não um app único.

| Critério | Um por núcleo | App único |
|---|---|---|
| Memória no Old (64 MB) | só o núcleo em uso: de 1,2 a 7,1 MB | os 7 núcleos somam 21,8 MB, e 29,6 MB com QuickNES e PicoDrive, sempre ocupados. Uma ROM de GBA chega a 32 MB |
| Tempo de abertura | o console lê só o programa e um núcleo | lê todos os núcleos a cada abertura |
| Conflito de símbolos | nenhum | 502 nomes globais repetidos entre os 7, sendo 25 da própria API libretro. Exigiria renomear símbolos a cada atualização |
| Licença | cada executável segue a do seu núcleo | juntaria GPLv2 com licenças que proíbem uso comercial, o que a GPL não permite |
| Falha num núcleo | só afeta aquele sistema | pode derrubar o app inteiro |
| Troca de sistema | o console fecha um programa e abre outro | imediata |
| Espaço no microSD | o programa se repete em cada executável | menor |

Os tamanhos são o teto medido em estudo.md. O que mais pesou foi a memória do Old e a licença. A troca mais lenta quase não aparece, porque cada jogo abre direto pelo seu ícone.

### Programa próprio, e não o RetroArch
O RetroArch com o Gambatte ocupa 10,9 MB de memória, e o núcleo é 1,35 MB disso. Um programa próprio é mais leve no Old, tem menu só em pt-BR e recebe as conquistas sem adaptar código alheio. O preço é escrever vídeo, som, controles e menu. O código fica em C, com libctru e citro3d.

O código do programa sai sob a licença MIT, que combina tanto com os núcleos GPL quanto com os não comerciais. Por isso nada do RetroArch (GPLv3) é copiado.

### Núcleos por modelo

| Sistema | Old 3DS | New 3DS |
|---|---|---|
| NES | QuickNES | FCEUmm |
| GB, GBC | Gambatte | Gambatte |
| Master System, Game Gear, Mega Drive | PicoDrive | Genesis Plus GX |
| PC Engine | Beetle PCE Fast | Beetle PCE Fast |
| Atari 2600 | Stella 2014 | Stella 2014 |
| SNES | Snes9x 2002 | Snes9x 2005 |
| GBA | mGBA | mGBA |

- **QuickNES e PicoDrive entram além do pedido** porque, no Old, FCEUmm e Genesis Plus GX têm relato de ~35 e ~15 quadros por segundo.
- **O dono pode trocar o núcleo** na configuração geral ou por jogo.
- **Snes9x 2002 no Old** porque tem rotinas em assembly ARM. No New, o 2005 é mais novo e tem folga.
- **GBA no Old** funciona, mas o caminho recomendado ali é o GBA nativo do 3ds-scan.
- **Fora:** gpSP, por depender de recompilador dinâmico, e Snes9x 2010, por ser mais pesado.

### Memória
Modo de 64 MB no Old e 124 MB no New, em todos os executáveis. Os modos maiores no Old fecham o HOME Menu, o que deixa a abertura lenta e complica o pulo de um app para outro.

### Title IDs
Unique IDs de `0xFF3E0` a `0xFF3EF` reservados para o emulador, dentro da faixa usada por homebrew. A tabela está em contrato-abertura.md. Cada `.cia` é cadastrado em `pack/cias-nossas.txt` quando existir.

### Ícones no HOME Menu
Só o app de menu aparece. Os executáveis dos núcleos saem sem a marca "visible" do ícone, para não encher o HOME Menu. Isso só dá para confirmar no console. Se não funcionar, eles ficam visíveis e vão para uma pasta.

### Licenças e distribuição
O pacote é gratuito, então os núcleos não comerciais podem ir nele. Como há núcleos GPL e outros que exigem o código das versões modificadas, o pacote leva um arquivo com os textos das licenças, o commit de cada núcleo e os nossos ajustes.

### Clock
**Escolha:** New 3DS a 804 MHz com cache L2, sempre ligados. Old 3DS a 268 MHz fixo.

- O modelo vem de `APT_CheckNew3DS`, uma vez, na abertura. Se a chamada falhar, vale Old. Old 2DS conta como Old, e New 2DS XL conta como New.
- No New: `osSetSpeedupEnable(true)` logo depois da detecção. Na libctru 2.7.0 essa chamada liga as duas coisas juntas (`PTMSYSM_ConfigureNew3DSCPU(3)`).
- No Old: `osSetSpeedupEnable` não é chamada.
- O `.rsf` de cada `.cia` também pede `CpuSpeed: 804MHz` e `EnableL2Cache: true`. O Old ignora esses campos.
- O modelo e o modo escolhido vão para o log na abertura.
- Motivo do clock sempre alto no New: comportamento previsível. O preço é gastar mais bateria em sistemas leves, como o Game Boy. Se incomodar, o ajuste por jogo resolve depois.

O modelo decide também o núcleo padrão e o pulo de quadros: automático no Old e desligado no New.

## Emu 2 (22/12/2026)

### Mudanças em relação ao Emu 1
O prompt do Emu 2 pediu caminhos e núcleo diferentes dos planejados. Vale o prompt:
- **Primeiro núcleo: FCEUmm**, e não Gambatte. O Gambatte passa para uma etapa seguinte.
- **Jogos em `sdmc:/rhos-3ds/roms/<sistema>/`**, e não em `sdmc:/roms/`.
- **Log em `sdmc:/rhos-3ds/emu/log.txt`**, e não em `log/emu.log`.
- **Lista de jogos dentro do executável do núcleo**, porque o app de menu ainda não existe. Por isso o ícone do `rh-emu-fceumm` fica **visível** no HOME Menu até o app de menu chegar.

### Núcleo
- **Submódulo no commit fixo**, em vez de cópia. O git já guarda origem e commit, e são dez núcleos previstos: copiados, inchariam o repositório. O `preparar.sh` baixa, então o checkout do workflow não muda.
- **Compilação fora do submódulo:** `nucleos/compilar.sh` exporta o commit para `emu/build/` e compila lá. O submódulo fica limpo, e a limpeza do `tools/compilar.sh` não estraga nada.
- **Sem alterar o código do FCEUmm.** Só opções de compilação: sem filtro NTSC, sem pacotes HD, sem as traduções do menu do RetroArch e imagem em RGB565. São as mesmas no 3DS e no Linux.
- **libretro-common junto na biblioteca.** Na versão estática, o núcleo espera achá-la no RetroArch. Sem ela, o app não liga.
- **Som a 32 kHz.** O DSP toca a 32,7 kHz. Mais que isso gasta processador à toa.
- **8 linhas cortadas em cima e embaixo** (256x224), que é o padrão do núcleo: são linhas que a TV escondia e onde muitos jogos mostram sujeira.

### Vídeo
- **citro3d para a imagem do jogo, citro2d para o texto e para desenhar o retângulo.** A citro2d é uma camada sobre a citro3d e vem na mesma imagem.
- **O núcleo desenha direto na memória que a GPU lê**, sem cópia. São dois buffers alternados, para não escrever num que a GPU ainda usa.
- **Escala inteira:** a maior que cabe. No NES é 1x, sem borrar.
- **Ritmo pela tela** (59,83 Hz). Jogo de 60 roda um quadro por atualização. Jogo PAL roda a 50, no tempo certo. Um quadro atrasado é compensado pelos seguintes, até 3; mais que isso é esquecido.

### Som
- **Fila de 3 quadros (50 ms)** no ndsp. A taxa varia até 0,5% para a fila nem esvaziar nem crescer, o que não se ouve.
- **Se o jogo não chega a 60, o som acompanha a velocidade dele** e fica mais grave, em vez de estalar. A primeira versão só olhava o tamanho da fila, e a simulação mostrou que ela esvaziava sem parar abaixo de 50 quadros por segundo. Agora a conta usa também a velocidade medida.
- **Sem `dspfirm.cdc`, sem som por enquanto**, com aviso na tela de baixo e no log. O caminho pelo CSND fica para o Emu 8.

### Saves
- **Na saída, no HOME Menu e na tampa**, e só se mudou. Gravação em `.tmp` com troca de nome. Se a energia faltar no meio da troca, o `.tmp` inteiro é usado na abertura seguinte.
- **Save que existe mas não abre impede o jogo de abrir.** Abrir com save vazio acabaria gravando por cima do progresso.

### Controles
A e X são o A do NES; B e Y são o B. Direções opostas ao mesmo tempo se anulam. **L + R + START** fecha o jogo.

### .cia
- **O mesmo `.cia` para Old e New.** O `.rsf` pede 804 MHz e cache L2, que o Old ignora.
- **Logo de abertura "Homebrew"**, que vem no makerom e é livre.
- **Só os serviços usados** no `.rsf`: tela, botões, microSD, DSP, configuração e clock.

### Testes e workflow
- **Conferência pelo texto da tela e pela imagem.** As ROMs de teste usam o código ASCII como número do bloco, então dá para ler "Passed" direto da memória de vídeo. É mais confiável que só o hash e explica a falha no log.
- **Quatro falhas conhecidas** no FCEUmm: `apu_test` 4, `instr_test-v5` completo (uma instrução não oficial), `ppu_vbl_nmi` 1 e `sprite_ram`. São limites do núcleo, não nossos.
- **Os testes rodam duas vezes:** no job `build`, para um núcleo quebrado não entrar no zip, e no job `emu`, que o prompt pediu. O custo é perto de um minuto.
- **O job `emu` vem depois do `build`**, porque o `publicar.sh` apaga todos os arquivos da pré-release. Se corressem juntos, os do emulador poderiam sumir.
- **Azahar na sessão**, como conferência manual. Foi ele que mostrou a imagem de cabeça para baixo na primeira versão. Ver testes.md.

## Emu 3 (23/12/2026)

### Mudanças em relação aos planos anteriores
Vale o prompt do Emu 3:
- **Os quatro núcleos entram juntos:** Gambatte, Genesis Plus GX, Beetle PCE Fast e Stella 2014. O QuickNES e o PicoDrive ficam para a etapa do desempenho, porque só servem para o Old ir mais rápido.
- **Genesis Plus GX também no Old**, só para Master System e Game Gear. Mega Drive fica para depois.
- **Atari 2600 em `roms/a26/`**, e o sistema se chama `a26`, e não `a2600`.

### Escolha do núcleo
- **O app de menu (`rh-emu`) escolhe.** Ele mostra os sistemas, com o número de jogos de cada um, depois os jogos, e abre o executável do núcleo. Continua valendo um executável por núcleo.
- **A pasta decide antes da extensão.** Um `.gb` em `roms/gbc/` conta como Game Boy Color, e um `.bin` em `roms/a26/`, como Atari. Fora das pastas, vale a extensão.
- **Uma tabela só**, em `app/comum/sistemas.c`: extensões, núcleo por modelo e proporção. O `nucleos.txt` sai dela no build, então não há como ficarem diferentes.
- **Só o menu aparece no HOME Menu.** Os executáveis dos núcleos saem sem a marca "visible", inclusive o do NES, que era visível no Emu 2.
- **Ao sair de um jogo aberto pelo menu, volta ao menu.** Aberto por um ícone, volta ao HOME Menu. O pedido diz quem abriu (`origem`).
- **A lista começa no último jogo aberto**, guardado em `ultimo.txt`.

### Imagem
| Sistema | Imagem | Pixel | Na tela de cima |
|---|---|---|---|
| NES | 256x224 | 1:1 | 256x224, sem escala, como no Emu 2 |
| Game Boy, Color | 160x144 | 1:1 | 267x240 |
| Game Gear | 160x144 | 6:5 | 320x240, a proporção 4:3 da tela original |
| Master System | 256x192 | 8:7 | 366x240 |
| PC Engine | 256x240 | 8:7 | 293x240. Em 320 ou 512 colunas, a largura é a mesma |
| Atari 2600 | 160x210 | 12:7 | 274x210 |

- **Imagem baixa cresce até 240 linhas; a partir de 200 linhas, fica 1:1 na vertical.** Ampliar 210 linhas para 240 borraria sem ganho visível.
- **Escala nítida em dois passos:** a GPU amplia um número inteiro de vezes, sem suavizar, e depois reduz suavizando. As bordas ficam limpas, sem pixels de tamanhos diferentes. Não gasta processador, só GPU.
- **Paletas:** Game Boy com o verde da tela original (`GB - DMG`). Game Boy Color com as cores corrigidas para a tela dele, na conta rápida. Quem decide entre os dois é o próprio jogo, e não a pasta: a pasta só muda onde fica o save. PC Engine em RGB. Os outros usam a do núcleo.

### Opções dos núcleos
- **Gambatte:** som reduzido pelo filtro `sinc` e sem cabo de conexão pela rede. O relógio do cartucho é salvo em `.rtc`.
- **Genesis Plus GX:** ROM de até 10 MB, em vez dos 32 MB que o núcleo reserva no 3DS e que não cabem no Old. Sem CD e sem procurar BIOS. Som FM só nos jogos que o usam. O save tem sempre 64 KB, porque o núcleo não diz o tamanho certo durante o jogo.
- **Beetle PCE Fast:** só HuCard, sem CD. Mostra as linhas 3 a 242.
- **Stella 2014:** START é o RESET do console, e SELECT é o SELECT. As chaves de dificuldade ficam para o menu do jogo.
- **X e Y repetem A e B** em todos, por enquanto.

### Testes
- **O executor lê o texto da tela do Game Boy** pela memória de vídeo, como no NES.
- **mooneye: só os testes que valem para o Game Boy comum.** Dos 94, 58 passam e 36 são falhas conhecidas do Gambatte: tempo exato da tela e do timer, e troca de banco em cartuchos MBC1 grandes e MBC2.
- **Sem suíte livre pronta para Game Gear, PC Engine e Atari 2600:** jogos livres, e o teste cobra que a imagem mude e não pare. A 240p Test Suite de PC Engine só tem o código no GitHub, e o binário fica num site que não dá para fixar por versão.
- **A de Master System roda em modo Mark III.** Ela desliga o cartucho para ler a BIOS, e o Genesis Plus GX sem BIOS não prevê isso.

### Velocidade
- **Estimativa por instruções contadas**, e não pelo FPS do servidor. Os núcleos são compilados para ARMv6 e contados no qemu, e os relatos do fórum dão quantos ciclos cada instrução gasta. O resultado é uma faixa, em desempenho.md.
- **O FPS e a contagem não reprovam o build.** No Actions, a máquina muda a cada vez e a contagem é lenta. Ficam como ferramenta de comparação.
- **Os sistemas lentos entram assim mesmo.** Funcionam no New e servem de base para medir o que melhora no Old.

## Emu 4 (23/12/2026)

### Mudanças em relação ao plano
Vale o prompt do Emu 4: SNES e Mega Drive entram agora, com o modelo detectado. **QuickNES e PicoDrive passam para o Emu 5**, porque só servem para o Old ir mais rápido. O PicoDrive continua sendo o caminho do Mega Drive no Old (desempenho.md).

### Núcleos
- **SNES: Snes9x 2002 no Old e Snes9x 2005 no New**, como decidido no Emu 1. A medição confirma: na mesma cena, o 2002 gasta 42% menos instruções que o 2005 num quadro desenhado. São dois `.cia`, e o menu abre o certo para o modelo.
- **Som do 2005 pelo caminho simples**, e não pelo exato (`USE_BLARGG_APU`), que pesa bem mais.
- **Mega Drive: o mesmo executável do Master System** (`rh-emu-gpgx`), nos dois modelos. Ele passou a se chamar "RH Emu: Mega Drive".
- **`.bin` fora das pastas conta como Mega Drive.** Em `roms/a26/` continua sendo Atari 2600.
- **Correções nos núcleos sem mexer nos submódulos:** `emu/nucleos/ajustes/<núcleo>.sed`, aplicado numa cópia. Se um trecho sumir numa versão nova, o build para, em vez de seguir sem a correção.
- **Mode 7 do Snes9x 2002:** o desenho em ARM tratava como 9 bits um deslocamento de 10, e a imagem saía fora do lugar. Voltou à conta da versão em C do mesmo núcleo.
- **Snes9x 2005 sem `HAVE_NO_LANGEXTRA`:** com essa opção, o original não compila (falta um `#endif`). O custo é ter as traduções das opções no executável.

### New 3DS: 804 MHz e cache L2
- Já valia para todos os sistemas. **Agora o programa confere:** mede uma conta fixa antes e depois de acelerar e grava no log "processador acelerado: X vezes". O esperado é 3,0.
- A libctru pede o clock de novo ao voltar do HOME Menu e da tampa, então ele não se perde.

### Aviso no Old
- **"Este jogo pode ficar lento neste modelo", com Continuar e Voltar**, só em SNES e Mega Drive.
- **"Continuar" vale para sempre naquele jogo.** "Voltar" também fica gravado, mas só deixa "Voltar" já marcado na próxima vez: se ele fechasse o jogo sem perguntar, não haveria como abri-lo de novo.
- **Pergunta antes de carregar o jogo**, tanto pelo menu quanto pelo ícone. Pelo menu, "Voltar" volta à lista de sistemas sem trocar de programa.

### Pulo de quadros
- **O jogo roda inteiro, com som, e só o desenho é pulado.** Os núcleos têm um pulo próprio, que decide pela fila de som. O nosso programa usa essa porta: diz ao núcleo que a fila está vazia quando quer pular. Assim a decisão é nossa e o código dos núcleos não muda.
- **Pula quando o quadro começa atrasado**, até 3 seguidos. No pior caso, um quadro em cada quatro aparece.
- **Ligado no Old, desligado no New.** O botão fica na tela de baixo durante o jogo, e a escolha é gravada por jogo. Para mudar em todos, `pular_quadros=sim` ou `nao` no `config.ini`.
- **Só em SNES e Mega Drive.** Os outros sistemas ficam para a etapa de desempenho.

### Imagem e som
| Sistema | Imagem | Pixel | Na tela de cima |
|---|---|---|---|
| SNES | 256x224 | 8:7 | 293x224. Em 512 colunas ou entrelaçado, o tamanho é o mesmo |
| Mega Drive | 320x224 | 1:1 | 320x224, ponto a ponto. Em 256 colunas, também 320 |

- **Mega Drive em ponto a ponto:** numa TV a imagem é uns 9% mais estreita, mas assim fica nítida.
- **Uma textura só**, reaproveitada em todos os quadros. Só as linhas usadas vão para a GPU.
- **SNES sem nenhuma cópia:** os dois Snes9x já desenham numa memória que a GPU lê. A imagem vai direto de lá.
- **Mega Drive com uma cópia simples**, sem conversão: o formato (RGB565) é o da textura.
- **Som do Mega Drive a 32.000 Hz**, e não a 44.100: o console toca a 32.728. A reamostragem passou do filtro longo para a linear. A do SNES já sai a 32.040, o próprio valor do console original. O ajuste final é feito pelo DSP do 3DS, sem gastar o processador.

### Testes
- **240p Test Suite pelo SourceForge**, que é a página oficial, em versão fixa e com SHA-256. O repositório no GitHub não tem release.
- **O Snes9x 2002 é testado na versão ARM**, com o qemu. A de PC usa outro código de desenho.

## Emu 5 (23/12/2026)

### Mudanças em relação ao plano
Vale o prompt do Emu 5: filtros de tela. **QuickNES e PicoDrive passam para o Emu 6**, e as etapas seguintes andam um número. Nas seções acima, "Emu 5" a "Emu 9" são os números antigos.

### Filtros
| Filtro | Tamanho | Como |
|---|---|---|
| Nítido | escala inteira | sem suavização. O Game Boy fica pequeno, 160x144: 2x não cabe nas 240 linhas |
| Suave | 240 linhas, na proporção da tela original | filtro linear da GPU |
| CRT | o mesmo do Suave | Suave, mais um shader que escurece uma linha sim, uma não: 25% na Fraca, 45% na Média, 70% na Forte |

- **Linhas do CRT pela tela, e não pelas linhas do jogo.** A tela tem 240 linhas e o jogo, 224: seriam precisas ao menos duas linhas da tela por linha do jogo. Tentar seguir o jogo faria faixas largas na imagem.
- **O shader desenha as linhas por cima da imagem**, numa segunda passada. A primeira versão fazia tudo numa passada só, com duas texturas, mas derrubava o Azahar no desenho por software. A causa não ficou clara, e nada é testado no console antes do fim: fica o caminho que funciona nos dois modos do emulador.
- **Pixel largo no Nítido:** usa o número inteiro mais perto da proporção. No Atari 2600 são 2 pontos por pixel, 17% mais largo que na TV. Nos outros, 1.
- **SNES e PC Engine em 512 colunas:** no Nítido, cada ponto é a média de dois pixels.
- **A proporção do NES e do Mega Drive agora é a da TV** (pixel de 8:7 e de 32:35). Antes era pixel quadrado, para ficar em 1:1. No Nítido, que é o padrão dos dois, nada muda.

### Padrão por sistema
- **Nítido em NES, SNES, Mega Drive e PC Engine:** em 1x a imagem já ocupa de 224 a 240 linhas, e a proporção muda pouco.
- **Suave em Game Boy, Game Boy Color, Game Gear, Master System e Atari 2600:** em 1x sobraria muita tela, ou a proporção mudaria demais.
- O SNES passa de 293x224 para 256x224. Game Boy e os outros do Suave ficam um pouco menos nítidos que no Emu 4, porque o filtro linear é o que o prompt pede.

### Proporção e borda
- **Esticada enche os 400x240** em qualquer filtro. No Nítido, isso não dá um número inteiro: a imagem é ampliada em número inteiro, sem suavizar, e depois reduzida, como no Emu 3. Só a emenda entre os pixels é suavizada.
- **Cor do jogo é a cor média da imagem inteira.** A cor só das beiradas seria preta em muitos jogos. Ela muda aos poucos, em perto de um segundo, para uma cena que pisca não fazer a tela inteira piscar.

### Escolha
- **Botões na tela de baixo**, durante o jogo: cada toque passa ao valor seguinte e grava no jogo. A intensidade do CRT faz parte do botão do filtro, para caberem os quatro botões e o aviso de falta de som. O menu do jogo completo continua previsto.
- **O padrão de um sistema pode ser trocado** no `config.ini`, com `filtro_snes=suave`, por exemplo. Ver microsd.md.

## Emu 6 (23/12/2026)

### Mudanças em relação ao plano
Vale o prompt do Emu 6: velocidade, saves e states. **QuickNES e PicoDrive passam para o Emu 7**, e as etapas seguintes andam um número. Nas seções acima, "Emu 6" em diante são os números antigos. O item de states e o de save automático, que eram da etapa do menu do jogo, já saem daqui.

### Atalhos padrão
Nenhum atalho padrão usa sozinho um botão do jogo.

| Ação | Old 3DS | Old 3DS, em SNES e Mega Drive | New 3DS |
|---|---|---|---|
| Avançar | R | só pela tela de baixo | ZR |
| Câmera lenta | só pela tela de baixo | só pela tela de baixo | ZL |
| Salvar state, carregar state, tela de states | só pela tela de baixo | só pela tela de baixo | só pela tela de baixo |
| Fechar o jogo | L + R + START | L + R + START | L + R + START |

- **Tudo tem botão na tela de baixo**, que nenhum jogo usa. O atalho é um extra.
- **SNES e Mega Drive usam todos os botões do Old.** Um atalho ali só poderia ser uma combinação, e o jogo veria o primeiro botão dela. Quem quiser escolhe uma na tela, como SELECT + R.
- **O L fica livre no Old**, sem virar câmera lenta: apertado sem querer, o jogo pareceria lento, e é justamente a lentidão que o teste final mede.
- **Troca na tela "Atalhos", por sistema**, e não por jogo: os botões livres mudam com o sistema. Vai para o `config.ini`. A tela avisa se o botão escolhido é do jogo.
- **O jogo não vê os botões de um atalho** enquanto ele está apertado, e cada um só volta depois de solto.
- **Um atalho com ZL, ZR ou C-stick é ignorado no Old**, que fica com o padrão: o mesmo microSD serve aos dois.
- **O `.rsf` ganhou o serviço `ir:rst`.** Sem ele, o ZL e o ZR não chegam ao programa.

### Avanço rápido
- **2x, 3x e Máximo, segurando ou alternando**, gravados por jogo. O padrão é 2x e segurar.
- **O jogo roda todos os quadros, e só parte aparece:** um em cada dois no 2x, um em cada três no 3x. No Máximo, um por atualização da tela, e no máximo um em cada quatro. O resultado do jogo é o mesmo.
- **Só SNES e Mega Drive deixam de desenhar no núcleo.** Nos outros, o quadro escondido é desenhado e não vai para a tela. O Genesis Plus GX descobre colisões ao desenhar, e muitos jogos de Master System dependem disso.
- **No Old, o avanço rende o que o processador der.** O log traz quanto foi de verdade, em cada velocidade.
- **Som abafado:** 30% do volume e só abaixo de 2 kHz. As amostras são juntadas na média, então o som fica agudo e curto, sem estalar. O filtro é do DSP, sem custo.

### Câmera lenta
- **75% e 50%**, com todos os quadros na tela. O som acompanha e fica mais grave.
- **Começa sempre desligada**, assim como o avanço. O avanço vale mais que ela.
- **O FPS médio do log só conta a velocidade normal.**

### Save states
- **4 espaços**, de 1 a 4, e não de 0 a 9 como no plano. O espaço atual, usado pelos atalhos, começa no state mais novo.
- **Salvar por cima pede um segundo toque** na tela. Pelo atalho, grava direto.
- **O arquivo guarda núcleo, versão, tamanho da ROM e um resumo do conteúdo.** Se algo não bate, o state não é carregado e a tela diz por quê. Um state de outra versão do núcleo poderia travar o jogo.
- **Sem os zeros do fim:** o do Genesis Plus GX cai de 1 MB para perto de 150 KB no Mega Drive.
- **Carregar um state traz junto o save do cartucho daquele momento**, e ele é gravado em até 60 segundos. É como nos outros emuladores: o cartucho faz parte da memória do jogo.
- **No SNES, o state do Old não abre no New**, porque o núcleo é outro. O save normal serve nos dois.
- **Game Gear e Mark III corrigidos** com uma linha em `nucleos/ajustes/gpgx.sed`: a tela voltava sem os desenhos.

### Save automático
- **A cada 60 segundos, só se mudou**, além da saída, do HOME Menu e da tampa.
- **Numa tarefa separada**, com uma cópia da memória: gravar no microSD leva tempo, e o jogo pararia a cada minuto. Na saída, no HOME Menu e na tampa, o programa espera a gravação acabar.

### Tela de baixo
- **Duas páginas.** A primeira tem os controles, Avançar, Câmera lenta, Save states e Mais. Em "Mais" ficam os filtros, a proporção, a borda, o pulo de quadros, as opções do avanço e os atalhos.

### Correção
- **Lixo na primeira linha dos `.ini` novos:** o primeiro ajuste gravado num jogo podia criar o arquivo com bytes soltos no começo. Não estragava nada, porque a linha era ignorada.
