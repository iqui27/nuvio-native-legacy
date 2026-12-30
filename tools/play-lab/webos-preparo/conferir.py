"""Recalcula os pares da série webOS já gravada sem iniciar o servidor."""
import csv
from pathlib import Path
from statistics import median

CENARIOS = ("fast", "normal", "slow", "playlist")
CONTROLES = ("disabled", "headers", "session", "unproven", "short", "unknown", "wrong", "whole", "redirect")


def conferir(dados):
    if not __debug__:
        raise SystemExit("Execute sem -O para conferir as asserções")
    plano = [(n, nome, v) for n in range(1, 7) for nome in CENARIOS
             for v in ("AB" if n % 2 else "BA")]
    plano += [(1, nome, "N" if nome == "disabled" else "B") for nome in CONTROLES]
    assert [(int(r["rep"]), r["scenario"], r["variant"]) for r in dados] == plano
    for r in dados:
        nome, variante = r["scenario"], r["variant"]
        uso = variante == "B" and nome in CENARIOS
        assert r["reuse"] == str(int(uso))
        assert r["prep_gets"] == ("0" if nome == "disabled" else "2" if nome == "redirect" else "1")
        assert r["probe_gets"] == ("0" if uso else "1")
        assert (int(r["prep_us"]) > 0) == (nome != "disabled") and int(r["prep_us"]) >= 0
        assert 0 < int(r["startup_us"])
        if nome == "playlist":
            assert r["media_verified"] == "0" and r["cache"] == "playlist" and not r["read_64k_us"]
        else:
            assert r["media_verified"] == "1" and int(r["read_64k_us"]) >= int(r["startup_us"])
            assert r["cache"] == ("timeout" if nome == "slow" and variante == "A" else "ready")
    assert sum(int(r["media_verified"]) for r in dados) == 45
    for nome in CENARIOS[:-1]:
        series = [{int(r["rep"]): r for r in dados if r["scenario"] == nome and r["variant"] == arm}
                  for arm in "AB"]
        for campo in ("prep_us", "startup_us", "read_64k_us"):
            a, b = [[int(s[n][campo]) for n in range(1, 7)] for s in series]
            ganho = median(x - y for x, y in zip(a, b))
            print(nome, campo, "medianas A e B e ganho pareado em µs", median(a), median(b), ganho)


if __name__ == "__main__":
    with Path(__file__).with_name("medicoes.csv").open(encoding="utf-8", newline="") as f:
        conferir(list(csv.DictReader(f)))
