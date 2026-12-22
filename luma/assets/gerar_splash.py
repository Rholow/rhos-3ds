#!/usr/bin/env python3
"""Desenha a splash do RH Luma: splash.png (tela de cima) e splashbottom.png (tela de baixo).

Só para refazer a arte; o build usa os PNG prontos. Precisa do Pillow, do numpy e da fonte Inter (OFL).
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

AQUI = Path(__file__).parent
FONTES = Path("/usr/share/fonts/opentype/inter")
NOITE, ANIL = np.array([9, 10, 26]), np.array([44, 32, 92])
AMBAR, CREME = np.array([255, 158, 44]), np.array([255, 240, 208])
Z = 4  # desenha 4 vezes maior e reduz, para as bordas ficarem lisas


def fonte(nome, tamanho):
    return ImageFont.truetype(str(FONTES / f"{nome}.otf"), tamanho)


def fundo(largura, altura, centro, raio):
    """Noite com um clarão no centro."""
    y, x = np.mgrid[0:altura, 0:largura]
    d = np.hypot(x - centro[0], y - centro[1]) / raio
    luz = np.clip(1 - d, 0, 1)[..., None] ** 1.6
    return NOITE + (ANIL - NOITE) * luz


def mascara(largura, altura, desenhar):
    m = Image.new("L", (largura * Z, altura * Z), 0)
    desenhar(ImageDraw.Draw(m))
    return m.resize((largura, altura), Image.LANCZOS)


def pintar(base, m, cor):
    a = np.asarray(m, dtype=float)[..., None] / 255
    return base * (1 - a) + cor * a


def somar_brilho(base, m, raio, forca):
    a = np.asarray(m.filter(ImageFilter.GaussianBlur(raio)), dtype=float)[..., None] / 255
    return base + AMBAR * a * forca


def espacado(d, centro_x, y, texto, f, vao, **op):
    larguras = [d.textlength(c, font=f) for c in texto]
    x = centro_x - (sum(larguras) + vao * (len(texto) - 1)) / 2
    for c, w in zip(texto, larguras):
        d.text((x, y), c, font=f, anchor="ls", **op)
        x += w + vao


def salvar(base, nome):
    # Um pouco de ruído esconde as faixas do degradê. Semente fixa: a mesma arte sempre.
    ruido = np.random.default_rng(3).uniform(-0.5, 0.5, base.shape[:2])[..., None]
    Image.fromarray(np.clip(np.rint(base + ruido), 0, 255).astype(np.uint8), "RGB").save(AQUI / nome, optimize=True)


def de_cima():
    w, h, cx, cy = 400, 240, 200, 104
    base = fundo(w, h, (cx, cy), 210)

    r = 82
    caixa = [(cx - r) * Z, (cy - r) * Z, (cx + r) * Z, (cy + r) * Z]
    # O anel de luz abre embaixo, onde entra o nome.
    anel = mascara(w, h, lambda d: d.arc(caixa, 128, 52, fill=255, width=3 * Z))
    base = somar_brilho(somar_brilho(base, anel, 9, 0.9), anel, 3, 0.5)
    base = pintar(base, anel, AMBAR)

    letras = mascara(w, h, lambda d: d.text((cx * Z, (cy + 4) * Z), "RH", font=fonte("Inter-ExtraBold", 82 * Z), anchor="mm", fill=255))
    base = somar_brilho(base, letras, 10, 0.25)
    t = np.clip((np.arange(h) - 72) / 64, 0, 1)[:, None, None]
    base = pintar(base, letras, CREME + (AMBAR - CREME) * t)

    nome = mascara(w, h, lambda d: espacado(d, cx * Z, 196 * Z, "LUMA", fonte("Inter-SemiBold", 27 * Z), 15 * Z, fill=255))
    salvar(pintar(base, nome, CREME), "splash.png")


def de_baixo():
    w, h = 320, 240
    base = fundo(w, h, (w / 2, -40), 230)
    linha = mascara(w, h, lambda d: d.rounded_rectangle([130 * Z, 104 * Z, 190 * Z, 106 * Z], Z, fill=255))
    base = pintar(somar_brilho(base, linha, 5, 0.8), linha, AMBAR)
    texto = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(texto)
    d.text((w // 2, 128), "Baseado no Luma3DS, da LumaTeam", font=fonte("Inter-Medium", 14), anchor="mm", fill=225)
    salvar(pintar(base, texto, CREME), "splashbottom.png")


de_cima()
de_baixo()
