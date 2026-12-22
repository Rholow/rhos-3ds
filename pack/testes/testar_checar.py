"""Testes da checagem. Nenhum arquivo real de console: só cabeçalhos falsos."""
import hashlib
import io
import os
import sys
import unittest
import zipfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.dont_write_bytecode = True
import checar  # noqa: E402

TID = "000400000ff3ff00"


def cia(tid=TID):
    def bloco(d):
        return d + bytes(-len(d) % 64)
    cab = (0x2020).to_bytes(4, "little") + bytes(4) + (0x40).to_bytes(4, "little") \
        + (0x350).to_bytes(4, "little") + (0xB34).to_bytes(4, "little")
    tmd = (0x10004).to_bytes(4, "big") + bytes(0x13C) + bytes(0x4C) + bytes.fromhex(tid)
    return bloco(cab.ljust(0x2020, b"\0")) + bytes(0x40) + bloco(bytes(0x350)) + bloco(tmd)


def zipar(nome, dados):
    b = io.BytesIO()
    with zipfile.ZipFile(b, "w") as z:
        z.writestr(nome, dados)
    return b.getvalue()


def ver(caminho, dados=b"\0\1", pacote=True, cias=None, exc=()):
    return checar.examinar(caminho, dados, pacote, cias or {}, set(exc))


class Checagem(unittest.TestCase):
    def test_permitidos(self):
        for c, d in [("LEIA-ME.txt", b"oi"), ("3ds/app/app.3dsx", b"3DSX\0\0"),
                     ("boot.firm", b"FIRM\0"), ("luma/config.ini", b"a=1"),
                     ("CLAUDE.md", b"# texto"), ("src/bios.py", b"x = 1"),
                     ("src/homemenu.c", b"int x;"), ("3ds/a.zip", zipar("a.txt", b"oi"))]:
            self.assertEqual(ver(c, d), [], c)

    def test_nomes_proibidos(self):
        for c in ["boot9.bin", "luma/boot9_prot.bin", "gm9/aeskeydb.bin", "aes_keys.txt",
                  "SeedDB.bin", "movable.sed", "otp.bin", "firm0.bin", "firmware.bin",
                  "sysnand.bin", "a.tmd", "a.tik", "bios7.bin", "gba_bios.bin", "scph5501.bin",
                  "bios_CD_U.bin", "disksys.rom", "syscard3.pce", "HomeMenu.app",
                  "Nintendo 3DS/x/y", "luma/titles/0004/code.bin", "luma/sysmodules/x.cxi"]:
            self.assertTrue(ver(c), c)

    def test_jogos(self):
        for c in ["a.3ds", "a.CIA", "a.nds", "a.gba", "a.gb", "a.gbc", "a.nes", "a.sfc",
                  "a.smc", "a.md", "a.gen", "a.sms", "a.gg", "a.pce", "a.iso", "a.cue",
                  "a.chd", "a.z64", "a.7z", "b.rar"]:
            self.assertTrue(ver("roms/" + c), c)

    def test_conteudo_renomeado(self):
        for pos, magica, motivo in checar.MAGICAS:
            self.assertTrue(ver("x.dat", bytes(pos) + magica), motivo)
        self.assertTrue(ver("x.dat", b"FIRM\0"))
        self.assertTrue(ver("x.dat", cia()))
        self.assertTrue(ver("x.zip", zipar("y.zip", zipar("jogo.nes", b"x"))))
        falso = b"bios falsa\0"
        checar.MD5_BIOS.add(hashlib.md5(falso).hexdigest())
        self.assertTrue(ver("x.dat", falso))

    def test_firm_so_na_raiz_do_pacote(self):
        self.assertTrue(ver("luma/payloads/x.firm", b"FIRM\0"))
        self.assertTrue(ver("boot.firm", b"FIRM\0", pacote=False))
        self.assertTrue(ver("boot.firm", b"outra coisa\0"))

    def test_cia(self):
        nossas = {"rh.cia": TID}
        self.assertEqual(ver("cias/rh.cia", cia(), cias=nossas), [])
        self.assertTrue(ver("cias/rh.cia", cia("0004000000030800"), cias=nossas))
        self.assertTrue(ver("cias/outro.cia", cia(), cias=nossas))
        self.assertTrue(ver("cias/rh.cia", b"lixo\0", cias=nossas))
        self.assertTrue(ver("cias/rh.cia", cia(), pacote=False, cias=nossas))

    def test_excecoes(self):
        d = b"homebrew\0"
        def e(caminho):
            return [(hashlib.sha256(d).hexdigest(), caminho)]
        self.assertEqual(ver("a/x.nds", d, exc=e("a/x.nds")), [])
        self.assertTrue(ver("b/x.nds", d, exc=e("a/x.nds")))
        self.assertTrue(ver("bios7.bin", d, exc=e("bios7.bin")))
        self.assertTrue(ver("x.cia", d, exc=e("x.cia")))


unittest.main(verbosity=0)
