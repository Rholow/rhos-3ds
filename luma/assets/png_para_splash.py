#!/usr/bin/env python3
"""Converte um PNG para a splash que o Luma3DS lê: BGR de 8 bits, coluna por coluna, de baixo para cima.

Uso: png_para_splash.py <entrada.png> <saida.bin>
Só usa a biblioteca padrão, porque a imagem do devkitPro não traz o Pillow.
"""
import struct
import sys
import zlib

TAMANHOS = [(400, 240), (320, 240)]  # tela de cima e tela de baixo


def ler_png(dados):
    """Devolve (largura, altura, linhas RGB)."""
    if dados[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit("ERRO: não é um PNG")
    pos, idat = 8, b""
    while pos < len(dados):
        tamanho, tipo = struct.unpack_from(">I4s", dados, pos)
        corpo = dados[pos + 8:pos + 8 + tamanho]
        if tipo == b"IHDR":
            largura, altura, *formato = struct.unpack(">2I5B", corpo)
        elif tipo == b"IDAT":
            idat += corpo
        pos += 12 + tamanho
    if (largura, altura) not in TAMANHOS or formato != [8, 2, 0, 0, 0]:
        sys.exit("ERRO: o PNG tem de ser RGB de 8 bits, sem transparência, com 400x240 ou 320x240")

    bruto, passo = zlib.decompress(idat), largura * 3
    linhas, acima = [], bytes(passo)
    for y in range(altura):
        filtro, linha = bruto[y * (passo + 1)], bytearray(bruto[y * (passo + 1) + 1:(y + 1) * (passo + 1)])
        for i in range(passo):
            a = linha[i - 3] if i >= 3 else 0
            b = acima[i]
            c = acima[i - 3] if i >= 3 else 0
            if filtro == 4:  # Paeth: o vizinho mais perto de a + b - c
                p = min((a, b, c), key=lambda v: abs(a + b - c - v))
            else:
                p = (0, a, b, (a + b) // 2)[filtro]
            linha[i] = (linha[i] + p) & 0xFF
        linhas.append(linha)
        acima = linha
    return largura, altura, linhas


def main(entrada, saida):
    with open(entrada, "rb") as f:
        largura, altura, linhas = ler_png(f.read())
    with open(saida, "wb") as f:
        for x in range(largura):
            for y in reversed(range(altura)):
                f.write(linhas[y][x * 3:x * 3 + 3][::-1])


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
