#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
python3 - <<'PY'
from pathlib import Path

source = Path("src/descoberta.c").read_text(encoding="utf-8")
titles = [line for line in source.splitlines() if "f0->titulo" in line and "snprintf(" in line]
assert sum('i18n("Continuar assistindo")' in line for line in titles) == 2
assert not any('"Continuar assistindo"' in line and "i18n(" not in line for line in titles)
catalog = Path("src/catalogo.c").read_text(encoding="utf-8")
assert 'snprintf(novas[0].titulo, sizeof novas[0].titulo, "%s", i18n("Continuar assistindo"));' in catalog
print("i18n: Continue Watching row localized in both assembly paths")
PY
