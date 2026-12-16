#!/bin/bash
# Fluxo 07, lote 2. Linux/GLES2, perfil sintetico, 18 vistas x 2 materiais.
# NV_F07_ARTE=/caminho/componentes2.lib-assets-2 bash tests/fluxo07_lote2_shot.sh ./saida
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="$(realpath "${TMPDIR:-/tmp}")"
saida=${1:-$TMPDIR/nuvio-fluxo07-lote2}
work=$(mktemp -d "$TMPDIR/nuvio-f07-lote2.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/obj" "$work/dados" "$work/glass" "$work/solid"
export NUVIO_DADOS="$work/dados" NV_CAPTURA=1 TZ=UTC
export NV_F07_ARTE="${NV_F07_ARTE:-${NV_F01_ARTE:-}}"
if [[ -n "$NV_F07_ARTE" && ! -d "$NV_F07_ARTE/f01" ]]; then
  echo 'NV_F07_ARTE deve apontar para a pasta que contem f01/' >&2
  exit 2
fi

packages=(sdl2 SDL2_image SDL2_ttf glesv2)
pkg-config --exists "${packages[@]}"
read -r -a includes <<< "$(pkg-config --cflags "${packages[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${packages[@]}")"
compiler=${CC:-cc}
flags=(-O1 -g -Isrc -DNV_LINUX_DESKTOP -DNV_SHOT_HOOKS -DAJUSTES_TESTE
       -DAVISOS_TESTE_ENVIO -DRESOLVER_TESTE -Wno-deprecated-declarations "${includes[@]}")
fonte=tests/fluxo07_lote2_shot.c
# Duas unidades: o estado interno de caca.c e a vista real de conquistas.c.
# As implementacoes fortes de caca e do stub SpotPessoa vencem os fallbacks weak.
"$compiler" "${flags[@]}" -DF07_CACA -c "$fonte" -o "$work/obj/fixture.o"
"$compiler" "${flags[@]}" -c "$fonte" -o "$work/obj/captura.o"
fontes=()
for src in src/*.c src/dts/*.c; do
  case "$src" in src/main.c|src/conquistas.c|src/caca.c|src/spotpessoa.c) continue ;; esac
  fontes+=("$src")
done
jobs=${FAROL_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN)}
printf '%s\0' "${fontes[@]}" | xargs -0 -P "$jobs" -I{} bash -c '
  obj="$1/${0//\//_}.o"
  shift
  "$@" -c "$0" -o "$obj"
' '{}' "$work/obj" "$compiler" "${flags[@]}"
"$compiler" "$work"/obj/*.o -o "$work/shot" "${libs[@]}" -lz -pthread -lm -ldl
unset SDL_VIDEODRIVER
{
  sha256sum "$work/shot"
  xvfb-run -a -s '-screen 0 1920x1080x24' env -u HOME "$work/shot" "$work"
} | tee "$work/capturas.log"
# So publique um conjunto completo desta execucao, sem contar PNGs antigos.
for material in glass solid; do
  arquivos=("$work/$material"/after-j-*.png)
  ajustes=("$work/$material"/j-*-ajustes.txt)
  [[ ${#arquivos[@]} == 18 && ${#ajustes[@]} == 18 ]]
  mkdir -p "$saida/$material"
  cp "${arquivos[@]}" "${ajustes[@]}" "$saida/$material/"
done
cp "$work/capturas.log" "$saida/"
(
  cd "$work"
  sha256sum glass/*.png solid/*.png glass/*.txt solid/*.txt capturas.log
) > "$saida/SHA256SUMS.txt"
(cd "$saida" && sha256sum -c SHA256SUMS.txt)
