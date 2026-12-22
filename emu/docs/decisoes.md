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

O modelo decide também o núcleo padrão, o modo de memória (64 ou 124 MB) e o pulo de quadros padrão: automático no Old e desligado no New.
