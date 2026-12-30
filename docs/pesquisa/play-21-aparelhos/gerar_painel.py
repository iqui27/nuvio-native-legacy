#!/usr/bin/env python3
"""Gere o painel local com python3 -B gerar_painel.py. Só a biblioteca padrão."""

import csv
from collections import Counter
from decimal import Decimal, ROUND_HALF_UP
from html import escape
from math import ceil, inf, isfinite
from pathlib import Path
from statistics import median

ROOT = Path(__file__).resolve().parent
LAB = ROOT.parents[2] / "tools/play-lab"
FAIXAS = LAB / "faixas"
TCL = {"A": "original_final", "G": "reparo_completo"}
GESTOS = {"E": ("Pela ficha", "ficha"), "Q": ("Volta rápida", "volta"), "W": ("Após a espera", "espera")}
CENARIOS = {
    "E": ("Prioridade pronta", "4K · recuperação ativa"),
    "L": ("Prioridade tardia", "4K · recuperação ativa"),
    "D": ("Configuração padrão", "4K · recuperação desligada"),
    "S": ("Uma fonte 4K", "Recuperação ativa"),
    "F": ("Uma fonte 1080p", "Recuperação ativa"),
}
AUSENTE = "Indisponível"


def ler(nome):
    with (ROOT / nome).open(encoding="utf-8-sig", newline="") as arquivo:
        return list(csv.DictReader(arquivo))


def valor(r, chave):
    try:
        n = float(r.get(chave, ""))
        return n if isfinite(n) and n >= 0 else None
    except (TypeError, ValueError):
        return None


def med(amostras, chave):
    tempos = [v for r in amostras if (v := valor(r, chave)) is not None]
    return median(tempos) if tempos else None


def inteiro(n):
    return int(Decimal(str(round(n, 5))).quantize(Decimal(1), rounding=ROUND_HALF_UP))


def seg(n):
    if n is None or not isfinite(n):
        return "—"
    return f"{inteiro(n)/1000:.3f}".replace(".", ",") + " s"


def intervalo(a, b):
    if a is None:
        return "—"
    if b == inf:
        return "Mais de " + seg(a)
    if b is None:
        return "—"
    return seg(a)[:-2] + "–" + seg(b)


def contagem(validas, total):
    return f"{validas}/{total}" if total else "—"


def tabela(titulo, colunas, linhas, compacta=False):
    if not linhas:
        return f'<p>{AUSENTE}</p>'
    cabecalho = "".join(f'<th scope="col">{escape(c)}</th>' for c in colunas)
    corpo = []
    for linha in linhas:
        rotulo, *valores = [escape(str(c)) for c in linha]
        corpo.append(f'<tr><th scope="row">{rotulo}</th>' +
                     "".join(f"<td>{c}</td>" for c in valores) + "</tr>")
    classe = "wrap compact" if compacta else "wrap"
    return (f'<div class="{classe}" tabindex="0" role="region" aria-label="{escape(titulo)}">'
            f'<table><caption>{escape(titulo)}</caption><thead><tr>{cabecalho}</tr></thead>'
            f'<tbody>{"".join(corpo)}</tbody></table></div>')


def detalhes(titulo, conteudo):
    return f'<details><summary>{escape(titulo)}</summary>{conteudo}</details>'


def escolha(nome, legenda, opcoes):
    controles, paineis, regras = [], [], []
    for i, (rotulo, conteudo) in enumerate(opcoes):
        chave = f"{nome}-{i}"
        marcado = " checked" if i == 0 else ""
        controles.append(f'<input type="radio" name="{nome}" id="{chave}"{marcado}>'
                         f'<label for="{chave}">{escape(rotulo)}</label>')
        regras.append(f'#{chave}:checked~.p-{chave}' + '{display:block}')
        paineis.append(f'<div class="view p-{chave}"><h4>{escape(rotulo)}</h4>{conteudo}</div>')
    estilo = "".join(regras)
    html = (f'<fieldset><legend>{escape(legenda)}</legend>'
            f'{"".join(controles)}{"".join(paineis)}</fieldset>')
    return html, estilo


def grafico(grupos, builds, teto_min=4000):
    """Uma escala comum por gráfico, mediana de tempos e fração usada por braço."""
    tempos = [n for _, _, dados in grupos for n, _, _ in dados if n is not None]
    teto = max(teto_min, ceil(max(tempos, default=0)/1000)*1000)
    linhas = []
    for titulo, contexto, dados in grupos:
        barras = []
        for v, (tempo, usados, total) in zip(builds, dados):
            tamanho = 100*tempo/teto if tempo is not None else 0
            referencia = "Controle" if builds in ("AX", "RI", "RJ", "UK") else "Original"
            nome = referencia if v == builds[0] else "Integrada" if builds in ("RI", "RJ", "UK") else "Candidata"
            valor_s = seg(tempo) if tempo is not None else AUSENTE
            barras.append(f'<div class="lane {"base" if v == builds[0] else "nova"}">'
                          f'<span class="arm">{nome} {v}</span>'
                          f'<span class="sample" title="Válidas sobre registradas">{contagem(usados,total)}</span>'
                          f'<span class="track" aria-hidden="true"><i style="width:{tamanho:.3f}%"></i></span>'
                          f'<strong>{valor_s}</strong></div>')
        a, b = (p[0] for p in dados)
        delta = "Sem par"
        if a is not None and b is not None:
            delta = delta_ms(b-a)
        linhas.append(f'<div class="comparison"><div class="context"><b>{escape(titulo)}</b>'
                      f'<small>{escape(contexto)}</small></div><div>{"".join(barras)}</div>'
                      f'<div class="difference"><span>{builds[1]} − {builds[0]}</span><b>{delta}</b></div></div>')
    return (f'<div class="scale">Medianas · escala de 0 a {teto//1000} s'
            f'<span>Usadas / registradas</span></div>{"".join(linhas)}')


def tcl_formato(r, grava=False):
    chaves = ("formato", "frequencia") if grava else ("tamanho", "hz")
    comum = (r.get(chaves[0]) == "1920x1080" and valor(r, chaves[1]) == 48000
             and r.get("audio") == "audio/ac3" and valor(r, "canais") == 6
             and valor(r, "duracao_ms") == 634533)
    return comum and (grava or (r.get("video") == "video/avc" and valor(r, "fps") == 30
                                and r.get("hdr") == "none"))


def tcl_ok(r):
    return r.get("estado") == "ok" and valor(r, "apresentacao_ms") is not None and tcl_formato(r)


def tcl_estado(r):
    if tcl_ok(r):
        return "Válida"
    return {"tecla_ambigua": "Tecla ambígua", "sem_quadro_20s": "Sem quadro em 20 s",
            "ok": "Formato ou tempo divergente"}.get(r.get("estado"), r.get("estado") or AUSENTE)


def tcl_superficie(dados):
    base = [r for r in dados if r.get("versao") in TCL and r.get("serie") == TCL[r["versao"]]
            and r.get("gesto") in GESTOS]
    pares = {g: [[r for r in base if r["gesto"] == g and r["versao"] == v] for v in TCL] for g in GESTOS}
    metricas = (
        ("Camada de vídeo", "apresentacao_ms", "Primeira apresentação da camada de vídeo. A interface ainda pode cobrir o filme."),
        ("Segunda imagem", "segunda_ms", "Do OK à segunda apresentação distinta. A primeira pode ficar parada enquanto o player se prepara."),
        ("Quatro quadros", "sequencia_ms", "Início de quatro apresentações seguidas no ritmo esperado. É um indício de movimento."),
        ("Aviso do player", "player_ms", "O aviso do player pode anteceder a apresentação. Use a conferência visual para identificar o filme."),
        ("Player pronto", "pronto_ms", "Quando o Media3 informou que podia reproduzir. Na retomada de um preparo, o vídeo pode ainda levar quase um segundo para aparecer."),
    )
    opcoes = []
    for rotulo, campo, explicacao in metricas:
        grupos = []
        for g, (titulo, _) in GESTOS.items():
            resultado, esperas = [], []
            for bloco in pares[g]:
                aceitas = [r for r in bloco if tcl_ok(r) and valor(r, campo) is not None]
                resultado.append((med(aceitas, campo), len(aceitas), len(bloco)))
                esperas.append(seg(med(aceitas, "espera_ms")))
            grupos.append((titulo, "Antes do OK · A e G\n" + " / ".join(esperas), resultado))
        opcoes.append((rotulo, f'<p class="explain">{explicacao}</p>' + grafico(grupos, "AG")))
    chart, css = escolha("tcl", "Marco do tempo", opcoes)
    ocorrencias, tabelas = [], []
    for v in TCL:
        amostras = [r for r in base if r["versao"] == v]
        falhas = Counter(tcl_estado(r) for r in amostras if not tcl_ok(r))
        total = len(amostras)
        n = sum(map(tcl_ok, amostras))
        texto = f"{n} válidas em {total} registradas" if total else AUSENTE
        if falhas:
            texto += ". " + ", ".join(f"{q} com {motivo.lower()}" if motivo.startswith("Tecla") else f"{q} {motivo.lower()}" for motivo, q in falhas.items())
        if 0 < total < 30:
            texto += f". Sem registro para {30-total} de 30 aberturas previstas"
        ocorrencias.append(f"<li><b>{v}</b> · {escape(texto)}.</li>")
    for g, (nome, _) in GESTOS.items():
        linhas = [(r["ensaio"], tcl_estado(r), *(seg(valor(r,c)) for c in
                   ("espera_ms","pronto_ms","player_ms","apresentacao_ms","segunda_ms","intervalo_ms","sequencia_ms")),
                   {"adotado":"Sim", "sem_sinal":"Sem sinal"}.get(r["preparo"],"—"))
                  for bloco in pares[g] for r in bloco]
        tabelas.append(tabela(nome, ["Ensaio", "Estado", "Antes do OK", "Pronto", "Aviso", "Camada", "Segunda", "Intervalo", "Sequência", "Pré-carga"], linhas))
    return (chart + f'<ul class="quality">{"".join(ocorrencias)}</ul>'
            '<p class="note">Cada barra parte do OK registrado pelo Android. O tempo antes do OK mede a espera desde a reabertura da ficha ou a tecla Voltar. '
            'A rodada final da original perdeu parte de um lote por interrupção de rede. As medições extras e as versões intermediárias ficam de fora. '
            'O cálculo das diferenças precede o arredondamento das medianas ao milissegundo. Poucos milissegundos de diferença não demonstram ganho.</p>'
            + detalhes("Ver tentativas da TCL", "".join(tabelas))), css


def visual_ok(r):
    a, b = valor(r, "primeira_cena_ms"), valor(r, "cena_nitida_ms")
    return tcl_formato(r, True) and a is not None and b is not None and a <= b


def ate_dois_segundos(aberturas, gravacoes):
    linhas = []
    for g, (titulo, condicao) in GESTOS.items():
        camadas, cenas = [], []
        for versao, serie in TCL.items():
            bloco = [r for r in aberturas if r["serie"] == serie and r["versao"] == versao and r["gesto"] == g]
            filmadas = [r for r in gravacoes if r["serie"] == serie and r["versao"] == versao
                        and r["condicao"] == condicao]
            camadas.append(contagem(sum(tcl_ok(r) and valor(r, "apresentacao_ms") <= 2000 for r in bloco),
                                     len(bloco)))
            cenas.append(contagem(sum(visual_ok(r) and valor(r, "primeira_cena_ms") <= 2000 for r in filmadas),
                                   len(filmadas)))
        linhas.append((titulo, *camadas, *cenas))
    return (tabela("Confirmações em até 2 s após o OK",
                   ["Gesto", "Camada A", "Camada G", "Cena A", "Cena G"], linhas, compacta=True)
            + '<p class="note">O denominador inclui todas as tentativas registradas no bloco, inclusive as inconclusivas. '
            'O traço indica que não houve gravação comparável. Os dois experimentos usam cliques diferentes. '
            'A confirmação em dois segundos não comprova os 30 segundos de reprodução estável.</p>')


def reserva_tcl(aberturas):
    grupos = {nome: [] for nome in ("Sem sinal de adoção", "Adotado sem reserva", "Adotado com reserva",
                                    "Reserva desconhecida")}
    for r in aberturas:
        if r.get("serie") != TCL["G"] or r.get("versao") != "G":
            continue
        ms = valor(r, "buffer_ms")
        if r.get("preparo") != "adotado":
            nome = "Sem sinal de adoção"
        elif ms is None:
            nome = "Reserva desconhecida"
        else:
            nome = "Adotado com reserva" if ms > 0 else "Adotado sem reserva"
        grupos[nome].append(r)
    linhas = []
    for nome, grupo in grupos.items():
        if not grupo:
            continue
        ok = [r for r in grupo if tcl_ok(r)]
        rapidas = sum(valor(r, "apresentacao_ms") <= 2000 for r in ok)
        linhas.append((nome, seg(med(grupo, "buffer_ms")), seg(med(grupo, "espera_ms")),
                       seg(med(ok, "apresentacao_ms")), seg(med(ok, "intervalo_ms")),
                       contagem(rapidas, len(grupo))))
    if not linhas:
        return ""
    return detalhes("Quanto vídeo estava pronto no instante do OK?",
                    tabela("TCL · versão G · medianas por estado do preparo",
                           ["Preparo", "Mídia pronta", "Antes do OK", "Camada", "Até a segunda", "Em até 2 s"],
                           linhas, compacta=True)
                    + '<p>Uma conexão em uso pode ainda não ter vídeo pronto. A última coluna conta a primeira '
                    'apresentação da camada em até 2 s. O intervalo até a segunda é medido em cada tentativa.</p>'
                    '<p class="note">Só G registrou a duração de mídia disponível. Toda reserva positiva ocorreu '
                    'após uma permanência longa na ficha. Esse recorte não isola o efeito da reserva. '
                    'A falta de registro não equivale a zero.</p>')


def tcl_pares_espera(dados, versao):
    """Q e W consecutivos da mesma série, lote, dupla de posições e número de repetição."""
    grupos = {}
    for r in dados:
        if (r.get("serie") != TCL[versao] or r.get("versao") != versao
                or r.get("gesto") not in ("Q", "W")):
            continue
        ordem = int(r["ordem"])
        if ordem not in (2, 3, 4, 5) or not r["ensaio"].startswith("P" + versao + r["gesto"]):
            raise ValueError("Posição ou nome inesperado na volta à ficha")
        grupo = grupos.setdefault((r["lote"], ordem // 2), {})
        if (r["gesto"] in grupo or any(t["ensaio"][3:] != r["ensaio"][3:]
                                      or int(t["ordem"]) == ordem for t in grupo.values())):
            raise ValueError("Par de volta à ficha inconsistente")
        grupo[r["gesto"]] = r
    pares = []
    for grupo in grupos.values():
        if not all(g in grupo and tcl_ok(grupo[g]) and valor(grupo[g], "espera_ms") is not None
                   and valor(grupo[g], "sequencia_ms") is not None for g in ("Q", "W")):
            continue
        q, w = grupo["Q"], grupo["W"]
        espera = valor(w, "espera_ms") - valor(q, "espera_ms")
        apos = valor(w, "sequencia_ms") - valor(q, "sequencia_ms")
        pronto = None
        if all(valor(t, "pronto_ms") is not None for t in (q, w)):
            pronto = espera + valor(w, "pronto_ms") - valor(q, "pronto_ms")
        pares.append((q["ensaio"], w["ensaio"], "QW" if int(q["ordem"]) < int(w["ordem"]) else "WQ",
                      espera, apos, espera + apos, pronto))
    return len(grupos), pares


def tcl_antes_do_ok(dados):
    resumo, detalhe = [], []
    for v in TCL:
        total, pares = tcl_pares_espera(dados, v)
        if not total:
            continue
        resumo.append((v, contagem(len(pares), total),
                       *(delta_ms(median(p[i] for p in pares) if pares else None) for i in (3, 4, 5)),
                       contagem(sum(p[5] > 0 for p in pares), len(pares))))
        detalhe.extend((q, w, ordem, *(delta_ms(t) for t in tempos)) for q, w, ordem, *tempos in pares)
    if not resumo:
        return ""
    return detalhes("O que acontece se contar a espera anterior ao OK",
                    tabela("Medianas das diferenças · espera longa menos volta rápida",
                           ["Versão", "Pares usados / iniciados", "Antes do OK", "OK até sequência",
                            "Desde Voltar¹", "Mais tarde¹"], resumo)
                    + '<p class="note">¹ Estimativa por tentativa. A espera entre Voltar e o registro de OK '
                      'é somada ao intervalo do evento de OK até o início de quatro apresentações seguidas. '
                      'O registro e o evento podem diferir. A última coluna abaixo confere a prontidão do player '
                      'no mesmo relógio de Voltar. Não equivale à cena visível. As medianas não se somam.</p>'
                    + tabela("Q é a volta rápida. W acrescenta cinco segundos antes de confirmar.",
                             ["Q", "W", "Ordem", "Antes do OK", "OK até sequência", "Desde Voltar¹",
                              "Voltar até pronto"], detalhe))


def resumo_aparelhos(gravacoes, curtas, tizen_serie, versoes="RJ"):
    """Mesmo marco de cada estudo. Medianas por versão e denominador de todos os OK."""
    def celula(tempo, prazo):
        return f"<td><strong>{escape(tempo)}</strong><small>{escape(prazo)} em até 2 s</small></td>"

    def linha(ancora, titulo, marco, medidas):
        return (f'<tr><th scope="row"><a href="#{ancora}">{escape(titulo)}</a>'
                f'<small>{escape(marco)}</small></th>' + "".join(medidas) + "</tr>")

    medidos = []
    for v, serie in TCL.items():
        g = [r for r in gravacoes if r["versao"] == v and r["serie"] == serie and r["condicao"] == "ficha"]
        ok = [r for r in g if visual_ok(r)]
        cedo = sum(valor(r, "primeira_cena_ms") <= 2000 for r in ok)
        medidos.append(celula(seg(med(ok, "primeira_cena_ms")), contagem(cedo, len(g))))
    linhas = [linha("android", "TCL · Ficha", "Primeira cena", medidos)]
    medidos = []
    for v in "AB":
        g = [r for r in curtas if r["versao"] == v and r["entrada"] == "Continue" and r["etapa"] == "repeticao"]
        cedo = sum(lg_ok(r) and credito(r)[1] <= 2000 for r in g)
        medidos.append(celula(intervalo(*med_credito(g)), contagem(cedo, len(g))))
    linhas.append(linha("lg", "LG C9 · Continuar", "Crédito legível", medidos))

    for c in "DE":
        grupo, _, pares = tizen_grupo(tizen_serie, c, tizen_abertura, versoes)
        medidos = []
        for i, arm in enumerate(versoes):
            tentativas = [r for r in grupo if r["arm"] == arm]
            prazo = tizen_intervalo(tizen_meta(tentativas, 2000)[:2], len(tentativas))
            medidos.append(celula(seg(med([p[i] for p in pares], "pc_imagem_ms")), prazo))
        linhas.append(linha("tizen", "Tizen · " + CENARIOS[c][0], "Emulador · Padrão em movimento", medidos))
    return ('<div class="wrap panorama" tabindex="0" role="region" aria-label="Comparação por aparelho">'
            '<table><caption>Medianas do OK à imagem e cliques dentro da meta</caption>'
            '<thead><tr><th scope="col">Ensaio</th><th scope="col">Referência</th>'
            '<th scope="col">Candidata</th></tr></thead><tbody>' + "".join(linhas) + '</tbody></table></div>')


def destaque(aberturas, gravacoes):
    camada, cena = [], []
    for v, serie in TCL.items():
        ensaios = [r for r in aberturas if r.get("serie") == serie and r.get("versao") == v
                   and r.get("gesto") == "E" and tcl_ok(r)]
        videos = [r for r in gravacoes if r.get("serie") == serie and r.get("versao") == v
                  and r.get("condicao") == "ficha" and visual_ok(r)]
        if not ensaios or not videos:
            return ("Compare as versões em cada aparelho. As medições usam marcos diferentes. "
                    "Abra as tentativas para conferir tempos e falhas.")
        camada.append(med(ensaios, "apresentacao_ms"))
        cena.append(med(videos, "primeira_cena_ms"))

    def diferenca(valores):
        ms = inteiro(valores[1]-valores[0])
        return f"{abs(ms)} ms {'antes' if ms < 0 else 'depois'}" if ms else "no mesmo tempo"

    return (f"Na TCL, ao abrir pela ficha, a candidata apresentou a camada de vídeo <strong>{diferenca(camada)}</strong>. "
            f"Nas gravações, a primeira cena apareceu <strong>{diferenca(cena)}</strong>. "
            "São medianas de séries independentes.")


def tcl_visual(dados):
    base = [r for r in dados if r.get("versao") in TCL and r.get("serie") == TCL[r["versao"]]]
    comparacao, registros, tempo_ficha = [], [], []
    for nome, cond in GESTOS.values():
        linhas = [r for r in base if r.get("condicao") == cond]
        if not linhas:
            continue
        for v in TCL:
            braco = [r for r in linhas if r["versao"] == v]
            validas = [r for r in braco if visual_ok(r)]
            if cond == "ficha":
                tempo_ficha.append(med(validas, "reabertura_ate_ok_ms"))
            resumo = [seg(med(validas, c)) if validas else AUSENTE for c in ("primeira_cena_ms","cena_nitida_ms")]
            comparacao.append((nome, "Original A" if v == "A" else "Candidata G",
                               contagem(len(validas), len(braco)), *resumo))
            for r in braco:
                registros.append((r["ensaio"], nome, "Válida" if r in validas else "Fora da mediana",
                                  seg(valor(r,"reabertura_ate_ok_ms")),
                                  intervalo(valor(r,"ultimo_negativo_ms"),valor(r,"primeira_cena_ms")),
                                  intervalo(valor(r,"anterior_nitido_ms"),valor(r,"cena_nitida_ms")),
                                  {"1":"Sim","0":"Não"}.get(r.get("adotado"),"—")))
    espera = ""
    if len(tempo_ficha) == 2 and all(n is not None for n in tempo_ficha):
        espera = (f'<p class="note">Nas gravações pela ficha, a espera mediana <b>antes do OK</b> foi de '
                  f'{seg(tempo_ficha[0])} em A e {seg(tempo_ficha[1])} em G. Essa diferença pode afetar a pré-carga. '
                  'As medianas incluem todas as gravações válidas, mesmo quando o player não aproveitou a pré-carga.</p>')
    fichas = [r for r in base if r["condicao"] == "ficha" and visual_ok(r)]
    cruzamento = [(r["ensaio"], *[seg(valor(r, coluna)) for coluna in
                   ("apresentacao_ms", "segunda_ms", "intervalo_ms", "primeira_cena_ms", "cena_nitida_ms")])
                  for r in fichas]
    return ('<h3>Quando o filme ficou visível</h3>'
            '<p>Em outra série, a tela gravada permite identificar a primeira cena e o momento em que ela fica nítida. '
            'A gravação pode afetar o desempenho. Os valores abaixo usam a primeira captura positiva de cada marco.</p>' + espera
            + tabela("Medianas das gravações",["Gesto","Versão","Usadas / total","Primeira cena","Cena nítida"],comparacao,compacta=True)
            + '<p class="note">Somente A final e G, em 1080p com AC-3 de seis canais. A nitidez aqui indica a legibilidade da abertura do filme. '
            'Não mede a definição do painel. Um comando Home externo chegou depois da imagem na terceira gravação pela ficha de A. A segunda série terminou ali, com duas gravações após espera em A.</p>'
            + detalhes("Comparar a camada e a cena no mesmo clique",
                       tabela("Ficha · Intervalo entre a primeira e a segunda apresentação",
                              ["Ensaio","Camada","Segunda","Intervalo","Primeira cena","Cena nítida"], cruzamento)
                       + '<p class="note">O restante dos tempos parte do OK. Os dois relógios podem diferir em alguns milissegundos. '
                       'Em PAV35 a gravação registrou a cena, mas a medição da camada foi interrompida.</p>')
            + detalhes("Ver intervalos de cada gravação",tabela("Última captura negativa até a primeira positiva",
                       ["Ensaio","Gesto","Estado","Antes do OK","Primeira cena","Cena nítida","Pré-carga"],registros)))

def credito(r):
    # A captura negativa final só dá um limite inferior. Preservar sua posição
    # na ordenação para não reduzir artificialmente a mediana do grupo.
    censura = valor(r, "credito_censurado_direita_ms")
    if censura is not None:
        return censura, inf
    inicio, fim = valor(r, "credito_min_ms"), valor(r, "credito_max_ms")
    if inicio is not None and fim is not None and inicio <= fim:
        return inicio, fim
    return None, None


def lg_ok(r):
    return (credito(r)[0] is not None and valor(r,"largura") == 4096 and valor(r,"altura") == 1744
            and r.get("codec") == "H264" and valor(r,"fps") == 24 and r.get("hdr") == "none"
            and r.get("audio") == "AC-3" and valor(r,"canais") == 2 and r.get("idioma") == "en"
            and valor(r,"duracao_ms") == 888000)


def med_credito(rows):
    limites = [credito(r) for r in rows if lg_ok(r)]
    return tuple(median(coluna) for coluna in zip(*limites)) if limites else (None, None)


def pausa(r):
    n = valor(r, "segunda_espera_ms")
    parcial = r.get("segunda_espera_censurada") == "1"
    if parcial:
        return "Em curso" if not n else "≥ " + seg(n)
    return "Nenhuma" if n == 0 else seg(n)


def lg(dados):
    amostras = [r for r in dados if r.get("entrada") == "Continue" and r.get("etapa") == "repeticao"]
    if not amostras:
        return "<p>Sem medições de Continuar disponíveis.</p>"
    limites, tentativas, rotas = [], [], []
    for v in "AB":
        bloco = [r for r in amostras if r.get("versao") == v]
        aceitas = [r for r in bloco if lg_ok(r)]
        lo, hi = med_credito(aceitas)
        pausas = sum((valor(r, "segunda_espera_ms") or 0)>0 or r.get("segunda_espera_censurada")=="1" for r in aceitas)
        observadas = sum(credito(r)[1] != inf for r in aceitas)
        limites.append((v,lo,hi,len(aceitas),len(bloco),pausas,observadas))
        for r in bloco:
            tentativas.append((r["rodada"].replace("-Sintel-","-"), r["rota"].capitalize(),
                               intervalo(*credito(r)), pausa(r), "Incluída" if lg_ok(r) else "Fora da mediana"))
        for rota in ("ficha preparada","fonte guardada"):
            sub = [r for r in aceitas if r["rota"] == rota]
            rotas.append((v,rota.capitalize(),len(sub),intervalo(*med_credito(sub))))
    fim = max([20000]+[ceil(n/5000)*5000 for v,lo,hi,*_ in limites
                        for n in (lo,hi) if n is not None and isfinite(n)])
    barras = []
    for v,lo,hi,n,total,pausas,observadas in limites:
        texto = "Original A" if v == "A" else "Candidata B"
        if lo is None:
            barras.append(f'<p>{texto} · {AUSENTE}</p>')
            continue
        a, b = 100*lo/fim, 100*min(hi,fim)/fim
        barras.append(f'<div class="range {"base" if v=="A" else "nova"}">'
                      f'<b>{texto}</b><div class="track" aria-hidden="true">'
                      f'<i style="left:{a:.3f}%;width:{b-a:.3f}%"></i></div><strong>{intervalo(lo,hi)}</strong>'
                      f'<small>{n}/{total} usadas · Crédito legível em {observadas}/{n} · Nova pausa em {pausas}/{n}</small></div>')
    return (f'<div class="scale">Intervalo da mediana · de 0 a {fim//1000:g} s</div>{"".join(barras)}'
            '<p class="note">As barras mostram os limites da mediana entre capturas. Em A-R8 o crédito ainda não estava visível aos '
            '20,730 s. Essa tentativa entra no cálculo com o limite superior aberto. Em B-R6 houve pelo menos 8,232 s de pausa '
            'após o crédito. A recuperação espontânea ficou sem confirmação.</p>'
            '<p>A candidata B rodou antes de A. Houve mais fichas preparadas em A, com diferentes condições de rede. '
            'O ensaio não isola o efeito da versão. O vídeo manteve 4096 × 1744, H.264 a 24 fps e áudio AC-3 em inglês, estéreo.</p>'
            + detalhes("Ver rotas, intervalos e pausas da LG",
                       tabela("Condições da retomada",["Versão","Rota","Usadas","Crédito legível"],rotas)
                       + tabela("Aberturas por Continuar",["Rodada","Rota","Crédito legível","Nova pausa","Situação"],tentativas)
                       + '<p class="note">“Em curso” indica que a pausa continuava no fim da observação. A e B designam as versões desta TV.</p>'))


def lg_inicio(curtas, longas, sondas):
    if not sondas:
        return ""
    registros = curtas + [r for r in longas if r["resultado"] in ("video_4K", "video_1080p")]
    por_id = {r["rodada"]: r for r in registros}
    if len(por_id) != len(registros) or Counter(r["rodada"] for r in sondas) != Counter(por_id.keys()):
        raise ValueError("Correspondência incompleta ou repetida entre os dois registros da LG")
    linhas = []
    iniciais, quadros = [], []
    for s in sondas:
        r = por_id[s["rodada"]]
        if (s["sonda_bytes"] != "0" or s["tamanho_sonda"] != "-1"
                or s["load_completed_ms"] != r["carga_ms"]):
            raise ValueError("Resultado de sonda ou duração de carga divergente na LG")
        if r["versao"] == "A":
            if any(v for k, v in s.items() if k.startswith("qoe_")):
                raise ValueError("A referência LG não tem a instrumentação da candidata")
            continue
        inicio, quadro, parada = (valor(s, "qoe_" + k + "_ms") for k in ("carga", "quadro", "parada"))
        if (s["qoe_pedido_ms"] != "0" or inicio is None or quadro is None or inicio >= quadro
                or s["qoe_estimado_ms"] != s["qoe_quadro_ms"] or (parada is not None and parada < quadro)
                or (valor(s, "qoe_preparo_ms") is not None) != (r["rota"] == "ficha preparada")):
            raise ValueError("Marcos da abertura LG incompatíveis")
        if r.get("etapa") != "repeticao":
            if s["qoe_estavel_ms"] != r["evento_estavel_ms"]:
                raise ValueError("Estabilidade da LG divergente na sessão longa")
            continue
        if (parada is not None) != ((valor(r, "segunda_espera_ms") or 0) > 0 or r["segunda_espera_censurada"] == "1"):
            raise ValueError("Pausa divergente nos registros da LG")
        iniciais.append(inicio)
        quadros.append(quadro)
        linhas.append((r["rodada"].replace("-Sintel-", "-"), f"{inicio:g} ms",
                       seg(valor(s, "load_completed_ms")), seg(quadro),
                       seg(parada - quadro) if parada is not None else "Não registrada"))
    if not iniciais:
        return ""
    return (f'<p>Na candidata B, o pedido interno iniciou a carga em '
            f'<strong>{min(iniciais):g} a {max(iniciais):g} ms</strong> nos {len(iniciais)} '
            f'casos curtos. O aviso de imagem estimada chegou em {seg(median(quadros))} na mediana. '
            f'A sonda inicial registrou zero bytes em {len(sondas)} aberturas de Sintel, incluindo as longas.</p>'
            + tabela("Eventos de B · o primeiro sinal de vídeo ainda não comprova a cena",
                     ["Rodada", "Pedido até carga", "Duração da carga interna", "Pedido até imagem estimada",
                      "Estimativa até a nova pausa"], linhas)
            + '<p class="note">O início da carga marca a entrega ao caminho de reprodução. A duração interna '
              'inclui a sonda e termina em loadCompleted. O serviço pode aceitar o pedido muito antes de completar '
              'a carga. A imagem estimada e o marcador de avanço do player usam critérios diferentes.</p>')


def lg_etapas(curtas, longas, sondas=()):
    """Mantém os três relógios separados e contabiliza esperas em curso."""
    if not curtas and not longas:
        return ""
    fases, pausas, aberturas = [], [], []
    perto = 0
    for versao in "AB":
        grupo = [r for r in curtas if r.get("versao") == versao and r.get("etapa") == "repeticao"
                 and r.get("entrada") == "Continue" and lg_ok(r)]
        if not grupo:
            continue
        ate_tocar, ate_marcador = [], []
        for r in grupo:
            pronto, tocando, marcador = (valor(r, k) for k in ("pronto_ms", "tocando_ms", "quadro_app_ms"))
            if None in (pronto, tocando, marcador) or not pronto <= tocando <= marcador:
                raise ValueError("Ordem inválida dos marcos do player LG")
            ate_tocar.append(tocando - pronto)
            ate_marcador.append(marcador - tocando)
            if (valor(r, "segunda_espera_ms") or 0) > 0 or r["segunda_espera_censurada"] == "1":
                pos, saldo = (valor(r, k) for k in ("posicao_segunda_espera_s", "reserva_segunda_espera_s"))
                if pos is None or saldo is None:
                    raise ValueError("Pausa da LG sem posição ou reserva")
                perto += Decimal(r["posicao_segunda_espera_s"]) + Decimal(r["reserva_segunda_espera_s"]) == 3
                pausas.append((r["rodada"].replace("-Sintel-", "-"), seg(pos * 1000), seg(saldo * 1000),
                               seg((pos + saldo) * 1000), pausa(r)))
        fases.append((versao, len(grupo), seg(med(grupo, "pronto_ms")), seg(median(ate_tocar)),
                      seg(median(ate_marcador)), seg(med(grupo, "quadro_app_ms"))))
    for r in longas:
        viu = r["resultado"] in ("video_4K", "video_1080p")
        if not viu:
            continue
        resp, fim = valor(r, "ok_ate_resposta_min_ms"), valor(r, "ok_ate_resposta_max_ms")
        if resp is None or fim is None or resp > fim:
            raise ValueError("Resposta do serviço da LG sem intervalo válido")
        correto = ((r["resultado"] == "video_4K" and lg_ok(r)) or
                   (r["resultado"] == "video_1080p" and valor(r, "largura") == 1920
                    and valor(r, "altura") == 1080 and r["audio"] == "AAC"))
        if not correto:
            raise ValueError("Formato divergente no acompanhamento da LG")
        aberturas.append((r["rodada"].replace("-Sintel-", "-"), "4K" if r["resultado"] == "video_4K" else "1080p",
                          intervalo(resp, fim), seg(valor(r, "carga_ms")), seg(valor(r, "quadro_app_ms")),
                          "Sim" if r["sem_pausa_30s"] == "1" else "Sem confirmação"))
    return (f'<p>Em <strong>{perto} de {len(pausas)} pausas</strong> nas aberturas por Continuar, '
            'a posição somada à reserva apontou para o segundo 3 do filme. Os dados vêm do último '
            'limite informado pelo player e têm precisão de décimos de segundo.</p>'
            + detalhes("Ver onde a LG esperou e como avançou nas sessões longas",
                       lg_inicio(curtas, longas, sondas)
                       + tabela("Medianas dos relógios internos da abertura por Continuar",
                              ["Versão", "Casos", "Até pronto", "Pronto até tocar", "Tocar até marcador",
                               "Até marcador"], fases)
                       + '<p class="note">Calculamos os intervalos por tentativa. A soma das medianas pode '
                         'diferir da mediana do total. O marcador estima o avanço da reprodução.</p>'
                       + tabela("Nova espera após tocar · dados da série curta",
                                ["Rodada", "Posição", "Reserva", "Fim informado", "Pausa"], pausas)
                       + tabela("Acompanhamento por mais de um minuto · sem misturar formatos",
                                ["Rodada", "Formato", "OK até resposta da LG", "Carga interna",
                                 "Marcador do player", "30 s sem pausa após o crédito"], aberturas)
                       + '<p class="note">O registro de carga mede o trabalho do backend. O intervalo de resposta '
                         'começa no envio do OK. Os relógios têm origens diferentes. A única sessão longa em 4K '
                         'parou aos 53,928 s por 4,720 s. Das oito tentativas adicionais, três exibiram aviso de '
                         'duração e uma falhou antes de tocar.</p>'))


def tizen_ok(r):
    esperado = "1920x1080" if r.get("scenario") == "F" else "3840x2160"
    referencia = "2" if r.get("scenario") == "L" else "1"
    return (r.get("visible") == r.get("moved") == r.get("quality") == "1" and r.get("decoder") == esperado
            and r.get("video") == "h264" and valor(r,"fps") == 24 and r.get("audio") == "2|aac"
            and r.get("served") == r.get("selected") == referencia and r.get("manual") == "0"
            and valor(r,"ok_frame") is not None)


def fases_tizen(base):
    marcos = ("ok_play", "ok_decision", "ok_prepared", "ok_frame")
    rotulos = ("OK até Play", "Escolha da fonte", "Até o fim do preparo", "Até a imagem")
    linhas, blocos = [], []
    for c, nome in (("E", "Pronta"), ("L", "Tardia")):
        for v in "AX":
            grupo = [r for r in base if r["scenario"] == c and r["build"] == v]
            fases, confirmadas, duvidas = [], 0, 0
            for r in grupo:
                if not tizen_ok(r):
                    continue
                infimo, teto = valor(r,"ok_low"), valor(r,"ok_high")
                pontos = [0] + [valor(r,k) for k in marcos]
                if None in pontos or infimo is None or teto is None:
                    continue
                if pontos != sorted(pontos) or not infimo <= pontos[-1] <= teto:
                    continue
                confirmadas += teto <= 2000
                duvidas += infimo <= 2000 < teto
                fases.append([b-a for a,b in zip(pontos,pontos[1:])])
            if not fases:
                continue
            medias = [sum(valores)/len(valores) for valores in zip(*fases)]
            caso = f"{nome} · {v}"
            linhas.append((caso,contagem(len(fases),len(grupo)),*(seg(x) for x in medias),
                           seg(sum(medias)),contagem(confirmadas,len(grupo)),duvidas))
            blocos.append((caso,medias))
    if not blocos:
        return ""
    limite = max(6000, max(sum(m) for _,m in blocos))
    legenda = ''.join(f'<span><i class="trecho{i}"></i>{escape(k)}</span>' for i,k in enumerate(rotulos))
    barras = []
    for caso, medias in blocos:
        partes = ''.join(f'<i class="trecho{i}" style="width:{t*100/limite:.4f}%" '
                         f'title="{escape(rotulos[i])} · {seg(t)}"></i>' for i,t in enumerate(medias))
        barras.append(f'<div class="decompoe"><span>{escape(caso)}</span><div>{partes}</div>'
                      f'<strong>{seg(sum(medias))}</strong></div>')
    return detalhes("Onde o Tizen ganhou ou perdeu tempo",
                    '<p>Tempo médio por etapa com a recuperação ativa. A média permite somar as etapas dos '
                    'mesmos cliques. O gráfico principal usa medianas.</p>'
                    f'<div aria-hidden="true"><div class="etapas">{legenda}</div>{"".join(barras)}</div>'
                    + tabela("Prioridade pronta ou tardia · médias por etapa",
                             ["Cenário","Usadas",*rotulos,"Total","Em até 2 s","Incerto aos 2 s"], linhas)
                    + '<p class="note">O primeiro trecho inclui o envio da tecla e o processamento pelo aplicativo. '
                    'O preparo começa aqui na decisão e inclui a abertura da fonte. Só confirmamos dois segundos '
                    'quando toda a janela de captura cabe nesse prazo. Uma janela que cruza o limite fica incerta.</p>')


def tizen_formato(r):
    return tuple(r.get(k) for k in ("largura", "altura", "fps", "video", "audio")) == (
        "3840", "2160", "24", "h264", "2|aac")


def tizen_grupo(dados, cenario, aceitar, versoes="RI"):
    """Conservar todos os OK, mas comparar tempos somente quando o par estiver completo."""
    grupo = [r for r in dados if r["scenario"] == cenario]
    pares = {}
    for r in grupo:
        par = pares.setdefault(r["pair"], {})
        if r["arm"] in par:
            raise ValueError("Versão duplicada no par de Tizen")
        if (not r["pair"].startswith(cenario) or r["sequence"] not in (versoes, versoes[::-1])
                or r["arm"] not in tuple(versoes)):
            raise ValueError("Identificação inválida do par de Tizen")
        if any(x["sequence"] != r["sequence"] for x in par.values()):
            raise ValueError("Ordem inconsistente no par de Tizen")
        par[r["arm"]] = r
    bons = [tuple(p[a] for a in versoes) for p in pares.values()
            if all(a in p and aceitar(p[a]) for a in versoes)]
    return grupo, len(pares), bons


def tizen_prazo(registros, minimo, maximo):
    rapidas = incertas = 0
    for r in registros:
        ini, fim = valor(r, minimo), valor(r, maximo)
        if ini is None or fim is None or fim < ini:
            raise ValueError("Janela de captura inválida")
        rapidas += fim <= 2000
        incertas += ini <= 2000 < fim
    return rapidas, incertas


def tizen_integrado_ok(r):
    fonte = {"E": "1", "L": "2"}.get(r.get("scenario"))
    inicio, meio, fim = (valor(r, k) for k in ("ok_imagem_min_ms", "ok_imagem_ms", "ok_imagem_max_ms"))
    return (fonte is not None and r.get("arm") in ("R", "I") and r.get("principal") == "1"
            and all(r.get(k + "_ok") == "1" for k in ("gesto", "imagem", "movimento", "fonte",
                                                       "formato", "saida_1080p", "configuracao"))
            and r.get("acao") == "Play" and r.get("tela") == "vídeo"
            and fonte == r.get("fonte_esperada") == r.get("escolhida") == r.get("servida")
            and tizen_formato(r)
            and None not in (inicio, meio, fim) and inicio <= meio <= fim)


def delta_ms(n):
    return "—" if n is None else f"{inteiro(n):+d} ms".replace("-", "−").replace("+0 ms", "0 ms")


def tizen_pares(dados):
    if not dados:
        return ""
    graf, etapas, tempos, linhas = [], [], [], []
    for cenario, titulo in (("E", "Prioridade pronta"), ("L", "Prioridade tardia")):
        grupo, total_pares, bons = tizen_grupo(dados, cenario, tizen_integrado_ok)
        if not grupo:
            continue
        barras = []
        for i, arm in enumerate("RI"):
            usadas = [p[i] for p in bons]
            total = sum(r["arm"] == arm for r in grupo)
            barras.append((med(usadas, "ok_imagem_ms"), len(usadas), total))
            validas = [r for r in grupo if r["arm"] == arm and tizen_integrado_ok(r)]
            rapidas, incertas = tizen_prazo(validas, "ok_imagem_min_ms", "ok_imagem_max_ms")
            parciais = sum(r["busca_parcial"] == "1" for r in usadas)
            tempos.append((titulo + " · " + arm, contagem(parciais, len(usadas)),
                           seg(med(usadas, "pedido_decisao_ms")), contagem(rapidas, total), incertas))
        graf.append((titulo, "Entrada 4K · recuperação ativa", barras))
        for chave, trecho in (("ok_imagem", "OK até imagem"), ("prepare_imagem", "Preparo até imagem"),
                              ("prepared_imagem", "Fim do preparo até imagem")):
            deltas, antes, depois = [], 0, 0
            for a, b in bons:
                baixo, meio, alto = (chave + k for k in ("_min_ms", "_ms", "_max_ms"))
                if any(valor(r, k) is None for r in (a, b) for k in (baixo, meio, alto)):
                    continue
                if any(not valor(r, baixo) <= valor(r, meio) <= valor(r, alto) for r in (a, b)):
                    continue
                diferenca = valor(b, meio) - valor(a, meio)
                deltas.append(diferenca)
                antes += valor(b, alto) < valor(a, baixo)
                depois += valor(b, baixo) > valor(a, alto)
                if chave == "ok_imagem":
                    linhas.append((a["pair"], a["sequence"], intervalo(valor(a, baixo), valor(a, alto)),
                                   intervalo(valor(b, baixo), valor(b, alto)), delta_ms(diferenca)))
            n = len(deltas)
            etapas.append((titulo + " · " + trecho, contagem(n, total_pares),
                           delta_ms(median(deltas) if n else None), antes, depois, n - antes - depois))
    return (grafico(graf, "RI", 6000)
            + tabela("Quando o app escolheu a fonte",
                     ["Cenário", "Sem esperar a outra", "Pedido até decisão", "Imagem em até 2 s", "Incerta aos 2 s"],
                     tempos)
            + '<p class="note">O gráfico usa a mediana dos pontos médios das capturas por versão, somente em pares '
              'válidos. Para confirmar dois segundos, o instante mais tardio da primeira imagem precisa caber nesse '
              'prazo. Os demais cliques continuam no total.</p>'
            + detalhes("Conferir os pares e o tempo de preparo",
                       tabela("Diferença mediana dentro de cada par",
                              ["Etapa", "Pares", "I − R", "I antes", "I depois", "Sobreposição"], etapas)
                       + '<p class="note">Antes e depois exigem janelas sem sobreposição. São limites de captura e '
                         'sincronização. Um marco sem alinhamento de relógios sai apenas do trecho que requer esse marco. '
                         'A diferença de duas medianas pode diferir da mediana das diferenças pareadas.</p>'
                       + tabela("Janela do OK à imagem · E pronta, L tardia", ["Par", "Ordem", "R", "I", "I − R"], linhas)))


def tizen_abertura(r):
    c = r.get("scenario")
    inicio, meio, fim = (valor(r, k) for k in ("pc_min_ms", "pc_imagem_ms", "pc_max_ms"))
    politica = "1" if c == "E" else "0"
    return (c in ("E", "D") and r.get("arm") in ("R", "J", "U", "K")
            and r.get("mode") == ("22" if c == "E" else "24")
            and r.get("recuperacao_esperada") == r.get("recuperacao") == r.get("complementos") == politica
            and r.get("provedores_consultados") == "2" and r.get("selecionada") == r.get("servida") == "1"
            and r.get("acao") == r.get("ramo") == "Play" and r.get("gesto_integro") == "1"
            and r.get("press_sdl") == r.get("solta_sdl") == "1" and r.get("repeat_sdl") == "0"
            and r.get("principal") == r.get("imagem") == "1" and r.get("estado") == "ok"
            and (valor(r, "faixa_pixels") or 0) > 0 and (valor(r, "contador_pixels") or 0) > 0
            and tizen_formato(r) and None not in (inicio, meio, fim) and inicio <= meio <= fim)


def tizen_estavel(r):
    def dentro(k, limite):
        n = valor(r, k)
        return n is not None and n <= limite

    return (tizen_abertura(r) and r.get("estavel_30s") == "1" and r.get("continuidade") == "ok"
            and r.get("capturas_apos") == "61" and r.get("inicios") == "1"
            and all(r.get(k) == "0" for k in ("sem_padrao", "pausa", "erro", "fim", "preso", "recuos"))
            and (valor(r, "duracao_tela_ms") or 0) >= 30000
            and (valor(r, "janela_relogio_ms") or 0) >= 30000 and (valor(r, "avanco_ms") or 0) >= 29000
            and dentro("max_lacuna_tela_ms", 1000) and dentro("max_lacuna_relogio_ms", 1000)
            and dentro("estatico_ms", 999.999) and dentro("imovel_ms", 999.999)
            and dentro("antes_emenda_ms", 19999) and (valor(r, "depois_emenda_ms") or 0) >= 20000)


def tizen_meta(grupo, prazo):
    def faixa(criterio):
        aceitas = [r for r in grupo if criterio(r)]
        certas = sum(valor(r, "pc_max_ms") <= prazo for r in aceitas)
        possiveis = sum(valor(r, "pc_min_ms") <= prazo for r in aceitas)
        return certas, possiveis

    return (*faixa(tizen_abertura), *faixa(tizen_estavel))


def tizen_intervalo(contagens, total):
    lo, hi = contagens
    return contagem(lo, total) if lo == hi else f"{lo}–{hi}/{total}"


def tizen_continuidade(dados, prazos, versoes="RJ"):
    series = {"RJ": ("J", {"D": 8, "E": 8}), "UK": ("Y", {"D": 12, "E": 8})}
    if versoes not in series:
        raise ValueError("Comparação Tizen desconhecida")
    marca, quantidades = series[versoes]
    base, nova = versoes
    if not dados:
        return ""
    graf, medidas, detalhes_pares, tentativas, limites = [], [], [], [], []
    if Counter(r["id"] for r in dados) != Counter(
            f"{a}{c}{marca}{i:02d}" for c, n in quantidades.items() for a in versoes for i in range(1, n + 1)):
        raise ValueError("Identificadores incompletos ou duplicados na medição de 30 segundos")
    for r in dados:
        if (r["id"] != r["arm"] + r["pair"] or r["principal"] != str(int(tizen_abertura(r)))
                or r["estavel_30s"] != str(int(tizen_estavel(r)))):
            raise ValueError("Conferir os marcos de " + r["id"])
    recebidos = {(r["scenario"], r["arm"], int(r["prazo_ms"])):
                 tuple(int(r[k]) for k in ("total", "principal_min", "principal_max",
                                            "estavel_30s_min", "estavel_30s_max")) for r in prazos}
    if len(recebidos) != len(prazos) or len(recebidos) != 16:
        raise ValueError("Conferir os quatro prazos de cada grupo")
    for cenario in "DE":
        titulo, contexto = CENARIOS[cenario]
        grupo, total, pares = tizen_grupo(dados, cenario, tizen_abertura, versoes)
        barras = []
        for i, arm in enumerate(versoes):
            todas = [r for r in grupo if r["arm"] == arm]
            certas = [r for r in todas if tizen_abertura(r)]
            estaveis = [r for r in todas if tizen_estavel(r)]
            n = len(todas)
            barras.append((med([p[i] for p in pares], "pc_imagem_ms"), len(pares), n))
            ate = []
            for prazo in (1000, 2000, 3000, 5000):
                meta = tizen_meta(todas, prazo)
                if recebidos.get((cenario, arm, prazo)) != (n, *meta):
                    raise ValueError("Prazo divergente na medição do Tizen")
                ate.append(tizen_intervalo(meta[2:], n))
                if prazo == 2000:
                    medidas.append((titulo + " · " + arm, contagem(len(certas), n),
                                    tizen_intervalo(meta[:2], n), contagem(len(estaveis), n), ate[-1]))
            limites.append((titulo + " · " + arm, *ate))
        graf.append((titulo, contexto, barras))
        for escopo, sub in (("Abertura", pares), ("Com 30 s", [p for p in pares if all(map(tizen_estavel, p))])):
            def efeito(duplas):
                return delta_ms(median(valor(b, "pc_imagem_ms") - valor(a, "pc_imagem_ms")
                                       for a, b in duplas)) if duplas else "—"
            antes = sum(valor(b, "pc_max_ms") < valor(a, "pc_min_ms") for a, b in sub)
            depois = sum(valor(b, "pc_min_ms") > valor(a, "pc_max_ms") for a, b in sub)
            detalhes_pares.append((titulo + " · " + escopo, contagem(len(sub), total), efeito(sub),
                                    efeito([p for p in sub if p[0]["sequence"] == versoes]),
                                    efeito([p for p in sub if p[0]["sequence"] == versoes[::-1]]),
                                    antes, depois, len(sub) - antes - depois))
        for r in grupo:
            falha = ("Sem imagem" if r["imagem"] != "1" else "Não qualificada")
            tentativas.append((r["id"], r["sequence"], "Válida" if tizen_abertura(r) else falha,
                               intervalo(valor(r, "pc_min_ms"), valor(r, "pc_max_ms")),
                               seg(valor(r, "tpk_preparo_ms")), seg(valor(r, "avanco_ms")),
                               "Sim" if tizen_estavel(r) else "Sem confirmação"))
    return (tabela("Todos os cliques · a última coluna exige as duas condições no mesmo OK",
                   ["Cenário", "Imagem válida", "Em até 2 s", "Estável por 30 s", "Até 2 s e estável"], medidas)
            + '<p class="note">Uma faixa de contagens indica que a janela da captura atravessou o prazo. '
              'O primeiro número é certo e o segundo inclui os casos possíveis.</p>'
            + grafico(graf, versoes)
            + '<p class="note">O gráfico usa os pontos médios dos pares com imagem válida nos dois lados. '
              'A diferença entre medianas pode divergir da mediana das diferenças dentro dos pares.</p>'
            + detalhes(f"Comparar prazos e ordem de execução nos {len(dados)} cliques",
                       tabela("Imagem até cada prazo com 30 s de continuidade",
                              ["Cenário", "1 s", "2 s", "3 s", "5 s"], limites)
                       + tabela(f"Diferenças pareadas de {nova} menos {base} · geral e por ordem",
                                ["Cenário", "Pares", "Geral", f"{base} primeiro", f"{nova} primeiro",
                                 f"{nova} antes", f"{nova} depois", "Sobreposição"], detalhes_pares)
                       + tabela("Do OK ao padrão móvel · avanço na janela do relógio do player",
                                ["Teste", "Ordem", "Imagem", "Janela de captura", "Preparo", "Avanço", "30 s"], tentativas)))


def tizen_etapas_uk(dados):
    """Não somar medianas. As durações internas compartilham o relógio do emulador."""
    campos = ("tpk_pedido_escolha_ms", "tpk_escolha_preparo_ms", "tpk_preparo_ms",
              "tpk_retorno_start_ms", "tpk_start_ms", "tpk_inicio_camada_ms")
    etapas, subgrupos = [], []
    for c in "DE":
        titulo = CENARIOS[c][0]
        grupo, total, pares = tizen_grupo(dados, c, tizen_abertura, "UK")
        for arm in "UK":
            linhas = [r for r in grupo if r["arm"] == arm and tizen_abertura(r)]
            if any(valor(r, campo) is None for r in linhas for campo in campos):
                raise ValueError("Falta uma etapa no relógio do Tizen")
            etapas.append((titulo + " · " + arm, contagem(len(linhas), total),
                           *(seg(med(linhas, campo)) for campo in campos)))
        for u, k in pares:
            for r in (u, k):
                real, ajuste, testado = (int(r[k]) for k in ("espera_contador_ms", "ajuste_contador_ms",
                                                             "comparacao_contador_ms"))
                if (not 0 <= real < 2**32 or ajuste not in (0, 1) or testado != (real - ajuste) % 2**32
                        or r["camada_motivo"] not in ("1", "2") or (r["arm"] == "K" and ajuste)):
                    raise ValueError("Relógio incoerente em " + r["id"])
                adiantou = r["camada_motivo"] == "2" and real < 3000 <= testado
                if r["disparo_antes_prazo"] != str(int(adiantou)):
                    raise ValueError("Disparo incoerente em " + r["id"])
        if c == "D":
            for situacao, nome in (("1", "U liberou por prazo inválido"), ("0", "U liberou por posição")):
                curtos = [(u, k) for u, k in pares if u["disparo_antes_prazo"] == situacao]
                if not curtos:
                    continue
                def diferenca(fim, inicio):
                    return median(valor(k, fim) - valor(u, inicio) for u, k in curtos)
                limite = (delta_ms(diferenca("pc_min_ms", "pc_max_ms")) + " a "
                          + delta_ms(diferenca("pc_max_ms", "pc_min_ms")))
                subgrupos.append((nome, contagem(len(curtos), total),
                                  sum(u["sequence"] == "UK" for u, _ in curtos),
                                  delta_ms(diferenca("tpk_inicio_camada_ms", "tpk_inicio_camada_ms")),
                                  delta_ms(diferenca("pc_imagem_ms", "pc_imagem_ms")), limite))
    return detalhes("Localizar a espera entre o pedido, a escolha da fonte e a imagem",
                    tabela("Medianas no emulador · segundos desde o marco anterior",
                           ["Cenário", "Imagens", "Escolha", "Até preparar", "Preparo", "Até Start", "Start", "Até a camada"],
                           etapas)
                    + '<p>A escolha conta do pedido recebido pelo aplicativo. O último intervalo vai do retorno de Start '
                      'até a liberação da camada do vídeo. Ficam fora a entrega da tecla e o tempo '
                      'da camada até a imagem reconhecida no PC. Não some as medianas.</p>'
                    + tabela("Somente modo padrão · mediana das diferenças de K menos U",
                             ["Comportamento de U", "Pares", "U primeiro", "Start até camada",
                              "OK até imagem", "Faixa de captura"], subgrupos)
                    + '<p class="note">Um erro de contagem podia expor a camada de vídeo de U no milissegundo '
                      'em que o prazo começava. A divisão é exploratória e a ordem pode influenciar os grupos. '
                      'A faixa de captura mede incerteza de tempo. Não é um intervalo estatístico.</p>')


def tizen_controle_ok(r):
    c = r.get("scenario")
    inicio, meio, fim = (valor(r, k) for k in ("pc_min_ms", "pc_imagem_ms", "pc_max_ms"))
    return (c in ("S", "D") and r.get("arm") in ("R", "I")
            and r.get("principal") == r.get("imagem") == "1" and r.get("estado") == "ok"
            and r.get("mode") == ("21" if c == "S" else "24")
            and r.get("provedores_consultados") == ("1" if c == "S" else "2")
            and r.get("recuperacao_esperada") == r.get("recuperacao") == r.get("complementos")
            == ("1" if c == "S" else "0")
            and r.get("selecionada") == r.get("servida") and r.get("servida") in (("1",) if c == "S" else ("1", "2"))
            and (valor(r, "faixa_pixels") or 0) > 0 and (valor(r, "contador_pixels") or 0) > 0
            and tizen_formato(r) and None not in (inicio, meio, fim) and inicio <= meio <= fim)


def tizen_controles(dados):
    if not dados:
        return ""
    graf, prazos, diferencas, tentativas = [], [], [], []
    for cenario in ("D", "S"):
        titulo, regra = CENARIOS[cenario]
        grupo, total_pares, pares = tizen_grupo(dados, cenario, tizen_controle_ok)
        barras = []
        if not grupo:
            continue
        for i, arm in enumerate("RI"):
            todas = [r for r in grupo if r["arm"] == arm]
            validas = [r for r in todas if tizen_controle_ok(r)]
            barras.append((med([p[i] for p in pares], "pc_imagem_ms"), len(pares), len(todas)))
            rapidas, incertas = tizen_prazo(validas, "pc_min_ms", "pc_max_ms")
            prazos.append((titulo + " · " + arm, contagem(len(validas), len(todas)),
                           contagem(rapidas, len(todas)), incertas,
                           seg(med(validas, "tpk_pedido_escolha_ms")), seg(med(validas, "tpk_preparo_ms"))))
        graf.append((titulo, regra, barras))
        deltas = [valor(b, "pc_imagem_ms") - valor(a, "pc_imagem_ms") for a, b in pares]
        antes = sum(valor(b, "pc_max_ms") < valor(a, "pc_min_ms") for a, b in pares)
        depois = sum(valor(b, "pc_min_ms") > valor(a, "pc_max_ms") for a, b in pares)
        diferencas.append((titulo, contagem(len(pares), total_pares),
                           delta_ms(median(deltas) if deltas else None), antes, depois, len(pares) - antes - depois))
        for r in grupo:
            estado = ("Válida" if tizen_controle_ok(r) else
                      "Sem imagem" if r.get("imagem") == "0" else "Fora da mediana")
            tentativas.append((r["id"], r["sequence"], estado, seg(valor(r, "injetor_ms")),
                               intervalo(valor(r, "pc_min_ms"), valor(r, "pc_max_ms")),
                               r.get("servida") or "—"))
    return (grafico(graf, "RI")
            + tabela("Todos os cliques, incluindo os que não chegaram ao vídeo",
                     ["Cenário", "Imagem válida", "Até 2 s", "Incerta aos 2 s", "Pedido até escolha", "Preparo"], prazos)
            + '<p class="note">Os tempos do gráfico usam pares com duas imagens válidas. A tabela conta cada OK '
              'por versão. A escolha e o preparo usam apenas tentativas válidas do respectivo lado. Nesta rodada, '
              'os relógios do PC e do app não foram alinhados. Não se pode subtrair tempos de um do outro.</p>'
            + detalhes("Ver os pares e as tentativas em configuração padrão ou com uma fonte",
                       tabela("Diferenças de tempo dentro de cada par",
                              ["Cenário", "Pares", "I − R", "I antes", "I depois", "Sobreposição"], diferencas)
                       + tabela("Do envio do OK à imagem · D padrão, S uma fonte",
                                ["Clique", "Ordem", "Resultado", "Duração do OK", "Janela de captura", "Fonte"], tentativas)))


def tizen_acao_aplicada(dados):
    if not dados:
        return ""
    linhas = []
    acertos = sum(acerto_gesto(r, "obtido") for r in dados)
    erros = [(r["id"], seg(valor(r, "injetor_ms")), seg(valor(r, "nui_ms")), seg(valor(r, "evento_sdl_ms")),
              r["esperado"], r["obtido"]) for r in dados if not acerto_gesto(r, "obtido")]
    for acao, gesto in (("Play", "Curto"), ("Fontes", "Longo")):
        for pausa in ("0", "950"):
            grupo = [r for r in dados if r["esperado"] == acao and r["atraso_programado_ms"] == pausa]
            linhas.append((gesto, pausa + " ms", acao, *(contagem(sum(acerto_gesto(r, k) for r in grupo), len(grupo))
                                                       for k in ("antes_acao", "obtido"))))
    return detalhes(f"Como o botão Assistir respondeu com a correção ativa · {acertos}/{len(dados)} acertos",
                    tabela("Teste separado na versão I", ["Toque", "Pausa", "Esperado", "Regra anterior", "Na tela"], linhas)
                    + (tabela("Onde a duração mudou nos erros observados",
                              ["Caso", "Emulador", "Tizen", "Fila do app", "Esperado", "Na tela"], erros) if erros else "")
                    + '<p class="note">Apenas a versão I recebeu estes comandos. A regra anterior foi calculada '
                      'sobre os mesmos eventos. A versão I decidiu qual tela abrir. A pausa foi imposta pela bancada.</p>')


def tizen(dados, auditoria):
    base = [r for r in dados if r.get("group") == "main" and r.get("scenario") in CENARIOS and r.get("build") in ("A", "X")]
    if not base:
        return "<p>Sem medições principais disponíveis.</p>"
    aceitas = [r for r in base if tizen_ok(r)]
    ids = {r["tag"] for r in base}
    avisos = [r for r in auditoria if r.get("tag") in ids and (valor(r, "pre_unknown") or 0) > 0]
    grupos, registros, pares = [], [], []
    for sc, (nome, contexto) in CENARIOS.items():
        resultado, por_par, linhas = [], {}, []
        for v in "AX":
            bloco = [r for r in base if r["scenario"] == sc and r["build"] == v]
            validas = [r for r in bloco if tizen_ok(r)]
            resultado.append((med(validas,"ok_frame"),len(validas),len(bloco)))
            for r in validas:
                por_par.setdefault(r["rep"], {})[v] = r
            for r in bloco:
                linhas.append((r["tag"], "Válida" if tizen_ok(r) else "Fora da mediana",
                               seg(valor(r,"ok_frame")), intervalo(valor(r,"ok_low"), valor(r,"ok_high")),
                               seg(valor(r,"play_decision")), "Lab" + r["served"] if r["served"] else "—"))
        grupos.append((nome,contexto,resultado))
        registros.append(tabela(nome, ["Ensaio","Situação","Imagem","Intervalo","Play até decisão","Fonte"],linhas))
        diffs, ax, xa, juntos = [], 0, 0, 0
        for par in por_par.values():
            if "A" not in par or "X" not in par:
                continue
            a, x = par["A"], par["X"]
            if any(valor(r,ch) is None for r in (a,x) for ch in ("ok_low","ok_high")):
                continue
            diffs.append(valor(x,"ok_frame")-valor(a,"ok_frame"))
            if valor(a,"ok_high") < valor(x,"ok_low"):
                ax += 1
            elif valor(x,"ok_high") < valor(a,"ok_low"):
                xa += 1
            else:
                juntos += 1
        delta = f"{inteiro(median(diffs)):+d} ms".replace("-", "−") if diffs else "—"
        pares.append((nome,len(diffs),ax,xa,juntos,delta))
    nota = (f'Em {len(avisos)} tentativas o servidor de teste recusou pedidos antes do OK. '
            'Os cliques permanecem na amostra.' if avisos else "")
    return (grafico(grupos, "AX", 6000)
            + f'<p><b>{contagem(len(aceitas), len(base))} tentativas incluídas.</b> Exigimos imagem, movimento, a fonte prevista e o formato do vídeo. '
            'Os pilotos ficam de fora. O padrão móvel usa H.264 a 24 fps com AAC estéreo silencioso. '
            'A saída do emulador foi 1080p inclusive com entrada 4K.</p>'
            '<p class="note">No modo padrão, ambas as versões já podiam decidir antes da segunda oferta. '
            'Com a recuperação ativa, a versão X antecipou a decisão quando a prioridade estava pronta. '
            f'Quando a prioridade era tardia, as duas aguardaram. {nota}</p>'
            + fases_tizen(base)
            + detalhes("Comparar os pares e ver cada tentativa do Tizen",
                       tabela("Ordem da imagem por par", ["Cenário","Pares","A antes","X antes","Sobreposição","X − A por par"],pares)
                       + '<p class="note">A última coluna usa a mediana das diferenças dentro dos pares. '
                       'O gráfico usa a diferença das medianas dos tempos por tentativa. Esse valor pode ser diferente. '
                       'O intervalo em cada linha identifica a última captura sem o padrão e a primeira que o reconheceu.</p>' + "".join(registros)))


def relogio(dados):
    base = [r for r in dados if r.get("group") == "main" and r.get("scenario") in ("E", "L")
            and r.get("build") in ("P", "T")]
    if not base:
        return "<p>Sem medições do relógio.</p>"
    aceitas = [r for r in base if tizen_ok(r) and r.get("issue") in ("0", "1")]
    sem_play = [(r["tag"], seg(valor(r,"hold_app")), seg(valor(r,"observed"))) for r in base
                if r.get("check_status") == "no_play"]
    sinais = []
    for v in "PT":
        grupo = [r for r in aceitas if r["build"] == v]
        sinais.append(contagem(sum(r["issue"] == "1" for r in grupo),len(grupo)))
    linhas = []
    for c in ("E", "L"):
        pares = {}
        for r in aceitas:
            if r["scenario"] == c:
                pares.setdefault(r["rep"], {})[r["build"]] = valor(r,"ok_frame")
        completos = [p for p in pares.values() if "P" in p and "T" in p]
        delta = median(p["T"]-p["P"] for p in completos) if completos else None
        tempos = [seg(median(p[v] for p in completos)) if completos else "—" for v in "PT"]
        linhas.append((CENARIOS[c][0], len(completos), *tempos,
                       f"{inteiro(delta):+d} ms".replace("-", "−") if delta is not None else "—"))
    return ('<h3>Quando o vídeo aparece</h3>'
            f'<p>Um segundo teste isolou o relógio da tela. <b>{contagem(len(aceitas),len(base))} cliques</b> '
            f'exibiram o padrão em movimento. O relógio antigo liberou o vídeo cedo em <b>{sinais[0]}</b> '
            f'reproduções. O corrigido fez isso em <b>{sinais[1]}</b>.</p>'
            + detalhes("Conferir o relógio e os cliques sem reprodução",
                       tabela("Só pares completos · do OK até a imagem",
                              ["Cenário","Pares","Antes (P)","Depois (T)","T − P por par"], linhas)
                       + '<p class="note">O tempo total variou conforme a ordem do teste. A correção fez o relógio '
                       'respeitar a posição do vídeo. Não há ganho geral comprovado.</p>'
                       + tabela("Falhas mantidas · um comando de 86 ms abriu a lista de fontes",
                                ["Ensaio","Duração no aplicativo","Tempo observado sem Play"], sem_play)
                       + '<p class="note">A ficha interpreta 700 ms como toque longo. Nestes dois casos medimos '
                       'a entrada do app. A decisão é tomada depois, na ficha. Os quatro pilotos e os quatro cliques extras ficaram '
                       'fora desta análise.</p>'))


def acerto_gesto(r, chave):
    telas = {"Play": ("vídeo",), "Fontes": ("Fontes", "Fontes (visual)")}
    return (r.get("completo") == "1" and r.get("estado") == "ok" and
            r.get("tela") in telas.get(r.get("obtido"), ()) and r.get(chave) == r["esperado"])


def controle_gesto(dados):
    linhas = []
    for tipo, acao in (("Curto", "Play"), ("Longo", "Fontes")):
        for pausa in ("0", "950"):
            g = [r for r in dados if r["esperado"] == acao and r["atraso_programado_ms"] == pausa]
            linhas.append((tipo, pausa + " ms", acao, *(contagem(sum(acerto_gesto(r, k) for r in g), len(g))
                                                        for k in ("obtido", "sombra_acao"))))
    return (tabela("Controle separado · pausa de 950 ms depois de pressionar",
                   ["Toque", "Pausa", "Esperado", "Na tela", "Pela fila"], linhas)
            + '<p class="note">A fila teria corrigido quatro erros em 12 gestos. Na coluna “Pela fila”, '
              'o aplicativo registrou a decisão alternativa sem usá-la. A ficha original decidiu a ação.</p>')


def gesto_tizen(dados, controles=None):
    if not dados:
        return ""
    linhas = []
    for nome, acao in [("Curto · 86 ms", "Play"), ("Longo · 1.100 ms", "Fontes")]:
        grupo = [r for r in dados if r["esperado"] == acao]
        linhas.append((nome, acao, *(contagem(sum(acerto_gesto(r, chave) for r in grupo), len(grupo))
                                    for chave in ("obtido", "sombra_acao"))))
    erros = [(r["id"], seg(valor(r, "injetor_ms")), seg(valor(r, "evento_sdl_ms")),
              seg(valor(r, "duracao_ms")), r.get("obtido") or "—")
             for r in dados if not acerto_gesto(r, "obtido")]
    return detalhes(f"Por que um toque abriu Fontes? · {len(dados)} novos gestos",
                    tabela("Acertos observados e estimados com a marca da fila",
                           ["Comando", "Esperado", "Na tela", "Simulação"], linhas)
                    + tabela("Erros observados · intervalo entre pressionar e soltar",
                             ["Caso", "Emulador", "Entrada na fila", "Ficha", "Ação"], erros)
                    + '<p>Em G49LC, pressionar esperou 5 ms e soltar esperou 1.025 ms na fila. '
                    'Um toque curto virou longo. Em G48EH o gesto longo já chegou abaixo de 700 ms à fila. '
                    'O segundo erro continuaria na simulação.</p>'
                    '<p class="note">Os eventos foram medidos em outra bateria, com a decisão original. '
                    'Os dois erros do teste anterior não têm esse detalhe.</p>'
                    + (controle_gesto(controles) if controles else ""))


CSS = """
:root{color-scheme:light;--paper:#f7f8f6;--ink:#162b3b;--muted:#465e6a;--rule:#d5dfe1;--base:#65788f;--new:#007665;--navy:#102e40}
*{box-sizing:border-box}
body{margin:0;background:var(--paper);color:var(--ink);font:16px/1.55 -apple-system,BlinkMacSystemFont,"Segoe UI",system-ui,sans-serif;font-variant-numeric:tabular-nums}
main,header>div,footer{width:min(1100px,calc(100% - 48px));margin:auto}
header{background:var(--navy);color:white}
.top,.brand,nav,.intro,.heading,.scale,summary{display:flex;align-items:center}
.top,.intro,.heading,.scale,summary{justify-content:space-between}
.top{padding:16px 0;border-bottom:1px solid #40606f}
.brand{gap:12px;letter-spacing:.075em;font-weight:680;font-size:14px}
nav{flex-wrap:wrap;gap:8px 20px}
a{color:inherit;text-underline-offset:5px}
nav a{padding:5px 0;text-decoration:none;font-size:14px;font-weight:560;color:#dcf1f2}
nav a:hover,footer a:hover{text-decoration:underline}
:focus-visible,input:focus-visible+label{outline:3px solid #c94700;outline-offset:4px}
header :focus-visible{outline-color:#a4ffdf}
.skip{position:absolute;top:8px;left:10px;padding:.75rem;transform:translateY(-180%);background:white;color:var(--navy)}
.skip:focus{transform:none}
.intro{gap:32px;padding:36px 0 40px}
.intro p{font-size:16px;margin:0;width:min(100%,455px);color:#d0e5eb}
.intro strong{color:#fff;white-space:nowrap}
code{font-size:.95em}
h1,h2,h3,h4{margin:0;line-height:1.12;letter-spacing:-.03em}
h1{font-size:clamp(38px,5.4vw,70px);font-weight:720;letter-spacing:-.05em}
h2{font-size:clamp(27px,3.5vw,38px)}
h3{margin:34px 0 12px;font-size:clamp(22px,2.8vw,28px)}
h4{display:none}
p{margin:10px 0 18px;max-width:89ch}
section{padding:42px 0 38px;border-bottom:1px solid #b9c9cb;scroll-margin-top:10px}
.heading{align-items:baseline;gap:12px;flex-wrap:wrap;margin-bottom:14px}
.heading span,.scale,.difference span,small,.note,.sample,legend{font-size:14px;color:var(--muted)}
.kicker{font-size:12px;text-transform:uppercase;letter-spacing:.12em;font-weight:720;color:#05665d;margin:0 0 8px}
fieldset{margin:22px 0 0;padding:0;border:0;min-inline-size:0}
legend{position:absolute;width:1px;height:1px;clip-path:inset(50%);overflow:hidden}
input{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
label{display:inline-flex;align-items:center;cursor:pointer;min-height:42px;padding:8px 15px;border:1px solid #bacbd1;background:#fff;font-size:14px;font-weight:640;border-radius:7px;margin:0 8px 8px 0}
label:hover{background:#e7f1ef}
input:checked+label{color:white;background:#123a4b;border-color:#123a4b}
.view{display:none}
.explain{margin:4px 0 21px;font-size:15px;color:var(--muted)}
.scale{gap:10px;margin:14px 0 5px;font-size:13px}
.comparison{display:grid;grid-template-columns:minmax(170px,1fr) minmax(0,3fr) 104px;align-items:center;gap:22px;border-top:1px solid var(--rule);padding:14px 0}
.context b{font-size:17px}
.context small{display:block;white-space:pre-line;font-size:13px;line-height:1.4;margin-top:2px}
.lane{display:grid;grid-template-columns:90px 48px 1fr 96px;align-items:center;gap:10px;padding:3px 0}
.arm,.sample{font-size:14px}
.lane strong,.range strong,.difference{text-align:right;white-space:nowrap}
.lane strong{font-size:15px}
.base{--bar:var(--base)}
.nova{--bar:var(--new)}
.nova strong,.nova b{color:#006557}
.track{position:relative;height:11px;overflow:hidden;border-radius:3px;background:#e3e9eb}
.track i{position:absolute;top:0;left:0;height:100%;border-radius:3px;background:var(--bar)}
.difference{padding-left:14px;border-left:1px solid var(--rule)}
.difference span{display:block;font-size:12px;letter-spacing:.07em}
.difference b{font-size:17px;letter-spacing:-.02em}
.quality{background:#e8eff0;list-style:none;margin:8px 0 14px;padding:13px 16px;border-left:3px solid #537489;font-size:14px}
.quality li+li{margin-top:4px}
.note{line-height:1.55;margin:14px 0;max-width:100ch}
summary{list-style:none;font-size:15px;cursor:pointer;font-weight:660;padding:13px 0;color:#035f56;gap:16px}
summary::-webkit-details-marker{display:none}
summary::after{content:"+";font-size:22px;font-weight:500;line-height:1}
details[open]>summary::after{content:"−"}
summary:hover{text-decoration:underline;text-underline-offset:4px}
details{margin:12px 0 0;border-top:1px solid var(--rule)}
.decompoe{display:grid;grid-template-columns:75px 1fr 67px;align-items:center;gap:9px;font-size:14px;margin:10px 0}
.decompoe div{display:flex;height:17px;border-radius:4px;overflow:hidden;background:#e7edef}
.decompoe strong{text-align:right}
.etapas{display:flex;flex-wrap:wrap;gap:6px 18px;margin:12px 0 20px;font-size:14px}
.etapas i{display:inline-block;height:10px;width:10px;border-radius:2px;margin-right:6px}
.trecho0{background:#63768f}.trecho1{background:#983e0b}.trecho2{background:#037563}.trecho3{background:#1e3f58}
.wrap{overflow-x:auto;background:white;border:1px solid var(--rule);border-radius:8px;margin:14px 0}
table{border-collapse:collapse;min-width:100%;font-size:14px;white-space:nowrap}
caption{background:#edf2f2;text-align:left;font-weight:650;padding:12px 14px}
td,th{padding:9px 14px;text-align:right;border-top:1px solid #e3eaec}
th:first-child{text-align:left}
thead th{font-size:13px;font-weight:600;color:var(--muted)}
tbody th{font-weight:560}
tbody tr:hover{background:#eef7f5}
.range{display:grid;grid-template-columns:145px 1fr 190px;gap:6px 15px;align-items:center;border-top:1px solid var(--rule);padding:15px 0}
.range .track{height:18px}
.range strong{font-size:18px}
.range small{grid-column:2 / -1}
footer{padding:21px 0 35px;display:flex;justify-content:space-between;gap:14px;color:var(--muted);font-size:14px}
footer span{max-width:74ch}
footer a{white-space:nowrap}
@media(max-width:870px){
  .intro{display:block;padding:27px 0}.intro p{margin-top:14px;width:auto}
  .comparison{gap:14px;grid-template-columns:1fr 100px;padding:15px 0}
  .comparison>div:nth-child(2){grid-column:1/-1;grid-row:2}
  .difference{grid-column:2;grid-row:1}
  .context small{white-space:pre-line}.range{grid-template-columns:125px 1fr 176px}
}
@media(max-width:600px){
  main,header>div,footer{width:calc(100% - 32px)}
  .top,.heading,footer{display:block}.top{padding-bottom:10px}
  nav{margin-top:10px;gap:0 16px}
  .intro{padding:23px 0}.intro p,p{font-size:15px}
  section{padding:30px 0 24px}
  .heading span{display:block;margin-top:5px}
  .context small{white-space:pre-line}
  .comparison{gap:8px;grid-template-columns:minmax(0,1fr) 91px}
  .lane{grid-template-columns:80px 41px minmax(0,1fr) 84px;gap:5px}
  .arm,.sample{font-size:13px}.lane strong,.difference b{font-size:14px}
  .difference{padding-left:5px}.difference b{font-size:16px}
  label{padding:7px 10px;font-size:13px;margin:0 5px 6px 0}
  .scale{align-items:end;font-size:12px}.scale span{text-align:right}
  td,th{padding:8px 11px}
  .compact table{width:100%;table-layout:fixed;white-space:normal;font-size:13px}
  .compact td,.compact th{padding:8px 4px;overflow-wrap:anywhere}
  .compact th:nth-child(3){width:15%}
  .compact th:nth-child(4),.compact th:nth-child(5){width:22%}
  .range{grid-template-columns:1fr auto}.range b,.range strong{font-size:15px}
  .range .track{grid-row:2;grid-column:1/-1}.range small{grid-column:1/-1}
  footer a{display:block;margin-top:14px}
}
@media(max-width:380px){
  .compact table,.compact thead th{font-size:12px}
  .lane{grid-template-columns:auto 1fr auto;gap:2px 8px}.track{height:9px}
  .lane .track{grid-row:2;grid-column:1/-1}
}
.panorama table{width:100%;table-layout:fixed;white-space:normal;font-size:16px}
.panorama th:first-child{width:38%}
.panorama td,.panorama th{padding:11px 16px}
.panorama small{display:block;margin-top:3px;font-weight:430;line-height:1.3}
.panorama td:last-child strong{color:#006855}
.panorama a{text-decoration-color:#9ab9b6;text-underline-offset:3px}
.panorama a:hover{text-decoration-color:currentColor}
@media(max-width:600px){
  .panorama table,.panorama small,.panorama thead th{font-size:13px}
  .panorama th:first-child{width:34%}
  .panorama td,.panorama th{padding:10px 6px;overflow-wrap:break-word}
  .panorama td strong{display:block;line-height:1.32}
  .panorama caption{font-size:14px}
}
@media print{
  header{background:white;color:#162b3b}.intro p,.intro strong{color:inherit}.top{border:0}
  nav,input,label,summary,footer a{display:none}
  .view,h4{display:block}.view{margin-top:24px}
  .track,.track i{print-color-adjust:exact;-webkit-print-color-adjust:exact}
  .comparison,.range,table{break-inside:avoid}.wrap{overflow:visible}
  main,header>div,footer{width:100%}
}
"""


def reserva_4k():
    """Piso de bytes antes do clique para 30 s de mídia aos 2 s de espera."""
    def preparo(demanda, vazao):
        mb = max(Decimal(0), (30 * Decimal(demanda) - 32 * vazao) / 8)
        return format(mb.normalize(), "f").replace(".", ",") + " MB"
    linhas = [(f"{taxa} Mb/s", preparo("49.46", taxa), preparo("52", taxa))
              for taxa in (23, 36, 52, 80)]
    return detalhes("Quantos dados precisam chegar antes do clique?",
                    '<p>Para abrir em 2 s e manter 30 s sem pausa, a rede tem 32 s para fornecer '
                    '30 s de vídeo. A 36 Mb/s chegam 144 MB. Um fluxo uniforme de 52 Mb/s exige '
                    '195 MB. Faltam 51 MB antes do clique.</p>'
                    + tabela("Reserva mínima · Simulação com taxa constante",
                             ["Entrega útil", "Vídeo de 49,46 Mb/s", "Vídeo de 52 Mb/s"], linhas)
                    + '<p class="note">Este cálculo ideal ignora conexão e decodificação. '
                    'Em um arquivo 4K sintético com taxa variável, a 36 Mb/s os bytes do primeiro '
                    'quadro chegariam em 83 ms. Sustentar os primeiros 5 s exigiria esperar '
                    '2,387 s. Para 30 s seriam 13,819 s. A vazão observada na TCL pode variar '
                    'durante o filme.</p>')


def internet():
    registros = ler("tcl-sintel.csv")
    grupos = [("4k", "4K", "DTS · 6 canais"), ("queda_1080p", "1080p", "AAC · 2 canais"),
              ("sem_comparacao", "Filme sem confirmação", "—")]
    linhas = []
    for chave, titulo, som in grupos:
        amostras = [r for r in registros if r["resultado"] == chave]
        linhas.append((titulo, str(len(amostras)), som, ", ".join(sorted({r["versao"] for r in amostras}))))
    return ('<h3>Sintel pela internet</h3>'
            '<p>Na mesma TCL, o filme em 4K chegou a parar por 6,6 s. Em outra abertura, o leitor pediu bytes '
            'após o fim do arquivo. A verificação de uma segunda fonte recebeu HTTP 404. O player acabou '
            'em 1080p com áudio estéreo. As aberturas seguintes mantiveram esse formato.</p>'
            + tabela(f"{len(registros)} tentativas · Contagem por formato observado", ["Resultado","Tentativas","Áudio final","Versões"], linhas)
            + '<p class="note">As versões receberam ofertas em horários diferentes. Os tempos de 1080p ficam fora '
            'da comparação 4K. A correção do limite de leitura passou no laboratório. Ainda falta observá-la '
            'com a mesma fonte 4K pública em condições comparáveis.</p>' + reserva_4k())


def laboratorio():
    """Os contadores do player medem a saída do decoder em cada caminho."""
    rede = ler("tcl-laboratorio-4k.csv")
    local = ler("tcl-4k-local.csv")
    piloto = ler("tcl-4k-loopback-v3.csv")
    interno = ler("tcl-4k-loopback.csv")
    grupos, tentativas = [], []
    eco = [r for r in rede if r["controle"] == "virtual" and "_echo_" in r["caso"]]
    def sucesso(prefixo):
        bloco = [r for r in eco if r["caso"].startswith(prefixo)]
        return contagem(sum(r["resultado"] == "sample" for r in bloco), len(bloco))

    def linha(titulo, dados, externo=False):
        entregues, descartados, aviso, posicao = (
            ("entregues", "descartados", "aviso_ms", "posicao_ms") if externo
            else ("rendered", "dropped", "first_ms", "media_ms"))
        validas, taxas = [], []
        for r in dados:
            ok = r.get("outcome", r.get("resultado")) == "sample"
            a, b = valor(r, entregues), valor(r, descartados)
            pct = None
            if ok and a is not None and b is not None and a + b > 0:
                validas.append(r)
                pct = 100*b/(a+b)
                taxas.append(pct)
            tentativas.append((titulo, r["n"], seg(valor(r, aviso)), seg(valor(r, posicao)),
                               r[entregues] or "—", r[descartados] or "—",
                               "—" if pct is None else f"{pct:.1f}%".replace(".", ",")))
        taxa = "—" if not taxas else f"{median(taxas):.1f}%".replace(".", ",")
        grupos.append((titulo, contagem(len(validas), len(dados)), seg(med(validas, aviso)),
                       seg(med(validas, posicao)), taxa))

    for nome, caso in (("HTTP via ADB · virtual", "virtual"), ("HTTP via ADB · arquivo", "arquivo")):
        linha(nome, [r for r in rede if r["controle"] == caso and int(r["n"]) % 12 == 0], True)
    for nome, caso in (("Arquivo local · AVC MKV", "avc_mkv"), ("Arquivo local · AVC MP4", "avc_mp4"),
                       ("Arquivo local · HEVC MKV", "hevc_mkv"), ("Arquivo local · AVC sem B", "avc_nob_mkv")):
        linha(nome, [r for r in local if r["sec"] == "fim" and r["case"] == caso])
    for versao, ensaio in (("v3", piloto), ("v4", interno)):
        for nome, caso in (("Media3", "default_loop"), ("leitor anterior", "before_loop"),
                           ("leitor corrigido", "fixed_loop")):
            linha(f"HTTP na TV · {versao} · {nome}",
                  [r for r in ensaio if r["sec"] == "fim" and r["case"] == caso])

    return ('<p>O arquivo de teste simula um índice nos 2.497 bytes finais de um MKV de 5,49 GB. '
            'Quando o servidor repetiu o fim de intervalo solicitado, o leitor anterior alcançou a amostra em '
            f'<b>{sucesso("before_")}</b> tentativas e o corrigido em <b>{sucesso("fixed_")}</b>. '
            'O reparo limita a leitura aos bytes que existem.</p>'
            '<p>O player isolado tocou vídeos sintéticos na mesma TV. As janelas longas terminam 33 segundos após o aviso '
            'de primeiro quadro. O percentual usa os descartes divididos pela soma de entregues e descartados.</p>'
            + tabela("Medianas das janelas longas", ["Caminho", "Usadas / total", "Aviso do player",
                     "Posição ao encerrar", "Descartes"], grupos, compacta=True)
            + '<p class="note">Na v3 o laboratório bloqueou as duas tentativas do leitor padrão antes '
            'da conexão. Na v4 a consulta aceita a origem local e a leitura exige o caminho exato do mesmo MKV. '
            'Os dois ensaios usam um servidor na própria TV. A linha sem amostras registra as tentativas que falharam.</p>'
            + '<p class="note">O HTTP via ADB usou o leitor corrigido e uma ponte entre o computador e a TV. '
            'Os arquivos AVC em MKV e MP4 têm os mesmos pacotes. Os outros dois foram recodificados. '
            'O contador do decoder não mede os pixels do painel. A validação de rede pública, HDR e som audível '
            'continua em aberto.</p>'
            + detalhes("Ver os contadores de cada execução", tabela("Fim de cada sessão",
                       ["Caminho", "Nº", "Aviso", "Posição", "Entregues", "Descartados", "Descartes"],
                       tentativas)))


def primeira_fonte(dados):
    atual = [r for r in dados if r["revisao"] == "b266012ce"]
    linhas = []
    for modo, nome in (("completo", "Esperar todos"), ("antecipado", "Escolher quando possível")):
        grupo = [r for r in atual if r["modo"] == modo]
        linhas.append((nome, len(grupo), seg(med(grupo, "decisao_ms")), seg(med(grupo, "busca_ate_quadro_ms"))))
    return ('<h3>Quando o último provedor já não muda a escolha</h3>'
            '<p>Simulamos quatro provedores. Um falhou. O 1080p chegou em 0,4 s, o 4K em 1,5 s '
            'e o 720p em 3 s. As duas regras escolheram a mesma cópia 4K. '
            'O primeiro quadro decodificado conferiu byte a byte em todas as execuções.</p>'
            + tabela("Da busca ao quadro 4K · mesma compilação", ["Regra", "Testes", "Decisão", "Quadro"],
                     linhas, compacta=True)
            + f'<p class="note">Economia mediana por par de {seg(med(atual, "economia_pareada_ms"))}. '
              'O relógio termina no FFmpeg. O ensaio não inclui controle remoto, decoder da TV ou tela.</p>')


def distribuicao(pares, av):
    """Comparações de FFmpeg com mídia própria. Nunca misturar com os relógios das TVs."""
    if not pares and not av:
        return "", ""
    inicial = {(r["ponto"], r["via"]): r for r in pares if r["alternativa"] == "preparo"}
    grade = {(r["ponto"], r["atraso_ms"], r["via"]): r for r in pares
             if r["base"] in ("hls6", "dash6")}
    fontes = ("hls2", "hls6", "dash2", "dash6")
    pontos = ("0", "10.5", "12.5")
    if (len(pares) != 25 or len(inicial) != 8 or len(grade) != 12
            or any(r["tentativas"] != r["pares"] for r in pares)
            or set(inicial) != {(t, v) for t in pontos[:2] for v in fontes}
            or set(grade) != {(t, m, v) for t in pontos for m in ("40", "300") for v in ("hls", "dash")}):
        raise ValueError("Série de segmentos incompleta")
    completos = {(r["via"], r["posicao"]): r for r in av if r["variante"] == "padrao"}
    if (len(av) != 24 or len(completos) != 20
            or set(completos) != {(v, t) for v in (*fontes, "mp4") for t in ("direto", *pontos)}
            or any(r["video_igual"] != "1" or r["blocos_video"] != "720" for r in completos.values())):
        raise ValueError("Conferir as janelas de qualidade")
    escolhas = []
    for pos, rotulo, texto in zip(pontos, ("Começo", "Retomar em 10,5 s", "Retomar em 12,5 s"), (
        "No começo, os segmentos das duas durações abrem no mesmo quadro.",
        "O segmento curto começa em 10 s. O longo exige voltar a 6 s.",
        "Os dois segmentos começam em 12 s. Não medimos preparo prévio neste ponto.",
    )):
        html = f"<p>{texto}</p>"
        if pos != "12.5":
            linhas = []
            for v in fontes:
                r = inicial[pos, v]
                linhas.append((v[:-1].upper() + " · " + v[-1] + " s", seg(valor(r, "base_ms")),
                               f'{int(float(r["preparo_bytes"])):,} B'.replace(",", "."),
                               seg(valor(r, "preparo_ms")), seg(valor(r, "alternativa_ms")),
                               seg(valor(r, "soma_ms")), contagem(int(r["alternativa_2s"]), int(r["tentativas"]))))
            html += tabela("Seis pares por linha · 300 ms antes de cada resposta",
                           ["Segmentos", "Direto", "Índices", "Preparo", "Após preparo", "Soma", "Após em até 2 s"], linhas)
            html += ('<p class="note">A espera após o preparo pressupõe que os índices já chegaram na ficha. '
                     'A soma é a mediana do tempo total por tentativa. Inclui o preparo.</p>')
        linhas = []
        for ms in ("40", "300"):
            for v in ("hls", "dash"):
                r = grade[pos, ms, v]
                linhas.append((v.upper() + " · " + ms + " ms", seg(valor(r, "base_ms")),
                               seg(valor(r, "alternativa_ms")), delta_ms(float(r["diferenca_ms"]))))
        html += tabela("Dez pares por linha · efeito de encurtar o segmento com busca explícita",
                       ["Atraso por resposta", "Grade de 6 s", "Grade de 2 s", "Diferença pareada"], linhas)
        if pos == "0":
            html += ('<p class="note">A segunda tabela inclui o custo de pedir uma busca em zero. '
                     'A primeira começa diretamente do início. O leitor repetiu pedidos na busca explícita.</p>')
        escolhas.append((rotulo, html))
    html, css = escolha("segmento", "Posição do primeiro quadro", escolhas)
    trilhas = []
    for via in ("mp4", *fontes):
        grupo = [r for (v, _), r in completos.items() if v == via]
        lacunas = [int(r["lacunas"]) for r in grupo]
        nome = "MP4" if via == "mp4" else via[:-1].upper() + " · " + via[-1] + " s"
        trilhas.append((nome, contagem(len(grupo), 4), contagem(lacunas.count(0), 4),
                         f"{min(lacunas)} a {max(lacunas)}" if max(lacunas) else "0"))
    html += detalhes("Conferir o som nos mesmos 30 segundos de vídeo",
                     tabela("FFmpeg em arquivo local · empacotamento padrão",
                            ["Via", "720 quadros iguais", "Som sem lacunas", "Lacunas por janela"], trilhas)
                     + '<p>Na retomada, o HLS teve som contínuo e diferença de 21,3 ms entre inícios de áudio e vídeo. '
                     'Em DASH, cada lacuna da saída decodificada durou 1.024 amostras. '
                     'Quatro controles sem listas de edição retiraram as lacunas e alteraram o primeiro som e a cadência.</p>')
    return html, css


def playlist_hls(dados):
    condicoes = (("antes", "normal"), ("depois", "normal"), ("depois", "asan_ubsan"))
    def get(rota, caso, versao, modo):
        grupo = [r for r in dados if (r["rota"], r["caso"], r["versao"], r["modo"])
                 == (rota, caso, versao, modo)]
        return grupo[0]["get_playlist"] if len(grupo) == 1 else "—"
    linhas = [(nome, situacao, *(get(rota, caso, *c) for c in condicoes))
              for rota, nome in (("addons", "Add-ons"), ("vod", "VOD direto"))
              for caso, situacao in (("hls_imagem", "Já exibiu imagem"), ("hls_valida", "Ainda sem imagem"))]
    return detalhes("A fonte inicial respondeu durante a busca da reserva",
                    '<p>O aplicativo voltou a conferir a necessidade da reserva após resolver seu endereço. '
                    'Se a origem já começou a tocar, o aplicativo pode poupar a consulta à playlist HLS.</p>'
                    + tabela("Consultas à playlist após a resolução do endereço",
                             ["Rota", "Origem", "Antes", "Depois", "Depois com ASan/UBSan"], linhas)
                    + '<p class="note">O prazo da consulta era de até 8 s. A rede e o player foram simulados. '
                    'Uma transferência já iniciada ainda pode terminar.</p>')


def prioridade_bloco(dados):
    """Mostra a troca entre o início e a continuidade, separada dos testes na TCL."""
    if not dados:
        return ""
    tabelas = []
    antes = depois = ideal = total = 0
    for taxa in ("2", "8"):
        for perfil in ("normal", "limitada"):
            for atraso in ("25", "350"):
                fatia = [r for r in dados if (r["taxa_mib"], r["perfil"], r["atraso_ms"]) == (taxa, perfil, atraso)]
                reserva = [r for r in fatia if r["alvo_us"] == "1500000"]
                fim = [r for r in fatia if r["alvo_us"] == "8000000"]
                for lote in (reserva, fim):
                    if Counter((r["bloco"], r["par"], r["ordem"]) for r in lote) != Counter([
                            ("1", "1", "NP"), ("1", "2", "PN"), ("2", "1", "PN"), ("2", "2", "NP")]):
                        raise ValueError("Pares de prioridade do bloco incompletos ou duplicados")
                def diferenca(lote, campo):
                    # O CSV traz economia da prioridade. No painel, usamos duração do teste menos referência.
                    return delta_ms(-median(int(r[campo]) for r in lote) / 1_000_000)
                limite = "Sem teto" if perfil == "normal" else ("0,5 MiB/s" if taxa == "2" else "2 MiB/s")
                tabelas.append((taxa + " MiB/s", limite, atraso + " ms", diferenca(reserva, "ganho_ns"),
                                diferenca(fim, "ganho_ns"), diferenca(fim, "ganho_ideal_ns")))
                total += len(fim)
                antes += sum(int(r["ganho_ns"]) > 0 for r in reserva)
                depois += sum(int(r["ganho_ns"]) < 0 for r in fim)
                ideal += sum(int(r["ganho_ideal_ns"]) > 0 for r in fim)
    return detalhes("Prioridade do primeiro bloco · teste do leitor Android na bancada",
                    f'<p>Dar prioridade ao primeiro bloco formou 1,5 s de áudio e vídeo mais cedo em {antes}/{total} pares. '
                    f'Chegou aos 8 s mais tarde em {depois}/{total}. Para atravessar os 8 s sem falta de dados, '
                    f'o início teórico ficou mais cedo em {ideal}/{total}.</p>'
                    + tabela("Diferença pareada de tempo · prioridade menos leitor atual",
                             ["Link total", "Teto por GET", "Atraso por GET", "Reserva de 1,5 s",
                              "Reserva de 8 s", "Início teórico"], tabelas)
                    + '<p class="note">Valores negativos favorecem a prioridade. Quatro pares por linha. '
                      'A bancada usou um MKV sintético de 11,38 Mb/s. O início teórico considera um consumo '
                      'contínuo dos dados recebidos a 1×. Não inclui decodificação, tela ou som na TV.</p>')


def validar_pares_de_bloco(pares, variante):
    redes = [("regular", taxa, atraso, "normal") for taxa in ("2", "8") for atraso in ("25", "350")]
    redes += [("regular", "8", atraso, "limitada") for atraso in ("25", "350")]
    redes += [("alta", "8", "350", perfil) for perfil in ("normal", "limitada")]
    campos = ("midia", "taxa_mib", "atraso_ms", "perfil", "rodada", "par", "ordem", "primeiro")
    ordens = ("N" + variante * 2 + "N", variante + "NN" + variante)
    esperado = Counter((*rede, str(i), str(j), ordem, ordem[2*j-2])
                       for rede in redes for i, ordem in enumerate(ordens, 1) for j in (1, 2))
    if Counter(tuple(r[k] for k in campos) for r in pares) != esperado:
        raise ValueError("Par ou condição de transferência incompleta")
    return redes


def partes_bloco(pares):
    validar_pares_de_bloco(pares, "C")
    linhas = []
    for chave, nome in (("regular", "11,38 Mb/s"), ("alta", "49,19 Mb/s")):
        g = [r for r in pares if r["midia"] == chave]
        def comparar_marco(t):
            dif = [-int(r[f"ganho_{t}_ns"]) for r in g]
            return f"{delta_ms(median(dif)/1e6)} · {sum(x < 0 for x in dif)}/{len(g)}"
        linhas.append((nome, *(comparar_marco(t) for t in (0, 2500, 5000, 16000))))
    extras = sum(int(r["delta_gets_fim"]) > 0 for r in pares)
    return detalhes("Android em bancada · Ler parte de um bloco de 4 MiB",
                    '<p>O leitor experimental entregou ao extrator a parte já recebida. '
                    'A primeira amostra mudou pouco. O efeito maior foi chegar antes a uma reserva de '
                    '2,5 segundos de áudio e vídeo.</p>' +
                    tabela("Diferença mediana em cada par e fração com vantagem da leitura em partes",
                           ["Arquivo 4K", "Primeira amostra", "Reserva de 2,5 s", "Até 5 s", "Até 16 s"], linhas) +
                    f'<p class="note">64 sessões na JVM. Em {extras} pares houve um pedido extra. '
                    'Com o vídeo de alta taxa e limitação por conexão, a reserva de 2,5 s ainda deixava '
                    'risco de pausa. O extrator não mede a exibição na TV.</p>')


def reserva_expirada(dados):
    modos = ("direto", "sequencial", "concorrente", "confirmada")
    if Counter(r["modo"] for r in dados) != Counter({k: 330 for k in modos}):
        raise ValueError("Rodada de retomada incompleta")
    linhas = []
    for caso, d4, dh, nome in [("hd_antes_404", "55", "0", "HD vencida · 4K em 55 ms"),
                               ("erro4", "0", "70", "4K vencida · HD em 70 ms"),
                               ("dupla", "0", "180", "Duas vencidas · HD em 180 ms")]:
        partes = []
        for modo in ("concorrente", "confirmada"):
            g = [r for r in dados if (r["serie"], r["caso"], r["d4_ms"], r["dh_ms"], r["modo"])
                 == ("pares", caso, d4, dh, modo)]
            if len(g) != 16 or len({(r["prioridade"], r["intervalo_us"], r["n"]) for r in g}) != 16:
                raise ValueError("Grupo de retomada incompleto")
            if any(r["entregas"] != "1" or int(r["entrega_us"]) <= 0 for r in g):
                raise ValueError("Ausência de entrega nesta comparação")
            tempo = median(int(r["entrega_us"]) for r in g)/1000
            partes += [f'{sum(r["altura"] == "2160" for r in g)}/16', f"{tempo:.1f} ms".replace(".", ",")]
        linhas.append([nome, *partes])
    return detalhes("Retomada · Quando o link salvo em HD já venceu",
                    '<p>A corrida simples encerra a decisão quando a HD responde. '
                    'A variante usa o tempo restante de 100 ms quando uma fonte responde 404. '
                    'A mesma espera que recuperou uma 4K atrasou a HD válida.</p>' +
                    tabela("Escolhas de 4K e tempo até a URL na última rodada de 1.320 ativações",
                           ["Condição", "4K · simples", "Tempo · simples", "4K · com 404", "Tempo · com 404"], linhas) +
                    '<p class="note">Simulação de um filme. Quando o segundo erro só chegou aos 180 ms, '
                    'o player já tinha recebido a URL. Nenhuma imagem foi medida nesta série.</p>')


def primeiro_bloco(pares, sessoes):
    """Recuperar os dois braços por identidade, sem depender da ordem física dos CSV."""
    redes = validar_pares_de_bloco(pares, "L")
    def condicao(r):
        return r["midia"], r["taxa_mib"], r["atraso_ms"], r["perfil"]

    def chave(r, lado):
        return (*condicao(r), r["rodada"], r["ordem"], r["par"], lado)

    por_sessao = {chave(r, r["lado"]): r for r in sessoes}
    if len(por_sessao) != 2 * len(pares) or len(sessoes) != len(por_sessao):
        raise ValueError("Sessão ausente ou duplicada no primeiro bloco")
    for par in pares:
        n, l = (por_sessao.get(chave(par, v)) for v in "NL")
        if not n or not l:
            raise ValueError("Versões ausentes no primeiro bloco")
        for sessao in (n, l):
            lugar = int(sessao["posicao"])
            if (not 1 <= lugar <= 4 or sessao["ordem"][lugar - 1] != sessao["lado"]
                    or (lugar + 1) // 2 != int(sessao["par"])):
                raise ValueError("Ordem inválida no primeiro bloco")
            tempos = [int(sessao["t_" + t]) for t in ("0", "1500", "2500", "5000", "16000")]
            cpu = int(sessao["cpu_total_ns"])
            if (tempos[0] < 0 or tempos != sorted(tempos) or cpu <= 0 or
                    cpu != int(sessao["cpu_leitor_ns"]) + int(sessao["cpu_pool_ns"])):
                raise ValueError("Relógio ou CPU inválido no primeiro bloco")
        for t in ("0", "1500", "2500", "5000", "16000"):
            if int(n["t_" + t]) - int(l["t_" + t]) != int(par[f"ganho_{t}_ns"]):
                raise ValueError("Diferença de tempo inconsistente")
        base, nova = int(n["cpu_total_ns"]), int(l["cpu_total_ns"])
        if (nova - base != int(par["delta_cpu_total_ns"]) or
                round((nova / base - 1) * 1e6) != int(par["delta_ppm_cpu_total_ns"])):
            raise ValueError("Diferença de CPU inconsistente")
    linhas, sinais, aumentos = [], 0, 0
    for rede in redes:
        midia, taxa, atraso, perfil = rede
        grupo = [r for r in pares if condicao(r) == rede]
        def variacao(t):
            return delta_ms(-median(int(r[f"ganho_{t}_ns"]) for r in grupo) / 1e6)
        cpu = median(int(r["delta_ppm_cpu_total_ns"]) for r in grupo) / 10000
        subiu = sum(int(r["delta_cpu_total_ns"]) > 0 for r in grupo)
        aumentos += subiu
        revisar = cpu >= 5 and subiu >= 3
        sinais += int(revisar)
        linhas.append(("11,38" if midia == "regular" else "49,19", taxa, atraso + " ms",
                       "2" if perfil == "limitada" else "Livre", variacao(2500), variacao(5000),
                       f"{cpu:+.2f}%".replace(".", ","), contagem(subiu, len(grupo)), "Sim" if revisar else "—"))
    return detalhes("Android em bancada · Entregar só o primeiro bloco em partes e medir CPU",
                    '<p>A variante L libera trechos de 256 KiB apenas no primeiro bloco de 4 MiB. '
                    'N aguarda o bloco completo. A variação é L menos N dentro do par. '
                    'Tempo negativo indica que o áudio e o vídeo chegaram antes ao extrator.</p>'
                    + tabela("Medianas de quatro pares por rede · vídeo em Mb/s e limites em MiB/s",
                             ["Vídeo", "Rede", "Atraso", "Teto por conexão", "Até 2,5 s", "Até 5 s",
                              "CPU", "CPU maior", "Rever CPU"], linhas)
                    + f'<p>O tempo de CPU subiu em {aumentos} de {len(pares)} pares. Em {sinais} das {len(redes)} condições '
                      'a mediana subiu ao menos 5% e o aumento apareceu em pelo menos três dos quatro pares.</p>'
                      '<p class="note">JVM em bancada. A CPU soma o leitor e os trabalhadores. A variante também valida '
                      'a identidade do arquivo. O teste não mede a primeira imagem nem o consumo de energia da TV. '
                      'A versão de produção mantém os limites de reserva.</p>')


def tamanho_bloco(dados):
    """Conta trios, sem tratar os dez marcos da mesma leitura como dez sessões."""
    redes = [("regular", taxa, atraso, "normal") for taxa in ("2", "8") for atraso in ("25", "350")]
    redes += [("regular", "8", atraso, "limitada") for atraso in ("25", "350")]
    redes += [("alta", "8", "350", perfil) for perfil in ("normal", "limitada")]
    ordens = ("421", "124", "214", "412", "142", "241")
    marcos = ("0", "1000000", "1500000", "2500000", "5000000", "8000000", "10000000", "12000000",
              "14000000", "16000000")
    esperado = Counter((*rede, str(i), ordem, mib, alvo) for rede in redes
                       for i, ordem in enumerate(ordens, 1) for mib in ("1", "2") for alvo in marcos)
    campos = ("midia", "taxa_mib", "atraso_ms", "perfil", "rodada", "ordem", "mib", "alvo_us")
    if Counter(tuple(r[k] for k in campos) for r in dados) != esperado:
        raise ValueError("Trios de leitura 4K incompletos ou repetidos")

    linhas = []
    for midia, rede, legenda in (("regular", None, "11,38 Mb/s · seis redes"),
                                 ("alta", "normal", "49,19 Mb/s · sem teto por conexão"),
                                 ("alta", "limitada", "49,19 Mb/s · teto por conexão")):
        for mib in ("2", "1"):
            g = [r for r in dados if r["midia"] == midia and r["mib"] == mib and (not rede or r["perfil"] == rede)]
            def coluna(alvo):
                t = [-int(r["ganho_ns"]) for r in g if r["alvo_us"] == alvo]
                return delta_ms(median(t) / 1e6) + " · " + contagem(sum(n < 0 for n in t), len(t))
            gets = median(int(r["delta_gets_fim"]) for r in g if r["alvo_us"] == "16000000")
            linhas.append((legenda, mib + " MiB", coluna("2500000"), coluna("16000000"),
                           f"{gets:+g}".replace(".", ",")))
    return detalhes("O tamanho do bloco depende da taxa do vídeo · 144 leituras 4K",
                    '<p>Com taxa moderada, 2 MiB anteciparam os dois marcos nas seis redes. Em alta taxa, '
                    'a cobertura de 16 s chegou mais tarde em todos os pares. O app mantém 4 MiB.</p>'
                    + tabela("Mediana da diferença para 4 MiB · pares com reserva mais cedo",
                             ["Arquivo e rede", "Bloco", "Até 2,5 s", "Até 16 s", "GETs extras"], linhas)
                    + '<p class="note">Tempos negativos indicam que a reserva chegou antes. Cada trio compara '
                      'os três tamanhos para a mesma mídia e rede. O número de GETs inclui pedidos até o encerramento. '
                      'As redes de alta taxa tinham 8 MiB/s compartilhados e 350 ms por pedido. Na segunda, '
                      'cada conexão podia usar até 2 MiB/s. O teste vai até o extrator, sem medir a TV.</p>')


def proximo_episodio(resumo, casos, custos):
    por_versao = {(r["revisao"], r["lg"]): r for r in resumo}
    if len(por_versao) != len(resumo) or len(resumo) != 6:
        raise ValueError("Falta uma variante de Próximo")
    final = por_versao["f919974d9", "0"]
    for v in (("f919974d9", "1"), ("909d5dbda", "0"), ("53c159803", "0")):
        if por_versao[v]["sha256"] != final["sha256"]:
            raise ValueError("A decisão mudou na otimização de Próximo")
    chaves = ("cenario", "manual", "guardada", "ordem", "politica", "prioridade")
    amostras = {}
    linhas = []
    for nome, rev in (("Base 2.1", "aa40147a8"), ("Antes do ajuste de grupo", "248038363"),
                      ("Integração", "f919974d9")):
        r = por_versao[rev, "0"]
        lote = [t for t in casos if t["revisao"] == r["dados"]]
        d = {tuple(x[k] for k in chaves): x for x in lote}
        if len(lote) != len(d) or len(d) != int(r["casos"]) or (amostras and d.keys() != amostras["aa40147a8"].keys()):
            raise ValueError("Casos de episódio incompatíveis")
        vizinhos = sum(t["video"] in ("1", "3") for t in lote)
        obsoletos = sum(t["cenario"] in ("perfil", "sessao") and (t["video"] != "0" or t["folha"] != "0")
                        for t in lote)
        if vizinhos != int(r["vizinhos"]):
            raise ValueError("Contagem de episódios incorretos divergente")
        linhas.append((nome, r["e2"], vizinhos, r["listas"], r["sem_acao"], obsoletos))
        amostras[rev] = d
    antes, depois = amostras["248038363"], amostras["f919974d9"]
    evitadas = sum(x["cenario"] == "proximo" and x["manual"] == "1" and x["folha"] == "1"
                   and depois[k]["video"] == "2" and depois[k]["sondas"] == "1" for k, x in antes.items())

    trabalho = []
    for lg, tipo, nome in (("0", "mkv", "MKV · Sem prioridade de MP4"),
                           ("1", "mkv", "LG · Todos MKV"), ("1", "mp4", "LG · Todos MP4"),
                           ("1", "misto", "LG · MP4 no final"), ("1", "vizinho", "LG · Só o último é E2")):
        valores = []
        for v in ("909d5dbda", "f919974d9"):
            g = [r for r in custos if r["versao"] == v and r["lg"] == lg and r["modo"] == tipo and r["total"] == "128"]
            if len(g) != 3 or len({r["consultas"] for r in g}) != 1:
                raise ValueError("Custo de seleção instável")
            valores.append(f'{int(g[0]["consultas"]):,}'.replace(",", "."))
        trabalho.append((nome, *valores))
    return (f"<p>A integração evitou <strong>{evitadas} aberturas da lista</strong> ao avançar com o grupo "
            "já escolhido. Em cada uma, o episódio certo seguiu para o player após uma única consulta à fonte.</p>"
            + tabela("276 cenários de episódio por versão · O destino esperado é o episódio 2, a lista ou nenhuma ação",
                     ["Versão", "Episódio 2", "Outro episódio", "Lista", "Sem ação", "Ações após mudar perfil ou sessão"], linhas)
            + '<p class="note">A última coluna identifica um subconjunto das ações anteriores. A lista é necessária '
              'quando falta o episódio ou a preferência exige uma escolha. A matriz usa uma temporada sintética e '
              'observa o arquivo entregue ao player. Ela não mede imagem nem frequência no catálogo.</p>'
            + detalhes("Quanto trabalho o app evitou na lista de 128 opções",
                       tabela("Consultas às regras de grupo · O arquivo escolhido foi o mesmo",
                              ["Cenário", "Antes", "Depois"], trabalho)
                       + '<p class="note">O app só calcula a melhor alternativa quando ela pode mudar a decisão. '
                         'Cada busca descarta esse resultado ao terminar. Na LG, o MP4 da mesma resolução '
                         'continuou com preferência quando a regra estava ativa.</p>'))


def resolucao_proximo(dados):
    """Compara a decisão final do mesmo conjunto de 240 entradas com e sem identidade."""
    itens = {(r["serie"], r["revisao"]): r for r in dados}
    revisoes = ("aa40147a8", "248038363", "b4f5a3d97", "faf9b5f72", "875ebc599")
    chaves = {(s, r) for s in ("rotas", "sem_id") for r in revisoes}
    chaves.update(("controles", r) for r in ("b4f5a3d97", "875ebc599"))
    if len(itens) != len(dados) or set(itens) != chaves:
        raise ValueError("Séries incompletas ou repetidas de resolução")
    for (serie, _), r in itens.items():
        total = 752 if serie == "controles" else 240
        contagens = [int(r[k]) for k in ("e1", "e2_1080p", "e2_2160p")]
        if (min(*contagens, int(r["lista"])) < 0 or int(r["casos"]) != total
                or sum(contagens) + int(r["lista"]) != total or sum(contagens) != int(r["sondas"])):
            raise ValueError("As entregas não correspondem às sondas")
    linhas = []
    for s, titulo in (("rotas", "Mesma instalação"), ("sem_id", "Sem identificação")):
        antes, depois = (itens[s, rev] for rev in ("b4f5a3d97", "875ebc599"))
        if any(antes[k] != depois[k] for k in ("e1", "lista", "sondas")) or int(depois["e1"]):
            raise ValueError("O controle de resolução alterou as entregas")
        linhas.append((titulo, antes["e2_2160p"], depois["e2_2160p"], depois["e2_1080p"],
                       depois["lista"], depois["sondas"]))
    a, b = (itens["rotas", rev] for rev in ("b4f5a3d97", "875ebc599"))
    ganho = int(b["e2_2160p"]) - int(a["e2_2160p"])
    return ('<h3>Quando o mesmo grupo passa de 4K para 1080p</h3>'
            f'<p>Em <strong>{ganho} casos adicionais</strong>, o próximo episódio manteve o 4K que já tocava, '
            'com uma consulta por entrega. A alternativa precisava vir da mesma instalação e passar pelos '
            'controles de edição, vídeo e som. Sem identidade confirmada, o app preservou o grupo em 1080p.</p>'
            + tabela("240 situações por linha · arquivo entregue para o episódio 2",
                     ["Origem", "4K antes", "4K depois", "1080p depois", "Lista depois", "Consultas depois"], linhas)
            + '<p class="note">Cada série inclui 1080p intencional, escolhas manuais e listas sem 4K. '
              'O controle compara os ajustes de grupo e de resolução. Outras 752 rotas controlam as preferências e '
              'as diferenças entre arquivos. As medidas vêm do seletor na VM e não comprovam a imagem na TV.</p>')


def prioridade_antecipada(dados):
    """Resume os dois caminhos conferidos por combinação sem duplicar a amostra."""
    titulos = {"addons": "Por complemento", "provedores": "Por serviço", "ambos": "Ambos",
               "invertida": "Ordem invertida", "terceiro": "Terceiro serviço", "quarto": "Quarto serviço",
               "total": "Total"}
    if not dados:
        return ""
    if Counter(r["politica"] for r in dados) != Counter(titulos.keys()):
        raise ValueError("Políticas de antecipação incompletas ou repetidas")
    campos = ("combinacoes", "antecipadas", "aguardaram", "hash", "url")
    blocos = {r["politica"]: [int(r[k]) for k in campos] for r in dados}
    linhas = []
    for nome, titulo in titulos.items():
        n, antes, depois, por_hash, url = blocos[nome]
        if min(blocos[nome]) < 0 or n != antes + depois or antes != por_hash + url:
            raise ValueError("Resumo de antecipação inconsistente")
        linhas.append((titulo, *(f"{x:,}".replace(",", ".") for x in blocos[nome])))
    if any(blocos["total"][i] != sum(b[i] for k, b in blocos.items() if k != "total")
           for i in range(len(campos))):
        raise ValueError("Contagem de antecipação divergente")
    return (f'<p>A decisão saiu antes da última resposta em <strong>{linhas[-1][2]} de {linhas[-1][1]} '
            'combinações</strong>. Nessas liberações, a escolha coincidiu com a lista completa tanto no Play '
            'direto quanto na ficha. As combinações são sintéticas. A proporção não estima a frequência no catálogo.</p>'
            + detalhes("Ver as regras de prioridade testadas",
                       tabela("Seleção no código de produção com respostas simuladas",
                              ["Regra", "Casos", "Antecipou", "Esperou", "Com hash", "URL direta"], linhas)))


def retomada_resolucao(dados):
    condicoes = {
        "normal": "Play na ficha, sem link",
        "continuar": "Continuar, sem link",
        "guardada": "Último link em 1080p",
        "manual": "Escolha manual e link em 1080p",
        "manual_sem_link": "Escolha manual sem link salvo",
        "falha": "Erro em 4K, alternativa 4K em outro caminho",
        "sonda": "Só a sonda falhou, 4K com novo token",
        "token": "Player e sonda falharam, 4K com novo token",
        "apos_token": "Retomada após a falha, outra 4K disponível",
    }
    if not dados:
        return ""
    chaves = Counter((r["prioridade"], r["caso"]) for r in dados)
    if chaves != Counter((p, c) for c in condicoes for p in ("maxima", "equilibrio")):
        raise ValueError("Controles de retomada incompletos ou repetidos")
    linhas = []
    for nome, descricao in condicoes.items():
        pares = [r for r in dados if r["caso"] == nome]
        if any(pares[0][k] != pares[1][k] for k in pares[0] if k != "prioridade"):
            raise ValueError("Divergência entre os modos, separar a apresentação dos resultados")
        r = pares[0]
        if (r["preferencia_manual"] != str(int(nome.startswith("manual")))
                or r["worker"] not in ("0", "1") or r["url_final_p"] not in ("1080", "2160")
                or r["ranking_apos"] not in ("1080", "2160") or r["aptas_apos"] not in ("1", "2")):
            raise ValueError("Resultado de retomada inválido")
        linhas.append((descricao, r["aptas_apos"], r["ranking_apos"] + "p",
                       "Sim" if r["worker"] == "1" else "Não", r["url_final_p"] + "p"))
    return detalhes("Ver as nove situações de retomada e escolha manual",
                    tabela("Mesma decisão nos modos Equilíbrio e Qualidade máxima",
                           ["Cenário", "Fontes aptas", "Seleção sem preferência", "Usou verificador", "Link entregue"], linhas)
                    + '<p class="note">Cada situação foi repetida cinco vezes nos dois modos. A lista já estava '
                      'carregada. A coluna de seleção mostra o resultado do classificador sem a preferência. '
                      'O teste termina ao entregar a URL ao player simulado.</p>')


def reservas(casos, filas):
    # O ensaio mede a decisão de trocar, sem abrir um vídeo. Um campo de
    # perda vazio identifica uma recusa e nunca entra como troca bem-sucedida.
    originais = [r for r in casos if r["serie"] == "original"]
    declaradas = [r for r in casos if r["serie"] == "declarada"]
    def linha(nome, grupo, prefixo=""):
        escolhidas = [r for r in grupo if r[prefixo + "destino"]]
        curtas = sum(r[prefixo + "prazo_ms"] == "15000" for r in grupo)
        perdas = sum(r[prefixo + "perda"] == "1" for r in escolhidas)
        return nome, len(grupo), curtas, len(escolhidas), len(grupo) - len(escolhidas), perdas
    agregado = [linha("Base 2.1", originais, "base_"),
                linha("Candidata · mesmas entradas", originais),
                linha("Candidata · faixa e áudio declarados", declaradas)]
    recusa = Counter(r["classe_recusa"] for r in casos if not r["destino"])
    curta = [r for r in filas if r["motivo"] == "curta"]
    seguras = sum(r["destino"] == "3" and r["estado_c"] == "sem_sonda" for r in curta)
    por_prazo = []
    for nome, grupo in (("Originais", originais), ("Com dados", declaradas)):
        for ms in (15000, 30000, 60000):
            parte = [r for r in grupo if r["prazo_ms"] == str(ms)]
            por_prazo.append((nome, f"{ms // 1000} s", len(parte), sum(bool(r["destino"]) for r in parte),
                              sum(not r["destino"] for r in parte),
                              sum(r["apos_erro_na_mesma_sessao"].startswith("fonte_") for r in parte)))
    return (tabela("O que a fila escolheu", ["Versão", "Casos", "Prazo de 15 s", "Trocas", "Sem destino", "Perdas"],
                   agregado, compacta=True)
            + '<p class="note">Perda significa menor resolução ou ausência da indicação de Dolby Vision '
              'que a origem trazia. Um selo ausente deixa a faixa desconhecida. O teste não decodificou o vídeo.</p>'
            + f'<p>Das {sum(recusa.values())} recusas nas duas séries da candidata, '
              f'{recusa["incompativel"]} tinham incompatibilidade explícita. '
              f'Em {recusa["incerteza_recusada"] + recusa["incerteza_adiada"]} faltavam dados. '
              f'Em {recusa["incerteza_adiada"]} destas, a mesma fila encontrou outra saída após uma falha real simulada.</p>'
            + detalhes("Ver o efeito do prazo e da primeira falha",
                       tabela("Candidata por prazo", ["Entradas", "Prazo", "Casos", "Trocas", "Sem destino",
                             "Recuperáveis após erro"], por_prazo, compacta=True)
                       + f'<p>Em outros {len(filas)} controles, a primeira reserva falhou. Nos '
                         f'{seguras} de {len(curta)} controles com prazo curto, o app pulou a candidata '
                         'incerta ou incompatível e encontrou a próxima opção compatível. '
                         'Os demais controles simularam uma falha da origem.</p>'))


def identidade_faixas(valor):
    # O Android acrescenta o tamanho salvo entre colchetes. O mesmo sinal
    # pode mudar de posição, por isso comparamos as duas identidades.
    nomes = valor.split()[:2]
    if len(nomes) != 2 or any(not nome.partition("@")[2].isdecimal() for nome in nomes):
        raise ValueError("Faltou a identidade ou a posição de uma das faixas")
    return tuple(nome.partition("@")[0] for nome in nomes)


def faixas(dados):
    nomes = {"pt20": "Principal estéreo", "pt51": "Principal 5.1", "coment": "Comentário",
             "en51": "Original 5.1", "inteira": "Completa", "forcada": "Forçada", "sdh": "SDH"}
    motivos = {"auto_canais": "Automático, estéreo primeiro",
               "auto_comentario": "Automático, comentário primeiro",
               "noite_processa": "Modo noite com processamento",
               "homonimas_invertidas": "Dois áudios de mesmo nome",
               "flags_memoria": "Tipo anterior sem marca própria",
               "sem_classificacao": "Legendas sem nome nem marca"}
    base, nova = "9d62925c3", "248038363"
    if not dados:
        return ""
    linhas, diferencas = [], []
    for versao, titulo in ((base, "Referência"), (nova, "Integrada")):
        acertos = [0, 0, 0]
        for r in dados:
            antes = identidade_faixas(r["abertura"])
            depois = identidade_faixas(r[versao])
            acertos[2] += antes == depois
            for i, (a, b) in enumerate(zip(antes, depois)):
                acertos[i] += a == b
                if a != b and versao == nova:
                    diferencas.append((motivos.get(r["caso"], r["caso"]), nomes[a], nomes[b]))
        linhas.append((titulo, *(contagem(n, len(dados)) for n in acertos)))
    return (tabela("Mesmos sinais após a troca de ordem",
                   ["Versão", "Áudio", "Legenda", "Ambos"], linhas, compacta=True)
            + detalhes("Em que casos a escolha ainda muda?",
                       tabela("Diferenças da versão integrada", ["Condição", "Antes", "Depois"], diferencas)
                       + '<p class="note">Dois áudios principais podem chegar em outra ordem. O app só grava '
                         'a preferência manual. Sem uma identificação confiável, um mesmo número pode esconder '
                         'uma troca entre a fala principal e os comentários ou entre a legenda completa e a forçada.</p>'))


def gerar():
    aberturas = ler("tcl-aberturas.csv")
    gravacoes = ler("tcl-visual.csv")
    superficie, selecao = tcl_superficie(aberturas)
    video = tcl_visual(gravacoes)
    curtas = ler("lg-curtas.csv")
    webos = lg(curtas)
    tizen_uk = ler("tizen-estabilidade-uk/tizen-estabilidade-uk.csv")
    tizen_rj = ler("tizen-estabilidade-rj/tizen-estabilidade-rj.csv")
    distrib, css_seg = distribuicao(ler(LAB / "segmentos/resumo.csv"), ler(LAB / "segmentos/av.csv"))
    samsung = tizen(ler("tizen-trials.csv"), ler("tizen-audit.csv"))
    return f"""<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; base-uri 'none'">
<title>Do OK à imagem · Nuvio 2.1</title>
<style>{CSS}{selecao}{css_seg}</style>
</head>
<body>
<header id="topo">
<a class="skip" href="#resumo">Ir aos resultados</a>
<div class="top">
<div class="brand"><svg width="29" height="27" viewBox="0 0 29 27" aria-hidden="true"><path d="M3 2v23L21 13.5Z" fill="#78e3c5"/><path d="M26 3v21" stroke="#a9bdd2" stroke-width="3"/></svg>NUVIO 2.1</div>
<nav aria-label="Ir para os resultados"><a href="#android">TCL</a><a href="#lab">4K</a><a href="#lg">LG C9</a><a href="#tizen">Tizen</a><a href="#reservas">Troca de fonte</a><a href="#distribuicao">HLS e DASH</a><a href="#faixas">Áudio e legendas</a></nav>
</div>
<div class="intro"><h1>Do OK à imagem</h1>
<p>{destaque(aberturas, gravacoes)}</p></div>
</header>
<main>
<section id="resumo" aria-labelledby="resumo-titulo">
<div class="kicker">30 de dezembro de 2026 · Versões em teste</div>
<div class="heading"><h2 id="resumo-titulo">Tempo até a primeira imagem</h2><span>Meta inicial de 2 segundos</span></div>
{resumo_aparelhos(gravacoes, curtas, tizen_uk, "UK")}
<p class="note">Compare as colunas de cada linha. Os filmes, versões e critérios de imagem variam entre aparelhos. As faixas indicam incerteza de captura. As contagens incluem todos os cliques. No Tizen, as medianas usam somente pares completos. A seção do emulador também verifica se o vídeo continuou por 30 segundos.</p>
</section>
<section id="android" aria-labelledby="tcl-titulo">
<div class="kicker">TV física · Big Buck Bunny</div>
<div class="heading"><h2 id="tcl-titulo">TCL com Android TV</h2><span>1080p · H.264 · 30 fps · AC-3 de seis canais</span></div>
<p>A versão original A foi medida novamente após a candidata G. O primeiro teste usa registros do Android. O segundo confere a imagem em gravações independentes.</p>
{superficie}
<h3>O que coube em dois segundos</h3>
<p>Na comparação final, a TCL só atingiu essa marca quando a pessoa já tinha passado mais tempo na ficha. Essa espera ocorreu antes do OK.</p>
{ate_dois_segundos(aberturas, gravacoes)}
{reserva_tcl(aberturas)}
{tcl_antes_do_ok(aberturas)}
{video}
</section>
<section id="lab" aria-labelledby="lab-titulo">
<div class="kicker">TCL física · Controle sintético</div>
<div class="heading"><h2 id="lab-titulo">Fluidez em 4K</h2><span>3840 × 2160 · 24 fps · SDR · AAC silencioso</span></div>
{laboratorio()}
{internet()}
{prioridade_bloco(ler(LAB / "promocao-android/matroska/bloco/prioridade/pares.csv"))}
{tamanho_bloco(ler(LAB / "promocao-android/matroska/bloco/tamanhos/comparacoes_regular.csv") + ler(LAB / "promocao-android/matroska/bloco/tamanhos/comparacoes_alta.csv"))}
{partes_bloco(ler(LAB / "promocao-android/matroska/bloco/partes/tabelas/pares.csv"))}
{primeiro_bloco(ler(LAB / "promocao-android/matroska/bloco/primeiro/tabelas/pares.csv"), ler(LAB / "promocao-android/matroska/bloco/primeiro/tabelas/sessoes.csv"))}
</section>
<section id="lg" aria-labelledby="lg-titulo">
<div class="kicker">TV física · Sintel</div>
<div class="heading"><h2 id="lg-titulo">LG C9 com webOS</h2><span>4K · Botão Continuar</span></div>
<p>As capturas delimitam quando o crédito inicial ficou legível sobre as montanhas. A abertura escura e as pausas até esse momento entram no tempo. A reprodução começou perto do início do filme.</p>
{webos}
{lg_etapas(ler("lg-curtas.csv"), ler("lg-longas.csv"), ler("lg-inicio.csv"))}
</section>
<section id="tizen" aria-labelledby="tizen-titulo">
<div class="kicker">Emulador no Windows · TPK nativo</div>
<div class="heading"><h2 id="tizen-titulo">Tizen 10</h2><span>Vídeo sintético · Saída em 1080p</span></div>
<p>O tempo vai do envio de OK ao reconhecimento de um padrão de cores. Nos cenários com dois provedores, o primeiro já tinha o vídeo pronto. O segundo ofereceu o mesmo arquivo quatro segundos após o Play.</p>
<h3>Imagem certa e 30 segundos de movimento</h3>
<p>Na série mais recente entre versões, U usa <code>1c6b044bc</code> e K usa <code>4dfdf63fb</code>. São 12 pares no padrão e oito com recuperação. O vídeo de 140 s tem AVC 4K a 24 fps e AAC estéreo silencioso. A saída é 1080p.</p>
{tizen_continuidade(tizen_uk, ler("tizen-estabilidade-uk/tizen-estabilidade-uk-prazos.csv"), "UK")}
<p><strong>Com recuperação ativa</strong>, K mostrou a fonte preferida antes em todos os oito pares. A escolha adiantou 4,041 s e a imagem adiantou 3,825 s nas medianas pareadas. O segundo provedor não podia melhorar a escolha.</p>
<p><strong>Na configuração padrão</strong>, a imagem chegou em até 2 s nos 24 cliques. K demorou 169 ms a mais na mediana pareada. As duas versões confirmaram os 30 s em 11 de 12 cliques. Em três dos 40 testes houve lacunas de observação. Não dá para afirmar que o vídeo parou nesses intervalos.</p>
{tizen_etapas_uk(tizen_uk)}
<p class="note">Estabilidade exige imagem em movimento, avanço de ao menos 29 s do relógio do player, passagem pela emenda aos 20 s e ausência de erro, pausa ou reinício na janela. Uma lacuna de observação pode impedir a confirmação. O ensaio não mede nitidez em TV física, áudio audível nem travamentos entre amostras.</p>
<details><summary>Comparação anterior de R e J · 32 cliques</summary>
<p>O controle R usa <code>9d62925c3</code>. A candidata J usa <code>248038363</code> com os reparos de áudio e legenda. São oito pares por cenário, com ordem alternada e um OK por tentativa. O vídeo de 140 s tem AVC 4K a 24 fps e AAC estéreo silencioso. A saída do emulador é 1080p.</p>
{tizen_continuidade(tizen_rj, ler("tizen-estabilidade-rj/tizen-estabilidade-rj-prazos.csv"))}
</details>
<details><summary>Comparar a revisão anterior e os testes de gesto</summary>
<h3>Preferência pronta ou tardia</h3>
<p>O controle R usa <code>9d62925c3</code>. A integração I usa <code>109b50a74</code>, anterior aos ajustes de áudio e legenda. Alternamos a ordem entre versões. Nos 32 cliques, confirmamos a fonte certa, o vídeo e o movimento. O arquivo era 4K AVC, 24 fps, SDR, com AAC estéreo silencioso.</p>
{tizen_pares(ler("tizen-integracao/tizen-pares.csv"))}
<p>O ganho veio de parar de aguardar o segundo provedor quando ele já não podia mudar a escolha. Na condição tardia, a primeira oferta tinha prioridade menor. As duas versões esperaram a preferida.</p>
{tizen_acao_aplicada(ler("tizen-integracao/gesto-aplicado/tizen-gesto-ok.csv"))}
<h3>Configuração padrão e uma única fonte</h3>
<p>Com dois provedores e recuperação desligada, a integração I levou mais tempo em cinco dos sete pares completos. Em ID04, um OK de 85,539 ms abriu Fontes. Não houve pedido de Play nem vídeo. Faltam os horários de entrada no app para explicar o erro.</p>
{tizen_controles(ler("tizen-padrao/tizen-controles.csv"))}
<p>Com uma fonte, a mediana das diferenças mudou de −341 ms para +84 ms ao retirar o primeiro bloco. A ordem das versões também afetou o resultado no modo padrão. Os dados não demonstram ganho geral.</p>
</details>
<details><summary>Consultar as primeiras rodadas com outras versões</summary>
<p class="note">O controle A usa a revisão <code>f3a8bddb5</code>. A candidata X usa <code>2a9862df6</code>. O teste foi executado no emulador, sem TV Samsung física.</p>
{samsung}
{relogio(ler("tizen-gatilho.csv"))}
{gesto_tizen(ler("tizen-gestos/tizen-gestos.csv"), ler("tizen-controle/tizen-controle.csv"))}
</details>
</section>
<section id="reservas" aria-labelledby="reservas-titulo">
<div class="kicker">Laboratório · IBM com Linux ARM64</div>
<div class="heading"><h2 id="reservas-titulo">Escolha e troca de fonte</h2><span>Vídeo sob demanda</span></div>
<p>No teste com uma fonte 4K e duas alternativas em 1080p, a troca automática foi bloqueada. O cartão de erro manteve o botão <strong>Próxima fonte</strong> para uma troca manual. A versão combinada passou nos testes do cartão em Linux e Android simulado, além dos 276 casos de episódio.</p>
{primeira_fonte(ler("ibm-integracao.csv"))}
{prioridade_antecipada(ler(LAB / "prioridade/resumo.csv"))}
<h3>Próximo sem escolher de novo</h3>
{proximo_episodio(ler(LAB / "proximo-episodio/resumo.csv"), ler(LAB / "proximo-episodio/casos.csv"), ler(LAB / "grupo/consultas.csv"))}
{resolucao_proximo(ler(LAB / "proximo-episodio/resolucao/resumo.csv"))}
<h3>Quando o 1080p fica salvo depois de um erro em 4K</h3>
<p>Ao retomar o mesmo filme, o último link de 1080p pôde vencer outra 4K apta. O atalho pulou o verificador mesmo sem escolha manual. O teste usou uma lista sintética. Falta saber quais fontes estavam disponíveis na TCL.</p>
{retomada_resolucao(ler(LAB / "retomada-qualidade/resultados.csv"))}
{reserva_expirada(ler(LAB / "reserva100/dados/amostras404rev.csv"))}
<h3>Quando a primeira fonte demora a responder</h3>
<p>Uma fonte sem sinal pode ganhar uma reserva aos 15 segundos. Para isso, o app precisa confirmar a qualidade antes da troca. Com os dados incompletos da primeira série, nenhuma das 48 aberturas da candidata recebeu o prazo curto.</p>
{reservas(ler("vod-matriz-casos.csv"), ler("vod-matriz-filas.csv"))}
{playlist_hls(ler("hls-casos.csv"))}
</section>
<section id="distribuicao" aria-labelledby="distribuicao-titulo">
<div class="kicker">Laboratório · FFmpeg 8.0.1 na IBM</div>
<div class="heading"><h2 id="distribuicao-titulo">Índices e segmentos</h2><span>4K · Mesmo vídeo em MP4, HLS e DASH</span></div>
<p>Nas 432 aberturas, o quadro decodificado coincidiu com o esperado. Antecipar os índices ajudou no início. Encurtar segmentos ajudou longe da fronteira de acesso. O DASH apresentou lacunas de som neste leitor.</p>
{distrib}
<p class="note">Origem sintética com limite conjunto de 8 MiB/s. Medimos a chegada do quadro completo na VM. O painel da TV e a seleção de qualidade não participam desse tempo.</p>
</section>
<section id="faixas" aria-labelledby="faixas-titulo">
<div class="kicker">Laboratório · Arquivos MKV sintéticos</div>
<div class="heading"><h2 id="faixas-titulo">Áudio e legendas</h2><span>AC-3 estéreo e 5.1 · Português e inglês</span></div>
<p>Trocar de episódio pode mudar o número da faixa. A versão integrada usa o nome e o tipo para reconhecer a escolha manual. Sem histórico, um comentário identificado perde o desempate para a faixa principal.</p>
{faixas(ler(FAIXAS / "escolhas_android.csv"))}
<p>Uma regra experimental tentou reconhecer uma legenda sem nome pela marca de outra faixa. Corrigiu a troca de ordem, mas escolheu a legenda errada quando só os marcadores mudaram. A versão K manteve a regra anterior.</p>
<p class="note">Comparação de <code>9d62925c3</code> e <code>248038363</code> na VM. Os rótulos do MKV e os do Android deram as mesmas contagens nos mesmos casos. A validação usou tons decodificados por canal e texto conhecido. Falta conferir a saída física, a sincronização e o instante da primeira fala na TV.</p>
</section>
</main>
<footer><span>Cada comparação mantém o formato de entrada do cenário. Uma queda de resolução fica fora da mediana. As medições não comprovam HDR, qualidade audível, estabilidade ao longo do filme ou o tempo de resposta do painel físico.</span><a href="#topo">Voltar ao início</a></footer>
</body></html>
"""


if __name__ == "__main__":
    (ROOT / "painel.html").write_text(gerar(), encoding="utf-8")
