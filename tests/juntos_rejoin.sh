#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-juntos-rejoin.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  plat_i=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  plat_l=(-L/opt/homebrew/lib -lSDL2)
  strip=(-Wl,-dead_strip)
else
  read -r -a plat_i <<< "$(pkg-config --cflags sdl2)"
  read -r -a plat_l <<< "$(pkg-config --libs sdl2) -lm"
  strip=(-Wl,--gc-sections)
fi
# Exercise the actual Back exit/retry branch alongside the room motor.
python3 - "$work/player_back.h" <<'PY'
import sys
from pathlib import Path
source = Path('src/player.c').read_text()
start = source.rfind('#ifdef NV_ANDROID', 0, source.index('      player_voltar_a_esperar(); pedFontes = 1;', source.index('// Back dismisses exactly one layer.')))
end = source.index('\n  }', start)
Path(sys.argv[1]).write_text(source[start:end])
# Compile the common teardown entry before unrelated progress/backend cleanup.
start = source.index('static void fecharSessao(')
end = source.index('  saiuVisto = 0;', start)
Path(sys.argv[1]).with_name('player_close.h').write_text(
    source[start:end] + '  (void)manter; (void)trocaFonte; playerOpen = prepared = 0;\n}\n')
# Every flagged build uses the same exit sink; verify lifecycle routes there too.
start = source.index('void player_ciclo_evento(')
end = source.index('\nvoid player_validar_retido(', start)
assert 'if (tipo != SDL_APP_LOWMEMORY && aberto && juntos_no_player()) player_encerrar();' in source[start:end]
app = Path('src/app.c').read_text()
for caller in ('static void abrirParte(', 'static void tocarFonteInterno('):
    start = app.index(caller)
    end = app.index('juntos_retomar_player(0)', start)
    block = app[start:end]
    assert block.index('int retomarSala = juntos_no_player()') < block.index('player_encerrar')
start = app.index('static void juntosAbrirEFonte(')
assert 'juntos_retomar_player(escolherFonteSala)' in app[start:]

# Compile the production input dispatch prefix and complete drawing entry point.
# Rendering primitives are counters; no SDL window or GPU is needed.
ui = Path('src/juntosui.c').read_text()
def function(signature):
    start = ui.index(signature)
    brace = ui.index('{', start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (ui[end] == '{') - (ui[end] == '}')
        end += 1
    return ui[start:end]
event = function('int juntosui_evento_sdl(')
# Reaching the room dispatch after Back is itself a failure, even without a panel.
end = event.index('  m = juntos_motor();')
event = event[:end] + '  return 1;\n}'
Path(sys.argv[1]).with_name('juntos_ui_boundary.h').write_text(
    # O corpo da sala; a fusao da pagina do codigo em volta dele e so desenho.
    event + '\n' + function('static void desenharJuntos(').replace('static void desenharJuntos(', 'void juntosui_desenhar(', 1))
PY
for platform in desktop NV_ANDROID NV_WEBOS __EMSCRIPTEN__ NV_TPK NV_TPK40; do
flags=(-std=gnu11)
if [ "$platform" != desktop ]; then flags+=("-D$platform"); fi
cc "${flags[@]}" -O1 -g -Isrc "${plat_i[@]}" -I"$work" \
  -ffunction-sections -fdata-sections tests/juntos_rejoin.c src/juntosfonte.c \
  src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c tests/nvbackend_stub.c -DNV_REC_URL='"http://fixture.invalid"' \
  "${plat_l[@]}" "${strip[@]}" -o "$work/rejoin"
printf 'teardown platform: %s\n' "$platform"
"$work/rejoin"
done
