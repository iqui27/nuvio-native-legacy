#!/usr/bin/env python3
"""Recalcula as três baterias TPK locais. Use python3 -B conferir.py."""

import csv
import math
from collections import Counter
from pathlib import Path
from statistics import median

DADOS = Path(__file__).resolve().parents[3] / "docs/pesquisa/play-21-aparelhos"
AB = """
A1080pilot B1080pilot
A1080r1 B1080r1 B2160r1 A2160r1 B1080r2 A1080r2
A1080r10 B1080r10 B2160r10 A2160r10 B1080r11 A1080r11 A2160r11 B2160r11
B2160r12 A2160r12 A1080r12 B1080r12 A2160r13 B2160r13 B1080r13 A1080r13
A2160r14 B2160r14 B2160r15 A2160r15 B2160r16 A2160r16 A2160r17 B2160r17
B1080r14 A1080r14 A1080r15 B1080r15 A1080r16 B1080r16 B1080r17 A1080r17
""".split()
AX = """
XEr0 AEr0 XLr0 ALr0
AEr1 XEr1 XLr1 ALr1 XSr1 ASr1 ADr1 XDr1 AFr1 XFr1 XEr2 AEr2
ALr2 XLr2 XEr3 AEr3 XDr2 ADr2 XFr2 AFr2 AEr4 XEr4 ASr2 XSr2
ASr3 XSr3 XEr5 AEr5 XFr3 AFr3 XDr3 ADr3 ALr3 XLr3 AEr6 XEr6
ADr4 XDr4 XLr4 ALr4 AEr7 XEr7 XSr4 ASr4 XEr8 AEr8 AFr4 XFr4
""".split()


def exigir(condicao, erro):
    if not condicao:
        raise ValueError(erro)


def tabela(nome, *colunas):
    linhas = {}
    with (DADOS / f"tizen-{nome}.csv").open(encoding="utf-8-sig", newline="") as f:
        for r in csv.DictReader(f):
            chave = tuple(r[c] for c in colunas)
            if len(chave) == 1:
                chave = chave[0]
            exigir(chave not in linhas and None not in r and None not in r.values(),
                   f"Linha repetida ou de tamanho incorreto em {nome}")
            linhas[chave] = r
    return linhas


def igual(linha, coluna, esperado):
    # As tabelas arredondam cada coluna para décimos de milissegundo.
    atual = linha[coluna]
    if isinstance(esperado, float):
        ok = atual and math.isclose(float(atual), esperado, rel_tol=0, abs_tol=0.100001)
    else:
        ok = atual == str(esperado)
    exigir(ok, f"Conferir {coluna} em {linha.get('tag', tuple(linha.values())[:3])}")


def tempo(t, chave):
    valor = float(t[chave])
    exigir(math.isfinite(valor), f"Valor não finito em {chave}")
    return valor


def imagem(t, campos, largura):
    lo, mid, hi = (tempo(t, k) for k in campos)
    exigir(0 <= lo <= mid <= hi, f"Intervalo inválido em {t['tag']}")
    igual(t, campos[1], (lo + hi) / 2)
    igual(t, largura, hi - lo)


def ordem(a, b, inicio, fim):
    if tempo(a, fim) < tempo(b, inicio):
        return "A"
    if tempo(b, fim) < tempo(a, inicio):
        return b["build"]
    return "="


def formato(t, altura, codec):
    igual(t, "decoder", "3840x2160" if altura == "2160" else "1920x1080")
    igual(t, "fps", 24)
    igual(t, codec, "h264")
    igual(t, "audio", "2|aac")


def uma_fonte():
    ensaios = tabela("uma-fonte-trials", "tag")
    publicado = tabela("uma-fonte-summary", "origin", "height", "build")
    pares = tabela("uma-fonte-paired", "origin", "height", "rep")
    exigir(list(ensaios) == AB and len(pares) == 19 and len(publicado) == 8, "Ordem ou contagem A/B")
    falhas = []
    for i, (tag, r) in enumerate(ensaios.items()):
        etapa = "pilot" if i < 2 else "moving" if i < 8 else "loopback"
        igual(r, "stage", etapa)
        igual(r, "height", tag[1:5])
        igual(r, "build", tag[0])
        igual(r, "vm_size", "1920x1080")
        formato(r, tag[1:5], "vcodec")
        if r["frame_mid"]:
            imagem(r, ("frame_lo", "frame_mid", "frame_hi"), "bracket")
            exigir(int(r["max_score"]) >= 31, f"Imagem sem padrão em {tag}")
        else:
            falhas.append(tag)
            exigir(not r["frame_lo"] and not r["frame_hi"] and not r["bracket"] and int(r["max_score"]) < 31,
                   f"Limites inconsistentes em {tag}")
            if etapa == "moving":
                exigir(tempo(r, "observed_ms") >= 92000, f"Janela incompleta em {tag}")
        if etapa == "loopback":
            for chave in ("manual", "first_in_list"):
                igual(r, chave, 0)
            igual(r, "player_starts", 1)
            exigir(r["loop_media_get"] and not r["media_get"] and not r["player_errors"], tag)
            exigir(min(int(r[k]) for k in ("post_1_5", "post_5_5")) >= 31, tag)
    exigir(falhas == ["A1080pilot", "B2160r1", "A2160r1"], "Falhas visuais A/B divergentes")
    print("A/B · 40 cliques. Sem imagem no prazo em", ", ".join(falhas))
    for altura in ("1080", "2160"):
        for origem, etapa in (("Ponte", "moving"), ("Interno", "loopback")):
            for v in "AB":
                grupo = [r for r in ensaios.values() if (r["stage"], r["height"], r["build"]) == (etapa, altura, v)]
                tem_imagem = [tempo(r, "frame_mid") for r in grupo if r["frame_mid"]]
                resumo = publicado[origem, altura, v]
                igual(resumo, "total", len(grupo))
                igual(resumo, "done", len(tem_imagem))
                igual(resumo, "median", median(tem_imagem) if tem_imagem else "")
                # A/B só publica o total de movimento, sem a diferença de pixels por clique.
                amostras = sum(bool(r["post_1_5"] and r["post_5_5"]) for r in grupo)
                igual(resumo, "motion_samples", amostras)
                igual(resumo, "movement", 0 if origem == "Ponte" and v == "A" else amostras)
        for primeiro, ultimo in ((1, 2 if altura == "1080" else 1), (10, 13), (14, 17)):
            origem = "Ponte" if primeiro == 1 else "Interno"
            tempos_a, tempos_b, antes = [], [], Counter()
            for i in range(primeiro, ultimo+1):
                a, b = (ensaios[f"{v}{altura}r{i}"] for v in "AB")
                par = pares[origem, altura, str(i)]
                if not a["frame_mid"] or not b["frame_mid"]:
                    igual(par, "earlier", "sem par completo")
                    igual(par, "delta", "")
                    continue
                ta, tb = tempo(a, "frame_mid"), tempo(b, "frame_mid")
                tempos_a.append(ta)
                tempos_b.append(tb)
                sinal = ordem(a, b, "frame_lo", "frame_hi")
                antes[sinal] += 1
                igual(par, "a", ta)
                igual(par, "b", tb)
                igual(par, "earlier", "sobreposição" if sinal == "=" else sinal)
                igual(par, "delta", tb-ta)
            if tempos_a:
                print(f"{origem} {altura} r{primeiro}–r{ultimo} · medianas A {median(tempos_a):.1f}, "
                      f"B {median(tempos_b):.1f} ms · A/B/sobreposição {antes['A']}/{antes['B']}/{antes['=']}")


def conferir_ax(t, auditoria, movimento):
    tag = t["tag"]
    v, c, repeticao = tag[0], tag[1], tag[3:]
    dupla = c in "ELD"
    preferida = 2 if c == "L" else 1
    altura = "1080" if c == "F" else "2160"
    parcial = c == "D" or (c == "E" and v == "X")
    campos = {
        "build": v, "scenario": c, "rep": repeticao, "group": "pilot" if repeticao == "0" else "main",
        "input": altura, "height": altura, "web_width": 1920, "web_height": 1080, "quality": 1,
        "mode": {"E": 22, "L": 23, "D": 24, "S": 21, "F": 11}[c],
        "rank1": -1 if c == "D" else int(c == "L"), "rank2": int(c == "E") if c in "EL" else -1,
        "manual": 0, "first_in_list": 0, "recovery": int(c != "D"), "deadline": 5000,
        "offers": 1+dupla, "addon_queries": 1+dupla, "published": "1|2" if dupla else "1",
        "partial": int(parcial), "candidates": 2 if dupla and not parcial else 1,
        "intended": preferida, "source_ok": "" if c == "D" else 1,
        "selected": preferida, "served": preferida, "all_sources": preferida, "starts": 1,
        "firmware_playing": 1, "visible": 1, "moved": 1,
    }
    for k, esperado in campos.items():
        igual(t, k, esperado)
    formato(t, altura, "video")
    imagem(t, ("ok_low", "ok_frame", "ok_high"), "width")
    igual(t, "cadence", 125.0)
    exigir(tempo(t, "clock_pos") > 0 and tempo(t, "offer1_play") > tempo(t, "ok_play") >= 0, tag)
    if dupla:
        atraso = tempo(t, "play_offer2")
        exigir(4000 <= atraso <= (4050 if t["group"] == "main" else 4190), tag)
        exigir((tempo(t, "play_decision") < atraso) == parcial, tag)
    else:
        igual(t, "play_offer2", "")
    for chave in ("group", "scenario", "build"):
        igual(auditoria, chave, campos[chave])
    for k, esperado in (("clicks",1), ("post_unknown",0), ("player_errors",0), ("other","")):
        igual(auditoria, k, esperado)
    exigir(int(auditoria["before_score"]) < 31 <= int(auditoria["recognized_score"]), tag)
    n = int(auditoria["pre_unknown"])
    igual(t, "errors", "|".join(["unknown_get"]*n))
    if n:
        exigir(tempo(auditoria, "earliest_ms") <= tempo(auditoria, "latest_ms") < 0, tag)
    for k in ("moving_strip_changed_pixels", "timecode_changed_pixels"):
        exigir(int(movimento[k]) > 0, f"Sem movimento em {tag}")
    for onde, ms in (("first",1500), ("last",5500)):
        exigir(int(movimento[onde+"_score"]) >= 31 and
               ms <= tempo(movimento, onde+"_ms") < ms+125, f"Captura posterior em {tag}")


def sensibilidade(duplas, linha):
    """Usa os cliques de cada par. As tabelas publicadas só entram para conferir o cálculo."""
    igual(linha, "n", len(duplas))
    antes = Counter(ordem(a, x, "ok_low", "ok_high") for a, x in duplas)
    for chave, codigo in (("A_first","A"), ("X_first","X"), ("overlap","=")):
        igual(linha, chave, antes[codigo])
    for i, k in enumerate(("A_ms", "X_ms")):
        igual(linha, k, median(tempo(p[i], "ok_frame") for p in duplas))
    colunas = {"paired_ms": ("ok_frame", "ok_frame"), "paired_low_ms": ("ok_low","ok_high"),
               "paired_high_ms": ("ok_high","ok_low")}
    for k in ("play_decision", "ok_play", "play_frame", "decision_frame"):
        colunas[k+"_ms"] = (k, k)
    for nome, (campo_x, campo_a) in colunas.items():
        m = median(tempo(x, campo_x)-tempo(a, campo_a) for a, x in duplas)
        igual(linha, nome, m)
    print(f"  {linha['subset']:22} n={len(duplas)} · mediana por par {linha['paired_ms']} ms · "
          f"A/X/sobreposição {antes['A']}/{antes['X']}/{antes['=']}")


def decompor(cenario, duplas):
    """Diferenças aditivas em décimos de ms. O relógio pode ser lido após a imagem."""
    marcos = "down play decision chosen prepare prepared start started clock frame".split()
    internos = {
        "decision": "play_decision", "chosen": "decision_chosen", "prepare": "chosen_prepare",
        "prepared": "prepare_duration", "start": "prepared_start", "started": "start_duration",
        "clock": "started_clock", "frame": "clock_frame",
    }

    def linha(r):
        return {k: round(10 * tempo(r, "ok_" + k)) for k in marcos + ["low", "high", "gate"]}

    def etapa(t):
        anterior = 0
        trechos = {}
        for k in marcos:
            trechos[k] = t[k] - anterior
            anterior = t[k]
        return trechos

    print(f"{cenario} · X menos A em ms · fim de cada trecho desde OK · " + " / ".join(marcos))
    linhas, depois, espera, decisao = [], [], [], []
    for a, x in duplas:
        ta, tx = linha(a), linha(x)
        for registro, tempos in ((a, ta), (x, tx)):
            duracoes = etapa(tempos)
            exigir(all(duracoes[k] >= 0 for k in marcos[:-1]), registro["tag"])
            for k, interno in internos.items():
                # O relógio interno publica milissegundos inteiros. A linha do OK usa décimos.
                exigir(abs(duracoes[k] - 10 * tempo(registro, interno)) <= 10,
                       f"{registro['tag']} · relógios divergentes em {k}")
            if tempos["gate"] > tempos["high"]:
                atraso = (tempos["gate"] - tempos["high"]) / 10
                print(f"    {registro['tag']} · ok_gate registrado {atraso:.1f} ms após ok_high")
        delta = {k: tx[k] - ta[k] for k in ta}
        partes = etapa(delta)
        exigir(sum(partes.values()) == delta["frame"], x["tag"])
        linhas.append(partes)
        espera.append(int(x["play_offer2"]) - int(a["play_offer2"]))
        decisao.append(int(x["play_decision"]) - int(a["play_decision"]))
        piso = tx["low"] - ta["high"] - delta["prepared"]
        teto = tx["high"] - ta["low"] - delta["prepared"]
        fim = delta["frame"] - delta["prepared"]
        depois.append((piso, fim, teto))
        print(f"  {cenario}{a['rep']} · " + " / ".join(f"{partes[k]/10:+.1f}" for k in marcos) +
              f" · total {delta['frame']/10:+.1f} · após PrepareAsync {fim/10:+.1f} "
              f"[{piso/10:+.1f}, {teto/10:+.1f}]")
    n = len(linhas)
    soma = {k: sum(parte[k] for parte in linhas) for k in marcos}
    print("  Soma · " + " / ".join(f"{soma[k]/10:+.1f}" for k in marcos) +
          f" · total {sum(soma.values())/10:+.1f}")
    print(f"  Média até Play {(soma['down']+soma['play'])/(10*n):+.2f} · "
          f"Play até decisão {soma['decision']/(10*n):+.3f} · "
          f"decisão até preparo concluído {sum(soma[k] for k in marcos[3:6])/(10*n):+.2f}")
    if cenario == "L":
        print(f"  Relógio interno · médias de Play até Lab2 {sum(espera)/n:+.2f}, "
              f"Lab2 até decisão {(sum(decisao)-sum(espera))/n:+.2f}, "
              f"Play até decisão {sum(decisao)/n:+.2f}")
    print(f"  Após PrepareAsync · média {sum(m for _,m,_ in depois)/(10*n):+.2f} · "
          f"mediana {median(m for _,m,_ in depois)/10:+.2f} · "
          f"X depois em {sum(lo>0 for lo,_,_ in depois)}/{n}, "
          f"antes em {sum(hi<0 for _,_,hi in depois)}/{n} fora da sobreposição")


def multifonte():
    t = tabela("trials", "tag")
    audit = tabela("audit", "tag")
    mov = tabela("motion", "tag")
    grupos = tabela("summary", "scenario", "build")
    pares = tabela("paired", "scenario", "rep")
    recortes = tabela("sensitivity", "scenario", "subset")
    exigir(list(t) == AX and t.keys() == audit.keys() == mov.keys(), "Ordem ou cobertura A/X")
    exigir((len(grupos), len(pares), len(recortes)) == (10,24,25), "Grupos ou pares A/X")
    for tag, r in t.items():
        conferir_ax(r, audit[tag], mov[tag])
    principal = [r for r in t.values() if r["group"] == "main"]
    avisos = [int(audit[r["tag"]]["pre_unknown"]) for r in principal if r["errors"]]
    atrasos = [tempo(r,"play_offer2") for r in principal if r["play_offer2"]]
    print(f"A/X · {len(principal)} principais, {len(t)-len(principal)} pilotos · "
          f"segunda oferta {min(atrasos):g}–{max(atrasos):g} ms após Play")
    print(f"Antes do OK, {sum(avisos)} pedidos sem rota em {len(avisos)} aberturas. "
          "Nenhum depois, nenhum erro do player.")
    for c in "ELDSF":
        duplas = []
        for v in "AX":
            sub = [r for r in principal if r["scenario"] == c and r["build"] == v]
            resumo = grupos[c,v]
            igual(resumo, "n", len(sub))
            for k in ("visible", "quality", "moved", "partial"):
                igual(resumo, k, sum(int(r[k]) for r in sub))
            igual(resumo, "errors", sum(bool(r["errors"]) for r in sub))
            for k in ("ok_frame", "ok_low", "ok_high", "play_decision", "play_frame", "decision_frame"):
                igual(resumo, k, median(tempo(r, k) for r in sub))
        print(f"{c} · medianas A {grupos[c,'A']['ok_frame']}, X {grupos[c,'X']['ok_frame']} ms")
        for i in range(1, 9 if c == "E" else 5):
            a, x = (t[f"{v}{c}r{i}"] for v in "AX")
            par = pares[c,str(i)]
            sinal = ordem(a, x, "ok_low", "ok_high")
            igual(par, "earlier", "overlap" if sinal == "=" else sinal)
            igual(par, "A", tempo(a, "ok_frame"))
            igual(par, "X", tempo(x, "ok_frame"))
            igual(par, "delta_ok_frame", tempo(x, "ok_frame")-tempo(a, "ok_frame"))
            igual(par, "delta_lower", tempo(x, "ok_low")-tempo(a, "ok_high"))
            igual(par, "delta_upper", tempo(x, "ok_high")-tempo(a, "ok_low"))
            duplas.append((a,x))
        conjuntos = {
            "all": duplas,
            "first_three_blocks": duplas[:6 if c == "E" else 3],
            "no_unhandled_request": [(a,x) for a,x in duplas if not a["errors"] and not x["errors"]],
            "order_AX": [(a,x) for a,x in duplas if AX.index(a["tag"]) < AX.index(x["tag"])],
            "order_XA": [(a,x) for a,x in duplas if AX.index(x["tag"]) < AX.index(a["tag"])],
        }
        for nome, sub in conjuntos.items():
            sensibilidade(sub, recortes[c,nome])
        if c in "EL":
            decompor(c, duplas)


PT = """
PEr0 TEr0 TLr0 PLr0 TLr1 PLr1 PEr1 TEr1 PLr2 TLr2 TEr2 PEr2
TEr3 PEr3 PLr3 TLr3 PEr4 TEr4 TLr4 PLr4 PEr5 TEr5 TLr5 PLr5
TEr6 PEr6 PLr6 TLr6 PLr7 TLr7 TEr7 PEr7 TLr8 PLr8 PEr8 TEr8
PEr9 TEr9 TEr10 PEr10
""".split()


def conferir_pt(r):
    tag = r["tag"]
    versao, cenario, i = tag[0], tag[1], int(tag[3:])
    grupo = "pilot" if i == 0 else "main" if i <= 8 else "extra"
    falhas = {"TEr3": 2505, "PEr8": 1656}
    pronta = cenario == "E"
    campos = dict(build=versao, scenario=cenario, rep=i, group=grupo, errors=0, post_unknown=0,
                  mode=22 if pronta else 23, rank1=int(not pronta), rank2=int(pronta),
                  web_width=1920, web_height=1080, cadence=85.0)
    for campo, esperado in campos.items():
        igual(r, campo, esperado)
    for campo in ("visible", "moved", "starts", "armed"):
        igual(r, campo, int(tag not in falhas))
    if tag in falhas:
        igual(r, "hold_app", falhas[tag])
        igual(r, "reason", "no_play")
        igual(r, "check_status", "no_play")
        for k in ("issue", "raw_tick", "ok_play", "ok_gate", "ok_frame", "ok_high", "ok_low", "width",
                  "position_ms", "served", "selected", "quality", "decoder"):
            igual(r, k, "")
        exigir(tempo(r, "observed") >= 48000 and int(r["peak_score"]) < 31, tag)
        return
    for campo, esperado in dict(check_status="ok", quality=1, source_ok=1, served=1 if pronta else 2,
                                selected=1 if pronta else 2, manual=0, first_in_list=0, recovery=1,
                                deadline=5000, partial=int(pronta)).items():
        igual(r, campo, esperado)
    formato(r, "2160", "video")
    imagem(r, ("ok_low", "ok_frame", "ok_high"), "width")
    exigir(0 <= tempo(r, "hold_app") < 700, tag)
    exigir((tempo(r, "play_decision") < tempo(r, "play_offer2")) == pronta, tag)
    exigir(min(int(r[k]) for k in ("peak_score", "first_score", "last_score")) >= 31, tag)
    for k in ("moving_strip_changed_pixels", "timecode_changed_pixels"):
        exigir(int(r[k]) > 0, tag)
    inicio, guardado, agora = (int(r[k]) for k in ("raw_tick","stored_tick","check_tick"))
    igual(r, "stored_tick", (inicio | 1) if versao == "P" else inicio)
    igual(r, "real_elapsed", (agora-inicio) % 2**32)
    calculado = (agora-guardado) % 2**32
    igual(r, "calculated_elapsed", calculado)
    antecipado = calculado == 2**32-1
    igual(r, "issue", int(antecipado))
    igual(r, "reason", "underflow" if antecipado else "position")
    exigir((int(r["position_ms"]) < 250) == antecipado, tag)
    if antecipado:
        igual(r, "real_elapsed", 0)
    for elo, fim, inicio in (("play_prepared","prepared","play"), ("after_prepared_gate","gate","prepared"),
                            ("gate_frame","frame","gate"), ("prepared_frame","frame","prepared"),
                            ("gate_swap","swapped","gate"), ("swapped_frame","frame","swapped")):
        igual(r, elo, tempo(r, "ok_"+fim) - tempo(r, "ok_"+inicio))


def par_pt(p, t, par):
    igual(par, "order", "PT" if PT.index(p["tag"]) < PT.index(t["tag"]) else "TP")
    igual(par, "pre_unknown", int(p["pre_unknown"])+int(t["pre_unknown"]))
    igual(par, "max_width", max(tempo(r,"width") for r in (p,t) if r["width"]))
    for v, r in (("P", p), ("T", t)):
        igual(par, v, r["ok_frame"])
        igual(par, "reason_"+v, r["reason"])
    if not (p["ok_frame"] and t["ok_frame"]):
        igual(par, "earlier", "incomplete")
        exigir(all(not par[k] for k in par if k.startswith(("paired_", "delta_", "ok_"))), p["tag"])
        return
    lo = tempo(t,"ok_low") - tempo(p,"ok_high")
    hi = tempo(t,"ok_high") - tempo(p,"ok_low")
    igual(par, "earlier", "P" if lo > 0 else "T" if hi < 0 else "overlap")
    igual(par, "paired_low", lo)
    igual(par, "paired_high", hi)
    for coluna in par:
        if coluna.startswith("delta_"):
            k = coluna[6:]
            igual(par, coluna, tempo(t,k)-tempo(p,k))
    for evento in ("ok_prepared", "ok_gate"):
        ajuste = tempo(t, evento)-tempo(p, evento)
        igual(par, evento+"_frame_low", lo-ajuste)
        igual(par, evento+"_frame_high", hi-ajuste)


def recorte_pt(pares, linha):
    completos = [p for p in pares if p["earlier"] != "incomplete"]
    contagem = Counter(p["earlier"] for p in pares)
    for k, esperado in (("pairs",len(pares)), ("complete",len(completos)), ("P_first",contagem["P"]),
                        ("T_first",contagem["T"]), ("overlap",contagem["overlap"]),
                        ("incomplete",contagem["incomplete"])):
        igual(linha, k, esperado)
    for k in linha:
        if k.startswith(("median_delta_", "mean_delta_")):
            funcao, campo = k.split("_",1)
            valores = [tempo(p, campo) for p in completos]
            resultado = "" if not valores else median(valores) if funcao == "median" else sum(valores)/len(valores)
            igual(linha, k, resultado)
        elif k in ("P", "T") or k.startswith(("paired_", "ok_")):
            igual(linha, k, median(tempo(p, k) for p in completos) if completos else "")


def gatilho():
    t = tabela("gatilho", "tag")
    pares = tabela("gatilho-pares", "group", "scenario", "rep")
    recortes = tabela("gatilho-recortes", "group", "scenario", "subset")
    exigir(list(t) == PT and len(pares) == 18 and len(recortes) == 15, "Cobertura P/T incorreta")
    for r in t.values():
        conferir_pt(r)
    for v, pares_ms, falhas in (("P",7,7), ("T",8,0)):
        boas = [r for r in t.values() if r["group"] == "main" and r["build"] == v and r["starts"] == "1"]
        exigir(len(boas) == 15 and sum(int(r["raw_tick"]) % 2 == 0 for r in boas) == pares_ms, v)
        exigir(sum(int(r["issue"]) for r in boas) == falhas, v)
        print(f"{v} · liberação antecipada em {falhas}/{len(boas)} reproduções, {pares_ms} inícios em ms par")
    for grupo, cenario, indices in (("main","E",range(1,9)), ("main","L",range(1,9)), ("extra","E",(9,10))):
        amostra = []
        for i in indices:
            par = pares[grupo,cenario,str(i)]
            par_pt(t[f"P{cenario}r{i}"], t[f"T{cenario}r{i}"], par)
            amostra.append(par)
        conjuntos = {"all": amostra}
        if grupo == "main":
            conjuntos.update(
                P_underflow=[p for p in amostra if p["reason_P"] == "underflow"],
                P_position=[p for p in amostra if p["reason_P"] == "position"],
                order_PT=[p for p in amostra if p["order"] == "PT"],
                order_TP=[p for p in amostra if p["order"] == "TP"],
                no_warnings=[p for p in amostra if int(p["pre_unknown"]) == 0],
                windows_upto_200ms=[p for p in amostra if tempo(p,"max_width") <= 200])
        for nome, parte in conjuntos.items():
            recorte_pt(parte, recortes[grupo,cenario,nome])
        total = recortes[grupo,cenario,"all"]
        print(f"{grupo} · {cenario} · {total['complete']}/{len(amostra)} pares completos · "
              f"T menos P {total['median_delta_ok_frame']} ms")


if __name__ == "__main__":
    try:
        uma_fonte()
        multifonte()
        gatilho()
    except (OSError, ValueError, KeyError, csv.Error) as erro:
        raise SystemExit(f"Conferência interrompida. {erro}") from erro
    print("As doze tabelas conferem. As falhas documentadas estão incluídas.")
