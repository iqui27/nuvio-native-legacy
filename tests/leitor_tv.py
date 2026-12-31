"""Linux TV, depois de bash tools/linux.sh --build, com python3-pyatspi e xdotool.
dbus-run-session -- xvfb-run -a -s '-screen 0 1920x1080x24' /usr/bin/python3 tests/leitor_tv.py
"""
import os
from pathlib import Path
import subprocess
import tempfile
import time

import pyatspi as spi
from gi.repository import GLib


def esperar(condicao):
    limite = time.monotonic() + 15
    while time.monotonic() < limite:
        while GLib.MainContext.default().iteration(False):
            pass
        if condicao():
            return
        assert app.poll() is None, "preview encerrou"
        time.sleep(0.05)
    raise AssertionError(condicao)


def tecla(nome):
    subprocess.run(["xdotool", "key", nome], check=True)


desktop = spi.Registry.getDesktop(0)
focos = []
spi.Registry.registerEventListener(
    lambda evento: focos.append(evento.source.name) if evento.detail1 else None,
    "object:state-changed:focused",
)
with tempfile.TemporaryDirectory() as dados:
    Path(dados, "ajustes.txt").write_text("performanceAutoVersaoLocal 1\nvidroLocal 1\n")
    Path(dados, "novidades-20-guia.txt").write_text("1\n")
    env = dict(os.environ, NUVIO_LEITOR="1", NUVIO_UI_PREVIEW="1", NUVIO_DADOS=dados,
               NUVIO_DEEPLINK="nuvio-legacy://search?q=test")
    app = subprocess.Popen(["build/linux/nuvio-native-legacy", "deploy/app/art"],
                           env=env, stdout=subprocess.DEVNULL)
    try:
        esperar(lambda: any(a.name == "Nuvio" for a in desktop))
        raiz = next(a for a in desktop if a.name == "Nuvio")
        # O cartao de novidades cobre a Busca no primeiro uso.
        assert raiz.childCount == 0
        tecla("Escape")
        esperar(lambda: raiz.childCount)
        grade = raiz[0]
        assert grade.name and grade.description == "test" and grade.childCount == 41
        a, b = grade[0], grade[1]
        assert a.getRole() == spi.ROLE_PUSH_BUTTON and a.getState().contains(spi.STATE_FOCUSED)
        assert a.queryComponent().getExtents(spi.WINDOW_COORDS).x < b.queryComponent().getExtents(spi.WINDOW_COORDS).x
        tecla("Right")
        esperar(lambda: focos and focos[-1] == b.name)
        assert a.queryComponent().grabFocus()
        esperar(lambda: focos[-1] == a.name)
        assert b.queryAction().doAction(0)
        esperar(lambda: grade.description == "test" + b.name)

        # Trocar para arabe. O mesmo indice agora pertence a outra tecla.
        assert grade[grade.childCount - 1].queryAction().doAction(0)
        esperar(lambda: raiz.childCount and raiz[0][0].name != "a")
        rtl = raiz[0]
        assert rtl[0].queryComponent().getExtents(spi.WINDOW_COORDS).x > rtl[1].queryComponent().getExtents(spi.WINDOW_COORDS).x
        assert b.getState().contains(spi.STATE_DEFUNCT)
        tecla("Escape")
        esperar(lambda: raiz.childCount == 0)
        print("PASS AT-SPI Busca TV")
    finally:
        app.terminate()
        app.wait(timeout=10)
