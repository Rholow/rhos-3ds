#!/usr/bin/env python3
"""Desenha o ícone (48x48), o banner (256x128) e o som do banner. Arte provisória e toda nossa.

Uso: gerar.py <pasta> <sigla>      (ex.: gerar.py build/fceumm/app NES)
Só usa a biblioteca padrão, porque a imagem do devkitPro não traz outras.
"""
import math
import os
import struct
import sys
import wave
import zlib

FUNDO, CORPO, ESCURO, CLARO, COR = (22, 24, 34), (46, 90, 136), (22, 24, 34), (242, 244, 248), (255, 200, 87)
LETRAS = {  # 3x5
    "A": "010101111101101", "B": "110101110101110", "C": "011100100100011", "D": "110101101101110",
    "E": "111100110100111", "G": "011100101101011", "H": "101101111101101", "I": "111010010010111",
    "M": "101111111101101", "N": "110101101101101", "P": "110101110100100", "R": "110101110101101",
    "S": "011100010001110", "T": "111010010010010", "U": "101101101101111", "X": "101101010101101",
    "2": "110001010100111", "6": "011100111101111", "0": "111101101101111", " ": "0" * 15,
}


def tela(larg, alt):
    return [[FUNDO] * larg for _ in range(alt)]


def forma(img, dentro, cor):
    for y, linha in enumerate(img):
        for x in range(len(linha)):
            if dentro(x + 0.5, y + 0.5):
                linha[x] = cor


def circulo(cx, cy, r):
    return lambda x, y: (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def bloco(x0, y0, x1, y1):
    return lambda x, y: x0 <= x < x1 and y0 <= y < y1


def controle(img, cx, cy, e):
    """Um controle genérico de dois punhos, na escala `e`, centrado em (cx, cy)."""
    forma(img, bloco(cx - 12 * e, cy - 8 * e, cx + 12 * e, cy + 4 * e), CORPO)
    for lado in (-1, 1):
        forma(img, circulo(cx + lado * 12 * e, cy, 8 * e), CORPO)
    forma(img, bloco(cx - 15 * e, cy - 1.5 * e, cx - 7 * e, cy + 1.5 * e), ESCURO)
    forma(img, bloco(cx - 12.5 * e, cy - 4 * e, cx - 9.5 * e, cy + 4 * e), ESCURO)
    forma(img, circulo(cx + 8.5 * e, cy + 2 * e, 2 * e), COR)
    forma(img, circulo(cx + 13.5 * e, cy - 2 * e, 2 * e), COR)


def texto(img, frase, cx, y, e, cor):
    x = cx - (len(frase) * 4 - 1) * e // 2
    for letra in frase:
        for i, ponto in enumerate(LETRAS[letra]):
            if ponto == "1":
                px, py = x + i % 3 * e, y + i // 3 * e
                forma(img, bloco(px, py, px + e, py + e), cor)
        x += 4 * e


def png(caminho, img):
    cru = b"".join(b"\0" + b"".join(bytes(p) + b"\xff" for p in linha) for linha in img)

    def parte(tipo, dados):
        return struct.pack(">I", len(dados)) + tipo + dados + struct.pack(">I", zlib.crc32(tipo + dados))

    with open(caminho, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + parte(b"IHDR", struct.pack(">2I5B", len(img[0]), len(img), 8, 6, 0, 0, 0))
                + parte(b"IDAT", zlib.compress(cru, 9)) + parte(b"IEND", b""))


def som(caminho):
    """Duas notas curtas, com volume caindo."""
    taxa, amostras = 32000, []
    for nota in (523.25, 783.99):
        total = int(taxa * 0.25)
        for i in range(total):
            volume = 0.25 * min(1, i / 200) * (1 - i / total) ** 2
            v = int(32767 * volume * math.sin(2 * math.pi * nota * i / taxa))
            amostras.append(struct.pack("<2h", v, v))
    with wave.open(caminho, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(taxa)
        w.writeframes(b"".join(amostras))


def main(pasta, sigla):
    os.makedirs(pasta, exist_ok=True)
    icone = tela(48, 48)
    controle(icone, 24, 18, 1)
    texto(icone, sigla, 24, 32, 2, CLARO)
    png(os.path.join(pasta, "icone.png"), icone)
    banner = tela(256, 128)
    controle(banner, 128, 44, 3)
    texto(banner, "RH EMU " + sigla, 128, 92, 4, CLARO)
    png(os.path.join(pasta, "banner.png"), banner)
    som(os.path.join(pasta, "banner.wav"))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
