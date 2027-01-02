#!/bin/bash
# Check the M2 translations and all current tables, even in a shallow checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 -I - <<'PY'
import importlib.util

spec = importlib.util.spec_from_file_location("idiomas", "tools/idiomas.py")
idiomas = importlib.util.module_from_spec(spec)
spec.loader.exec_module(idiomas)

for lang in idiomas.IDIOMAS:
    entries = {key: value for _, key, value in idiomas.ler_irma(lang)}
    for key in ("Melhor para este iPhone", "RESULTADOS", "Títulos, pessoas"):
        if not entries.get(key):
            raise SystemExit(f"FAIL: missing translation in {lang}: {key}")
print(f"PASS: three M2 keys translated in all {len(idiomas.IDIOMAS)} locale tables")
PY
python3 -I tools/idiomas.py
