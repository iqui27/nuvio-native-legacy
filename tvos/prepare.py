import json
import re
import runpy
import shutil
from pathlib import Path

TVOS = Path(__file__).resolve().parent
ROOT = TVOS.parent
OUTPUT = TVOS / "Generated"
ART = ROOT / "deploy/app/art"


def prepare_art():
    destination = OUTPUT / "Art"
    files = {"catalogo.txt", "marcas/logo-novo-horizontal.png"}
    for line in (ART / "catalogo.txt").read_text(encoding="utf-8").splitlines():
        backdrop, poster, logo, *_ = line.split("|")
        files.update(path for path in (backdrop, poster, logo) if path)
    for name in sorted(files):
        if not re.fullmatch(r"(?:poster/)?\d\d\.jpg|logo/\d\d\.png|marcas/logo-novo-horizontal\.png|catalogo\.txt", name):
            raise ValueError(f"Recurso inesperado no catálogo: {name}")
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ART / name, target)
    print(f"{len(files)} recursos do catálogo")


def prepare_strings():
    tables = runpy.run_path(str(ROOT / "tools/idiomas.py"))
    locales = {"ptpt": "pt-PT", "zhcn": "zh-Hans", "zhtw": "zh-Hant"}
    keys = set()
    for path in (TVOS / "Sources").glob("*.swift"):
        keys.update(re.findall(r'String\(localized: "([^"]+)"\)', path.read_text(encoding="utf-8")))
    if not keys:
        raise ValueError("Nenhum texto localizado")
    english = {key: value for _, key, value in tables["ler_mestra"]() if key in keys}
    strings = {key: {"localizations": {}} for key in sorted(keys)}
    for code in ("pt-BR", "en", *tables["IDIOMAS"]):
        if code == "pt-BR":
            translations = {key: key for key in keys}
        elif code == "en":
            translations = english
        else:
            translations = {key: value for _, key, value in tables["ler_irma"](code) if key in keys}
        for key, entry in strings.items():
            value = tables["decodificar"](translations[key] or english[key]).decode("utf-8")
            entry["localizations"][locales.get(code, code)] = {
                "stringUnit": {"state": "translated", "value": value}
            }
    catalog = {"sourceLanguage": "pt-BR", "strings": strings, "version": "1.0"}
    (OUTPUT / "Localizable.xcstrings").write_text(json.dumps(catalog, ensure_ascii=False), encoding="utf-8")
    print(f"{len(keys)} textos em {len(tables['IDIOMAS']) + 2} idiomas")


if __name__ == "__main__":
    prepare_art()
    prepare_strings()
