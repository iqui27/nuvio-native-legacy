"""Rotação real ou correção apenas dos marcadores? Usar somente os MKVs sintéticos."""
import csv
import subprocess
from gerar import PASTA, ffmpeg
from verificar import ler, exigir


def criar(nome, ordem, disposicoes):
    destino = PASTA / (nome + ".mkv")
    mapas = []
    for i in ordem:
        mapas.extend(["-map", f"0:s:{i}"])
    for i, disp in enumerate(disposicoes):
        mapas.extend([f"-disposition:s:{i}", disp])
    if nome.startswith("par_"):
        mapas.extend(["-metadata:s:s:2", "language=spa"])
    ffmpeg("-protocol_whitelist", "file", "-copyts", "-i", str(PASTA / "flags.mkv"),
           "-map", "0:v", "-map", "0:a", *mapas, "-c", "copy", "-avoid_negative_ts", "disabled", str(destino))


def pacotes(dados, indice):
    return tuple(tuple(p[k] for k in ("pts", "dts", "duration", "size", "flags", "data_hash"))
                 for p in dados["packets"] if p["stream_index"] == indice)


def ler_sinais(nome, referencia):
    dados = ler(PASTA / (nome + ".mkv"))
    for i in range(5):
        exigir(pacotes(dados, i) == pacotes(referencia, i), "vídeo ou áudio mudou")
    comprovados = [(pacotes(referencia, 5+i), nome) for i, nome in enumerate(
        ["inteira", "forcada", "sdh", "ingles"])]
    pistas = [(f["codec_name"], f["tags"].get("language"), f["tags"].get("title"),
               f["disposition"]["forced"], f["disposition"]["hearing_impaired"])
              for f in dados["streams"][5:]]
    return pistas, [dict(comprovados)[pacotes(dados, i)] for i in range(5, 9)]


def selecionar(versao, modo, nome, inicial):
    cmd = [f"{versao}/{modo}", f"amostras/{inicial}.mkv", f"amostras/{nome}.mkv",
           "en", "-1", "0", "grupo-A", "0", "0"]
    linhas = subprocess.check_output(cmd, text=True).splitlines()
    fx = tuple(l for l in linhas if l.startswith("FX\t"))
    selecoes = [l.split("\t") for l in linhas if l.startswith("ESCOLHA\t")]
    exigir(len(fx) == 8 and len(selecoes) == 2 and selecoes[0][2] == "0", "abertura inesperada")
    return fx, int(selecoes[1][2])


def reproduzir():
    # Nos controles "marca" os dados de cada faixa não mudam, só o estado das flags.
    # Na referência "giro" as flags acompanham os dados.
    # No par há só duas PT. A terceira pista tem outra língua em toda essa série.
    criar("par_base", "0123", ["0", "forced", "hearing_impaired", "0"])
    criar("par_giro", "1023", ["forced", "0", "hearing_impaired", "0"])
    criar("par_marca", "0123", ["forced", "0", "hearing_impaired", "0"])
    criar("tres_marca", "0123", ["forced", "hearing_impaired", "0", "0"])
    referencia = ler(PASTA / "flags.mkv")
    with open("contraprovas.csv", "w", newline="") as out:
        w = csv.writer(out, lineterminator="\n")
        w.writerow(["troca", "adaptador", "versao", "mesmas_pistas", "alvo_rotacao",
                    "alvo_so_flags", "escolha_nos_dois", "sinal_rotacao", "sinal_so_flags"])
        for caso, inicial, giro, marca in [
                ("2_PT", "par_base", "par_giro", "par_marca"),
                ("3_PT", "flags", "flags_inv", "tres_marca")]:
            inicio_meta, inicio = ler_sinais(inicial, referencia)
            exigir(inicio[0] == "inteira" and sum(f[1] == "por" for f in inicio_meta) == int(caso[0]),
                   "lista inicial inesperada")
            p, a = ler_sinais(giro, referencia)
            q, b = ler_sinais(marca, referencia)
            exigir(p == q and a != b, "faltou a ambiguidade de metadados")
            for modo in ("politica", "rotulo_android"):
                for versao in ("base", "nova"):
                    fx_a, i = selecionar(versao, modo, giro, inicial)
                    fx_b, j = selecionar(versao, modo, marca, inicial)
                    exigir(fx_a == fx_b and i == j, "o C conseguiu distinguir as entradas")
                    exigir((a[i] == "inteira") != (b[j] == "inteira"), "controle inconclusivo")
                    w.writerow([caso, modo, versao, 1, a.index("inteira"), b.index("inteira"),
                                i, a[i], b[j]])


if __name__ == "__main__":
    reproduzir()
