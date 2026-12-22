#!/usr/bin/env python3
"""Barra firmware, chaves, arquivos do sistema, BIOS, jogos e .cia que não seja nosso.

Uso: checar.py repo                 confere os arquivos versionados
     checar.py pacote <zip|pasta>   confere o que vai para o microSD
"""
import fnmatch
import hashlib
import io
import os
import re
import subprocess
import sys
import zipfile

AQUI = os.path.dirname(os.path.abspath(__file__))

# Nomes proibidos em qualquer pasta (comparados em minúsculas).
NOMES = {
    "chave ou dado único do console": """
        *keys.txt boot9*.bin boot11*.bin aeskeydb*.bin slot0x*key*.bin seeddb.bin seedsave.bin
        movable.sed otp*.bin otp*.mem secureinfo_* localfriendcodeseed_* *titlekeys*.bin
        encslot*.bin sector0x96*.bin keys.bin *.keys prod.keys twl_consoleid*
        nand_cid* essential.exefs configsavegame.bin""",
    "firmware ou arquivo do sistema da Nintendo": """
        firmware.bin firmware*.bin firm.bin firm0*.bin firm1*.bin *_firm.bin native_firm*
        twl_firm* agb_firm* *nand*.bin *.nand cetk* ticket.db title.db certs.db import.db
        *.tik *.tmd homemenu* home_menu*""",
    "BIOS": """
        *bios*.bin *bios*.rom bios.* scph*.bin ps-*.bin *_boot.bin dmg_rom.bin
        syscard*.pce disksys.rom gexpress.pce *.bios""",
}
CAMINHOS = [
    "nintendo 3ds/*", "*/nintendo 3ds/*", "luma/sysmodules/*.cxi", "luma/sysmodules/*.app",
    "luma/titles/*/code.bin", "luma/titles/*/exheader.bin",
]
TEXTO_OK = set("c cpp h hpp s py sh md json yml yaml mk ini html css js svg".split())
EXT_JOGO = set("""3ds cci cxi cfa ncch nds srl gba agb gb gbc sgb nes fds unf unif sfc smc z64
    n64 v64 sms gg pce sgx cue iso chd cdi gdi pbp a26 a52 a78 lnx ngp ngc wsc nsp xci""".split())
# Extensões que também são de texto ou código: só contam se o arquivo for binário.
EXT_AMBIGUA = set("md gen smd sg 32x vb ws col app dsi fig swc".split())
EXT_FECHADA = set("7z rar gz tgz xz bz2 zst lz4 lzma tar".split())

LOGO_GBA = bytes.fromhex("24ffae51699aa221")
MAGICAS = [
    (0x100, b"NCSD", "jogo ou NAND de 3DS"),
    (0x100, b"NCCH", "título de 3DS"),
    (0xC0, LOGO_GBA, "jogo de DS"),
    (0x04, LOGO_GBA, "jogo de GBA"),
    (0x104, bytes.fromhex("ceed6666cc0d000b"), "jogo de Game Boy"),
    (0, b"NES\x1a", "jogo de NES"),
    (0, b"FDS\x1a", "jogo de Famicom Disk"),
    (0, bytes.fromhex("80371240"), "jogo de N64"),
    (0, bytes.fromhex("37804012"), "jogo de N64"),
    (0, bytes.fromhex("40123780"), "jogo de N64"),
    (0x100, b"SEGA", "jogo da Sega"),
    (0x7FF0, b"TMR SEGA", "jogo de Master System ou Game Gear"),
    (0x8001, b"CD001", "imagem de CD"),
    (0, b"\0" + b"\xff" * 10 + b"\0", "imagem de CD"),
    (0, b"MComprHD", "imagem de CD"),
]

# MD5 de BIOS conhecidas (libretro-database, dat/System.dat), para pegar cópias renomeadas.
MD5_BIOS = set("""
    df692a80a5b1bc90728bc3dfc76cd948 a392174eb3e572fed6447e956bde4b25
    e66fa1dc5820d254611fdcdba0662372 278a9397d192149e84e820ac621a8edd
    2efd74e3232ff260e371b99f84024f7f dbfce9db9deaa2567f6a84fde55f9680
    ca30b50f880eb660a320674ed365ef7a 32fbbd84168d3482956eb3c5051637f5
    559dae4ea78eb9d67702c56c1d791e81 87b665fce118f76251271c3732532777
    e45033d9b0fa6b0de071292bba7c9d13 a860e8c0b6d573d191e4ec7db1b1e4f6
    924e392ed05558ffdb115408c263dccf 6e3735ff4c7dc899ee98981385f6f3d0
    8dd7d5296a650fac7319bce665a6a53c 490f666e1afb15b7362b406ed1cea246
    32736f17079d0b2b7024407c39bd3050 1e68c231d0896b7eadcad1d7d8e76129
    d574d4f9c12f305074798f54c091a8b4 38179df8f4ac870017db21ebcbf53114
    0754f903b52e3b3342202bdafb13efa5""".split())


def ler_lista(nome):
    with open(os.path.join(AQUI, nome), encoding="utf-8") as f:
        linhas = (linha.split("#")[0].split(None, 2) for linha in f)
        return [campos for campos in linhas if campos]


def carregar_listas():
    cias, excecoes = {}, set()
    for campos in ler_lista("cias-nossas.txt"):
        if len(campos) != 2 or not re.fullmatch(r"[0-9a-fA-F]{16}", campos[1]):
            sys.exit(f"ERRO: linha inválida em cias-nossas.txt: {' '.join(campos)}")
        cias[campos[0]] = campos[1].lower()
    for campos in ler_lista("excecoes.txt"):
        if len(campos) != 3 or not re.fullmatch(r"[0-9a-fA-F]{64}", campos[0]):
            sys.exit(f"ERRO: linha inválida em excecoes.txt: {' '.join(campos)}")
        excecoes.add((campos[0].lower(), campos[1]))
    return cias, excecoes


def title_id_do_cia(dados):
    """Lê o title ID no TMD do .cia. Devolve None se o arquivo não for um .cia válido."""
    def alinhar(n):
        return (n + 63) & ~63

    if len(dados) < 0x20 or int.from_bytes(dados[:4], "little") != 0x2020:
        return None
    certs, ticket = (int.from_bytes(dados[p:p + 4], "little") for p in (0x08, 0x0C))
    tmd = alinhar(0x2020) + alinhar(certs) + alinhar(ticket)
    corpo = {0x10003: 0x240, 0x10004: 0x140, 0x10005: 0x80}.get(
        int.from_bytes(dados[tmd:tmd + 4], "big"))
    if corpo is None:
        return None
    tid = dados[tmd + corpo + 0x4C:tmd + corpo + 0x54]
    return tid.hex() if len(tid) == 8 else None


def casa(texto, padroes):
    return any(fnmatch.fnmatchcase(texto, p) for p in padroes)


def examinar(caminho, dados, no_pacote, cias, excecoes, nivel=0):
    """Devolve a lista de problemas de um arquivo."""
    baixo = caminho.lower().replace("\\", "/")
    nome = baixo.rsplit("/", 1)[-1]
    ext = nome.rsplit(".", 1)[-1] if "." in nome else ""
    binario = b"\0" in dados

    # Regras sem exceção. Texto e código passam pelo nome (ex.: um script chamado bios.py).
    if binario or ext not in TEXTO_OK:
        for motivo, padroes in NOMES.items():
            if casa(nome, padroes.split()):
                return [f"{motivo}: {caminho}"]
    if casa(baixo, CAMINHOS):
        return [f"conteúdo do sistema ou de jogo da Nintendo: {caminho}"]
    if hashlib.md5(dados).hexdigest() in MD5_BIOS:
        return [f"BIOS (pelo conteúdo): {caminho}"]
    if ext == "cia" or dados[:8] == bytes.fromhex("2020000000000000"):
        if not no_pacote:
            return [f".cia versionado no repositório: {caminho}"]
        esperado = cias.get(caminho.rsplit("/", 1)[-1])
        if ext != "cia" or esperado is None or title_id_do_cia(dados) != esperado:
            return [f".cia que não é nosso: {caminho} (title ID {title_id_do_cia(dados)})"]
        return []

    if (hashlib.sha256(dados).hexdigest(), caminho) in excecoes:
        return []
    if ext == "firm" or dados[:4] == b"FIRM":
        if no_pacote and caminho == "boot.firm" and dados[:4] == b"FIRM":
            return []
        return [f"firm não permitido: {caminho}"]
    if ext in EXT_JOGO or (ext in EXT_AMBIGUA and binario):
        return [f"jogo (extensão .{ext}): {caminho}"]
    for pos, magica, motivo in MAGICAS:
        if dados[pos:pos + len(magica)] == magica:
            return [f"{motivo} (pelo conteúdo): {caminho}"]
    if ext in EXT_FECHADA:
        return [f"arquivo compactado que não dá para conferir: {caminho}"]
    if dados[:4] == b"PK\x03\x04":
        if nivel >= 3:
            return [f"zip dentro de zip demais: {caminho}"]
        return [p for n, d in ler_zip(io.BytesIO(dados), caminho + "/")
                for p in examinar(n, d, no_pacote, cias, excecoes, nivel + 1)]
    return []


def ler_zip(origem, prefixo=""):
    with zipfile.ZipFile(origem) as z:
        for info in z.infolist():
            if not info.is_dir():
                yield prefixo + info.filename, z.read(info)


def ler_pasta(raiz):
    for base, _, arquivos in os.walk(raiz):
        for a in arquivos:
            inteiro = os.path.join(base, a)
            with open(inteiro, "rb") as f:
                yield os.path.relpath(inteiro, raiz).replace(os.sep, "/"), f.read()


def ler_repo():
    raiz = os.path.dirname(AQUI)
    nomes = subprocess.run(["git", "ls-files", "-z"], cwd=raiz, check=True,
                           stdout=subprocess.PIPE).stdout.decode().split("\0")
    for n in filter(None, nomes):
        inteiro = os.path.join(raiz, n)
        if os.path.isfile(inteiro) and not os.path.islink(inteiro):
            with open(inteiro, "rb") as f:
                yield n, f.read()


def main(args):
    if args == ["repo"]:
        fonte, no_pacote = ler_repo(), False
    elif len(args) == 2 and args[0] == "pacote" and os.path.exists(args[1]):
        fonte = ler_pasta(args[1]) if os.path.isdir(args[1]) else ler_zip(args[1])
        no_pacote = True
    else:
        sys.exit(__doc__)
    cias, excecoes = carregar_listas()
    total, problemas = 0, []
    for caminho, dados in fonte:
        total += 1
        problemas += examinar(caminho, dados, no_pacote, cias, excecoes)
    for p in problemas:
        print(f"PROIBIDO: {p}", file=sys.stderr)
    if problemas:
        sys.exit(1)
    print(f"Checagem de {args[-1]}: {total} arquivos, nada proibido.")


if __name__ == "__main__":
    main(sys.argv[1:])
