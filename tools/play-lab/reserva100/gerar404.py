"""Usar os fontes já preparados para a primeira bateria da janela."""
from pathlib import Path

lab = Path(__file__).resolve().parent
assert str(lab) == "/lab/kbase/tools/play-lab/reserva100"
a = (lab / "app.c").read_text()
r = (lab / "roteador.c").read_text()
assert a.count('#include "janela.inc"') == r.count('#include "app.c"') == 1
a = a.replace('#include "janela.inc"', '#include "janela404.inc"')
r = r.replace('#include "app.c"', '#include "app404.c"')
antes = '  if (recuoLab) rv.estado = RV_ESPERAR;\n  renovarListaDoPlayer();'
assert a.count(antes) == 1
a = a.replace(antes, '  if (recuoLab) rv.estado = RV_ESPERAR;\n  else if (lab_tardia()) return;\n  renovarListaDoPlayer();')
(lab / "app404.c").write_text(a)
(lab / "roteador404.c").write_text(r)
