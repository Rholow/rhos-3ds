"""Confere um boot.firm: cabeçalho, hash e endereço das seções, e os sysmodules embutidos."""
import hashlib
import struct
import sys

MODULOS = ["loader", "sm", "pm", "pxi", "rosalina"]
ENDERECOS = [0x18180000, 0x1FF80000, 0x08006000, 0x18000000]  # módulos, arm11, arm9, k11_extension


def confere(ok, mensagem):
    if not ok:
        sys.exit(f"FALHA: {mensagem}")


firm = open(sys.argv[1], "rb").read()
confere(firm[:4] == b"FIRM", "não é um FIRM")
arm11, arm9 = struct.unpack_from("<2I", firm, 8)
confere((arm11, arm9) == (0x1FF80000, 0x08006000), f"entrada errada: {arm11:#x} {arm9:#x}")

secoes = []
for i, endereco in enumerate(ENDERECOS):
    inicio, destino, tamanho, _, sha = struct.unpack_from("<4I32s", firm, 0x40 + 0x30 * i)
    dados = firm[inicio:inicio + tamanho]
    confere(destino == endereco, f"seção {i} em {destino:#x}")
    confere(tamanho > 0 and len(dados) == tamanho, f"seção {i} vazia ou cortada")
    confere(hashlib.sha256(dados).digest() == sha, f"hash da seção {i} não bate")
    secoes.append(dados)

# Os sysmodules são NCCH, um depois do outro, com o tamanho em blocos de 0x200 bytes.
nomes, pos = [], 0
while secoes[0][pos + 0x100:pos + 0x104] == b"NCCH":
    nomes.append(secoes[0][pos + 0x200:pos + 0x208].rstrip(b"\0").decode())
    pos += struct.unpack_from("<I", secoes[0], pos + 0x104)[0] * 0x200
confere(nomes == MODULOS, f"sysmodules embutidos: {nomes}")
print(f"boot.firm: {len(firm)} bytes, 4 seções íntegras, sysmodules {', '.join(nomes)}")
