#!/bin/bash
# P8 (F11-25) no Android: a pergunta "Retomar" abre sobre o quadro ja no ponto salvo.
# Pipeline falso (como player_android_retomada.sh). SANITIZE=1 liga ASan/UBSan.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-android-p8.XXXXXX")
trap 'rm -rf "$dir"' EXIT
export NUVIO_DADOS="$dir/dados"
mkdir -p "$NUVIO_DADOS"
flags=(-O1 -g -std=gnu11 -Isrc -Wno-deprecated-declarations -Wno-macro-redefined -w)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a dep_inc <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a dep_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  flags+=("${dep_inc[@]}" -DNV_LINUX_DESKTOP)
  libs=("${dep_libs[@]}" -ldl -pthread -lm)
fi
pure=()
if [ "${SANITIZE:-0}" = 1 ]; then
  pure+=(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  # Com ASan, o sdl2-compat do Homebrew nao acha o SDL3 e para num dialogo.
  # Mesmo contorno de calibra_disco.sh: @executable_path desta pasta.
  if [ "$(uname -s)" = Darwin ] && [ -f /opt/homebrew/lib/libSDL3.dylib ]; then
    ln -s /opt/homebrew/lib/libSDL3.dylib "$dir/libSDL3.dylib"
  fi
fi
renomes=()
for nome in tocar parar pausar buscar pausa_confirmada tocando pronto ativo falhou conflito_recurso pos pos_amostra duracao url_atual; do
  renomes+=("-Dvideo_$nome=nv_base_video_$nome")
done
mkdir -p "$dir/objs"
cc "${flags[@]}" "${renomes[@]}" -c src/video.c -o "$dir/video.o" &
NV_P8_OBJDIR="$dir/objs"
export NV_P8_OBJDIR
printf '%s\0' "${flags[@]}" ${pure[@]+"${pure[@]}"} > "$dir/flags"
printf "%s\n" src/*.c src/dts/*.c | grep -vE "^src/(main|player|video)\.c$" | \
  xargs -P "${NJOBS:-8}" -n 1 bash -c '
    f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$1"
    src="$2"
    cc "${f[@]}" -c "$src" -o "$NV_P8_OBJDIR/$(echo "$src" | tr / _).o"
  ' _ "$dir/flags"
wait

# Apple e mpv também usam o player.c real com vídeo simulado. Nesses dois
# alvos só exercitamos os capítulos, sem ligar frameworks ou decoders.
for plat in ANDROID WEBOS TPK APPLE_AVPLAYER DESKTOP_MPV; do
  echo "P8: $plat"
  rm -rf "$NUVIO_DADOS" && mkdir -p "$NUVIO_DADOS"
  defs=(-DNV_$plat)
  if [ "$plat" = ANDROID ]; then defs+=(-DNV_PLAYHISTORICO_TESTE); fi
  cc "${flags[@]}" ${pure[@]+"${pure[@]}"} "${defs[@]}" -c src/player.c -o "$dir/player-$plat.o"
  cc "${flags[@]}" ${pure[@]+"${pure[@]}"} "${defs[@]}" "$dir/objs"/*.o tests/player_android_p8.c tests/player_android_coto.c \
    "$dir/player-$plat.o" "$dir/video.o" -o "$dir/test-$plat" "${libs[@]}"
  "$dir/test-$plat" | tee "$dir/$plat.log"
  grep -q '^ok capitulos:' "$dir/$plat.log"
  if [[ $plat == APPLE_AVPLAYER || $plat == DESKTOP_MPV ]]; then continue; fi
  # O primeiro quadro do pedido Next veio da segunda tentativa. A CTA
  # Continuar, já confirmada, não pode disparar a pergunta do Play comum.
  python3 -B - "$dir/$plat.log" <<'PYTEST'
from pathlib import Path
import re
import sys
events = {}
for line in Path(sys.argv[1]).read_text(errors="replace").splitlines():
    match = re.search(r"\[play-qoe\] id=(\d+) tentativa=(\d+) evento=(\w+)", line)
    if match:
        key, attempt, event = match.groups()
        events.setdefault(key, []).append((int(attempt), event))
def by_kind(kind):
    sessions = [v for v in events.values() if (0, kind) in v]
    assert len(sessions) == 1, (kind, sessions)
    return sessions[0]
resume = by_kind("retomar")
assert (1, "pergunta") not in resume and (1, "quadro") in resume, resume
nxt = by_kind("proximo")
assert (1, "erro") in nxt and (2, "quadro") in nxt, nxt
assert not any(k == 1 and e in ("quadro", "estimado", "confirmado") for k, e in nxt), nxt
assert sum(e == "quadro" for _, e in nxt) == 1, nxt
assert any((1, "pergunta") in v for v in events.values())
assert all(v.count((0, "dialogos_ativos")) == 1 for v in events.values())
curtas = [v for v in events.values() if (0, "assistir") in v]
assert len(curtas) == 2, curtas
assert curtas[0].count((1, "dialogo_duracao")) == 1
assert curtas[0].index((1, "dialogo_duracao")) < curtas[0].index((1, "quadro"))
assert (1, "dialogo_duracao") not in curtas[1] and (1, "quadro") in curtas[1]
PYTEST
done
