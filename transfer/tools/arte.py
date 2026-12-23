#!/usr/bin/env python3
"""Desenha gfx/icon.png (48x48), gfx/banner.png (256x128) e gfx/banner.wav. Arte toda nossa.

Os três ficam versionados: isto só é usado na sessão, quando a arte muda. O build não precisa do Pillow.
Uso: python3 transfer/tools/arte.py   (Pillow e a fonte Inter instalados)
"""
import math
import pathlib
import struct
import wave

from PIL import Image, ImageDraw, ImageFont

GFX = pathlib.Path(__file__).resolve().parent.parent / "gfx"
FONTE = "/usr/share/fonts/opentype/inter/Inter-%s.otf"
# As cores do app (source/tela.c).
FUNDO, TEXTO, APAGADO = (0x16, 0x1B, 0x26), (0xFF, 0xFF, 0xFF), (0xA6, 0xB0, 0xC3)
AZUL = (0x5A, 0xB4, 0xFF)
E = 8  # desenha oito vezes maior e reduz, para as bordas saírem lisas

# Letras de 7 pixels de altura: nesse tamanho uma fonte comum vira borrão.
LETRAS = {
    "3": "##. ..# ..# .#. ..# ..# ##.", "d": "..# ..# .## #.# #.# #.# .##", "s": "... ... .## #.. .#. ..# ##.",
    "-": ".. .. .. .. ## .. ..", "t": ".#. .#. ### .#. .#. .#. .##", "r": ".. .. ## #. #. #. #.",
    "a": "... ... .## #.# #.# #.# .##", "n": "... ... ##. #.# #.# #.# #.#", "f": ".# #. ## #. #. #. #.",
    "e": "... ... .#. #.# ### #.. .##",
}


def simbolo(d, cx, topo, lado):
    """Um microSD com uma seta entrando. `lado` é a altura do cartão."""
    def p(x, y):
        return (cx + x * lado) * E, (topo + y * lado) * E

    corpo = [p(-0.40, 0.08), p(-0.32, 0), p(0.14, 0), p(0.40, 0.26), p(0.40, 0.92), p(0.32, 1), p(-0.32, 1),
             p(-0.40, 0.92)]
    d.polygon(corpo, fill=AZUL)
    d.rectangle([p(-0.09, 0.20), p(0.09, 0.58)], fill=FUNDO)
    d.polygon([p(-0.25, 0.54), p(0.25, 0.54), p(0, 0.82)], fill=FUNDO)


def tela(larg, alt):
    img = Image.new("RGB", (larg * E, alt * E), FUNDO)
    return img, ImageDraw.Draw(img)


def letreiro(img, frase, y, cor):
    larg = sum(len(LETRAS[c].split()[0]) + 1 for c in frase) - 1
    x = (img.width - larg) // 2
    for c in frase:
        linhas = LETRAS[c].split()
        for j, linha in enumerate(linhas):
            for i, ponto in enumerate(linha):
                if ponto == "#":
                    img.putpixel((x + i, y + j), cor)
        x += len(linhas[0]) + 1


def icone():
    img, d = tela(48, 48)
    simbolo(d, 24, 5, 27)
    img = img.resize((48, 48), Image.Resampling.BOX)
    letreiro(img, "3ds-transfer", 37, TEXTO)
    img.save(GFX / "icon.png", optimize=True)


def banner():
    img, d = tela(256, 128)
    simbolo(d, 128, 14, 54)
    d.text((128 * E, 88 * E), "3ds-transfer", font=ImageFont.truetype(FONTE % "Bold", 30 * E), fill=TEXTO, anchor="mm")
    d.text((128 * E, 112 * E), "rhos-3ds", font=ImageFont.truetype(FONTE % "Medium", 13 * E), fill=APAGADO,
           anchor="mm")
    img.resize((256, 128), Image.Resampling.BOX).save(GFX / "banner.png", optimize=True)


def som():
    """Duas notas baixas e curtas, 0,6 segundo no total."""
    taxa, dados = 32000, bytearray()
    for i in range(int(taxa * 0.6)):
        t, v = i / taxa, 0.0
        for inicio, nota in ((0.0, 587.33), (0.14, 880.0)):
            if t >= inicio:
                u = t - inicio
                v += min(1, u / 0.008) * math.exp(-9 * u) * math.sin(2 * math.pi * nota * u)
        v *= 0.22 * min(1, (0.6 - t) / 0.05)
        dados += struct.pack("<2h", *[int(32767 * v)] * 2)
    with wave.open(str(GFX / "banner.wav"), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(taxa)
        w.writeframes(bytes(dados))


icone()
banner()
som()
