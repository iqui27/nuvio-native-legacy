# Opções comuns dos testes C do Fluxo 10. O SDL2 do Homebrew também fornece
# sdl2-config quando pkg-config não está instalado.
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  read -r -a sdl_cf <<< "$(pkg-config --cflags sdl2)"
  read -r -a sdl_lf <<< "$(pkg-config --libs sdl2)"
  sdl_include="$(pkg-config --variable=includedir sdl2)"
else
  read -r -a sdl_cf <<< "$(sdl2-config --cflags)"
  read -r -a sdl_lf <<< "$(sdl2-config --libs)"
  sdl_include="$(sdl2-config --prefix)/include"
fi
if [ "$(uname -s)" = Darwin ] && [ -n "$sdl_include" ]; then
  sdl_cf+=("-I$sdl_include")
fi
if "$ccbin" -Werror -Wformat-truncation -x c -fsyntax-only /dev/null >/dev/null 2>&1; then
  flags+=(-Wno-format-truncation)
fi
