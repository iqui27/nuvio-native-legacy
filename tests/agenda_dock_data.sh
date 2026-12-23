#!/bin/bash
# A data da estreia na Dock sai inteira no idioma da tela. Ver tests/agenda_dock_data.c.
#
#   bash tests/agenda_dock_data.sh
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-dock-data.XXXXXX")
trap 'rm -rf "$D"' EXIT
{ sed -n '/^static void dockSemana(/,/^}/p' src/agendaui.c
  sed -n '/^static void dockData(/,/^}/p' src/agendaui.c
  sed -n '/^void agendaui_dock_dia(/,/^}/p' src/agendaui.c
} > "$D/agenda_dock.inc"
cc -std=gnu11 -O1 -w -Isrc -I"$D" $(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2") \
  tests/agenda_dock_data.c src/idioma.c -o "$D/agenda-dock-data"
"$D/agenda-dock-data"
