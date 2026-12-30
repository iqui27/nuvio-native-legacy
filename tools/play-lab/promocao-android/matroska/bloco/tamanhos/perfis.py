"""Registra a mídia física e a referência de pacotes sem guardar o MKV."""
import csv
from fractions import Fraction
from hashlib import sha256
import json
from pathlib import Path
import struct
import subprocess
import sys


def hash_arquivo(caminho):
    md = sha256()
    with caminho.open("rb") as arq:
        for dados in iter(lambda: arq.read(1 << 20), b""):
            md.update(dados)
    return md.hexdigest()


def medir(midia):
    local = Path("alta" if midia == "alta" else ".")
    caminho = local / "final.mkv"
    info = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-threads", "1", "-show_data_hash", "sha256", "-show_entries",
        "packet=stream_index,pts,dts,duration,size,flags,data_hash:"
        "stream=index,codec_name,time_base,extradata_hash:format=size,duration", "-of", "json", str(caminho)]))
    meta = info.pop("format")
    total, cues, *clusters = struct.unpack(">50q", (local / "final.layout").read_bytes())
    assert total == int(meta["size"]) == caminho.stat().st_size and cues > max(clusters)
    duracao = int(Fraction(meta["duration"]) * 1_000_000)
    tempos = [Fraction(s["time_base"]) for s in info["streams"]]
    assert [s["codec_name"] for s in info["streams"]] == ["h264", "aac"]
    trilhas = [[p for p in info["packets"] if p["stream_index"] == i] for i in range(2)]
    assert len(trilhas[0]) == 48 * 24 and "K" in trilhas[0][0]["flags"]
    inicio = sum(int(p["size"]) for p in info["packets"] if int(p["pts"]) * tempos[p["stream_index"]] < 16)
    return dict(midia=midia, total=total, duracao_us=duracao, cues=cues, clusters=len(clusters),
                videos=len(trilhas[0]), audios=len(trilhas[1]),
                video_bytes=sum(int(p["size"]) for p in trilhas[0]),
                audio_bytes=sum(int(p["size"]) for p in trilhas[1]),
                primeiro_video_bytes=int(trilhas[0][0]["size"]), primeiros_16s_bytes=inicio,
                taxa_bits_s=round(total * 8 * 10**6 / duracao),
                taxa_inicial_bits_s=round(inicio * 8 / 16),
                arquivo_sha256=hash_arquivo(caminho), ordem_sha256=hash_arquivo(local / "ordem.bin"),
                pacotes_sha256=sha256(json.dumps(info, sort_keys=True).encode()).hexdigest())


def verificar(caminho):
    with caminho.open(encoding="ascii", newline="") as arq:
        registros = list(csv.DictReader(arq))
    assert [r["midia"] for r in registros] == ["regular", "alta"]
    for r in registros:
        for chave in ("arquivo_sha256", "ordem_sha256", "pacotes_sha256"):
            assert len(r[chave]) == 64 and int(r[chave], 16) >= 0
        assert int(r["clusters"]) == 48 and int(r["videos"]) == 48 * 24
        assert int(r["total"]) > int(r["video_bytes"]) + int(r["audio_bytes"])
        assert int(r["taxa_bits_s"]) == round(int(r["total"]) * 8 * 10**6 / int(r["duracao_us"]))
        assert int(r["taxa_inicial_bits_s"]) == round(int(r["primeiros_16s_bytes"]) * 8 / 16)
        print(r["midia"], "bits/s", r["taxa_bits_s"], "primeiros 16s", r["taxa_inicial_bits_s"])
    assert int(registros[1]["taxa_bits_s"]) > int(registros[0]["taxa_bits_s"])
    return registros


if __name__ == "__main__":
    destino = Path(sys.argv[-1])
    if len(sys.argv) == 3 and sys.argv[1] == "--medir":
        perfis = [medir(nome) for nome in ("regular", "alta")]
        with destino.open("x", encoding="ascii", newline="") as arq:
            w = csv.DictWriter(arq, fieldnames=tuple(perfis[0]), lineterminator="\n")
            w.writeheader()
            w.writerows(perfis)
    elif len(sys.argv) != 2:
        raise SystemExit("Uso: perfis.py [--medir] perfis.csv")
    verificar(destino)
