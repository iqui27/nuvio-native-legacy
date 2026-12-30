"""Dois MKVs físicos vindos da mesma fonte, com verificação de todos os pacotes."""
import hashlib
import json
from mmap import ACCESS_READ, mmap
from pathlib import Path
import struct
import subprocess

from fixture import (CLUSTER, CUES_ID, POSITION, SEEK_HEAD, SEGMENT, SOURCE, TARGET_ID,
                     children, element, require)
from verify import probe


def pacotes(path):
    raw = subprocess.check_output([
        "ffprobe", "-v", "error", "-threads", "1", "-show_data_hash", "sha256",
        "-show_entries", "packet=stream_index,pts,dts,duration,size,flags,data_hash:"
        "stream=index,codec_name,time_base,extradata_hash", "-of", "json", str(path)])
    dados = json.loads(raw)
    require(len(dados["streams"]) == 2, "trilhas")
    require(all("extradata_hash" in s for s in dados["streams"]), "configuração do codec")
    for pacote in dados["packets"]:
        require({"pts", "flags", "data_hash", "size"} <= set(pacote), "pacote")
    return dados


def inteiro(b):
    return int.from_bytes(b, "big")


def layout(path, frente):
    with path.open("rb") as arquivo, mmap(arquivo.fileno(), 0, access=ACCESS_READ) as dados:
        _, _, pos = element(dados, 0)
        tag, base, fim = element(dados, pos)
        require(tag == SEGMENT and fim == len(dados), "segmento")
        itens = list(children(dados, base, fim))
        clusters = [p for t, p, _, _ in itens if t == CLUSTER]
        [(_, cues, a, b)] = [i for i in itens if i[0] == CUES_ID]
        require((cues < clusters[0]) if frente else (cues > clusters[-1]), "posição de Cues")
        [(_, _, x, y)] = [i for i in itens if i[0] == SEEK_HEAD]
        alvos = []
        for _, _, ini, stop in children(dados, x, y):
            campos = {t: dados[u:v] for t, _, u, v in children(dados, ini, stop)}
            if campos.get(TARGET_ID) == CUES_ID:
                alvos.append(base + inteiro(campos[POSITION]))
        require(alvos == [cues], "SeekHead")
        pontos = []
        for tag, _, p, q in children(dados, a, b):
            if tag == b"\xbb":
                for tag2, _, i, j in children(dados, p, q):
                    if tag2 == b"\xb7":
                        for campo, _, u, v in children(dados, i, j):
                            if campo == b"\xf1":
                                pontos.append(base + inteiro(dados[u:v]))
        require(len(pontos) == 48 and pontos == clusters, "CuePoints")
        return cues, b - cues, clusters


referencia = pacotes(SOURCE)
for i in (0, 1):
    itens = [p for p in referencia["packets"] if p["stream_index"] == i]
    print("trilha", i, len(itens), sum(int(p["size"]) for p in itens), "bytes")
print("pacotes_sha256", hashlib.sha256(json.dumps(referencia, sort_keys=True).encode()).hexdigest())
for frente in (0, 1):
    nome = "frente" if frente else "final"
    destino = Path(nome + ".mkv")
    if not destino.exists():
        subprocess.run(["nice", "-n", "12", "ffmpeg", "-cpucount", "1", "-v", "error", "-nostdin",
                        "-n", "-copyts", "-i", str(SOURCE), "-map", "0", "-c", "copy",
                        "-avoid_negative_ts", "disabled", "-write_crc32", "0",
                        "-cues_to_front", str(frente), str(destino)], check=True)
    probe(destino)
    copia = pacotes(destino)
    require(copia == referencia, "mudança de payload, tempos ou configuração")
    cues, tamanho, clusters = layout(destino, frente)
    Path(nome + ".layout").write_bytes(struct.pack(">50q", destino.stat().st_size, cues, *clusters))
    print(nome, destino.stat().st_size, "indice", cues, "bytes", tamanho, "cluster", clusters[0])
