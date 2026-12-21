# Opções de compilação e execução das capturas de sala e player.
# O SDL usa uma janela oculta no macOS e pode usar Xvfb no Linux.
flags=(-std=gnu11 -O1 -g -Isrc -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DNV_SHOT_HOOKS
       -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-parameter)
runner=()
if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
if [ "$(uname -s)" = Darwin ]; then
  source tests/f10_sdl.sh
  flags+=("${sdl_cf[@]}" -Wno-macro-redefined)
  libs=("${sdl_lf[@]}" -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  sha=(shasum -a 256)
else
  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
  flags+=(-DNV_LINUX_DESKTOP -Wno-format-truncation "${cf[@]}")
  libs=("${lf[@]}" -lz -pthread -lm -ldl)
  sha=(sha256sum)
  if [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
    export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
    runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
  fi
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
# Os dois programas incluem juntos.c para preparar a sala local.
printf '%s\n' src/*.c src/dts/*.c | grep -vE '^src/(main|juntos)\.c$' > "$work/fontes"
printf '%s\0' "${flags[@]}" > "$work/flags"
