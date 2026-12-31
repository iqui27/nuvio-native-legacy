#!/usr/bin/env python3
"""Resumo local de uma captura por processo, sem reimprimir conteúdo do log."""

import argparse
import json
import re
import sys
from collections import defaultdict
from dataclasses import dataclass
from typing import Optional

LINHA = re.compile(
    rb"\[play-qoe\] id=([0-9]{1,10}) tentativa=([0-9]{1,10}) "
    rb"evento=([a-z_]{1,24}) ms=([0-9]{1,10}) carga_ms=([0-9]{1,10})\s*$"
)
ENTRADAS = {"assistir", "retomar", "proximo", "retido"}
SINAIS = {"confirmado", "estimado"}
PREPAROS = {"preparo", "preparando"}
DECISOES = {"parcial", "coleta"}
FINS = {"fim", "fim_curto", "fim_sem_quadro", "fim_erro"}
EVENTOS = ENTRADAS | PREPAROS | DECISOES | SINAIS | FINS | {
    "pedido", "dialogos_ativos", "pergunta", "dialogo_duracao",
    "carga", "quadro", "novo_quadro", "erro", "parada", "estavel"
}
META_DIRETA = "imagem_2s_estavel_30s_sem_troca_sem_intervencao"


@dataclass
class Pedido:
    entrada: str = "outros"
    preparo: str = "sem_marca"
    sinal: str = "sem_marca"
    dialogos_ativos: bool = False
    pergunta: bool = False
    dialogo_duracao: bool = False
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

    @property
    def com_intervencao(self):
        return self.pergunta or self.dialogo_duracao

    @property
    def sem_intervencao(self):
        # Uma captura antiga ou cortada durante a abertura não comprova
        # ausência das duas perguntas. Um evento positivo sempre vale.
        return self.dialogos_ativos and not self.com_intervencao and (self.estavel or bool(self.fim))

    def evento(self, nome, tentativa, ms, carga_ms):
        # Perder uma carga ou um quadro compromete a atribuição de tempo à fonte.
        if self.estavel and nome != "fim":
            return False
        if ms < self.ultimo_ms or tentativa != self.tentativas + (nome == "carga"):
            return False
        self.ultimo_ms = ms
        if nome == "carga":
            self.tentativas = tentativa
            self.carga = ms
            self.quadro_atual = self.erro_atual = self.parada_atual = False
            if self.quadro is None:
                self.sinal = "sem_marca"
            if self.primeira_carga is None:
                self.primeira_carga = ms
        if carga_ms != (ms - self.carga if tentativa else 0):
            return False
        if nome in ENTRADAS:
            self.entrada = nome
        elif nome == "dialogos_ativos":
            if tentativa or ms or self.dialogos_ativos:
                return False
            self.dialogos_ativos = True
        elif nome == "pergunta":
            self.pergunta = True
        elif nome == "dialogo_duracao":
            self.dialogo_duracao = True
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
            if nome == "quadro":
                self.quadro, self.ate_quadro = ms, carga_ms
        elif nome == "erro":
            self.erro_atual = self.erro = True
        elif nome in ("parada", "estavel"):
            if not self.quadro_atual or self.erro_atual or self.parada_atual:
                return False
            if nome == "parada":
                self.parada_atual = self.parada = True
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
    inicios = sum(p.quadro is not None or bool(p.fim) for p in pedidos)
    rapidos = sum(p.quadro is not None and p.quadro <= 2000 for p in pedidos)
    bons = [p for p in pedidos if p.estavel and p.tentativas == 1 and not p.erro]
    diretos = [p for p in bons if p.quadro <= 2000 and p.sem_intervencao]
    com = sum(p.com_intervencao for p in pedidos)
    sem = sum(p.sem_intervencao for p in pedidos)
    avaliados = sum(p.estavel or p.tentativas > 1 or p.erro or p.parada for p in pedidos)
    # As falhas antes da imagem não têm sinal. Não formar uma taxa de sucesso
    # só com os pedidos que chegaram a produzir quadro.
    por_sinal = {}
    for sinal in ("confirmado", "estimado", "sem_marca"):
        quadros = [p for p in pedidos if p.quadro is not None and p.sinal == sinal]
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
        "com_nova_carga": sum(p.tentativas > 1 for p in pedidos),
        "cargas_extras": sum(max(0, p.tentativas - 1) for p in pedidos),
        "com_parada": sum(p.parada for p in pedidos),
        "com_pergunta": sum(p.pergunta for p in pedidos),
        "com_dialogo_duracao": sum(p.dialogo_duracao for p in pedidos),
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
        META_DIRETA: taxa(len(diretos), sum(p.dialogos_ativos for p in pedidos)),
        "pedido_decisao_ms": percentis(p.decisao for p in pedidos),
        "pedido_carga_ms": percentis(p.primeira_carga for p in pedidos),
        "carga_quadro_ms": percentis(p.ate_quadro for p in pedidos),
        "pedido_quadro_ms": percentis(p.quadro for p in pedidos),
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
            grupos[p.entrada, p.preparo].append(p)
    return {
        "diagnostico": diagnostico,
        "geral": resumir(pedidos),
        "segmentos": [
            {"entrada": entrada, "preparo": preparo, **resumir(grupo)}
            for (entrada, preparo), grupo in sorted(grupos.items())
        ],
    }


def imprimir_resumo(r):
    print("  Pedidos {pedidos}, incompletos {incompletos}, saída sem quadro "
          "{saida_sem_quadro}, fim curto {fim_curto}".format(**r))
    print("  Com erro {com_erro}, fim por erro sem quadro {erro_sem_quadro}, "
          "após quadro {erro_apos_quadro}, com parada {com_parada}".format(**r))
    print("  Com pergunta {com_pergunta}, primeiros quadros confirmados {quadro_confirmado}, "
          "estimados {quadro_estimado}, sem marca {quadro_sem_marca}".format(**r))
    print("  Com alerta de duração {com_dialogo_duracao}, com intervenção {com_intervencao}, "
          "sem intervenção {sem_intervencao}, desconhecida {intervencao_desconhecida}".format(**r))
    print("  Nova carga em {com_nova_carga} pedidos, cargas extras {cargas_extras}, "
          "decisões parciais {decisoes_parciais}".format(**r))
    for chave in ("imagem_2s", "estavel_30s_sem_troca", "imagem_2s_estavel_30s_sem_troca", META_DIRETA):
        t = r[chave]
        pct = "—" if t["pct"] is None else "%.2f%%" % t["pct"]
        print("  %-32s %d/%d  %s" % (chave, t["n"], t["base"], pct))
    print("  %-21s %7s %7s %7s %7s" % ("Tempos em ms", "n", "p50", "p90", "p95"))
    for chave in ("pedido_decisao_ms", "pedido_carga_ms", "carga_quadro_ms", "pedido_quadro_ms"):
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
    if args.json:
        print(json.dumps(resultado, ensure_ascii=False, indent=2))
    else:
        for grupo, dados in resultado.items():
            print(grupo.upper())
            print("  Linhas inválidas {linhas_invalidas}, eventos sem pedido "
                  "{eventos_sem_pedido}, pedidos inválidos {pedidos_invalidos}".format(**dados["diagnostico"]))
            imprimir_resumo(dados["geral"])
            for parte in dados["segmentos"]:
                print("{entrada} / {preparo}".format(**parte))
                imprimir_resumo(parte)


if __name__ == "__main__":
    main()
