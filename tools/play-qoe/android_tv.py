#!/usr/bin/env python3
"""Cruza OK, Media3 e SurfaceFlinger na TV sem exportar linhas livres do logcat."""
import argparse
import csv
import re
import sys
from decimal import Decimal
from pathlib import Path

NS = 1_000_000
TETO = (1 << 63) - 1
ID = r"P[A-Z][EQWV]\d{2}"
CAMPOS = (
    "ensaio", "estado", "espera_ms", "player_ms", "apresentacao_ms", "sequencia_ms",
    "preparo", "video", "tamanho", "fps", "hdr", "audio", "idioma", "canais", "hz",
    "duracao_ms", "faixas_audio", "faixas_legenda", "retomada_pct", "cargas", "dialogos",
    "segunda_ms", "intervalo_ms", "pronto_ms", "audio_estimado_ms", "audio_callback_ms",
    "saida_audio", "buffer_adotado_ms", "estado_audio",
)
FORMATO = CAMPOS[CAMPOS.index("video"):CAMPOS.index("cargas")]
HDR = r"(?:none|HDR10\+?|HLG|DolbyVision|SDR|HDR|unknown)"
IDIOMA = r"(?:[a-zA-Z]{2,3}(?:[-_][a-zA-Z]{4})?(?:[-_](?:[a-zA-Z]{2}|[0-9]{3}))?|null)"
SAIDAS = {"pcm", "codificado", "offload", "tunneling", "offload+tunneling", "desconhecida"}


def campo(linha, chave, padrao):
    valores = re.findall(r"(?:^|\s)" + chave + r"=(\S*)", linha)
    if len(valores) == 1 and re.fullmatch(padrao, valores[0]):
        return valores[0]
    return ""


def sessao(linha):
    return campo(linha, "sessao", r"[0-9]{1,10}")


def saida_audio(linha):
    # AudioFormat do AudioTrack de saída. O MIME de entrada não determina a saída.
    encoding = campo(linha, "encoding", r"[0-9]{1,3}")
    offload = campo(linha, "offload", "true|false")
    tunel = campo(linha, "tunneling", "true|false")
    if not (encoding and offload and tunel):
        return "desconhecida"
    if offload == "true":
        return "offload+tunneling" if tunel == "true" else "offload"
    if tunel == "true":
        return "tunneling"
    if int(encoding) in (2, 3, 4, 21, 22):
        return "pcm"
    if 5 <= int(encoding) <= 20 or 23 <= int(encoding) <= 32:
        return "codificado"
    return "desconhecida"


def categorias(linha):
    """A lista permitida elimina URLs, IDs de catálogo, caminhos, perfis e texto livre."""
    if "NuvioAB" in linha:
        m = re.search(r"\b(" + ID + r"_(?:arm|begin|sent|back|timeout|intervencao|meta|callback|surface))\b", linha)
        if m:
            return "mark " + m[1]
    elif "handleKeyBeforeQueueing" in linha and "ACTION_DOWN" in linha:
        m = re.search(r"KEYCODE_(DPAD_CENTER|ENTER|BACK)\b.*\beventTime=(\d+)", linha)
        if m:
            return f"key {m[1]} eventTime={m[2]}"
    elif "onRenderedFirstFrame renderer=video" in linha:
        hdr = campo(linha, "hdr", HDR)
        if hdr:
            chave = sessao(linha)
            return "quadro hdr=" + hdr + (" sessao=" + chave if chave else "")
    elif "[audio]" in linha and "AudioTrack " in linha:
        chave = sessao(linha) or "?"
        if re.search(r"AudioTrack avancando(?:\s|$)", linha):
            inicio = campo(linha, "inicioMs", r"[0-9]{13}") or "invalido"
            return f"atrack sessao={chave} inicio_ms={inicio}"
        if "AudioTrack encoding=" in linha:
            return f"atrack sessao={chave} saida={saida_audio(linha)}"
    elif "[play-qoe]" in linha:
        m = re.search(r"\bevento=(pedido|carga|dialogos_ativos|pergunta|dialogo_duracao|dialogo_outro_corte)(?=\s|$)", linha)
        if m:
            return "qoe evento=" + m[1]
    elif "[quadro] video=" in linha:
        m = re.search(r"\bvideo=([\d.]+)fps", linha)
        if m:
            return "fps video=" + m[1] + "fps"
    elif "onPlaybackStateChanged state=" in linha:
        estado = campo(linha, "state", r"[1-4]")
        m = re.search(r"\bvideo\((video/[a-zA-Z0-9._-]+)\)", linha)
        if estado or m:
            return "state" + (" st=" + estado if estado else "") + (f" video({m[1]})" if m else "")
    elif "selecionada grupoIndice=" in linha:
        m = re.search(r"\bidioma=" + IDIOMA + r" mime=audio/[a-zA-Z0-9._-]+ canais=\d+ hz=\d+", linha)
        if m:
            return "audio " + m[0]
    elif "[preparo] adotado" in linha:
        buffer = campo(linha, "buffer_ms", r"[0-9]{1,9}")
        return "prebuffer adotado" + (" buffer_ms=" + buffer if buffer else "")
    elif "[video] android evento 1 (" in linha:
        m = re.search(r"evento 1 \((\d+),", linha)
        if m:
            return "duration " + m[1]
    elif "[video] android evento 6 (" in linha:
        m = re.search(r"evento 6 \((\d+),\s*(\d+)\)", linha)
        if m:
            return "size " + m[1] + ", " + m[2]
    elif "[video] faixas:" in linha:
        m = re.search(r"faixas: (\d+) audio, (\d+) legenda", linha)
        if m:
            return f"tracks {m[1]} {m[2]}"
    elif "[player]" in linha and "tocando em" in linha:
        m = re.search(r"retomada (\d+)%", linha)
        if m:
            return "app tocando em retomada " + m[1] + "%"
    elif "erro do player" in linha or "onPlayerError" in linha:
        return "erro_player"
    return None


def filtrar(linhas):
    for linha in linhas:
        linha = linha.strip()
        if re.fullmatch(r"SF (?:start " + ID + r"|render \d+\.\d+|(?:ui|layer) \d+|"
                        r"f \d+ \d+ \d+|frames \d+(?: \d+)?|abort [a-z]+)", linha):
            yield linha
        elif re.match(r"^\d{10}\.\d+ ", linha):
            evento = categorias(linha)
            if evento:
                yield linha.split()[0] + " " + evento


def tempos_superficie(dados, tecla, fps):
    """Posição 2 é actualPresentTime. Exige timestamps de um buffer de vídeo."""
    if (len(dados.get("ui", [])) != 1 or len(dados.get("layer", [])) != 1
            or dados["ui"] == dados["layer"] or len(dados.get("frames", [])) != 1):
        raise ValueError("camada_ambigua")
    n = int(dados["frames"][0].split()[0])
    linhas = dados.get("f", [])
    # A TCL expõe até 127 entradas. Valores inválidos são filtrados no
    # aparelho. 126 entradas válidas já podem corresponder ao anel cheio.
    if n >= 120 or n < len(linhas):
        raise ValueError("janela_invalida")
    quadros = []
    for linha in linhas:
        pedido, apresentado, pronto = map(int, linha.split())
        if not (0 < pedido < TETO and 0 < pronto < TETO and 0 < apresentado < TETO):
            continue
        if apresentado < tecla or (quadros and apresentado < quadros[-1]):
            raise ValueError("relogio_invalido")
        if not quadros or quadros[-1] != apresentado:
            quadros.append(apresentado)
    if not quadros:
        raise ValueError("sem_apresentacao")
    if len(dados.get("render", [])) != 1:
        raise ValueError("sem_callback")
    aviso = int(Decimal(dados["render"][0]) * 1_000_000_000)
    if aviso < tecla:
        raise ValueError("callback_anterior")
    # Quatro apresentações distintas. Tolera o intervalo de dois quadros + 1 ms.
    limite = 2_000_000_000 / fps + NS if fps > 0 else 0
    seq = next((q for i, q in enumerate(quadros[:-3]) if all(
        quadros[j+1] - quadros[j] <= limite for j in range(i, i+3))), None)
    segunda = quadros[1] if len(quadros) > 1 else None
    intervalo = round((segunda - quadros[0]) / NS, 1) if segunda is not None else ""
    tempos = tuple(round((t - tecla) / NS, 1) if t is not None else ""
                   for t in (aviso, quadros[0], seq, segunda))
    return (*tempos, intervalo)


def valor(bloco, padrao):
    opcoes = {m[1] for m in re.finditer(padrao, bloco)}
    if len(opcoes) > 1:
        raise ValueError("mudanca_de_formato")
    return next(iter(opcoes), "")


def epoca_ms(linha):
    instante = linha.partition(" ")[0]
    if not re.fullmatch(r"[0-9]{10}\.[0-9]{1,9}", instante):
        return None
    return Decimal(instante) * 1000


def medir_audio(resultado, linhas, quadro, ok, fim):
    """Falhas exclusivas de AudioTrack não invalidam a medição do vídeo."""
    eventos = [l for l in linhas if " atrack " in l]
    if not eventos:
        return "sem_sinal"
    alvo = sessao(quadro)
    if not alvo or any(not sessao(l) for l in eventos):
        return "sem_sessao"
    mesmos = [l for l in eventos if sessao(l) == alvo]
    if not mesmos:
        return "outra_sessao"
    configs = [l for l in mesmos if " saida=" in l]
    avancos = [l for l in mesmos if " inicio_ms=" in l]
    if len(configs) > 1 or len(configs) + len(avancos) != len(mesmos):
        return "configuracao_ambigua"
    if len(avancos) > 1:
        return "avanco_ambiguo"
    if ok is None or fim is None or any(
            (t := epoca_ms(l)) is None or not ok <= t <= fim for l in mesmos):
        return "relogio_invalido"
    via = campo(configs[0], "saida", r"[a-z+]+") if configs else "desconhecida"
    if via not in SAIDAS:
        return "configuracao_invalida"
    if not avancos:
        resultado["saida_audio"] = via if via != "desconhecida" else ""
        return "sem_avanco"
    callback = epoca_ms(avancos[0])
    inicio = campo(avancos[0], "inicio_ms", r"[0-9]{13}")
    if (not inicio or not ok <= int(inicio) <= callback or
            (configs and epoca_ms(configs[0]) > callback)):
        return "relogio_invalido"
    resultado.update(audio_estimado_ms=float(round(int(inicio) - ok, 1)),
                     audio_callback_ms=float(round(callback - ok, 1)),
                     saida_audio=via if via != "desconhecida" else "")
    return "ok"


def medir_marcos(resultado, linhas, clique, quadro):
    # Os eventos do logcat e inicioMs usam epoch. eventTime e SurfaceFlinger
    # são monotônicos e ficam no cálculo de vídeo, com a validação já feita.
    ok = epoca_ms(clique)
    fim = epoca_ms(next((l for l in linhas if " key BACK " in l), linhas[-1]))
    pronto = next((l for l in linhas if re.search(r" state (?:st|state)=3(?: |$)", l)), None)
    if pronto and ok is not None and fim is not None:
        instante = epoca_ms(pronto)
        if instante is not None and ok <= instante <= fim:
            resultado["pronto_ms"] = float(round(instante - ok, 1))
    adotados = [l for l in linhas if " prebuffer adotado" in l]
    if len(adotados) == 1 and ok is not None and fim is not None:
        buffer = campo(adotados[0], "buffer_ms", r"[0-9]{1,9}")
        instante = epoca_ms(adotados[0])
        if buffer and instante is not None and ok <= instante <= fim:
            resultado["buffer_adotado_ms"] = int(buffer)
    resultado["estado_audio"] = medir_audio(resultado, linhas, quadro, ok, fim)


def amostra(nome, linhas, dados, espera):
    resultado = dict.fromkeys(CAMPOS, "")
    resultado["ensaio"] = nome
    bloco = "\n".join(linhas)
    try:
        cliques = [l for l in linhas if re.search(r" key (DPAD_CENTER|ENTER) ", l)]
        if len(cliques) != 1 or "eventTime=" not in cliques[0]:
            raise ValueError("tecla_ambigua")
        tecla = int(cliques[0].split("eventTime=")[1])
        if espera:
            resultado["espera_ms"] = int((Decimal(cliques[0].split()[0]) - espera) * 1000)
        resultado["preparo"] = "adotado" if " prebuffer adotado" in bloco else "sem_sinal"
        if re.search(r"\bevento=carga\b", bloco):
            resultado["cargas"] = len(re.findall(r"\bevento=carga\b", bloco))
        alertas = [nome for nome in ("pergunta", "dialogo_duracao", "dialogo_outro_corte")
                   if re.search(r"\bevento=" + nome + r"\b", bloco)]
        resultado["dialogos"] = ("+".join(alertas) if alertas else
                                  "sem_sinal" if "evento=dialogos_ativos" in bloco else "desconhecido")
        if alertas:
            raise ValueError("intervencao_detectada")
        if " erro_player" in bloco or " falha" in bloco:
            raise ValueError("erro_player")
        if "_timeout" in bloco:
            raise ValueError("sem_quadro_20s")
        if "_intervencao" in bloco:
            raise ValueError("sem_confirmacao_antes_de_voltar")
        if not linhas or not linhas[-1].endswith("_back"):
            raise ValueError("corte")
        if " app tocando em " not in bloco:
            raise ValueError("reproducao_nao_confirmada")
        if " key BACK " in bloco.partition(" app tocando em ")[0]:
            raise ValueError("intervencao_antes_da_confirmacao")
        if bloco.count(" quadro ") != 1:
            raise ValueError("quadro_ambiguo")
        fps = valor(bloco, r" fps video=(\d+(?:\.\d+)?)fps")
        aviso, imagem, sequencia, segunda, intervalo = tempos_superficie(dados, tecla, float(fps or 0))
        callback = next(l for l in linhas if " quadro " in l)
        demora = Decimal(callback.split()[0]) - Decimal(cliques[0].split()[0])
        if abs(float(demora * 1000) - aviso) > 50:
            raise ValueError("relogios_divergentes")
        resultado.update(player_ms=aviso, apresentacao_ms=imagem, sequencia_ms=sequencia, fps=fps,
                         segunda_ms=segunda, intervalo_ms=intervalo)
        medir_marcos(resultado, linhas, cliques[0], callback)
        # As primeiras coletas registravam loadMs e sessao antes do HDR.
        # Aceitar o campo em qualquer posição só no único evento de quadro.
        resultado["hdr"] = campo(callback, "hdr", HDR)
        for chave, padrao in (
            ("video", r"\bvideo\((video/[\w.-]+)\)"),
            ("tamanho", r" size ([1-9]\d*,\s*[1-9]\d*)"),
            ("audio", r"\bmime=(audio/[\w.-]+)"),
            ("idioma", r"\bidioma=(" + IDIOMA + r")(?=\s|$)"),
            ("canais", r"\bcanais=(\d+)"),
            ("hz", r"\bhz=(\d+)"),
            ("duracao_ms", r" duration ([1-9]\d*)"),
            ("faixas_audio", r" tracks (\d+) \d+"),
            ("faixas_legenda", r" tracks \d+ (\d+)"),
            ("retomada_pct", r" app tocando em .*?retomada (\d+)%"),
        ):
            resultado[chave] = valor(bloco, padrao)
        resultado["tamanho"] = re.sub(r",\s*", "x", resultado["tamanho"])
        resultado["estado"] = ("sem_sequencia" if sequencia == "" else
                               "dados_incompletos" if any(resultado[c] == "" for c in FORMATO)
                               else "ok")
    except (ValueError, ArithmeticError) as erro:
        codigo = str(erro)
        resultado["estado"] = codigo if re.fullmatch(r"[a-z0-9_]{1,45}", codigo) else "formato_invalido"
    return resultado


def analisar(linhas):
    superficies = {}
    grupos = {}
    tempos = {}
    anterior = None
    evento = None
    atual = None
    for linha in linhas:
        linha = linha.strip()
        if linha.startswith("SF "):
            _, chave, dado = linha.split(maxsplit=2)
            if chave == "render":
                if evento is not None or not re.fullmatch(r"[0-9]{1,12}\.[0-9]{1,9}", dado):
                    raise ValueError("callback inválido ou repetido")
                evento = dado
            elif chave == "start":
                if dado in superficies or not re.fullmatch(ID, dado):
                    raise ValueError("identificador de camada inválido ou duplicado")
                superficies[dado] = {"render": [evento] if evento else []}
                evento = None
                camada = superficies[dado]
            elif chave == "abort":
                # Um bloqueio anterior ao próximo OK não invalida cliques
                # anteriores já encerrados. Jamais fabrique uma nova amostra.
                if dado not in ("semquadro", "intervencao", "foco", "layers", "saiu", "semui",
                                "titulo", "inicio", "filme", "armado", "escuta"):
                    raise ValueError("captura interrompida antes de terminar o lote")
            elif superficies:
                camada.setdefault(chave, []).append(dado)
            continue
        marca = re.fullmatch(r"(\d+\.\d+) mark (" + ID + r")_(meta|arm|timeout|intervencao|back)", linha)
        if marca:
            nome, acao = marca[2], marca[3]
            if acao == "meta":
                tempos[nome] = Decimal(marca[1])
            elif acao == "arm":
                if nome in grupos:
                    raise ValueError("ensaio repetido")
                grupos[nome] = []
                atual = nome
                tempos.setdefault(nome, anterior)
            elif nome != atual:
                raise ValueError("registro incompleto")
        if atual:
            grupos[atual].append(linha)
            if marca and marca[3] in ("back", "intervencao", "timeout"):
                atual = None
        if " key BACK " in linha:
            anterior = Decimal(linha.split()[0])
    if evento is not None or not grupos or superficies.keys() - grupos.keys():
        raise ValueError("faltam eventos de entrada ou de superfície")
    return [amostra(nome, g, superficies.get(nome, {}), tempos[nome]) for nome, g in grupos.items()]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("arquivos", type=Path, nargs="*")
    parser.add_argument("--filtrar", action="store_true", help="filtra a captura recebida em stdin")
    args = parser.parse_args()
    if args.filtrar:
        if args.arquivos:
            parser.error("use apenas stdin para filtrar")
        for evento in filtrar(sys.stdin):
            print(evento)
        return
    try:
        linhas = []
        for arquivo in args.arquivos:
            with arquivo.open(encoding="utf-8") as f:
                linhas.extend(analisar(f))
        if not args.arquivos:
            linhas = analisar(sys.stdin)
        if len({l["ensaio"] for l in linhas}) != len(linhas):
            raise ValueError("ensaio repetido em duas capturas")
    except (OSError, ValueError, ArithmeticError) as e:
        parser.error(str(e) if isinstance(e, OSError) else "formato inválido, incompleto ou ensaio repetido")
    escritor = csv.DictWriter(sys.stdout, fieldnames=CAMPOS, lineterminator="\n")
    escritor.writeheader()
    escritor.writerows(linhas)
    if any(l["estado"] != "ok" for l in linhas):
        sys.exit(1)


if __name__ == "__main__":
    main()
