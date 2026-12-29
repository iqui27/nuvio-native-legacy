import io
import json
import re
import sys
import tempfile
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from fontTools import subset
from PIL import Image, ImageDraw, ImageOps


ROKU = Path(__file__).resolve().parents[1]
REPO = ROKU.parent
APP = REPO / "deploy/app"
ART = APP / "art/guia20"
BRAND = APP / "art/marcas/logo-novo-horizontal.png"


def read_tokens():
    header = (REPO / "src/nv_tokens.h").read_text()
    tokens = {}
    for name, value in re.findall(r"^#define (NV_\w+)\s+(\S+)\s+// \$", header, re.M):
        if value.startswith("0x"):
            tokens[name] = value.removesuffix("u")
        else:
            tokens[name] = json.loads(value.removesuffix("f"))
    return tokens


def emit(archive, path, data):
    info = ZipInfo(path)
    info.external_attr = 0o100644 << 16
    archive.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)


def texture(archive, name, image):
    output = io.BytesIO()
    image.save(output, "PNG")
    emit(archive, f"images/{name}.png", output.getvalue())


def rounded(size, radius, stroke=0):
    width, height = size
    mask = Image.new("L", (width * 4, height * 4))
    pen = ImageDraw.Draw(mask)
    pen.rounded_rectangle((0, 0, width * 4 - 1, height * 4 - 1), radius * 4, fill=255)
    if stroke:
        inset = stroke * 4
        pen.rounded_rectangle(
            (inset, inset, width * 4 - 1 - inset, height * 4 - 1 - inset),
            (radius - stroke) * 4, fill=0
        )
    image = Image.new("RGBA", size, "white")
    image.putalpha(mask.resize(size, Image.Resampling.LANCZOS))
    return image


def chrome(archive, tokens):
    background = bytes.fromhex(tokens["NV_C_BG"][2:8])
    for name, size in (("splash-sd", (720, 480)), ("splash-hd", (1280, 720)), ("splash-fhd", (1920, 1080)),
                       ("icon-hd", (290, 218)), ("icon-fhd", (540, 405))):
        ratio = 0.82 if name.startswith("icon") else 0.35
        canvas = Image.new("RGB", size, tuple(background))
        logo = Image.open(BRAND).convert("RGBA")
        logo.thumbnail((int(canvas.width * ratio), canvas.height))
        canvas.paste(logo, ((canvas.width - logo.width) // 2, (canvas.height - logo.height) // 2), logo)
        texture(archive, name, canvas)
    for name, size in (("action", (280, 60)), ("clock", (128, 60)), ("notice", (560, 60)),
                       ("cursor", (392, 60)), ("dot", (12, 12))):
        texture(archive, name, rounded(size, size[1] // 2))
    texture(archive, "badge", rounded((134, 36), tokens["NV_R_BADGE"]))
    texture(archive, "border", rounded((280, 60), 30, 1))
    texture(archive, "menu", rounded((464, 542), tokens["NV_R_ISLAND"]))
    for name, size in (("wide", (396, 222)), ("portrait", (212, 322))):
        radius = tokens["NV_R_CARD"] if name == "wide" else 22
        texture(archive, name, rounded(size, radius))
        texture(archive, name + "-ring", rounded(size, radius, tokens["NV_FOCUS_RING_W"]))
    for name, fade_start, fade_end in (("home", 290, 540), ("detail", 670, 1080)):
        scrim = Image.new("RGBA", (480, 270), tuple(background))
        alpha = []
        for top in range(0, 1080, 4):
            vertical = max(0, min(1, (top - fade_start) / (fade_end - fade_start)))
            for left in range(0, 1920, 4):
                horizontal = 0.92 - 0.88 * max(0, min(1, (left - 590) / 900))
                alpha.append(round(255 * (horizontal + (1 - horizontal) * vertical)))
        mask = Image.new("L", scrim.size)
        mask.putdata(alpha)
        scrim.putalpha(mask)
        texture(archive, name, scrim)
    shade = Image.new("RGBA", (396, 222), tuple(background))
    mask = rounded(shade.size, tokens["NV_R_CARD"]).getchannel("A")
    for top in range(shade.height):
        opacity = min(0.96, max(0, (top - 58) / 137))
        for left in range(shade.width):
            mask.putpixel((left, top), round(mask.getpixel((left, top)) * opacity))
    shade.putalpha(mask)
    texture(archive, "shade", shade)


def catalog_art(archive, tokens):
    catalog = json.loads((ROKU / "images/catalog.json").read_text())
    emit(archive, "images/brand.png", BRAND.read_bytes())
    for slug, item in catalog["items"].items():
        if item.get("logo"):
            emit(archive, f"images/{slug}-logo.png", (ART / f"{slug}-logo.png").read_bytes())
        backdrop = ART / f"{slug}-hero.jpg"
        if not item.get("noBackdrop"):
            emit(archive, f"images/{slug}-hero.jpg", backdrop.read_bytes())
        if not item.get("noPoster"):
            poster = ImageOps.fit(Image.open(ART / f"{slug}-poster.jpg"), (212, 322))
            poster.putalpha(rounded(poster.size, 22).getchannel("A"))
            texture(archive, slug + "-poster", poster)
        if slug in catalog["rows"][0]["items"]:
            wide = ImageOps.fit(Image.open(backdrop), (396, 222))
            wide.putalpha(rounded(wide.size, tokens["NV_R_CARD"]).getchannel("A"))
            texture(archive, slug + "-wide", wide)


def fonts(archive):
    folder = APP / "fonts"
    emit(archive, "fonts/LICENSE.txt", (folder / "LICENSE.txt").read_bytes())
    for weight, face in ((400, "Regular"), (500, "Medium"), (600, "SemiBold"), (700, "Bold")):
        options = subset.Options()
        font = subset.load_font(str(folder / f"InterDisplay-{face}.ttf"), options)
        glyphs = subset.Subsetter(options)
        glyphs.populate(unicodes=[*range(32, 256), *range(0x2000, 0x2070)])
        glyphs.subset(font)
        output = io.BytesIO()
        font.save(output)
        emit(archive, f"fonts/Inter-{weight}.ttf", output.getvalue())


def package(destination):
    if destination.is_relative_to(REPO) or destination.suffix != ".zip":
        raise SystemExit("Escolha um caminho .zip fora da worktree.")
    destination.parent.mkdir(parents=True, exist_ok=True)
    tokens = read_tokens()
    with tempfile.TemporaryDirectory(dir=destination.parent) as staging:
        temporary = Path(staging) / destination.name
        with ZipFile(temporary, "w") as archive:
            for pattern in ("manifest", "source/*.brs", "components/*.xml", "components/*.brs", "images/catalog.json"):
                for path in sorted(ROKU.glob(pattern)):
                    emit(archive, path.relative_to(ROKU).as_posix(), path.read_bytes())
            emit(archive, "tokens.json", json.dumps(tokens, separators=(",", ":")).encode())
            fonts(archive)
            chrome(archive, tokens)
            catalog_art(archive, tokens)
        with ZipFile(temporary) as archive:
            if archive.testzip() is not None:
                raise SystemExit("Falha de integridade no ZIP.")
            print(f"{len(tokens)} tokens, {len(archive.namelist())} arquivos, {temporary.stat().st_size} bytes")
        temporary.replace(destination)
    print(destination)


if __name__ == "__main__":
    package(Path(sys.argv[1]).resolve())
