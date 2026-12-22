#!/usr/bin/env python3
"""Baixa as ROMs livres da lista.txt, roda cada uma no executor e compara com o esperado.

Uso: rodar.py <pasta com um executor por núcleo> [--fotos PASTA] [--roms PASTA] [--mostrar]
  --fotos   guarda a última imagem de cada teste, em .ppm
  --roms    usa e guarda as ROMs nesta pasta, em vez de uma temporária
  --mostrar imprime o que cada teste deu, para preencher a lista
"""
import argparse
import concurrent.futures
import hashlib
import os
import subprocess
import sys
import tempfile
import time
import urllib.request

AQUI = os.path.dirname(os.path.abspath(__file__))
CAMPOS = ("nome", "nucleo", "rom", "sha256", "quadros", "opcoes", "texto", "hash", "situacao")


def ler_lista():
    base, testes = "", []
    with open(os.path.join(AQUI, "lista.txt"), encoding="utf-8") as f:
        for numero, linha in enumerate(f, 1):
            linha = linha.strip()
            if not linha or linha.startswith("#"):
                continue
            if linha.startswith("base="):
                base = linha[5:]
                continue
            valores = [v.strip() for v in linha.split("|")]
            if len(valores) != len(CAMPOS) or valores[-1] not in ("passa", "falha conhecida"):
                sys.exit(f"ERRO: lista.txt, linha {numero}: formato inválido")
            teste = dict(zip(CAMPOS, valores))
            teste["url"] = base + teste["rom"]
            testes.append(teste)
    return testes


def baixar(url, sha256, pasta):
    """Devolve (arquivo, erro). Arquivo None e erro None: fora do ar."""
    destino = os.path.join(pasta, sha256[:16] + "-" + url.rsplit("/", 1)[-1])
    if os.path.exists(destino):
        with open(destino, "rb") as f:
            dados = f.read()
    else:
        for tentativa in range(4):
            try:
                with urllib.request.urlopen(url, timeout=20) as r:
                    dados = r.read()
                break
            except OSError as e:
                print(f"  {url}: {e}")
                time.sleep(2 ** tentativa)
        else:
            return None, None
    achado = hashlib.sha256(dados).hexdigest()
    if achado != sha256:
        return None, f"SHA-256 diferente ({achado})"
    with open(destino, "wb") as f:
        f.write(dados)
    return destino, None


def rodar(teste, rom, args):
    comando = [os.path.join(args.executores, teste["nucleo"], "executor"), rom, teste["quadros"]]
    comando += teste["opcoes"].split()
    if args.fotos:
        comando += ["--ppm", os.path.join(args.fotos, teste["nome"].replace(" ", "_") + ".ppm")]
    try:
        r = subprocess.run(comando, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=120)
    except subprocess.TimeoutExpired:
        return {}, ["passou de 120 segundos"]
    saida = dict(l.split("=", 1) for l in r.stdout.decode("utf-8", "replace").splitlines() if "=" in l)
    problemas = []
    if r.returncode != 0:
        problemas.append(f"o executor saiu com {r.returncode} {r.stderr.decode(errors='replace').strip()}")
        return saida, problemas
    if teste["texto"] not in saida.get("texto", ""):
        problemas.append(f"texto: esperava \"{teste['texto']}\"")
    if saida.get("hash") != teste["hash"]:
        problemas.append(f"imagem: esperava {teste['hash']}, veio {saida.get('hash')}")
    for conferencia in ("state", "reabrir"):
        if "--" + conferencia in teste["opcoes"] and saida.get(conferencia) != "ok":
            problemas.append(f"{conferencia}: {saida.get(conferencia)}")
    # O som tem de sair no ritmo certo: taxa / fps amostras por quadro, com folga de 1%.
    esperado = float(saida["taxa"]) / float(saida["fps"]) * int(teste["quadros"])
    if abs(int(saida["som"]) - esperado) > esperado * 0.01:
        problemas.append(f"som: esperava {esperado:.0f} amostras, vieram {saida['som']}")
    return saida, problemas


def conferir(teste, args, pasta):
    rom, erro = baixar(teste["url"], teste["sha256"], pasta)
    if erro:
        return "FALHOU", [erro], {}
    if not rom:
        return "PULADO", ["a ROM não baixou"], {}
    saida, problemas = rodar(teste, rom, args)
    return ("FALHOU" if problemas else "ok"), problemas, saida


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("executores")
    p.add_argument("--fotos")
    p.add_argument("--roms")
    p.add_argument("--mostrar", action="store_true")
    args = p.parse_args()
    testes = ler_lista()
    contagem = {"ok": 0, "FALHOU": 0, "PULADO": 0}
    with tempfile.TemporaryDirectory() as temporaria:
        pasta = args.roms or temporaria
        for d in filter(None, (args.roms, args.fotos)):
            os.makedirs(d, exist_ok=True)
        with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 2) as fila:
            resultados = fila.map(lambda t: conferir(t, args, pasta), testes)
            for teste, (estado, problemas, saida) in zip(testes, resultados):
                contagem[estado] += 1
                nota = " (falha conhecida, como esperado)" if estado == "ok" and teste["situacao"] != "passa" else ""
                print(f"{estado:7} {teste['nucleo']}: {teste['nome']}{nota}")
                for problema in problemas:
                    print(f"        {problema}")
                if estado == "FALHOU" or args.mostrar:
                    for chave, valor in saida.items():
                        print(f"        {chave}={valor}")
                if estado == "FALHOU" and teste["situacao"] != "passa":
                    print("        Era uma falha conhecida e mudou: confira a imagem e atualize a lista.txt.")
                if estado == "PULADO":
                    print(f"::warning::Teste do emulador pulado, a ROM não baixou: {teste['nome']}")
    print(f"ROMs de teste: {contagem['ok']} como esperado, {contagem['FALHOU']} com falha, {contagem['PULADO']} puladas")
    return 1 if contagem["FALHOU"] else 0


if __name__ == "__main__":
    sys.exit(main())
