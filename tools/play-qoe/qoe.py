#!/usr/bin/env python3
"""Resumo local de uma captura por processo, sem reimprimir conteúdo do log."""

import argparse
import json
import re
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from typing import Optional

LINHA = re.compile(
    rb"\[play-qoe\] id=([0-9]{1,10}) tentativa=([0-9]{1,10}) "
    rb"evento=([a-z_]{1,24}) ms=([0-9]{1,10}) carga_ms=([0-9]{1,10})\s*$"
)
ENTRADAS = {"assistir", "retomar", "proximo", "retido", "episodio", "pela_sala",
            "biblioteca", "guia", "reparo"}
ALVOS = {"alvo_android", "alvo_tpk", "alvo_webos", "alvo_outro"}
# Vocabulario de src/playmotivo.h.
MOTIVOS = {"troca_falha", "troca_prazo", "troca_travou", "troca_lenta", "troca_pessoa",
           "troca_reparo", "repete", "recarga", "troca_internet",
           "adaptavel_apos_falha", "adaptavel_preventiva", "adaptavel_volta"}
SAIDAS = {"saida_outra", "saida_voltar", "saida_fim", "saida_proximo", "saida_externo",
          "saida_desistiu", "saida_suspensa", "saida_app"}
CLASSES = {"erro_rede", "erro_http", "erro_formato", "erro_audio", "erro_sistema",
           "erro_parado", "erro_outro", "erro_sem_fonte"}
COBERTURA = ("dialogos_ativos", "esperas_ativas")
SINAIS = {"confirmado", "estimado"}
PREPAROS = {"preparo", "preparando"}
DECISOES = {"parcial", "coleta"}
# O que ainda pode sair depois de "estavel", ate o primeiro minuto.
MINUTO = {"trava", "destrava", "minuto", "erro_tardio", "carga_tardia", "fundo"}
FINS = {"fim", "fim_curto", "fim_sem_quadro", "fim_erro"}
EVENTOS = ENTRADAS | PREPAROS | DECISOES | SINAIS | FINS | ALVOS | MOTIVOS | SAIDAS | CLASSES | {
    "esperas_ativas", "erro_desfeito", "fundo", "folha", "sala", "cancelado",
    "pedido", "dialogos_ativos", "pergunta", "dialogo_duracao", "dialogo_outro_corte",
    "carga", "quadro", "novo_quadro", "erro", "parada", "estavel"
} | MINUTO
META_DIRETA = "imagem_2s_estavel_30s_sem_troca_sem_intervencao"


@dataclass
class Pedido:
    entrada: str = "outros"
    preparo: str = "sem_marca"
    sinal: str = "sem_marca"
    dialogos_ativos: bool = False
    pergunta: bool = False
    dialogo_duracao: bool = False
    dialogo_outro_corte: bool = False
    decisao: Optional[int] = None
    parcial: bool = False
    primeira_carga: Optional[int] = None
    quadro: Optional[int] = None
    ate_quadro: Optional[int] = None
    tentativas: int = 0
    ultimo_ms: int = 0
    carga: int = 0
    quadro_atual: bool = False
    erro_atual: bool = False
    erro: bool = False
    parada_atual: bool = False
    parada: bool = False
    estavel: bool = False
    fim: str = ""
    invalido: bool = False
    alvo: str = "sem_marca"
    esperas_ativas: bool = False
    folha: bool = False
    sala: bool = False
    cancelado: bool = False
    saida: str = ""
    desfeitos: int = 0
    fundo_atual: bool = False
    fundo_antes: bool = False
    parada_fundo: bool = False
    motivo: str = ""
    motivo_ms: int = 0
    decidido_ms: Optional[int] = None
    motivos: list = field(default_factory=list)
    trocas_ms: list = field(default_factory=list)
    classes: list = field(default_factory=list)
    minuto: bool = False
    trava_em: Optional[int] = None
    travas: int = 0
    travas_fundo: int = 0
    travas_ms: list = field(default_factory=list)
    erros_tardios: int = 0
    cargas_tardias: int = 0

    @property
    def com_intervencao(self):
        return self.pergunta or self.dialogo_duracao or self.dialogo_outro_corte or self.folha or self.sala

    @property
    def sem_intervencao(self):
        # Uma captura antiga ou cortada durante a abertura não comprova
        # ausência das duas perguntas. Um evento positivo sempre vale.
        return (self.coberto and not self.com_intervencao and
                (self.estavel or bool(self.fim)))

    @property
    def minuto_limpo(self):
        return self.minuto and not self.travas and not self.travas_fundo

    @property
    def coberto(self):
        return all(getattr(self, marca) for marca in COBERTURA)

    def evento(self, nome, tentativa, ms, carga_ms):
        # Perder uma carga ou um quadro compromete a atribuição de tempo à fonte.
        if self.estavel and nome != "fim" and nome not in SAIDAS | MINUTO:
            return False
        if ms < self.ultimo_ms or tentativa != self.tentativas + (nome == "carga"):
            return False
        self.ultimo_ms = ms
        # Carga, erro ou interrupcao da pessoa deixam a trava sem duracao.
        if nome in ("carga", "carga_tardia", "erro", "erro_tardio", "fundo",
                    "pergunta", "dialogo_duracao"):
            self.trava_em = None
        if nome == "carga":
            self.tentativas = tentativa
            self.carga = ms
            self.quadro_atual = self.erro_atual = self.parada_atual = False
            self.fundo_atual = False
            # So uma carga extra conta motivo; a primeira nao troca nada.
            self.decidido_ms = self.motivo_ms if self.motivo and tentativa > 1 else None
            if tentativa > 1:
                self.motivos.append(self.motivo or "sem_motivo")
            self.motivo = ""
            if self.quadro is None:
                self.sinal = "sem_marca"
            if self.primeira_carga is None:
                self.primeira_carga = ms
        if carga_ms != (ms - self.carga if tentativa else 0):
            return False
        if nome in ENTRADAS:
            self.entrada = nome
        elif nome in COBERTURA:
            if tentativa or ms or getattr(self, nome):
                return False
            setattr(self, nome, True)
        elif nome in ALVOS:
            if tentativa:
                return False
            self.alvo = nome
        elif nome in ("folha", "sala"):
            setattr(self, nome, True)
        elif nome == "cancelado":
            self.cancelado = True
        elif nome == "fundo":
            self.fundo_atual = True
            if self.quadro is None:
                self.fundo_antes = True
        elif nome in ("trava", "destrava", "minuto"):
            if not self.quadro_atual or self.erro_atual or self.minuto:
                return False
            if nome == "minuto":
                self.minuto = True
            elif nome == "destrava":
                if self.trava_em is None:
                    return False
                if not self.fundo_atual:
                    self.travas_ms.append(ms - self.trava_em)
                self.trava_em = None
            elif self.fundo_atual:
                self.travas_fundo += 1
                self.trava_em = ms
            else:
                # Outra trava sem "destrava": a anterior foi cortada no player.
                self.travas += 1
                self.trava_em = ms
        elif nome == "erro_tardio":
            self.erros_tardios += 1
        elif nome == "carga_tardia":
            self.cargas_tardias += 1
        elif nome in MOTIVOS:
            self.motivo, self.motivo_ms = nome, ms
        elif nome in SAIDAS:
            if self.saida:
                return False
            self.saida = nome
        elif nome == "pergunta":
            self.pergunta = True
        elif nome == "dialogo_duracao":
            self.dialogo_duracao = True
        elif nome == "dialogo_outro_corte":
            self.dialogo_outro_corte = True
        elif nome in SINAIS and self.quadro is None and tentativa:
            # A marca precede o quadro. Só tem valor se o quadro vier nesta carga.
            self.sinal = nome
        elif nome in PREPAROS:
            self.preparo = nome
        # Uma decisão só depois da carga inicial pertence à recuperação.
        elif nome in DECISOES and not tentativa and self.decisao is None:
            self.decisao = ms
            self.parcial = nome == "parcial"
        elif nome in ("quadro", "novo_quadro"):
            if not tentativa or self.quadro_atual or self.erro_atual:
                return False
            if (nome == "quadro") != (self.quadro is None):
                return False
            self.quadro_atual = True
            if self.decidido_ms is not None:
                self.trocas_ms.append(ms - self.decidido_ms)
                self.decidido_ms = None
            if nome == "quadro":
                self.quadro, self.ate_quadro = ms, carga_ms
        elif nome == "erro":
            self.erro_atual = True
            # A troca por rede lenta fecha um filme que andava: nao e erro.
            self.erro = self.erro or self.motivo != "troca_lenta"
        elif nome in CLASSES:
            if not self.erro_atual:
                return False
            if self.motivo != "troca_lenta":
                self.classes.append(nome)
        elif nome == "erro_desfeito":
            if not self.erro_atual:
                return False
            self.erro_atual = False
            self.desfeitos += 1
        elif nome in ("parada", "estavel"):
            if not self.quadro_atual or self.erro_atual or self.parada_atual:
                return False
            if nome == "parada":
                self.parada_atual = True
                # Na volta do segundo plano o buffer nao prova fonte ruim.
                if self.fundo_atual:
                    self.parada_fundo = True
                else:
                    self.parada = True
            else:
                self.estavel = True
        elif nome in FINS:
            esperado = ("fim" if self.estavel else "fim_erro" if self.erro_atual
                        else "fim_curto" if self.quadro is not None else "fim_sem_quadro")
            self.fim = nome
            return nome == esperado
        return True


def ler(linhas, diagnostico):
    """O player mantém uma intenção por vez. Cada pedido reinicia o contexto."""
    atual = ident = None
    for linha in linhas:
        if b"[play-qoe]" not in linha:
            continue
        match = LINHA.search(linha) if linha.count(b"[play-qoe]") == 1 else None
        if match:
            numero, tentativa, ms, carga_ms = map(int, match.group(1, 2, 4, 5))
            nome = match[3].decode("ascii")
        if (not match or nome not in EVENTOS or
                max(numero, tentativa, ms, carga_ms) > 0xffffffff):
            diagnostico["linhas_invalidas"] += 1
            continue
        if nome == "pedido":
            if atual is not None:
                yield atual
            ident = numero
            atual = Pedido(invalido=bool(tentativa or ms or carga_ms))
        elif atual is None or numero != ident:
            diagnostico["eventos_sem_pedido"] += 1
        else:
            if not atual.invalido and not atual.evento(nome, tentativa, ms, carga_ms):
                atual.invalido = True
            if nome in FINS:
                yield atual
                atual = ident = None
    if atual is not None:
        yield atual


def percentis(valores):
    ordenados = sorted(v for v in valores if v is not None)
    n = len(ordenados)
    resultado = {"n": n}
    for p in (50, 90, 95):
        resultado["p%d" % p] = ordenados[(n * p + 99) // 100 - 1] if n else None
    return resultado


def taxa(sim, total):
    return {"n": sim, "base": total, "pct": round(100 * sim / total, 2) if total else None}


def resumir(pedidos):
    # Um fim curto por si só não demonstra que a fonte travou. Se a captura
    # termina depois do quadro, o tempo de abertura continua observável.
    # Player externo e pedido cancelado nao sao fracasso do Play.
    contaveis = [p for p in pedidos if p.saida != "saida_externo" and not p.cancelado]
    inicios = sum(p.quadro is not None or bool(p.fim) for p in contaveis)
    rapidos = sum(p.quadro is not None and p.quadro <= 2000 for p in contaveis)
    # Segundo plano antes da imagem: o relogio correu sem a pessoa esperar.
    tempos = [p for p in pedidos if not p.fundo_antes]
    bons = [p for p in pedidos if p.estavel and p.tentativas == 1 and not p.erro]
    diretos = [p for p in bons if p.quadro <= 2000 and p.sem_intervencao]
    com = sum(p.com_intervencao for p in pedidos)
    sem = sum(p.sem_intervencao for p in pedidos)
    avaliados = sum(p.estavel or p.tentativas > 1 or p.erro or p.parada for p in pedidos)
    # As falhas antes da imagem não têm sinal. Não formar uma taxa de sucesso
    # só com os pedidos que chegaram a produzir quadro.
    por_sinal = {}
    for sinal in ("confirmado", "estimado", "sem_marca"):
        quadros = [p for p in tempos if p.quadro is not None and p.sinal == sinal]
        if quadros:
            por_sinal[sinal] = {
                "pedido_quadro_ms": percentis(p.quadro for p in quadros),
                "carga_quadro_ms": percentis(p.ate_quadro for p in quadros),
                "imagem_2s_estavel_30s_sem_troca": sum(
                    p.sinal == sinal and p.quadro <= 2000 for p in bons),
                META_DIRETA: sum(p.sinal == sinal for p in diretos),
            }
    return {
        "por_sinal": por_sinal,
        "pedidos": len(pedidos),
        "incompletos": sum(not p.fim for p in pedidos),
        "saida_sem_quadro": sum(p.fim == "fim_sem_quadro" for p in pedidos),
        "fim_curto": sum(p.fim == "fim_curto" for p in pedidos),
        "erro_sem_quadro": sum(p.fim == "fim_erro" and p.quadro is None for p in pedidos),
        "erro_apos_quadro": sum(p.fim == "fim_erro" and p.quadro is not None for p in pedidos),
        "com_erro": sum(p.erro for p in pedidos),
        "erros_desfeitos": sum(p.desfeitos for p in pedidos),
        "erros_por_classe": dict(sorted(Counter(c for p in pedidos for c in p.classes).items())),
        "cargas_por_motivo": dict(sorted(Counter(m for p in pedidos for m in p.motivos).items())),
        "troca_quadro_ms": percentis(v for p in pedidos for v in p.trocas_ms),
        "saidas": dict(sorted(Counter(p.saida for p in pedidos if p.saida).items())),
        "saida_externo": sum(p.saida == "saida_externo" for p in pedidos),
        "cancelados": sum(p.cancelado for p in pedidos),
        "com_fundo_antes_do_quadro": sum(p.fundo_antes for p in pedidos),
        "com_parada_apos_fundo": sum(p.parada_fundo for p in pedidos),
        "com_folha": sum(p.folha for p in pedidos),
        "com_sala": sum(p.sala for p in pedidos),
        "com_nova_carga": sum(p.tentativas > 1 for p in pedidos),
        "cargas_extras": sum(max(0, p.tentativas - 1) for p in pedidos),
        "com_parada": sum(p.parada for p in pedidos),
        # Quem saiu antes do minuto sem travar nao entra: nem sucesso nem falha.
        # Nem quem so travou depois do segundo plano: ali nao prova nada.
        "minuto_sem_trava": taxa(sum(p.minuto_limpo for p in pedidos),
                                 sum(p.minuto_limpo or p.travas > 0 for p in pedidos)),
        "minuto_desconhecido": sum(p.quadro is not None and not p.minuto_limpo and not p.travas
                                   for p in pedidos),
        "com_trava": sum(p.travas > 0 for p in pedidos),
        "travas": sum(p.travas for p in pedidos),
        "travas_apos_fundo": sum(p.travas_fundo for p in pedidos),
        "trava_ms": percentis(v for p in pedidos for v in p.travas_ms),
        "erros_tardios": sum(p.erros_tardios for p in pedidos),
        "cargas_tardias": sum(p.cargas_tardias for p in pedidos),
        "com_pergunta": sum(p.pergunta for p in pedidos),
        "com_dialogo_duracao": sum(p.dialogo_duracao for p in pedidos),
        "com_dialogo_outro_corte": sum(p.dialogo_outro_corte for p in pedidos),
        "com_intervencao": com,
        "sem_intervencao": sem,
        "intervencao_desconhecida": len(pedidos) - com - sem,
        "quadro_confirmado": sum(p.quadro is not None and p.sinal == "confirmado" for p in pedidos),
        "quadro_estimado": sum(p.quadro is not None and p.sinal == "estimado" for p in pedidos),
        "quadro_sem_marca": sum(p.quadro is not None and p.sinal == "sem_marca" for p in pedidos),
        "decisoes_parciais": sum(p.parcial for p in pedidos),
        "imagem_2s": taxa(rapidos, inicios),
        "estavel_30s_sem_troca": taxa(len(bons), avaliados),
        "imagem_2s_estavel_30s_sem_troca": taxa(sum(p.quadro <= 2000 for p in bons), len(pedidos)),
        # Erros, desistências e cortes continuam na base das versões que
        # registram os dois diálogos. Não presumir cobertura de versões antigas.
        META_DIRETA: taxa(len(diretos), sum(p.coberto for p in pedidos)),
        "pedido_decisao_ms": percentis(p.decisao for p in tempos),
        "pedido_carga_ms": percentis(p.primeira_carga for p in tempos),
        "carga_quadro_ms": percentis(p.ate_quadro for p in tempos),
        "pedido_quadro_ms": percentis(p.quadro for p in tempos),
    }


def analisar(arquivos):
    diagnostico = {"linhas_invalidas": 0, "eventos_sem_pedido": 0, "pedidos_invalidos": 0}
    pedidos = []
    grupos = defaultdict(list)
    for linhas in arquivos:
        for p in ler(linhas, diagnostico):
            if p.invalido:
                diagnostico["pedidos_invalidos"] += 1
                continue
            pedidos.append(p)
            grupos[p.alvo, p.entrada, p.preparo].append(p)
    return {
        "cobertura": {
            "alvos": sorted({p.alvo for p in pedidos}),
            "sinais": sorted({p.sinal for p in pedidos if p.quadro is not None}),
            "faltam": [m for m in COBERTURA if not all(getattr(p, m) for p in pedidos)],
        },
        "diagnostico": diagnostico,
        "geral": resumir(pedidos),
        "segmentos": [
            {"alvo": alvo, "entrada": entrada, "preparo": preparo, **resumir(grupo)}
            for (alvo, entrada, preparo), grupo in sorted(grupos.items())
        ],
    }


def incomparavel(controle, variante):
    """Motivos para nao por as duas versoes lado a lado; vazio se sao equivalentes."""
    c, v = controle["cobertura"], variante["cobertura"]
    motivos = []
    for nome, lado in (("controle", c), ("variante", v)):
        falta = list(lado["faltam"])
        if not lado["alvos"] or "sem_marca" in lado["alvos"]:
            falta.append("alvo_*")
        if falta:
            motivos.append("falta %s no %s" % (", ".join(falta), nome))
    if c["alvos"] != v["alvos"] or len(c["alvos"]) > 1:
        motivos.append("alvos diferentes (%s / %s)" % (",".join(c["alvos"]), ",".join(v["alvos"])))
    if c["sinais"] and v["sinais"] and c["sinais"] != v["sinais"]:
        motivos.append("sinal de imagem diferente (%s / %s)" % (
            ",".join(c["sinais"]), ",".join(v["sinais"])))
    return motivos


def imprimir_resumo(r):
    print("  Pedidos {pedidos}, incompletos {incompletos}, saída sem quadro "
          "{saida_sem_quadro}, fim curto {fim_curto}".format(**r))
    print("  Com erro {com_erro}, fim por erro sem quadro {erro_sem_quadro}, "
          "após quadro {erro_apos_quadro}, com parada {com_parada}".format(**r))
    print("  Com pergunta {com_pergunta}, primeiros quadros confirmados {quadro_confirmado}, "
          "estimados {quadro_estimado}, sem marca {quadro_sem_marca}".format(**r))
    print("  Com alerta de duração {com_dialogo_duracao}, pergunta de outro corte {com_dialogo_outro_corte}, "
          "com intervenção {com_intervencao}, "
          "sem intervenção {sem_intervencao}, desconhecida {intervencao_desconhecida}".format(**r))
    print("  Nova carga em {com_nova_carga} pedidos, cargas extras {cargas_extras}, "
          "decisões parciais {decisoes_parciais}".format(**r))
    print("  Com folha {com_folha}, com sala {com_sala}, externo {saida_externo}, "
          "cancelados {cancelados}".format(**r))
    print("  Segundo plano antes do quadro {com_fundo_antes_do_quadro}, parada após "
          "fundo {com_parada_apos_fundo}, erros desfeitos {erros_desfeitos}".format(**r))
    print("  Primeiro minuto: desconhecido {minuto_desconhecido}, com trava {com_trava}, "
          "travas {travas} (após fundo {travas_apos_fundo}), erros tardios {erros_tardios}, "
          "cargas tardias {cargas_tardias}".format(**r))
    for rotulo, chave in (("Cargas extras por motivo", "cargas_por_motivo"),
                          ("Erros por classe", "erros_por_classe"), ("Saídas", "saidas")):
        if r[chave]:
            print("  %s: %s" % (rotulo, ", ".join("%s %d" % par for par in r[chave].items())))
    for chave in ("minuto_sem_trava", "imagem_2s", "estavel_30s_sem_troca", "imagem_2s_estavel_30s_sem_troca", META_DIRETA):
        t = r[chave]
        pct = "—" if t["pct"] is None else "%.2f%%" % t["pct"]
        print("  %-32s %d/%d  %s" % (chave, t["n"], t["base"], pct))
    print("  %-21s %7s %7s %7s %7s" % ("Tempos em ms", "n", "p50", "p90", "p95"))
    for chave in ("pedido_decisao_ms", "pedido_carga_ms", "carga_quadro_ms", "pedido_quadro_ms",
                  "troca_quadro_ms", "trava_ms"):
        p = r[chave]
        valores = [str(p[k]) if p[k] is not None else "—" for k in ("n", "p50", "p90", "p95")]
        print("  %-21s %7s %7s %7s %7s" % (chave, *valores))
    for sinal, recorte in r["por_sinal"].items():
        p = recorte["pedido_quadro_ms"]
        print("  Pedido até quadro {0}, n {n}, p50 {p50} ms, p90 {p90} ms, p95 {p95} ms, "
              "{1} em até 2 s e estáveis por 30 s sem troca".format(
                  sinal, recorte["imagem_2s_estavel_30s_sem_troca"], **p))


def abrir(caminhos):
    for caminho in caminhos:
        if caminho == "-":
            yield sys.stdin.buffer
        else:
            with open(caminho, "rb") as arquivo:
                yield arquivo


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("controle", metavar="CAPTURA", nargs="*", help="controle, padrão stdin")
    parser.add_argument("--variante", metavar="CAPTURA", action="append", default=[],
                        help="segunda versão, repita para mais capturas")
    parser.add_argument("--json", action="store_true", help="resultado em JSON")
    args = parser.parse_args()
    controle = args.controle or ["-"]
    if (controle + args.variante).count("-") > 1:
        parser.error("a entrada padrão só pode ser usada uma vez")
    try:
        resultado = {"controle": analisar(abrir(controle))}
        if args.variante:
            resultado["variante"] = analisar(abrir(args.variante))
    except (OSError, ValueError):
        sys.exit("Não foi possível ler uma das capturas.")
    if args.variante:
        motivos = incomparavel(resultado["controle"], resultado["variante"])
        if motivos:
            sys.exit("Comparação recusada: %s. Resuma cada captura separadamente."
                     % "; ".join(motivos))
    if args.json:
        print(json.dumps(resultado, ensure_ascii=False, indent=2))
    else:
        for grupo, dados in resultado.items():
            print(grupo.upper())
            print("  Linhas inválidas {linhas_invalidas}, eventos sem pedido "
                  "{eventos_sem_pedido}, pedidos inválidos {pedidos_invalidos}".format(**dados["diagnostico"]))
            imprimir_resumo(dados["geral"])
            for parte in dados["segmentos"]:
                print("{alvo} {entrada} / {preparo}".format(**parte))
                imprimir_resumo(parte)


if __name__ == "__main__":
    main()
