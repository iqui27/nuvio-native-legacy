#!/bin/bash
# O "Player externo" do Resolver depois de renovar o token e de trocar de
# perfil, com as funções reais de player.c.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-externo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
python3 - "$dir/externo.inc" <<'PY'
from pathlib import Path
import re, sys
src = Path("src/player.c").read_text(encoding="utf-8")
partes = []
for assinatura in (r"static void farolTentativaIniciar\(void\)",
                   r"static void farolFonteRegistrar\(const char \*url, int temCabs\)",
                   r"int player_externo_disponivel_tentativa\(uint64_t tentativa\)"):
    m = re.search(r"^" + assinatura + r" \{\n.*?^\}", src, re.M | re.S)
    if not m: raise SystemExit("função não encontrada: " + assinatura)
    partes.append(m[0])
Path(sys.argv[1]).write_text("\n".join(partes) + "\n", encoding="utf-8")
PY
cc -std=gnu11 -DNV_ANDROID -Wall -Wextra -Werror -Isrc -I"$dir" -fsanitize=address,undefined \
  tests/player_externo_identidade.c -o "$dir/teste"
"$dir/teste"
