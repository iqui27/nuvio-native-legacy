#!/bin/bash
# Preferencias locais da TV, controle, gravação negada e reinício.
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-calibra.XXXXXXXX")
d=$(cd "$d" && pwd -P)
trap 'rm -rf "$d"' EXIT
mkdir "$d/objs"
flags=(-std=gnu11 -Isrc -O0 -g -DAJUSTES_TESTE -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a inc <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a deps <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  flags+=("${inc[@]}" -DNV_LINUX_DESKTOP -D_GNU_SOURCE)
  libs=("${deps[@]}" -ldl -pthread -lm)
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  # Com ASan, o sdl2-compat do Homebrew pode nao resolver sua biblioteca
  # dinamica. Deixe-a acessivel em @executable_path apenas neste teste.
  if [ "$(uname -s)" = Darwin ] && [ -f /opt/homebrew/lib/libSDL3.dylib ]; then
    ln -s /opt/homebrew/lib/libSDL3.dylib "$d/libSDL3.dylib"
  fi
fi
# Relogio e contagem de fileiras manuais apenas no assistente, persistencia e
# descarga dublês apenas no gravador. As demais unidades sao as reais.
printf '%s\0' "${flags[@]}" > "$d/flags"
printf "%s\n" src/*.c src/dts/*.c | grep -vE '^src/(main|calibra|ajustes)\.c$' | \
  xargs -P "${NJOBS:-5}" -n 1 bash -c '
    opts=(); while IFS= read -r -d "" v; do opts+=("$v"); done < "$1/flags"
    "${CC:-cc}" "${opts[@]}" -c "$2" -o "$1/objs/${2//\//_}.o"
  ' _ "$d"
"${CC:-cc}" "${flags[@]}" -DSDL_GetTicks=calibra_teste_hora -Dhome_fileiras_n=calibra_teste_fileiras -c src/calibra.c -o "$d/objs/calibra.o"
"${CC:-cc}" "${flags[@]}" -Ddados_persistente=calibra_teste_persistente -Ddados_sincronizar_logo=calibra_teste_descarga -c src/ajustes.c -o "$d/objs/ajustes.o"
"${CC:-cc}" "${flags[@]}" tests/calibra_disco.c "$d"/objs/*.o "${libs[@]}" -o "$d/calibra"
n=0
rodar() {
  n=$((n + 1))
  export NUVIO_DADOS="$d/dados-$n"
  mkdir "$NUVIO_DADOS"
  if [ "$1" = 1 ]; then export NUVIO_TV_MODEL=OLED65C9; else export NUVIO_TV_MODEL=LCD; fi
  for releitura in 0 1; do
    if ! "$d/calibra" "$@" "$releitura" > "$d/saida" 2>&1; then
      echo "Falha na calibração $* releitura=$releitura" >&2
      tail -18 "$d/saida" >&2
      exit 1
    fi
    grep -Eq '^CAL (fluxo|releitura) ok$' "$d/saida"
  done
}
export NUVIO_TV_MODEL=LCD
falhas=0
for caso in nova diario persistencia sempasta trava corrida; do
  export NUVIO_DADOS="$d/dados-$caso"
  mkdir "$NUVIO_DADOS"
  if "$d/calibra" "$caso" > "$d/saida" 2>&1; then
    grep "^CAL $caso ok$" "$d/saida"
  else
    echo "Falha na calibração, caso $caso" >&2
    tail -6 "$d/saida" >&2
    falhas=$((falhas + 1))
  fi
done
[ "$falhas" = 0 ] || exit 1
for oled in 0 1; do
  for rota in 0 1 2; do
    for vista in 0 1; do
      for acao in {0..9}; do rodar "$oled" "$rota" "$vista" "$acao" 3 0; done
    done
  done
done
for luz in {0..3}; do
  for texto in {0..3}; do rodar 0 0 1 1 "$luz" "$texto"; done
done
echo "PASS: $n fluxos de calibração e $n releituras, com seis falhas de escrita e duas fases de recuperação por cenário."
