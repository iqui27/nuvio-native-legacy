"""Verifica PNGs da IBM entre si e com os manifestos das pranchas PT."""
import hashlib
from collections import Counter
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont


ESTADOS = {
    "P2a": ("IoDk5", "dbaKL"), "P2b": ("oaJC8", "t9O8f"),
    "P2c": ("q6wqL", "gPxT4"), "P2d": ("z19qH", "MCWac"),
    "R01-anexo": ("egHUR", "XvLzA"), "R02": ("tuwzw", "coRiK"),
    "R03": ("EOKNs", "W9QnNp"), "R04": ("EV39w", "MitWL"),
    "R05": ("AmRKP", "TSKub"), "R06": ("i4UiEK", "Mjl1n"),
    "R07": ("yZfI6", "biCzv"), "R08": ("qd1td", "v4ni2w"),
}
T4 = {
    "T4-000": ("FMsub", "cHlpE"), "T4-050": ("Ut4H4", "a5sDQN"),
    "T4-100": ("c8St2O", "jDz3M"), "T4-RM": ("ZNeZN", "gcWze"),
}


def abrir(caminho):
    with Image.open(caminho) as f:
        assert f.size == (1920, 1080), caminho
        return f.convert("RGB")


def manifesto(caminho):
    with caminho.open() as f:
        return {nome: md5 for md5, nome in map(str.split, f)}


def checar_md5(caminho, esperado):
    assert hashlib.md5(caminho.read_bytes()).hexdigest() == esperado, caminho


def luminancia(rgb):
    canales = [v / 255 for v in rgb]
    return sum(peso * (v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4)
               for peso, v in zip((.2126, .7152, .0722), canales))


def contraste(a, b):
    escuro, claro = sorted((luminancia(a), luminancia(b)))
    return (claro + .05) / (escuro + .05)


def switch(saida, material):
    antes = abrir(saida / f"B17-antes-on-{material}.png")
    depois = abrir(saida / f"B17-depois-on-{material}.png")
    faixa = [depois.getpixel((1240, y)) for y in range(630, 945)]
    cores = Counter(cor for cor in faixa if cor[0] > 150 and cor[1] < 100 and cor[2] > 100)
    acento = cores.most_common(1)[0][0]
    linhas = [y for y, cor in enumerate(faixa, 630) if cor == acento]
    # O centro do interruptor coincide com a linha de foco inteira.
    assert len(linhas) >= 45 and max(acento) - min(acento) > 110
    y = linhas[len(linhas) // 2]
    ant = contraste(antes.getpixel((720, 520)), antes.getpixel((784, 520)))
    novo = contraste(depois.getpixel((1232, y)), depois.getpixel((1276, y)))
    assert ant <= 1.1 and novo >= 3.0, (material, y, ant, novo)
    print(f"B17 {material} · contraste trilha/foco {ant:.2f}:1 → {novo:.2f}:1")
    resultado = Image.new("RGB", (3840, 2288), "#131416")
    draw = ImageDraw.Draw(resultado)
    fonte = ImageFont.truetype("DejaVuSans.ttf", 34)
    for coluna, momento in enumerate(("antes", "depois")):
        for linha, estado in enumerate(("off", "on")):
            x, y = coluna * 1920, linha * 1144
            rotulo = "Anexo desligado" if estado == "off" else "Anexo ligado"
            draw.text((x + 24, y + 11), f"{momento.capitalize()} · {rotulo} · {material}", font=fonte, fill="white")
            resultado.paste(abrir(saida / f"B17-{momento}-{estado}-{material}.png"), (x, y + 64))
    resultado.save(saida / f"B17-antes-depois-{material}.png")


def comparar(saida, refs, estados, movimento=False):
    refset = "movimento-e4-lote2" if movimento else "c5-pt-1312"
    md5 = manifesto(refs / "md5.txt") if movimento else manifesto(refs / refset / "_md5.txt")
    fonte = ImageFont.truetype("DejaVuSans.ttf", 23)
    resultado = Image.new("RGB", (1920, len(estados) * 302), "#131416")
    draw = ImageDraw.Draw(resultado)
    for linha, (estado, ids) in enumerate(estados.items()):
        y = linha * 302
        for i, (material, id_ref) in enumerate(zip("GS", ids)):
            arquivo = f"{id_ref}.png"
            ref = refs / refset / arquivo
            checar_md5(ref, md5[f"{refset}/{arquivo}" if movimento else arquivo])
            nome = f"{estado}-{material}" if movimento else f"{estado}-pt-{material}"
            for j, (origem, label) in enumerate(((ref, "Pencil"), (saida / f"{nome}.png", "App"))):
                x = (2 * i + j) * 480
                draw.text((x + 12, y + 1), f"{estado} · {material} · {label}", font=fonte, fill="white")
                resultado.paste(abrir(origem).resize((480, 270), Image.Resampling.LANCZOS), (x, y + 32))
    resultado.save(saida / ("paridade-T4.png" if movimento else "paridade-P2-R.png"))


def verificar(saida, refs):
    for material in "GS":
        consentimento = [f"P2c-{idioma}-{material}" for idioma in ("pt", "en", "es")]
        imagens = [abrir(saida / f"{nome}.png") for nome in consentimento]
        assert ImageChops.difference(imagens[0], imagens[1]).getbbox()
        assert ImageChops.difference(imagens[1], imagens[2]).getbbox()
        quadros = [abrir(saida / f"{estado}-{material}.png") for estado in T4]
        assert not ImageChops.difference(quadros[0], abrir(saida / f"R01-anexo-pt-{material}.png")).getbbox()
        assert ImageChops.difference(quadros[0], quadros[1]).getbbox()
        assert ImageChops.difference(quadros[1], quadros[2]).getbbox()
        assert not ImageChops.difference(quadros[2], quadros[3]).getbbox()
        assert not ImageChops.difference(quadros[2], abrir(saida / f"R02-pt-{material}.png")).getbbox()
        assert not ImageChops.difference(quadros[1].crop((0, 0, 1100, 1080)),
                                         quadros[2].crop((0, 0, 1100, 1080))).getbbox()
        switch(saida, material)
    comparar(saida, refs, ESTADOS)
    comparar(saida, refs, T4, movimento=True)
    print("32 referências PT com MD5 conferido. Quadros T4 e capturas em três idiomas conferidos.")


if __name__ == "__main__":
    verificar(*map(Path, sys.argv[1:]))
