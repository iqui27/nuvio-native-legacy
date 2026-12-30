#!/usr/bin/env python3
"""Confere a bancada de rede K apenas com Python 3 e os arquivos publicados."""
import argparse
import csv
from collections import Counter, defaultdict
from hashlib import sha256
import json
from pathlib import Path
import re

K = "4dfdf63fb9905c58faaaee0507b4934dda975091"
FORMAS = ("mp4", "m4s", "faixa_mp4", "faixa_m4s")
CORPO = bytes((i * 73 + 41) % 251 for i in range(828))
LISTAS = {
    "mpd": b'<MPD type="static" xmlns="urn:mpeg:dash:schema:mpd:2011"><Period/></MPD>',
    "m3u8": (b"#EXTM3U\n#EXT-X-VERSION:7\n#EXT-X-TARGETDURATION:2\n#EXT-X-PLAYLIST-TYPE:VOD\n"
             b'#EXT-X-MAP:URI="init.mp4"\n#EXTINF:2,\nparte.m4s\n#EXT-X-ENDLIST\n'),
}


def casos():
    for nome in FORMAS:
        yield nome, "frio", "sem", "entrada", 0
        for etapa in ("sem", "get", "aberto", "meio", "penultimo", "completo"):
            yield nome, "ficha", etapa, "entrada", 0
        for etapa in ("aberto", "completo"):
            yield nome, "proximo", etapa, "entrada", 0
        for etapa in ("antes", "get", "aberto", "meio", "completo"):
            yield nome, "cancelar", etapa, "entrada", 0
        for etapa in ("sem", "aberto", "meio"):
            yield nome, "ficha", etapa, "entrada", 1
        for etapa in ("completo", "aberto"):
            yield nome, "ficha", etapa, "direto", 0
    for nome in ("mp4", "m4s"):
        for acao in ("http_eof", "frio_eof"):
            yield nome, acao, "sem", "entrada", 0
    for nome in ("m3u8", "mpd"):
        for etapa in ("get", "aberto"):
            yield nome, "ficha", etapa, "entrada", 0


def exigir(ok, *motivo):
    if not ok:
        raise ValueError(" ".join(map(str, motivo)))


def ler(pasta, nome):
    with (pasta / (nome + ".csv")).open(encoding="utf-8", newline="") as f:
        linhas = list(csv.DictReader(f))
    exigir(linhas and all(None not in v and None not in v.values() for v in linhas), nome)
    return linhas


def validar(pasta):
    origem = json.loads((pasta / "origem.json").read_text())
    deps = json.loads((pasta / "dependencias.json").read_text())
    exigir(origem["revisao"] == K, "Revisão incorreta")
    for chave in ("bancada", "entradas"):
        exigir(all(re.fullmatch("[a-f0-9]{64}", v) for v in origem[chave].values()), chave)
    exigir(all("media3-" + n + "-1.8.0.jar" in deps
               for n in ("extractor", "datasource", "exoplayer", "common")), "Media3")
    exigir(all(re.fullmatch("[a-f0-9]{64}", v) for v in deps.values()), "SHA de dependência")
    for arquivo in ("InitAdaptativo.kt", "executar.sh", "conferir.py", "executar-extrator.sh",
                    "gerar.py", "ExtratorInit.java", "Fragmentos.kt"):
        p = Path(__file__).with_name(arquivo)
        if p.exists():
            exigir(sha256(p.read_bytes()).hexdigest() == origem["bancada"][arquivo], arquivo)
    http = defaultdict(list)
    for linha in ler(pasta, "http"):
        http[int(linha["id"])].append(linha)
    eventos = ler(pasta, "eventos")
    plano = list(casos())
    exigir(len(eventos) == len(plano) == 84, "Plano incompleto", len(eventos))
    exigir(set(http) <= set(range(1, 85)), "ID inexistente")
    cortes = Counter()
    saldos = Counter()
    resumo = []
    for i, (evento, caso) in enumerate(zip(eventos, plano), 1):
        nome, acao, etapa, leitor, corte = caso
        exigir(i == int(evento["id"]) and caso ==
               tuple(evento[k] for k in ("recurso", "acao", "etapa", "leitor")) + (int(evento["corte"]),),
               i, "ordem")
        def numero(campo):
            return int(evento[campo])
        dados = LISTAS.get(nome, CORPO)
        faixa = nome.startswith("faixa_")
        total = len(dados) + (56 if faixa else 0)
        no_fim = acao.endswith("_eof")
        pos = total if no_fim else 19 if faixa else 0
        tamanho = len(dados) if faixa else -1
        etapas = dict(sem=-1, get=0, antes=0, aberto=0, meio=len(dados)//2,
                      penultimo=len(dados)-1, completo=len(dados))
        marco = etapas[etapa]
        exigir((numero("posicao"), numero("comprimento"), numero("marco")) ==
               (pos, tamanho, marco), i, "pedido ou momento")
        n = numero("lidos")
        exigir(0 <= n <= len(dados) and evento["sha256"] == sha256(dados[:n]).hexdigest(), i, "bytes")
        exigir(numero("vagas_fim") == 0 and numero("iniciadas") == numero("encerradas")
               and numero("iniciando") >= numero("iniciadas") and numero("trafego") == n,
               i, "eventos e reservas")
        vagas = -1 if etapa == "sem" else 0 if etapa == "antes" or (nome in LISTAS and etapa == "aberto") else 1
        exigir(numero("vagas_marco") == vagas, i, "reserva inicial", numero("vagas_marco"), vagas)
        pedidos = http[i]
        exigir(numero("gets") == len(pedidos) and len(pedidos) <= 2, i, "contagem de GET")
        for ordem, reg in enumerate(pedidos, 1):
            campo = reg["faixa"]
            if campo == "inteiro":
                inicio, fim, codigo = 0, total, 200
            else:
                m = re.fullmatch(r"(\d+)-(\d*)", campo)
                exigir(m, i, "Range")
                inicio = int(m[1])
                fim = min(total, int(m[2]) + 1 if m[2] else total)
                codigo = 206 if inicio < total else 416
            limite = pos + len(dados)//2 if corte else total
            oferta = max(0, min(fim, limite) - inicio)
            exigir((ordem, codigo, inicio, fim, total, oferta) == tuple(
                int(reg[k]) for k in ("ordem", "status", "inicio", "fim_exclusivo", "total", "oferta")),
                i, "limites da resposta")
            exigir(inicio == pos + (marco if ordem > 1 else 0), i, "deslocamento da reabertura")
            if faixa:
                exigir(fim == pos + len(dados), i, "fim da faixa")
        fim = evento["fim"]
        status = numero("codigo")
        expostos = (nome in ("mp4", "faixa_mp4") and acao in ("ficha", "proximo") and
                    etapa != "sem" and (not faixa or etapa != "completo"))
        esperado = 0 if etapa == "antes" else 2 if expostos else 1
        exigir(len(pedidos) == esperado, i, "GET em K", len(pedidos), esperado)
        if esperado == 2:
            exigir(pedidos[1]["faixa"] != "inteiro", i, "GET de continuação")
        if acao == "cancelar":
            exigir(fim == "cancelado" and status == 0 and n == marco, i, "cancelamento")
        elif corte:
            exigir(n <= len(dados)//2 and fim in ("io", "eof_curto") and status == 0,
                   i, "recurso truncado", fim, n)
            cortes[fim] += 1
        elif no_fim or (expostos and etapa == "completo"):
            exigir(int(pedidos[-1]["status"]) == 416 and n == (0 if no_fim else len(dados)), i, "416")
            exigir((fim, status) in (("http", 416), ("eof", 0)), i, "tipo de fim", fim, status)
            saldos[fim] += 1
        else:
            exigir(n == len(dados) and fim == "eof" and status == 0, i, "leitura completa", n, fim, status)
        if (nome == "mp4" and acao == "ficha" and etapa in ("aberto", "completo")
                and not corte) or no_fim:
            resumo.append((i, nome, acao, etapa, leitor, len(pedidos), n, fim, status))
    pares = ler(pasta, "sobreposicao")
    exigir([p["ordem"] for p in pares] == ["fechado", "sobreposto", "apos_play"], "ordem dos pares")
    for par in pares:
        bloqueado = par["ordem"] == "sobreposto"
        esperado = (828, int(par["ordem"] != "fechado"), -2 if bloqueado else 828,
                    int(bloqueado), int(not bloqueado), 1 if bloqueado else 2, 0)
        exigir(tuple(int(par[k]) for k in
                     ("video", "vagas_antes", "audio", "recusas", "adotado", "gets", "vagas_fim")) == esperado,
               "sobreposição", par["ordem"])
        exigir(par["motivo"] == ("InterruptedIOException" if bloqueado else "-"), "recusa")
    print("K", K, "casos", len(eventos), "pares", len(pares), "GETs", sum(map(len, http.values())))
    print("Resposta HTTP 416", dict(saldos), "Truncamento", dict(cortes))
    for linha in resumo:
        print(*linha)



def validar_extrator(pasta):
    init = json.loads((pasta / "init.json").read_text())["trilhas"]
    exigir(set(init) == {"video", "audio"}, "Inicializações incompletas")
    for info in init.values():
        tam = info["caixas"]
        exigir(set(tam) == {"ftyp", "moov", "moof", "mdat"} and all(x >= 8 for x in tam.values())
               and 64 < info["total"] == tam["ftyp"] + tam["moov"] < 16384
               and re.fullmatch("[a-f0-9]{64}", info["sha256"]), "Cabeçalho fMP4")
    eventos = ler(pasta, "extrator")
    plano = [(trilha, nome, etapa) for trilha in ("video", "audio") for nome in FORMAS
             for etapa in ("sem", "aberto", "primeira", "completo", "depois")]
    exigir(len(eventos) == len(plano) == 40, "Matriz fMP4 incompleta")
    pedidos = defaultdict(list)
    for linha in ler(pasta, "http_extrator"):
        pedidos[int(linha["id"])].append(linha)
    exigir(set(pedidos) == set(range(1, 41)), "Identificadores do extrator")
    saldos = Counter()
    for i, (evento, controle) in enumerate(zip(eventos, plano), 1):
        trilha, nome, etapa = controle
        def num(k):
            return int(evento[k])
        exigir(num("id") == i and controle == (evento["trilha"], evento["recurso"], evento["etapa"]),
               i, "sequência fMP4")
        info = init[trilha]
        n = info["total"]
        faixa = nome.startswith("faixa_")
        pos = 19 if faixa else 0
        total = n + 56 if faixa else n
        exigir(num("lidos") == n and evento["sha256"] == info["sha256"] and num("formatos") >= 1 and
               num("posicao") == pos + n and evento["mime"] == ("video/avc" if trilha == "video" else "audio/mp4a-latm"),
               i, "trilha, bytes ou posição")
        exigir(num("vagas_fim") == 0 and num("iniciadas") == num("encerradas") and
               num("iniciando") >= num("iniciadas") and num("trafego") == n + num("reler"),
               i, "eventos do extrator")
        if etapa == "primeira":
            exigir(0 < num("marco") < n, i, "primeira leitura")
        else:
            exigir(num("marco") == dict(sem=-1, aberto=0, completo=n, depois=n)[etapa], i, "instante do Play")
        exigir(num("reservas") == (-1 if etapa == "sem" else 1), i, "reserva no Play")
        exigir(num("apos_ultimo") >= 0 and bool(num("apos_ultimo")) == bool(num("proximo_pedido")),
               i, "observação de EOF")
        log = pedidos[i]
        exigir(len(log) == num("total_gets"), i, "pedidos do extrator")
        for ordem, p in enumerate(log, 1):
            de, ate = int(p["inicio"]), int(p["fim_exclusivo"])
            codigo = int(p["status"])
            exigir(int(p["ordem"]) == ordem and int(p["total"]) == total and de <= ate == pos + n
                   and int(p["oferta"]) == ate - de, i, "limites HTTP do extrator")
            if p["faixa"] == "inteiro":
                exigir(de == 0 and codigo == 200, i, "200 fMP4")
            else:
                m = re.fullmatch(r"(\d+)-(\d*)", p["faixa"])
                exigir(m and de == int(m[1]) and (not m[2] or int(m[2]) + 1 >= ate)
                       and codigo == (416 if de == total else 206), i, "faixa fMP4")
        exigir(int(log[0]["inicio"]) == pos, i, "origem da primeira faixa")
        troca = nome.endswith("mp4") and (etapa in ("aberto", "primeira") or
                 (etapa == "completo" and not faixa and num("apos_ultimo") > 0))
        exigir(num("gets") == (2 if troca else 1), i, "GET durante promoção")
        if troca:
            exigir(int(log[1]["inicio"]) == pos + num("marco"), i, "retomada do transporte")
        if evento["fim"] == "http416":
            exigir(nome == "mp4" and etapa == "completo" and num("apos_ultimo") > 0
                   and log[1]["status"] == "416" and len(log) == 4 and num("acumulado") == 3, i, "416 no fim")
            exigir(int(log[2]["inicio"]) == n and evento["reentrada"] in ("http416", "eof")
                   and log[2]["status"] == "416" and int(log[3]["inicio"]) == 0 and
                   evento["reinicio"] == "eof" and num("reler") == n and evento["sha_reler"] == info["sha256"],
                   i, "restauração fMP4")
        else:
            exigir(evento["fim"] == "eof" and evento["reentrada"] == evento["reinicio"] == "-"
                   and num("total_gets") == num("gets") and num("acumulado") == num("reler") == 0 and
                   evento["sha_reler"] == sha256(b"").hexdigest(), i, "EOF fMP4")
        saldos[evento["fim"]] += 1
        if etapa == "completo":
            print(trilha, nome, n, "pedido seguinte", num("proximo_pedido"), "GET", num("gets"),
                  evento["fim"], evento["reentrada"], evento["reinicio"])
    print("Extrator", len(eventos), "casos", dict(saldos))

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pasta", type=Path)
    parser.add_argument("--extrator", action="store_true")
    args = parser.parse_args()
    validar(args.pasta)
    if args.extrator or (args.pasta / "extrator.csv").is_file():
        validar_extrator(args.pasta)
