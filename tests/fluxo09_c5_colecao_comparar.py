"""Conferência do manifesto, comparativos em tamanho nativo e diferença por canal."""
import csv
import hashlib
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageStat


def main(refs: Path, output: Path) -> None:
    refs_md5 = {}
    for line in (refs / "md5.txt").read_text().splitlines():
        checksum, name = line.split(maxsplit=1)
        refs_md5[name] = checksum
    palco_yh = {"SN08": (112, 808), "SN09": (122, 816), "SN10": (76, 936),
                "SN11": (124, 812), "SN12": (98, 834)}
    shots = []
    for line in (refs / "sense-r2" / "_map.txt").read_text().splitlines():
        spec, design = line.split()
        state, _, material = design.split("_", maxsplit=2)
        if state not in palco_yh:
            continue
        material = "vidro" if material.endswith("_G") or material == "G" else "solido"
        shot = f"{state}-{material}"
        reference = f"sense-r2/{spec}.png"
        path = refs / reference
        assert hashlib.md5(path.read_bytes()).hexdigest() == refs_md5[reference], reference
        app = output / "app" / f"{shot}.png"
        with Image.open(path) as ref_raw, Image.open(app) as app_raw:
            assert ref_raw.size == app_raw.size == (1920, 1080), shot
            ref, render = ref_raw.convert("RGB"), app_raw.convert("RGB")
        side = Image.new("RGB", (3840, 1080))
        side.paste(ref, (0, 0))
        side.paste(render, (1920, 0))
        side.save(output / "comparativos" / f"{shot}-{spec}.png")
        y, h = palco_yh[state]
        diff = ImageChops.difference(ref, render)
        full_error = sum(ImageStat.Stat(diff).mean) / 3
        stage_error = sum(ImageStat.Stat(diff.crop((220, y, 1700, y + h))).mean) / 3
        shots.append((shot, spec, refs_md5[reference], hashlib.sha256(app.read_bytes()).hexdigest(),
                      round(full_error, 3), round(stage_error, 3)))
    assert len(shots) == 10 and len({shot[0] for shot in shots}) == 10
    with (output / "comparacao.csv").open("w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["estado", "pencil", "md5_referencia", "sha256_app", "mae_tela_0_255", "mae_palco_0_255"])
        writer.writerows(shots)


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
