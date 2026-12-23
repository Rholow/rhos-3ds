#!/usr/bin/env python3
"""Baixa as ROMs livres da lista.txt, roda cada uma no executor e compara com o esperado.
Cada teste roda de novo em avanço rápido e, com --state, carrega o state gravado em outro processo.

Uso: rodar.py <pasta com um executor por núcleo> [--fotos PASTA] [--roms PASTA] [--mostrar]
  --fotos   guarda a última imagem de cada teste, em .ppm
  --roms    usa e guarda as ROMs nesta pasta, em vez de uma temporária
  --mostrar imprime o que cada teste deu, para preencher a lista
"""
import argparse
import collections
import concurrent.futures
import hashlib
import os
import re
import shlex
import subprocess
import sys
import tempfile
import threading
import time
import urllib.request
import zipfile

AQUI = os.path.dirname(os.path.abspath(__file__))
CAMPOS = ("nome", "nucleo", "rom", "sha256", "quadros", "opcoes", "texto", "hash", "situacao")
PARADO_MAX = 120        # com --mudar, a imagem tem de continuar mudando nos últimos quadros
trancas = collections.defaultdict(threading.Lock)       # um download por vez para o mesmo arquivo


def ler_lista():
    base, pacote, testes = "", None, []
    with open(os.path.join(AQUI, "lista.txt"), encoding="utf-8") as f:
        for numero, linha in enumerate(f, 1):
            linha = linha.strip()
            if not linha or linha.startswith("#"):
                continue
            if linha.startswith("base="):
                base, pacote = linha[5:], None
                continue
            if linha.startswith("zip="):
                pacote = tuple(v.strip() for v in linha[4:].split("|"))
                continue
            valores = [v.strip() for v in linha.split("|")]
            if len(valores) != len(CAMPOS) or valores[-1] not in ("passa", "falha conhecida"):
                sys.exit(f"ERRO: lista.txt, linha {numero}: formato inválido")
            teste = dict(zip(CAMPOS, valores))
            teste["arquivo"], _, novo = teste["rom"].partition(" > ")
            teste["extensao"] = os.path.splitext(novo or teste["arquivo"])[1]
            if pacote:
                teste["url"], teste["sha256"] = pacote
            else:
                teste["url"] = base + teste["arquivo"]
            teste["no_zip"] = pacote is not None
            testes.append(teste)
    return testes


def baixar(url, sha256, pasta):
    """Devolve (arquivo, erro). Arquivo None e erro None: fora do ar."""
    destino = os.path.join(pasta, sha256[:16] + "-" + url.rsplit("/", 1)[-1])
    if os.path.exists(destino):         # só entra aqui depois de conferido
        return destino, None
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
    with open(destino + ".parte", "wb") as f:
        f.write(dados)
    os.replace(destino + ".parte", destino)
    return destino, None


def preparar(teste, pasta, temporaria):
    """Deixa a ROM pronta, tirando do zip e trocando a extensão se for o caso."""
    with trancas[teste["url"]]:
        arquivo, erro = baixar(teste["url"], teste["sha256"], pasta)
    if not arquivo:
        return arquivo, erro
    if not teste["no_zip"] and arquivo.endswith(teste["extensao"]):
        return arquivo, None
    if teste["no_zip"]:
        try:
            with zipfile.ZipFile(arquivo) as z:
                dados = z.read(teste["arquivo"])
        except (KeyError, zipfile.BadZipFile) as e:
            return None, f"zip: {e}"
    else:
        with open(arquivo, "rb") as f:
            dados = f.read()
    # Uma cópia por teste: os testes rodam ao mesmo tempo.
    rom = tempfile.NamedTemporaryFile(dir=temporaria, prefix="rom-", suffix=teste["extensao"], delete=False)
    with rom:
        rom.write(dados)
    return rom.name, None


def executar(comando):
    """Devolve (o que o executor informou, problemas)."""
    try:
        r = subprocess.run(comando, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=120)
    except subprocess.TimeoutExpired:
        return {}, ["passou de 120 segundos"]
    saida = dict(l.split("=", 1) for l in r.stdout.decode("utf-8", "replace").splitlines() if "=" in l)
    if r.returncode != 0:
        return saida, [f"o executor saiu com {r.returncode} {saida.get('erro', '')} {r.stderr.decode(errors='replace').strip()}"]
    return saida, []


def so_do_jogo(teste, *tipos):
    """As opções do teste que mudam o jogo (botões e opções do núcleo), sem as conferências."""
    partes = shlex.split(teste["opcoes"])
    return [p for i, o in enumerate(partes) if o in tipos for p in partes[i:i + 2]]


def conferir_avanco(teste, rom, args, som_normal):
    """O avanço rápido roda os mesmos quadros: o texto e a imagem do fim não podem mudar."""
    problemas = []
    velocidades = {"3": 3, "max": 7, "2": 2} if "--state" in teste["opcoes"].split() else {"3": 3}
    for avanco, vezes in velocidades.items():
        saida, erro = executar([os.path.join(args.executores, teste["nucleo"], "executor"), rom, teste["quadros"],
                                "--avanco", avanco] + so_do_jogo(teste, "--botao", "--opcao"))
        if not erro and (saida.get("hash") != teste["hash"] or teste["texto"] not in saida.get("texto", "")):
            erro = [f"imagem {saida.get('hash')}, texto \"{saida.get('texto', '')}\""]
        if not erro and abs(int(saida["som"]) - som_normal / vezes) > som_normal / vezes * 0.01:
            erro = [f"som: esperava {som_normal / vezes:.0f} amostras, vieram {saida['som']}"]
        problemas += [f"avanço {avanco}: {e}" for e in erro]
    return problemas


def conferir_state(teste, rom, args, arquivo, saida):
    """Carrega, em outro processo, o state que o primeiro gravou: 60 quadros depois a imagem é a mesma."""
    outra, erro = executar([os.path.join(args.executores, teste["nucleo"], "executor"), rom, "1", "--state-de", arquivo]
                           + so_do_jogo(teste, "--opcao"))
    saida["state_kb"] = str(os.path.getsize(arquivo) // 1024)
    if not erro and outra["state_arquivo"] != saida["state_arquivo"]:
        erro = [f"esperava {saida['state_arquivo']}, veio {outra['state_arquivo']}"]
    return [f"state no arquivo: {e}" for e in erro]


def rodar(teste, rom, args, temporaria):
    comando = [os.path.join(args.executores, teste["nucleo"], "executor"), rom, teste["quadros"]]
    comando += shlex.split(teste["opcoes"])
    state = os.path.join(temporaria, f"state-{id(teste)}.st") if "--state" in teste["opcoes"].split() else None
    if state:
        comando += ["--state-em", state]
    if args.fotos:
        comando += ["--ppm", os.path.join(args.fotos, re.sub(r"[^\w.-]+", "_", teste["nome"]) + ".ppm")]
    saida, problemas = executar(comando)
    if problemas:
        return saida, problemas
    if teste["texto"] not in saida.get("texto", ""):
        problemas.append(f"texto: esperava \"{teste['texto']}\"")
    if saida.get("hash") != teste["hash"]:
        problemas.append(f"imagem: esperava {teste['hash']}, veio {saida.get('hash')}")
    for conferencia in ("state", "reabrir"):
        if "--" + conferencia in teste["opcoes"] and saida.get(conferencia) != "ok":
            problemas.append(f"{conferencia}: {saida.get(conferencia)}")
    if "--mudar" in teste["opcoes"]:
        minimo = int(re.search(r"--mudar (\d+)", teste["opcoes"])[1])
        if int(saida["mudancas"]) < minimo:
            problemas.append(f"a imagem mudou {saida['mudancas']} vezes, esperava pelo menos {minimo}")
        if int(teste["quadros"]) - int(saida["ultima_mudanca"]) > PARADO_MAX:
            problemas.append(f"a imagem parou no quadro {saida['ultima_mudanca']}")
    if "--pular" in teste["opcoes"]:
        cada = int(re.search(r"--pular (\d+)", teste["opcoes"])[1]) + 1
        desenhar = -(-int(teste["quadros"]) // cada)
        if int(saida["desenhados"]) != desenhar:
            problemas.append(f"desenhou {saida['desenhados']} quadros, esperava {desenhar}")
    if "--som" in teste["opcoes"]:
        pico = int(re.search(r"--som (\d+)", teste["opcoes"])[1])
        if int(saida["som_pico"]) < pico:
            problemas.append(f"som: o pico foi {saida['som_pico']}, esperava pelo menos {pico}")
    # O som tem de sair no ritmo certo: taxa / fps amostras por quadro, com folga de 1%.
    esperado = float(saida["taxa"]) / float(saida["fps"]) * int(teste["quadros"])
    if abs(int(saida["som"]) - esperado) > esperado * 0.01:
        problemas.append(f"som: esperava {esperado:.0f} amostras, vieram {saida['som']}")
    problemas += conferir_avanco(teste, rom, args, esperado)
    if state:
        problemas += conferir_state(teste, rom, args, state, saida)
    return saida, problemas


def conferir(teste, args, pasta, temporaria):
    if not os.path.exists(os.path.join(args.executores, teste["nucleo"], "executor")):
        return "PULADO", ["este núcleo não foi compilado"], {}
    rom, erro = preparar(teste, pasta, temporaria)
    if erro:
        return "FALHOU", [erro], {}
    if not rom:
        return "PULADO", ["a ROM não baixou"], {}
    saida, problemas = rodar(teste, rom, args, temporaria)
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
    inicio = time.monotonic()
    with tempfile.TemporaryDirectory() as temporaria:
        pasta = args.roms or temporaria
        for d in filter(None, (args.roms, args.fotos)):
            os.makedirs(d, exist_ok=True)
        with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 2) as fila:
            resultados = fila.map(lambda t: conferir(t, args, pasta, temporaria), testes)
            for teste, (estado, problemas, saida) in zip(testes, resultados):
                contagem[estado] += 1
                nota = " (falha conhecida, como esperado)" if estado == "ok" and teste["situacao"] != "passa" else ""
                fps = f" ({saida['velocidade']} FPS)" if "velocidade" in saida else ""
                print(f"{estado:7} {teste['nucleo']}: {teste['nome']}{fps}{nota}")
                for problema in problemas:
                    print(f"        {problema}")
                if estado == "FALHOU" or args.mostrar:
                    for chave, valor in saida.items():
                        print(f"        {chave}={valor}")
                if estado == "FALHOU" and teste["situacao"] != "passa":
                    print("        Era uma falha conhecida e mudou: confira a imagem e atualize a lista.txt.")
                if estado == "PULADO":
                    print(f"::warning::Teste do emulador pulado, {problemas[0]}: {teste['nome']}")
    print(f"ROMs de teste: {contagem['ok']} como esperado, {contagem['FALHOU']} com falha, {contagem['PULADO']} puladas, "
          f"em {time.monotonic() - inicio:.0f} s")
    return 1 if contagem["FALHOU"] else 0


if __name__ == "__main__":
    sys.exit(main())
