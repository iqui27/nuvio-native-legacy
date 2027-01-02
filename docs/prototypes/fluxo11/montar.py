"""Empacota a prévia em um HTML offline, com a arte do checkout ou do Fluxo 11."""
import argparse
import base64
import json
import mimetypes
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
ART = HERE.parents[2] / "deploy/app/art"


def dados(path):
    mime = mimetypes.guess_type(path.name)[0] or "application/octet-stream"
    return f"data:{mime};base64," + base64.b64encode(path.read_bytes()).decode()


def montar(saida, pasta):
    arquivos = {
        "hero": ART / "guia20/severance-hero.jpg",
        "film": ART / "guia20/arrival-hero.jpg",
        "logo": ART / "guia20/severance-logo.png",
        "dv": ART / "badges/v-dv.webp",
        "atmos": ART / "badges/a-atmos.webp",
        "credit": ART / "guia20/severance-hero.jpg",
    }
    elenco = ["adam-scott", "britt-lower", "john-turturro", "zach-cherry", "patricia-arquette",
              "tramell-tillman", "christopher-walken", "dichen-lachman", "jen-tullock", "michael-chernus"]
    if pasta:
        arquivos.update({
            "logo": pasta / "componentes2.lib-assets-2/f01/severance-logo.png",
            "hero": pasta / "componentes2.lib-assets-2/f01/severance-hero.jpg",
            "film": pasta / "componentes2.lib-assets-2/f01/arrival-hero.jpg",
            "credit": pasta / "images/f11/sev-creditos.jpg",
            "inter": pasta / "pencil-live/fonts/inter-latin.woff2",
            "atmos": pasta / "fluxo11-assets/selos/a-atmos.webp",
            "dv": pasta / "fluxo11-assets/selos/v-dv.webp",
        })
        for i, ator in enumerate(elenco):
            arquivos[f"ator{i}"] = pasta / f"fluxo02-estudo-assets/ruptura/elenco-{ator}.jpg"
        for i in range(1, 7):
            arquivos[f"cap{i}"] = pasta / f"images/f11/sev-cap{i}.jpg"
    js = (HERE / "player.js").read_text()
    lista = re.search(r"""const\s+icones\s*=\s*['"]([^'"]+)['"]""", js)
    if not lista:
        raise ValueError("Falta a lista de ícones do player.")
    icones = lista.group(1).split()
    for icone in icones:
        arquivos[icone] = ART / "icones" / (icone + ".png")
    css = (HERE / "player.css").read_text()
    if "inter" in arquivos:
        fonte = dados(arquivos.pop("inter"))
        css = "@font-face{font-family:Inter;src:url(" + fonte + ");font-weight:100 900}" + css
    pack = json.dumps({k: dados(v) for k, v in arquivos.items()})
    html = (HERE / "index.html").read_text()
    html = html.replace('<link rel="stylesheet" href="player.css">', '<style>' + css + '</style>')
    html = html.replace('<link rel="stylesheet" href="menus.css">',
                        '<style>' + (HERE / "menus.css").read_text() + '</style>')
    for nome in ("controls", "sources", "study", "menus"):
        html = html.replace(f'<script src="{nome}.js"></script>',
                            '<script>' + (HERE / f"{nome}.js").read_text() + '</script>')
    html = html.replace('<script src="player.js"></script>',
                        '<script>window.midia=' + pack + ';</script>\n<script>' + js + '</script>')
    saida.parent.mkdir(parents=True, exist_ok=True)
    saida.write_text(html, encoding="utf-8")
    if saida.name == "index.html":
        (saida.parent / "menus.html").write_text(html.replace("<body>", '<body data-start="menus">'), encoding="utf-8")
        (saida.parent / "focos.html").write_bytes((HERE / "focos.html").read_bytes())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("saida", type=Path)
    parser.add_argument("--arte", type=Path, help="Pasta com as referências da prancha")
    args = parser.parse_args()
    if args.saida.resolve().is_relative_to(HERE):
        parser.error("Escolha um destino fora da pasta do código-fonte.")
    montar(args.saida, args.arte)
