#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

modo=${1:-mt}
export EMCC_CFLAGS="${EMCC_CFLAGS:-} -sINCOMING_MODULE_JS_API=arguments,canvas,noInitialRun,preRun,print,printErr,setStatus,wasmMemory,instantiateWasm"
case "$modo" in
  mt) set -- ;;
  st) set -- --um-fio; export EMCC_CFLAGS="$EMCC_CFLAGS -Wl,--wrap=SDL_CondWaitTimeout" ;;
  *) echo "Uso: bash tools/vidaa-build.sh [mt|st]" >&2; exit 2 ;;
esac

export EM_FILE_PACKAGER_MAX_CHUNK_SIZE_MB=24
export NUVIO_ARTE_ESTAGIO="${NUVIO_ARTE_ESTAGIO:-build/art-vidaa-$modo}"
saida=${NUVIO_SAIDA:-build/vidaa/$modo}
registro=$(mktemp "${TMPDIR:-/tmp}/vidaa-build.XXXXXXXX")
trap 'rm -f "$registro"' EXIT
if bash tools/tizen.sh --vidaa "$@" 2>&1 | tee "$registro"; then
  :
else
  codigo=$?
  limite="tizen.sh: ERRO — $saida/index.wasm passa de 25 MiB, o maximo por arquivo do Workers Assets"
  if [ "$codigo" != 1 ] || [ "$(tail -n 1 "$registro")" != "$limite" ] ||
     [ ! -s "$saida/.nuvio-build-stamp" ] || [ ! -s "$saida/index.wasm" ] ||
     [ "$(wc -c < "$saida/index.wasm")" -le 26214400 ]; then
    exit "$codigo"
  fi
  echo "vidaa-build.sh: módulo local completo, preparando partes para Workers Assets"
fi
cp deploy/app/art/marcas/logo-novo-horizontal.png "$saida/marca.png"
python3 tools/vidaa-wasm.py "$saida"
