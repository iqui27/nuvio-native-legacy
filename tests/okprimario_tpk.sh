#!/usr/bin/env bash
# Linux, sem tela, SDK da TV ou conteúdo externo. SANITIZE=1 ativa ASan e UBSan.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-okprimario.XXXXXX")
trap 'rm -rf "$dir"' EXIT
deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
pkg-config --print-errors --exists "${deps[@]}"
read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
flags=(-std=gnu11 -O1 -g -Isrc -ffunction-sections -fdata-sections
       -Wno-deprecated-declarations "${sdk[@]}")
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi

# Como em detail21, a ficha entra pelo próprio teste. O restante do app
# usa o backend Linux. A ponte e a ficha recebem as macros dos dois TPKs.
mkdir "$dir/obj"
printf '%s\0' "${flags[@]}" -DNV_LINUX_DESKTOP > "$dir/flags"
for fonte in src/*.c src/dts/*.c; do
  case "$fonte" in src/main.c|src/detail.c|src/tpkteclas.c) continue;; esac
  printf '%s\0' "$fonte"
done | xargs -0 -P "${NJOBS:-2}" -n 1 bash -ec '
  flags=()
  while IFS= read -r -d "" f; do flags+=("$f"); done < "$1/flags"
  "${CC:-cc}" "${flags[@]}" -c "$2" -o "$1/obj/${2//\//_}.o"
' _ "$dir"

rc=0
for alvo in TPK TPK40; do
  tv=(-DNV_TPK -include src/tpk.h)
  if [[ $alvo == TPK40 ]]; then tv+=(-DNV_TPK40); fi
  "${CC:-cc}" "${flags[@]}" "${tv[@]}" tests/okprimario_tpk.c src/tpkteclas.c \
    "$dir"/obj/*.o -o "$dir/$alvo" "${libs[@]}" -ldl -pthread -lm -Wl,--gc-sections
  mkdir "$dir/dados-$alvo"
  echo "$alvo"
  HOME="$dir" NUVIO_DADOS="$dir/dados-$alvo" "$dir/$alvo" || rc=1
done
exit "$rc"
