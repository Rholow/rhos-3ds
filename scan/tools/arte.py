#!/usr/bin/env python3
"""Desenha gfx/icon.png (48x48). Arte toda nossa.

Fica versionado: isto só é usado na sessão, quando a arte muda. O build não precisa do Pillow.
Uso: python3 scan/tools/arte.py
"""
import pathlib

from PIL import Image, ImageDraw

SAIDA = pathlib.Path(__file__).resolve().parent.parent / "gfx" / "icon.png"
# As cores do app (source/tela.c).
FUNDO, BRANCO, AZUL = (0x16, 0x1B, 0x26), (0xFF, 0xFF, 0xFF), (0x5A, 0xB4, 0xFF)
QUADROS = [(0x5B, 0xD6, 0x8A), (0xFF, 0xC8, 0x57), (0xFF, 0x6B, 0x6B), (0x2E, 0x38, 0x4D)]
E = 8  # desenha oito vezes maior e reduz, para as bordas saírem lisas

img = Image.new("RGB", (48 * E, 48 * E), FUNDO)
d = ImageDraw.Draw(img)


def caixa(x0, y0, x1, y1):
    return [x0 * E, y0 * E, x1 * E - 1, y1 * E - 1]


# Quatro ícones do HOME Menu e uma lupa por cima do que falta.
for i, cor in enumerate(QUADROS):
    x, y = 6 + i % 2 * 19, 6 + i // 2 * 19
    d.rounded_rectangle(caixa(x, y, x + 17, y + 17), 4 * E, fill=cor)
d.line([39 * E, 39 * E, 43.5 * E, 43.5 * E], fill=BRANCO, width=5 * E)
d.ellipse(caixa(23, 23, 42, 42), fill=BRANCO)
d.ellipse(caixa(26, 26, 39, 39), fill=AZUL)
img.resize((48, 48), Image.LANCZOS).save(SAIDA, optimize=True)
