"""Condições fixadas por índice. Toda execução começa em processo isolado."""
import csv
import subprocess
from typing import NamedTuple


class Caso(NamedTuple):
    nome: str
    inicio: str
    fim: str
    k: int = 0
    prototipo: int = 0
    escolha: int = 0
    audio: str = "eng"
    auto: int = 1
    modo: str = "normal"


CASOS = [
    Caso("dupla", "uf", "fu", 0, 1),
    Caso("dupla_inversa", "fu", "uf", 1, 0, 1),
    Caso("dupla_audio_pt", "uf", "fu", 0, 1, audio="por"),
    Caso("dupla_auto_off", "uf", "fu", 0, 1, auto=0),
    Caso("trio", "ufs", "fsu", 0, 2),
    Caso("trio_com_en", "ufse", "fsue", 0, 2),
    Caso("trio_inverso", "fsu", "suf", 2, 1, 2),
    Caso("trio_ingles_primeiro", "eufs", "efsu", 1, 3, 1),
    Caso("letreiros", "ul", "lu", 0, 1),
    Caso("br_concorda", "bF", "Fb", 0, 1),
    Caso("pt_concorda", "pT", "Tp", 0, 1),
    Caso("reprocessar", "uf", "fu", 0, 1, modo="reprocessar"),
    Caso("tardia", "uf", "fu", 0, 1, modo="tardia"),
    Caso("tardia_tipada", "uf", "fu", 0, 1, modo="tardia_tipada"),
    Caso("tardia_prazo", "uf", "fu", modo="tardia_prazo"),
    Caso("tardia_manual", "uf", "fu", modo="tardia_manual"),
    Caso("tardia_desligar", "uf", "fu", -1, -1, modo="tardia_desligar"),
    Caso("perfil", "uf", "fu", audio="por", modo="trocar_perfil"),
    Caso("antiga", "uf", "fu", modo="antiga"),
    Caso("gravar_pendente", "uf", "fu", modo="origem_incompleta"),
    Caso("sem_evidencia", "uu", "fu"),
    Caso("sem_marca_atual", "uf", "uu"),
    Caso("sem_marca_ambas", "uu", "uu"),
    Caso("nome_anterior", "nf", "fu"),
    Caso("nome_posterior", "uf", "fn"),
    Caso("nome_outra_longo", "uh", "fu"),
    Caso("rotulo_anterior", "rf", "fu"),
    Caso("rotulo_posterior", "uf", "fr"),
    Caso("mudou_regiao", "bF", "Tp"),
    Caso("candidato_regiao", "bF", "Fp"),
    Caso("origem_mista", "bT", "Fb"),
    Caso("regiao_por_nome", "uf", "fx"),
    Caso("regiao_por_rotulo", "uf", "fq"),
    Caso("outra_comum", "uf", "fuu"),
    Caso("outra_forcada", "uf", "ffu"),
    Caso("outra_sdh", "uf", "fus"),
    Caso("outra_lingua", "uf", "fue"),
    Caso("nova_lingua", "ufs", "fue"),
    Caso("nova_sdh", "ufe", "fus"),
    Caso("duplicada_inicio", "uff", "fue"),
    Caso("duplicada_numero", "uf", "fm"),
    Caso("fora_do_mapa", "uf", "fD"),
    Caso("outro_numero", "uf", "fd"),
    Caso("sem_ordinal", "uf", "fi"),
    Caso("pgs_recuperada", "uf", "fj"),
    Caso("sem_idioma", "uf", "fz"),
    Caso("mudou_formato", "uf", "fw"),
    Caso("forcada_ou_letr", "uf", "lu"),
    Caso("so_letreiro_bool", "uf", "ku"),
    Caso("faltando", "uf", "f"),
    Caso("ocupa_sdh", "ufs", "sfu"),
    Caso("nao_se_movem", "ufs", "ufs"),
    Caso("automatica_pt", "uf", "fu", escolha=-2, audio="por"),
    Caso("automatica_en", "uf", "fu", 1, 1, -2),
    Caso("automatica_pt_off", "uf", "fu", 1, 1, -2, "por", 0),
    Caso("inteira_pt", "gf", "fg", 1, 1, audio="por"),
    Caso("forcada_pedida_pt", "uf", "fu", escolha=1, audio="por"),
    Caso("forcada_pedida_en", "uf", "fu", escolha=1),
    Caso("forcada_pedida_sdh", "ufs", "fsu", escolha=1),
    Caso("sdh_pedida", "sgf", "gsf", 1, 1),
    Caso("desligada", "uf", "fu", -1, -1, -1),
]


def executar(v, alvo, caso):
    args = [f"{v}/{alvo}", caso.inicio, caso.fim, str(caso.escolha), caso.audio, str(caso.auto), caso.modo]
    p = subprocess.run(args, capture_output=True, text=True, timeout=8)
    if p.returncode:
        raise RuntimeError(f"{v} {alvo} {caso.nome}: {p.stderr[-300:]}")
    id_, obtida, espera, pedidos, repetida = [
        x.split("\t")[1:] for x in p.stdout.splitlines() if x.startswith("OP\t")
    ][0]
    return id_, int(obtida), int(espera), int(pedidos), int(repetida)


def testar():
    desvios = []
    with open("matriz.csv", "w", newline="") as saida:
        w = csv.writer(saida, lineterminator="\n")
        w.writerow(["caso", "alvo", "id_K", "id_prototipo", "K", "prototipo", "esperou_K", "esperou_prototipo"])
        for alvo in ["desktop", "webos", "tpk"]:
            casos = CASOS + ([Caso("queima", "uf", "fu", modo="queima")] if alvo != "desktop" else [])
            for c in casos:
                k, n = (executar(v, alvo, c) for v in ("base", "nova"))
                w.writerow([c.nome, alvo, k[0], n[0], k[1], n[1], k[2], n[2]])
                if k[1] != c.k or n[1] != c.prototipo or (
                        c.modo.startswith("tardia") and (k[2], n[2]) != (0, 1)):
                    desvios.append((alvo, c.nome, k, n))
            print(alvo, len(casos), "casos")
    if desvios:
        raise SystemExit(str(desvios))


if __name__ == "__main__":
    testar()
