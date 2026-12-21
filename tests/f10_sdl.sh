# Opções comuns dos testes C do Fluxo 10. O SDL2 do Homebrew também fornece
# sdl2-config quando pkg-config não está instalado.
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  read -r -a sdl_cf <<< "$(pkg-config --cflags sdl2)"
  read -r -a sdl_lf <<< "$(pkg-config --libs sdl2)"
  sdl_include="$(pkg-config --variable=includedir sdl2)"
  sdl_libdir="$(pkg-config --variable=libdir sdl2)"
else
  read -r -a sdl_cf <<< "$(sdl2-config --cflags)"
  read -r -a sdl_lf <<< "$(sdl2-config --libs)"
  sdl_include="$(sdl2-config --prefix)/include"
  sdl_libdir="$(sdl2-config --prefix)/lib"
fi
if [ "$(uname -s)" = Darwin ] && [ -n "$sdl_include" ]; then
  sdl_cf+=("-I$sdl_include")
  # O sdl2-compat procura a SDL3 ao lado do binário quando o ASan está ativo.
  if [ "${SANITIZE:-0}" = 1 ]; then
    for sdl3 in "$sdl_libdir/libSDL3.dylib" /opt/homebrew/lib/libSDL3.dylib /usr/local/lib/libSDL3.dylib; do
      if [ -f "$sdl3" ]; then
        ln -s "$sdl3" "$work/libSDL3.dylib"
        break
      fi
    done
  fi
fi
if "$ccbin" -Werror -Wformat-truncation -x c -fsyntax-only /dev/null >/dev/null 2>&1; then
  flags+=(-Wno-format-truncation)
fi
