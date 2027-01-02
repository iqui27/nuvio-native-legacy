#!/usr/bin/env python3
"""Gera as trilhas de PREMIOS da Caca a partir do Wikidata (CC0).

Por que Wikidata: e a fonte de dados de premios com licenca livre (CC0) e com
os ids do IMDb (P345) e do TMDB (P4947) de cada filme — a TV casa o "visto"
pelo imdb e o Worker resolve o resto pelo TMDB. Plano social-pessoal, 8.2 [R7].

Saida: servidor/recomendacoes/src/trilhas-dados.js (versionado; o Worker serve
em /v1/trilha?id=...). Rodar de novo depois de cada cerimonia:

    python3 tools/trilhas-wikidata.py

So filmes (tem P4947, o id de FILME no TMDB, e imdb "tt..."): a declaracao de
premio do Wikidata tambem fica nos produtores que receberam a estatueta.
"""
import json
import pathlib
import re
import sys
import urllib.parse
import urllib.request

RAIZ = pathlib.Path(__file__).resolve().parent.parent
SAIDA = RAIZ / "servidor" / "recomendacoes" / "src" / "trilhas-dados.js"
UA = "nuvio-native-legacy trilhas (github.com/iqui27/nuvio-native-legacy)"

# id da trilha -> (item do premio no Wikidata, nomes)
PREMIOS = {
    "oscar-melhor-filme": ("Q102427", {
        "pt-BR": "Oscar de Melhor Filme", "pt": "Óscar de Melhor Filme",
        "en": "Academy Award for Best Picture", "es": "Óscar a la mejor película",
        "fr": "Oscar du meilleur film", "de": "Oscar für den besten Film",
        "it": "Oscar al miglior film"}),
    "oscar-filme-internacional": ("Q105304", {
        "pt-BR": "Oscar de Melhor Filme Internacional", "pt": "Óscar de Melhor Filme Internacional",
        "en": "Academy Award for Best International Feature", "es": "Óscar a la mejor película internacional",
        "fr": "Oscar du meilleur film international", "de": "Oscar für den besten internationalen Film",
        "it": "Oscar al miglior film internazionale"}),
}

# Premiados honorarios, de antes de a categoria existir (1956). O Wikidata guarda
# esses premios em outro item, entao entram aqui, com os ids conferidos nele.
# The Walls of Malapaga ja vem na consulta.
HONORARIOS = {
    "oscar-filme-internacional": [
        (43469, "tt0038913", "Shoeshine", 19460427),
        (43460, "tt0039632", "Monsieur Vincent", 19470101),
        (5156, "tt0040522", "Bicycle Thieves", 19480101),
        (548, "tt0042876", "Rashomon", 19500825),
        (5000, "tt0043686", "Forbidden Games", 19520509),
        (43349, "tt0045935", "Gate of Hell", 19530101),
        (31372, "tt0047444", "Samurai I: Musashi Miyamoto", 19540101),
    ],
}


def com_honorarios(tid, filmes):
    tem = {f["imdb"] for f in filmes}
    novos = [{"tmdb": t, "imdb": i, "titulo": n, "data": d}
             for t, i, n, d in HONORARIOS.get(tid, []) if i not in tem]
    return sorted(filmes + novos, key=lambda f: f["data"])


CONSULTA = """
SELECT ?f ?fLabel ?imdb ?tmdb (MIN(?d) AS ?data) WHERE {
  ?f p:P166 ?s . ?s ps:P166 wd:%s .
  ?f wdt:P345 ?imdb . ?f wdt:P4947 ?tmdb .
  OPTIONAL { ?f wdt:P577 ?d }
  SERVICE wikibase:label { bd:serviceParam wikibase:language "en". }
} GROUP BY ?f ?fLabel ?imdb ?tmdb ORDER BY ?data
"""


def consultar(q):
    url = "https://query.wikidata.org/sparql?" + urllib.parse.urlencode({"query": q})
    req = urllib.request.Request(url, headers={"Accept": "application/sparql-results+json", "User-Agent": UA})
    with urllib.request.urlopen(req, timeout=60) as r:
        return json.load(r)["results"]["bindings"]


def ler_saida():
    texto = SAIDA.read_text(encoding="utf-8")
    return json.loads(texto[texto.index("{"):texto.rindex("}") + 1])


def main():
    # Sem nome em ingles, o Wikidata devolve o numero do item: fica o titulo que ja havia.
    antes = {f["imdb"]: f["titulo"] for t in ler_saida().values() for f in t["filmes"]}
    trilhas = {}
    for tid, (premio, nomes) in PREMIOS.items():
        vistos, filmes = set(), []
        for b in consultar(CONSULTA % premio):
            imdb = b["imdb"]["value"]
            if not imdb.startswith("tt") or imdb in vistos:
                continue
            vistos.add(imdb)
            m = re.match(r"\+?(\d{4})-(\d{2})-(\d{2})", b.get("data", {}).get("value", ""))
            titulo = b["fLabel"]["value"]
            if re.fullmatch(r"Q\d+", titulo):
                titulo = antes.get(imdb, titulo)
            filmes.append({"tmdb": int(b["tmdb"]["value"]), "imdb": imdb,
                           "titulo": titulo,
                           "data": int("".join(m.groups())) if m else 0})
        filmes = com_honorarios(tid, filmes)
        trilhas[tid] = {"id": tid, "tipo": "trilha", "nome": nomes, "ordem": "lancamento", "filmes": filmes}
        print(f"{tid}: {len(filmes)} filmes")
    SAIDA.write_text(
        "// GERADO por tools/trilhas-wikidata.py a partir do Wikidata (CC0). Nao editar a mao.\n"
        "export const TRILHAS_PREMIOS = " + json.dumps(trilhas, ensure_ascii=False, indent=1) + ";\n",
        encoding="utf-8")


def exportar_local():
    """Embarca IDs ja versionados; --local nao consulta a rede."""
    trilhas = ler_saida()
    # IDs do Oscar preservam src/conquistas_oscar.inc; os metadados completos
    # embarcam junto: a tela de trilha le titulo, ano e id sem depender de rede.
    ids = [f['imdb'] for f in trilhas['oscar-melhor-filme']['filmes']]
    linhas = ['// Gerado por tools/trilhas-wikidata.py --local, do catalogo Wikidata CC0 versionado.',
              'static const char *const OSCAR_FILMES[] = {']
    for i in range(0, len(ids), 7):
        linhas.append('  ' + ', '.join(json.dumps(k) for k in ids[i:i + 7]) + ',')
    linhas.append('};')
    (RAIZ / 'src' / 'conquistas_oscar.inc').write_text('\n'.join(linhas) + '\n', encoding='utf-8')

    linhas = ['// Gerado por tools/trilhas-wikidata.py --local, do catalogo Wikidata CC0 versionado.',
              'typedef CqPasso CqPassoG;']
    for tid, trilha in trilhas.items():
        nome = trilha['nome'].get('pt-BR') or trilha['nome'].get('en') or tid
        tabela = re.sub(r'[^A-Za-z0-9]', '_', tid.upper())
        linhas.append(f'static const CqPassoG G_{tabela}[] = {{')
        for f in trilha['filmes']:
            ano = int(f['data'] / 10000) if f['data'] else 0
            linhas.append('  { %s, %s, %d, %d },' % (
                json.dumps(f['titulo'], ensure_ascii=False), json.dumps(f['imdb']), f['tmdb'], ano))
        linhas.append('};')
    linhas.append('static const CqTrilha TRILHAS_G[] = {')
    for tid, trilha in trilhas.items():
        nome = trilha['nome'].get('pt-BR') or trilha['nome'].get('en') or tid
        tabela = re.sub(r'[^A-Za-z0-9]', '_', tid.upper())
        linhas.append('  { %s, %s, %s, %d, (const CqPasso *)G_%s },' % (
            json.dumps(tid), json.dumps(nome, ensure_ascii=False),
            json.dumps('ordem de lançamento', ensure_ascii=False), len(trilha['filmes']), tabela))
    linhas += ['};', 'static const int TRILHAS_G_N = (int)(sizeof TRILHAS_G / sizeof TRILHAS_G[0]);']
    (RAIZ / 'src' / 'trilhas_catalogo.inc').write_text('\n'.join(linhas) + '\n', encoding='utf-8')


if __name__ == "__main__":
    if "--local" not in sys.argv:
        main()
    exportar_local()
