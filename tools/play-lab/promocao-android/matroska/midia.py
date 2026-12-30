"""Guarda só os trechos materiais da Fixture. O servidor repõe os zeros dos Void."""
import hashlib
from pathlib import Path
import struct

from fixture import Fixture, CUES_AT, TOTAL, SOURCE
from verify import layout, probe

mkv = Fixture()
layout(mkv)
probe(SOURCE)
regioes = [(0, mkv.original_cues)]
regioes.extend((p, p + len(cab)) for p, cab, _ in mkv.voids)
regioes.append((CUES_AT, TOTAL))
with Path("trechos.bin").open("xb") as out:
    out.write(struct.pack(">i", len(regioes)))
    for inicio, fim in regioes:
        out.write(struct.pack(">qi", inicio, fim - inicio))
        marca = out.tell()
        for parte in mkv.blocks(inicio, fim):
            out.write(parte)
        assert out.tell() - marca == fim - inicio
print("source", SOURCE.stat().st_size, "sha256", hashlib.sha256(SOURCE.read_bytes()).hexdigest())
print("cues", mkv.point_count, CUES_AT, "cluster", mkv.clusters[0], "fim", TOTAL)
