"""Ordem de demux e fronteira de apresentação sem lacunas para cada trilha."""
from fractions import Fraction
from hashlib import sha256
import json
from pathlib import Path
import struct
import subprocess
from fixture import CLUSTER, children, element


def tempos_do_conteiner():
    # ffprobe aplica o CodecDelay do AAC, enquanto o extrator desta revisão
    # entrega o tempo do bloco. Conferir ambos antes de medir a cobertura.
    dados = Path("final.mkv").read_bytes()
    _, _, offset = element(dados, 0)
    _, ini, fim = element(dados, offset)
    atrasos = {}
    faixas = {1: [], 2: []}
    for tag, _, a, z in children(dados, ini, fim):
        if tag.hex() == "1654ae6b":
            for item, _, c, d in children(dados, a, z):
                if item.hex() != "ae":
                    continue
                v = {chave.hex(): int.from_bytes(dados[x:y], "big")
                     for chave, _, x, y in children(dados, c, d) if chave.hex() in ("d7", "56aa")}
                atrasos[v["d7"]] = v.get("56aa", 0)
        if tag == CLUSTER:
            inicio = None
            for elem, _, c, d in children(dados, a, z):
                if elem.hex() == "e7":
                    inicio = int.from_bytes(dados[c:d], "big")
                if elem.hex() == "a3":
                    assert inicio is not None and dados[c] in (129, 130) and dados[c+3] & 6 == 0
                    relativo = int.from_bytes(dados[c+1:c+3], "big", signed=True)
                    faixas[dados[c] & 127].append((inicio + relativo) * 1000)
            if len(faixas[1]) > 144:
                break
    return atrasos, faixas


atrasos, blocos = tempos_do_conteiner()

d = json.loads(subprocess.check_output([
    "ffprobe", "-v", "error", "-threads", "1", "-show_entries",
    "packet=stream_index,pts,flags:stream=index,time_base,codec_name", "-of", "json", "final.mkv"]))
saida = bytearray()
for indice, (codec, passo) in enumerate([("h264", Fraction(1_000_000, 24)),
                                       ("aac", Fraction(1_000_000 * 1024, 48_000))]):
    trilha = d["streams"][indice]
    assert trilha["index"] == indice and trilha["codec_name"] == codec
    unidade = Fraction(trilha["time_base"]) * 1_000_000
    pacotes = [p for p in d["packets"] if p["stream_index"] == indice]
    pts = [int(unidade * int(p["pts"])) for p in pacotes]
    ajuste = round(atrasos[indice+1] / (1000 * unidade)) * int(unidade)
    originais = blocos[indice+1]
    assert originais == [t + ajuste for t in pts[:len(originais)]]
    print(codec, "CodecDelay ns", atrasos[indice+1], "ajuste us", ajuste)
    ordem = sorted(pts)
    assert len(pts) == len(set(pts)) and ordem[-1] > 6_000_000
    assert abs(ordem[0]) <= 22000 and (indice != 0 or ordem[0] == 0)
    assert all(abs(t - ordem[0] - i * passo) < 1100 for i, t in enumerate(ordem[:300]))
    assert (ordem != pts) == (indice == 0), "a amostra deve conter vídeo com reordenação"
    saida.extend(struct.pack(">i", len(pts)))
    vistos = set()
    consecutivos = 0
    cobertura = []
    for t in pts:
        vistos.add(t)
        while consecutivos < len(ordem) and ordem[consecutivos] in vistos:
            consecutivos += 1
        fim = ordem[consecutivos] if consecutivos < len(ordem) else ordem[-1] + int(passo)
        cobertura.append(fim)
        saida.extend(struct.pack(">qq", t + ajuste, fim))
    print(codec, "PTS", pts[:6], "contínuos", cobertura[:6], "amostras para 1/1,5/2,5/5s",
          [next(i + 1 for i, fim in enumerate(cobertura) if fim >= alvo)
           for alvo in (1_000_000, 1_500_000, 2_500_000, 5_000_000)])
Path("ordem.bin").write_bytes(saida)
print("ordem_sha256", sha256(saida).hexdigest())
