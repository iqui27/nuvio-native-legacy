"""Conferência offline dos CSV. Os tempos são observações, sem expectativa de valores exatos."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
from comparar import MUDANCAS, ABANDONOS

BASE = Path(__file__).resolve().parent


def carregar(p):
    with p.open(encoding="ascii", newline="") as f:
        leitor = csv.DictReader(f)
        assert len(set(leitor.fieldnames)) == len(leitor.fieldnames)
        return list(leitor)


def antiga(d):
    linhas = carregar(d / "antiga.csv")
    assert len(linhas) == 4
    esperado = {
        (p, t): ((3,1,1,1,1,1,0) if t == 0 else (0,0,0,1,1,0,1))
        for p in ("equilibrio","maxima") for t in (0,150)
    }
    assert {(r["prioridade"], int(r["orcamento_ms"])): tuple(map(int, list(r.values())[2:]))
            for r in linhas} == esperado


def conflitos(d, revista):
    casos = []
    for p in ("equilibrio","maxima"):
        for m in (0,1,2):
            nomes = (ABANDONOS if m != 2 else []) + MUDANCAS
            if m == 2:
                nomes += ["inalterada", "imagem"]
            if revista:
                nomes += ["invertida"]
                if m == 2:
                    nomes += ["substituta","outra_conta"]
            casos += [(p, m, a) for a in nomes]
    linhas = carregar(d / ("conflitos404rev.csv" if revista else "conflitos404.csv"))
    assert [(r["prioridade"],int(r["momento"]),r["caso"]) for r in linhas] == casos
    for l in linhas:
        r = {k: int(v) for k, v in l.items() if k not in ("prioridade","caso")}
        a, m = l["caso"], r["momento"]
        assert r["get_total"] <= 2 and r["http_hd"] == 404
        assert r["entregas"] == int(m > 0 and a not in ABANDONOS)
        assert r["altura"] == r["entregas"] * 1080
        assert r["manual"] == int(a == "manual_apos")
        assert not (r["marca_hd"] or r["marca_4k"])
        assert r["folha"] == int(a not in ABANDONOS and a != "imagem")
        assert r["descartes"] == (2 if a == "inalterada" else 0)
        if m == 0:
            assert r["fim_hd_us"] <= r["alteracao_us"] < r["fim_4k_us"]
        else:
            assert r["fim_4k_us"] <= r["alteracao_us"] < r["fim_hd_us"]
            assert r["status_4k"] == 404 and r["erro_4k"] == 0
        if m == 2:
            assert 0 <= r["entrega_us"] <= r["alteracao_us"]
        if a == "imagem":
            assert r["recuo_us"] == -1
        mudada = a in (MUDANCAS + ["invertida"]) and m > 0
        fresca = a in ("substituta","outra_conta")
        repete = not revista and mudada
        assert r["tentativa_hd"] == int(repete or fresca)
        assert r["tentativa_4k"] == int((repete and a != "revisao") or fresca)
        if revista and mudada:
            assert r["tardia"] and r["recuo_us"] >= r["fim_hd_us"]
    print("CRUZADOS", len(linhas), "revisada" if revista else "original")


def executar(temporaria, rotas, arquivos, erro=False):
    p = subprocess.run([sys.executable, "-B", str(BASE / ("verificar404.py" if rotas else "verificar.py")),
                        *map(str, arquivos)], cwd=temporaria, capture_output=True, timeout=20)
    if erro:
        assert p.returncode != 0 and b"AssertionError" in p.stderr
    else:
        assert p.returncode == 0 and p.stdout.endswith(b"OK\n")


def conferir(d, tmp):
    for sufixo in ("","404","404rev"):
        fontes = [d / ("controles"+sufixo+".csv"), d / ("pares"+sufixo+".csv")]
        if not sufixo:
            fontes.append(d / "sensivel.csv")
        executar(tmp, sufixo, fontes)
        for k in ("amostras","resumo"):
            gerado = tmp / (k + ("404" if sufixo else "") + ".csv")
            arquivado = d / (k + sufixo + ".csv")
            assert gerado.read_bytes() == arquivado.read_bytes()
        print("CONFERIDO", sufixo or "tres", len(carregar(d / ("amostras"+sufixo+".csv"))))


def negativos(d, tmp):
    alvo = tmp / "corrompida.csv"
    orig = carregar(d / "pares404rev.csv")
    for falha in ("incompleta","deduplicar","get_hd","extras","voltas","entregas","fim_4k_us"):
        linhas = [dict(r) for r in orig]
        if falha == "incompleta":
            linhas.pop()
        elif falha == "deduplicar":
            linhas[1] = linhas[0].copy()
        else:
            grupo = [r for r in linhas if r["modo"] == "confirmada"]
            if falha == "fim_4k_us":
                r = next(r for r in grupo if r["altura"] == "2160")
                r[falha] = "100000"
            else:
                r = next(r for r in grupo if r["sem_url"] == "1")
                r[falha] = {"get_hd":"2", "extras":"1","voltas":"0","entregas":"1"}[falha]
        with alvo.open("w", encoding="ascii", newline="") as f:
            w = csv.DictWriter(f, list(orig[0]), lineterminator="\n")
            w.writeheader()
            w.writerows(linhas)
        executar(tmp, "404", [d / "controles404rev.csv", alvo], True)
    print("NEGATIVOS 7/7")


def main():
    if not __debug__ or len(sys.argv) != 2:
        raise SystemExit("Use python3 -B auditar.py pasta")
    d = Path(sys.argv[1]).resolve()
    antiga(d)
    conflitos(d, False)
    conflitos(d, True)
    with tempfile.TemporaryDirectory() as t:
        conferir(d, Path(t))
        negativos(d, Path(t))
    print("OK")


if __name__ == "__main__":
    main()
