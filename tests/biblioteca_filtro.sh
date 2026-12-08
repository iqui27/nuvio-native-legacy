#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-bibfiltro.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
flags=()
if [ -n "${BIB_REV:-}" ]; then
  git show "$BIB_REV:src/biblioteca.c" > "$tmp/biblioteca.c"
  flags+=("-DBIB_FONTE=\"$tmp/biblioteca.c\"")
fi
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-Wl,-dead_strip)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 glesv2 egl)"
  libs=(-Wl,--gc-sections -lm -pthread)
fi
for plat in tv android; do
  def=(); [ "$plat" = android ] && def=(-DNV_ANDROID)
  ${CC:-cc} "${flags[@]}" "${def[@]}" tests/biblioteca_filtro.c src/salvos.c src/focus.c src/buscanorm.c \
    -Isrc -O1 -g -ffunction-sections -fdata-sections "${cflags[@]}" "${libs[@]}" -o "$tmp/teste"
  "$tmp/teste" | tee "$tmp/log"
  if [ "${BIB_EXIGIR_LOG:-1}" = 1 ]; then
    if ! grep -q 'modo=0 tipo=0 ocultar=1 .*total=130 .*excl_meta=0 grade=130' "$tmp/log" ||
       ! grep -q 'modo=0 tipo=0 ocultar=1 .*total=130 .*excl_meta=2 grade=128' "$tmp/log"; then
      echo "FAIL: diagnostico deve manter desconhecidos e excluir apenas futuros ($plat)"
      exit 1
    fi
    echo "biblioteca diagnostico ($plat): PASS"
  fi
done
