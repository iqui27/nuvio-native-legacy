import json
import shutil
import sys
import time
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

import pexpect
from PIL import Image, ImageChops


KEYS = {"down": "\033[B", "right": "\033[C", "back": "\033[3~", "ok": "\r"}


def capture(app, path):
    for attempt in range(8):
        app.send("\x13")
        if app.expect(["Screenshot saved as .*?png", "No frame was rendered"]) == 0:
            with Image.open(path) as image:
                return image.convert("RGB")
        time.sleep(1)
    raise SystemExit("O simulador não desenhou a cena.")


def press(app, *keys):
    for key in keys:
        app.send(KEYS[key])
        time.sleep(1)


def check_cycles(app, snapshot, output, accent):
    app.expect("Nuvio Legacy")
    time.sleep(4)
    capture(app, snapshot)
    press(app, "down", "down", "right")
    reference = capture(app, snapshot)
    sample = reference.getpixel((470, 550))
    if reference.size != (1920, 1080) or max(abs(actual - target) for actual, target in zip(sample, accent)) > 15:
        raise SystemExit("O segundo cartaz não recebeu foco em FHD.")
    reference.save(output / "cartaz.png")
    for cycle in range(1, 21):
        press(app, "ok")
        details = capture(app, snapshot)
        if min(details.getpixel((160, 665))) < 225:
            raise SystemExit(f"Ciclo {cycle} não abriu os detalhes.")
        press(app, "ok")
        loading = capture(app, snapshot)
        if loading.getpixel((470, 550)) == sample or min(loading.getpixel((160, 665))) > 225:
            raise SystemExit(f"Ciclo {cycle} não abriu o player.")
        if cycle == 1:
            details.save(output / "detalhes.png")
            loading.save(output / "carregamento.png")
        press(app, "back", "back")
        current = capture(app, snapshot)
        changed = ImageChops.difference(reference, current).getbbox()
        if changed and not (changed[0] >= 1672 and changed[1] >= 64 and changed[2] <= 1800 and changed[3] <= 124):
            current.save(output / "divergencia.png")
            raise SystemExit(f"Ciclo {cycle} divergiu fora do relógio em {changed}.")
        print(f"OK {cycle}/20 · entrada no player e retorno ao segundo cartaz", flush=True)
    current.save(output / "retorno.png")


def simulate(package, output):
    if output.is_relative_to(Path(__file__).resolve().parents[2]):
        raise SystemExit("Use um diretório de evidências fora da worktree.")
    executable = shutil.which("brs-cli")
    if not executable:
        raise SystemExit("Inclua o brs-cli do pacote brs-node no PATH.")
    output.mkdir(parents=True, exist_ok=True)
    with ZipFile(package) as archive:
        accent = bytes.fromhex(json.loads(archive.read("tokens.json"))["NV_C_ACCENT"][2:8])
    with TemporaryDirectory() as staging:
        snapshot = Path(staging) / "frame.png"
        app = pexpect.spawn(executable, ["--snapshot", str(snapshot), str(package)],
                            cwd=staging, encoding="utf-8", timeout=20, echo=False)
        try:
            check_cycles(app, snapshot, output, accent)
        finally:
            if app.isalive():
                app.send("\x03")
            app.close(force=True)


if __name__ == "__main__":
    simulate(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
