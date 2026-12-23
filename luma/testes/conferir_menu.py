"""Confere o menu da Rosalina dentro do rosalina.elf compilado: árvore, funções originais, textos e memória.

Uso: conferir_menu.py <rosalina.elf> [--arvore]
"""
import struct
import sys

# Memória da Rosalina no Luma3DS v13.5 original, compilado com os mesmos pacotes: código, constantes e dados.
PAGINA = 0x1000
PAGINAS_ORIGINAL = 32 + 9 + 43

# Funções que o menu original oferecia. "Power off / reboot" virou Reboot e PowerOff.
ORIGINAIS = {
    "ferramentasMenu": """
        RosalinaMenu_TakeScreenshot RosalinaMenu_Cheats PluginLoader__MenuCallback RosalinaMenu_ProcessList
        RosalinaMenu_SaveSettings RosalinaMenu_ReturnToHomeMenu RosalinaMenu_ShowSystemInfo
        RosalinaMenu_ShowDebugInfo""",
    "screenFiltersMenu": """
        ScreenFiltersMenu_SetDefault ScreenFiltersMenu_SetAquarium ScreenFiltersMenu_SetOvercastSky
        ScreenFiltersMenu_SetDaylight ScreenFiltersMenu_SetFluorescent ScreenFiltersMenu_SetHalogen
        ScreenFiltersMenu_SetIncandescent ScreenFiltersMenu_SetWarmIncandescent ScreenFiltersMenu_SetCandle
        ScreenFiltersMenu_SetEmber ScreenFiltersMenu_SetTopScreenSrgbColorCurve
        ScreenFiltersMenu_SetTopScreenSrgbColorCurve ScreenFiltersMenu_AdvancedConfiguration""",
    "N3DSMenu": """
        N3DSMenu_EnableDisableL2Cache N3DSMenu_ChangeClockRate N3DSMenu_ToggleSs3d N3DSMenu_TestBarrierPositions
        N3DSMenu_Ss3dCalibration""",
    "debuggerMenu": """
        DebuggerMenu_EnableDebugger DebuggerMenu_DisableDebugger DebuggerMenu_DebugNextApplicationByForce""",
    "sysconfigMenu": """
        SysConfigMenu_AdjustVolume SysConfigMenu_ControlWifi SysConfigMenu_SetLedMasterBrightnessOverride
        SysConfigMenu_ToggleWireless SysConfigMenu_TogglePowerButton SysConfigMenu_ToggleCardIfPower
        SysConfigMenu_ChangeScreenBrightness""",
    "audioRoutingMenu": """
        SysConfigMenu_SetAudioRoutingAuto SysConfigMenu_SetAudioRoutingHeadphones
        SysConfigMenu_SetAudioRoutingSpeakers""",
    "miscellaneousMenu": """
        MiscellaneousMenu_SwitchBoot3dsxTargetTitle MiscellaneousMenu_ChangeMenuCombo
        MiscellaneousMenu_InputRedirection MiscellaneousMenu_UpdateTimeDateNtp
        MiscellaneousMenu_NullifyUserTimeOffset MiscellaneousMenu_DumpDspFirm
        MiscellaneousMenu_ToggleTemperatureUnit""",
    "sistemaMenu": "RosalinaMenu_Reboot RosalinaMenu_PowerOff RosalinaMenu_ShowAbout",
}
# Trocadas no lugar de um item do menu enquanto o console roda: basta existirem no programa.
EM_USO = """
    SysConfigMenu_DisableForcedWifiConnection ScreenFiltersMenu_SetBottomScreenSrgbColorCurve
    ScreenFiltersMenu_RestoreTopScreenColorCurve ScreenFiltersMenu_RestoreBottomScreenColorCurve""".split()
# Itens que o código acha pela posição: (menu, posição, função).
POSICOES = [
    ("ferramentasMenu", 3, "PluginLoader__MenuCallback"),
    ("N3DSMenu", 0, "N3DSMenu_EnableDisableL2Cache"),
    ("N3DSMenu", 2, "N3DSMenu_ToggleSs3d"),
    ("sysconfigMenu", 1, "SysConfigMenu_ControlWifi"),
    ("miscellaneousMenu", 0, "MiscellaneousMenu_SwitchBoot3dsxTargetTitle"),
    ("miscellaneousMenu", 2, "MiscellaneousMenu_InputRedirection"),
    ("miscellaneousMenu", 6, "MiscellaneousMenu_ToggleTemperatureUnit"),
    ("screenFiltersMenu", 10, "ScreenFiltersMenu_SetTopScreenSrgbColorCurve"),
    ("screenFiltersMenu", 11, "ScreenFiltersMenu_SetTopScreenSrgbColorCurve"),  # como no original, ver NOTAS.md
]
SECOES = ["Desempenho", "Jogo atual", "Rede", "Ferramentas", "Sistema"]
# Itens sem função: A não faz nada.
SO_TEXTO = [b"Clock fixo em 268 MHz neste modelo", b"Abra um jogo para ajustar"]
# Menus sem item fixo: um destes dois sempre aparece, porque uma condição é o contrário da outra.
OPOSTAS = {"jogoAtualMenu": {"JogoAtualMenu_TemJogo", "JogoAtualMenu_SemJogo"}}
# Cada ajuste por jogo, e a condição para aparecer. O clock nunca aparece no Old 3DS.
JOGO_ATUAL = [(None, "JogoAtualMenu_SemJogo"),
              ("JogoAtualMenu_AlternarCpu", "JogoAtualMenu_TemJogoNoNew3ds"),
              ("JogoAtualMenu_AlternarPlugin", "JogoAtualMenu_TemJogo"),
              ("JogoAtualMenu_AlternarIps", "JogoAtualMenu_TemJogo"),
              ("JogoAtualMenu_VoltarAoPadrao", "JogoAtualMenu_TemJogo")]
METODO, SUBMENU = 1, 2
# 48 letras cabem ao lado do cursor; o título divide a linha com o relógio.
MAX_ITEM, MAX_TITULO = 48, 30
LETRAS = set(range(0x20, 0x7F)) | set("áàâéêíóôúçãõ".encode("cp850"))


def confere(ok, mensagem):
    if not ok:
        sys.exit(f"FALHA: menu: {mensagem}")


class Elf:
    def __init__(self, caminho):
        d = self.dados = open(caminho, "rb").read()
        confere(d[:4] == b"\x7fELF", "não é um ELF")
        phoff, shoff = struct.unpack_from("<2I", d, 0x1C)
        phnum, shnum = struct.unpack_from("<H", d, 0x2C)[0], struct.unpack_from("<H", d, 0x30)[0]
        # tipo, posição no arquivo, endereço, -, tamanho no arquivo, tamanho na memória
        self.segmentos = [s for i in range(phnum)
                          if (s := struct.unpack_from("<6I", d, phoff + 32 * i))[0] == 1]
        secoes = [struct.unpack_from("<10I", d, shoff + 40 * i) for i in range(shnum)]
        tabela = next(s for s in secoes if s[1] == 2)
        nomes = secoes[tabela[6]][4]
        self.simbolos, self.funcoes = {}, {}
        for pos in range(tabela[4], tabela[4] + tabela[5], 16):
            nome, valor, _, info = struct.unpack_from("<3IB", d, pos)
            fim = d.index(b"\0", nomes + nome)
            texto = d[nomes + nome:fim].decode()
            if info & 15 in (1, 2):
                self.simbolos[texto] = valor
            if info & 15 == 2 and valor:
                self.funcoes[valor & ~1] = texto
        self.menus = {v: n for n, v in self.simbolos.items() if n.endswith("Menu") and v & ~1 not in self.funcoes}

    def posicao(self, endereco):
        for _, arquivo, inicio, _, tamanho, _ in self.segmentos:
            if inicio <= endereco < inicio + tamanho:
                return arquivo + endereco - inicio
        return None  # .bss: o texto só existe com o console ligado

    def palavras(self, endereco, n):
        return struct.unpack_from(f"<{n}I", self.dados, self.posicao(endereco))

    def texto(self, endereco):
        pos = self.posicao(endereco)
        return b"" if pos is None else self.dados[pos:self.dados.index(b"\0", pos)]

    def menu(self, endereco):
        """Título e itens (texto, tipo, alvo, condição ou 0) de um struct Menu."""
        itens, pos = [], endereco + 4
        while (item := self.palavras(pos, 4))[1] != 0:
            itens.append((self.texto(item[0]), item[1], item[2], item[3]))
            pos += 16
        return self.texto(self.palavras(endereco, 1)[0]), itens


def percorre(elf, endereco, nivel=0):
    """Lista (nível, menu, título, itens) de um menu e de todos os que ele abre."""
    confere(nivel < 5, "menus em círculo")
    titulo, itens = elf.menu(endereco)
    yield nivel, elf.menus[endereco], titulo, itens
    for _, tipo, alvo, _ in itens:
        if tipo == SUBMENU:
            yield from percorre(elf, alvo, nivel + 1)


elf = Elf(sys.argv[1])
arvore = list(percorre(elf, elf.simbolos["rosalinaMenu"]))

if "--arvore" in sys.argv:
    for nivel, nome, titulo, itens in arvore:
        print("  " * nivel + f"{titulo.decode('cp850')} ({nome})")
        for texto, tipo, alvo, condicao in itens:
            destino = elf.menus.get(alvo) if tipo == SUBMENU else elf.funcoes.get(alvo & ~1, "sem função")
            print("  " * nivel + f"  - {texto.decode('cp850') or '(texto na hora)'} -> {destino}"
                  + (" (com condição)" if condicao else ""))
    sys.exit()

menus = {nome: (titulo, itens) for _, nome, titulo, itens in arvore}
confere(len(menus) == len(arvore), "um submenu aparece em dois lugares")
confere([i[0].decode("cp850") for i in menus["rosalinaMenu"][1]] == SECOES, "seções do menu principal")

for nome, (titulo, itens) in menus.items():
    condicoes = {elf.funcoes.get(i[3] & ~1) for i in itens}
    confere(itens and (not all(i[3] for i in itens) or OPOSTAS.get(nome, {None}) <= condicoes),
            f"{nome}: precisa de um item sempre visível")
    for texto, limite in [(titulo, MAX_TITULO)] + [(i[0], MAX_ITEM) for i in itens]:
        confere(len(texto) <= limite, f"{nome}: texto longo demais: {texto.decode('cp850')}")
        confere(set(texto) <= LETRAS, f"{nome}: letra que a fonte não tem: {texto!r}")
    for texto, tipo, alvo, _ in itens:
        confere(tipo in (METODO, SUBMENU), f"{nome}: tipo de item {tipo}")
        confere(alvo or texto in SO_TEXTO, f"{nome}: item sem função: {texto!r}")

for nome, funcoes in ORIGINAIS.items():
    confere(nome in menus, f"{nome} sumiu do menu")
    achadas = [elf.funcoes.get(i[2] & ~1) for i in menus[nome][1] if i[1] == METODO]
    confere(achadas == funcoes.split(), f"{nome}: funções diferentes das originais: {achadas}")
confere(elf.funcoes.get(menus["rosalinaMenu"][1][SECOES.index("Rede")][2] & ~1) == "RedeMenu_Mostrar", "seção Rede")
confere([(elf.funcoes.get(i[2] & ~1), elf.funcoes.get(i[3] & ~1)) for i in menus["jogoAtualMenu"][1]] == JOGO_ATUAL,
        "itens da seção Jogo atual")
for nome in EM_USO:
    confere(nome in elf.simbolos, f"{nome} saiu do programa")
for nome, posicao, funcao in POSICOES:
    confere(elf.funcoes.get(menus[nome][1][posicao][2] & ~1) == funcao, f"{nome}: o item {posicao} não é {funcao}")

paginas = sum(-(-s[5] // PAGINA) for s in elf.segmentos)
if paginas > PAGINAS_ORIGINAL:  # só avisa: uma função nova ou uma libctru maior também podem passar daqui
    print(f"::warning::A Rosalina ocupa {paginas} páginas de memória, e a original, {PAGINAS_ORIGINAL}.")
funcoes = sum(len(f.split()) for f in ORIGINAIS.values())
print(f"menu: {len(SECOES)} seções e {funcoes} funções no lugar; "
      f"memória da Rosalina: {paginas * PAGINA // 1024} KB (original: {PAGINAS_ORIGINAL * PAGINA // 1024} KB)")
