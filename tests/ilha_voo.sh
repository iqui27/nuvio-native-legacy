#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-ilha-voo.XXXXXX")
trap 'rm -f "$bin"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then
  inc=(-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-lm)
else
  inc=(-Isrc $(pkg-config --cflags sdl2 glesv2 egl))
  libs=(-lm)
  flags+=(-DNV_LINUX_DESKTOP)
fi
cc tests/ilha_voo.c "${inc[@]}" \
  -o "$bin" -O1 -g -Werror ${flags[@]+"${flags[@]}"} "${libs[@]}" -Wno-deprecated-declarations
"$bin"
python3 - <<'PY'
from pathlib import Path
ilha = Path('src/ilha.c').read_text()
assert '* 0.14f' not in ilha, 'ilha.c voltou a usar lerp por-frame * 0.14f em atvBarraA'
assert 'anim_mola(atvBarraA, alvoB, ilhaDtQuadro, NV_MOTION_VEIL_K)' in ilha
assert 'NV_C_GLASS_SOLID' in ilha.split('void ilha_material_solido(', 1)[1].split('\n}', 1)[0]
print('ilha_voo: ilha.c dt-invariancia (atvBarraA) e Solido NV_C_GLASS_SOLID ok')
PY
