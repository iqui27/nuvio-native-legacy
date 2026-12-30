import io
import json
import re
import sys
import xml.etree.ElementTree as XML
from pathlib import Path
from zipfile import ZipFile

from fontTools.ttLib import TTFont
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]


def require(condition, message):
    if not condition:
        raise SystemExit(f"ERRO: {message}")


def luminance(color):
    channels = [value / 255 for value in bytes.fromhex(color[2:8])]
    linear = [value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4 for value in channels]
    return sum(value * weight for value, weight in zip(linear, (0.2126, 0.7152, 0.0722)))


def validate_tokens(archive, scripts):
    tokens = json.loads(archive.read("tokens.json"))
    header = (ROOT.parent / "src/nv_tokens.h").read_text()
    expected = dict(re.findall(r"^#define (NV_\w+)\s+(\S+)\s+// \$", header, re.M))
    require(tokens.keys() == expected.keys(), "inventário diferente de src/nv_tokens.h")
    for name, value in expected.items():
        encoded = value[:-1] if value.startswith("0x") else json.loads(value.removesuffix("f"))
        require(tokens[name] == encoded, name)
    for name in set(re.findall(r"\bNV_\w+", scripts)):
        require(name in tokens, name)
    require(tokens["NV_FOCUS_SCALE"] == 1.06 and tokens["NV_FOCUS_RING_W"] == 3, "foco D02")
    for ink, surface, minimum in [
        ("GLASS_BG", "HOME21_C_F4F5F7FF", 4.5), ("GLASS_FG", "GLASS_SOLID", 4.5),
        ("GLASS_FG", "SOLID_INFO", 4.5), ("TEXT_SECONDARY", "BG", 4.5),
    ]:
        check_contrast(tokens, ink, surface, minimum)
    for accent in ("ACCENT", "AC_AZUL_ARTICO", "AC_JADE", "AC_AMBAR"):
        check_contrast(tokens, accent, "BG", 3)
    print(f"OK {len(tokens)} tokens e contraste das cores sólidas")


def check_contrast(tokens, ink, surface, minimum):
    levels = [luminance(tokens["NV_C_" + key]) + 0.05 for key in (ink, surface)]
    ratio = max(levels) / min(levels)
    require(ratio >= minimum, f"contraste {ink}/{surface}")
    print(f"  {ink}/{surface} {ratio:.2f}:1")


def validate(archive):
    files = set(archive.namelist())
    require(len(files) == len(archive.namelist()) and archive.testzip() is None, "ZIP duplicado ou corrompido")
    require(all(re.fullmatch(r"manifest|tokens\.json|(?:components|source|images|fonts)/[\w.-]+", path)
                for path in files), "arquivo fora do app")
    text = {name: archive.read(name).decode() for name in sorted(files)
            if name == "manifest" or name.endswith((".xml", ".brs"))}
    for name, data in text.items():
        require(data == (ROOT / name).read_text(), f"{name} desatualizado")
        for path in re.findall(r'pkg:/([\w./-]+\.\w+)', data):
            require(path in files, f"{path} ausente")
    manifest = dict(line.split("=", 1) for line in text["manifest"].splitlines() if line)
    require(manifest["ui_resolutions"] == "fhd" and manifest["title"] and text["manifest"].endswith("\n"), "manifest")
    require(manifest["rsg_version"] == "1.3" and manifest["run_as_process"] == "1", "SceneGraph")
    for field in ("major_version", "minor_version", "build_version"):
        require(manifest[field].isdigit(), field)
    for role, size in {"mm_icon_focus_hd": (290, 218), "mm_icon_focus_fhd": (540, 405),
                       "splash_screen_sd": (720, 480), "splash_screen_hd": (1280, 720),
                       "splash_screen_fhd": (1920, 1080)}.items():
        image = Image.open(io.BytesIO(archive.read(manifest[role].removeprefix("pkg:/"))))
        require(image.size == size, role)
    print("OK manifest, ícones, splash, CRC e caminhos estáticos")
    scripts = "\n".join(data for path, data in text.items() if path.endswith(".brs"))
    components = {}
    for path, data in text.items():
        if not path.endswith(".xml"):
            continue
        node = XML.fromstring(data)
        components[node.attrib["name"]] = node
        scope = "\n".join(text[tag.attrib["uri"].removeprefix("pkg:/")] for tag in node.findall("script"))
        handlers = [tag.attrib["onChange"] for tag in node.findall(".//*[@onChange]")]
        handlers.extend(re.findall(r'observeField(?:Scoped)?\("[^"]+", "(\w+)"\)', scope))
        for handler in handlers:
            require(re.search(rf"\b(?:sub|function)\s+{handler}\(", scope, re.I), handler)
        print(f"OK {path}, {len(handlers)} vínculos")
    scene = components["NuvioScene"]
    require(scene.find(".//RowList").attrib["itemComponentName"] in components, "cartão")
    require(scene.find(".//Video").attrib["enableUI"] == "true", "controles de vídeo")
    validate_tokens(archive, scripts)
    catalog = json.loads(archive.read("images/catalog.json"))
    require(catalog == json.loads((ROOT / "images/catalog.json").read_text()), "catálogo desatualizado")
    require(catalog["url"].startswith("https://") and catalog["url"].endswith(".m3u8"), "HLS")
    for slug in catalog["featured"] + [slug for row in catalog["rows"] for slug in row["items"]]:
        item = catalog["items"][slug]
        require(0 <= item.get("position", 0) < catalog["duration"], slug)
        for suffix, used in [("logo.png", item.get("logo")), ("hero.jpg", not item.get("noBackdrop")),
                             ("poster.png", not item.get("noPoster")), ("wide.png", slug in catalog["rows"][0]["items"])]:
            if used:
                require(f"images/{slug}-{suffix}" in files, f"{slug}-{suffix}")
    content = json.dumps(catalog, ensure_ascii=False) + scripts + text["components/NuvioScene.xml"]
    for weight in (400, 500, 600, 700):
        font = TTFont(io.BytesIO(archive.read(f"fonts/Inter-{weight}.ttf")))
        require(font["OS/2"].usWeightClass == weight, f"peso {weight}")
        require(all(ord(char) in font.getBestCmap() for char in content if char.isprintable()), f"glifos {weight}")
    print(f"OK {len(catalog['items'])} títulos, artes, 4 pesos da Inter e glifos")


if __name__ == "__main__":
    with ZipFile(sys.argv[1]) as package:
        validate(package)
