"""Resume as amostras completas, sem tratar uma ausência de entrega como zero."""
import csv
from math import ceil
from statistics import median
import sys


def ms(x):
    return f"{x/1000:.1f}".replace(".", ",")


def tempos(valores):
    if not valores:
        return "—"
    v = sorted(valores)
    return " / ".join(ms(x) for x in (median(v), v[ceil(len(v) * .90)-1], max(v)))


def agrupar(linhas):
    grupos = {}
    for linha in linhas:
        r = {k: (v if k in ("prioridade", "caso") else int(v)) for k, v in linha.items()}
        assert r["get_hd"] + r["get_4k"] == 1
        assert r["entregas"] in (0, 1) and r["entregas"] == (r["entrega_us"] >= 0)
        assert r["altura"] != 2160 or 0 <= r["io_us"] < 150000
        chave = tuple(r[k] for k in ("intervalo_us", "caso", "atraso_ms", "prioridade", "n"))
        par = grupos.setdefault(chave, {})
        assert r["orcamento_ms"] not in par
        par[r["orcamento_ms"]] = r
    saida = {}
    for chave, par in grupos.items():
        assert set(par) == {0, 150}
        a, b = par[0], par[150]
        assert a["altura"] == 1080 and a["get_hd"] == 1
        saida.setdefault(chave[:3], []).append((a, b))
    return saida


def resumo(linhas):
    grupos = agrupar(linhas)
    print("| Laço µs | Cenário | Atraso ms | 4K / pares | Imediato ms | Espera ms | Diferença pareada ms |")
    print("| --- | --- | --- | --- | --- | --- | --- |")
    for (intervalo, caso, atraso), pares in grupos.items():
        ganhos = sum(b["altura"] == 2160 for _, b in pares)
        diretos = [a["entrega_us"] for a, _ in pares]
        esperas = [b["entrega_us"] for _, b in pares if b["entregas"]]
        diferencas = [b["entrega_us"]-a["entrega_us"] for a, b in pares if b["entregas"]]
        print(f"| {intervalo} | {caso} | {atraso} | {ganhos} / {len(pares)} | "
              f"{tempos(diretos)} | {tempos(esperas)} | {tempos(diferencas)} |")
    todos = [p for pares in grupos.values() for p in pares]
    for lado, orcamento in ((0, 0), (1, 150)):
        itens = [p[lado] for p in todos]
        print(f"\n{orcamento} ms em {len(itens)} pedidos, "
              f"{sum(r['get_hd'] for r in itens)} GET HD, {sum(r['get_4k'] for r in itens)} GET 4K, "
              f"{sum(r['head_raiz'] for r in itens)} HEAD de aquecimento.")
    for intervalo in (16667, 1000):
        a = [b for _, b in todos if b["intervalo_us"] == intervalo and b["caso"] == "voltar"]
        assert all(not r["entregas"] and r["liberacao_us"] >= 0 for r in a)
        print(f"\nCom laço de {intervalo} µs e {len(a)} abandonos, "
              f"Voltar em {tempos([r['voltar_us'] for r in a])} ms, "
              f"fim do pedido em {tempos([r['io_us'] for r in a])} ms, "
              f"liberação após cancelar em {tempos([r['liberacao_us'] for r in a])} ms.")


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as arq:
        resumo(csv.DictReader(arq))
