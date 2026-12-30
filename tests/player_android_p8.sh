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
for nome in tocar parar pausar buscar pausa_confirmada tocando pronto ativo falhou conflito_recurso pos duracao url_atual; do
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

for plat in ANDROID WEBOS TPK; do
  echo "P8: $plat"
  rm -rf "$NUVIO_DADOS" && mkdir -p "$NUVIO_DADOS"
  cc "${flags[@]}" ${pure[@]+"${pure[@]}"} -DNV_$plat -c src/player.c -o "$dir/player-$plat.o"
  cc "${flags[@]}" ${pure[@]+"${pure[@]}"} -DNV_$plat "$dir/objs"/*.o tests/player_android_p8.c tests/player_android_coto.c \
    "$dir/player-$plat.o" "$dir/video.o" -o "$dir/test-$plat" "${libs[@]}"
  "$dir/test-$plat"
done
