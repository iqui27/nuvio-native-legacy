#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ -z ${FV_BUILD:-} ]]; then
  FV_BUILD=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f09-c5-voz.XXXXXX")
  trap 'rm -rf "$FV_BUILD"' EXIT
fi
mkdir -p "$FV_BUILD"
CC=${CC:-cc}
flags=(-std=gnu17 -O1 -g -Isrc)
if [[ $(uname -s) == Darwin ]]; then
  # O render usa --wrap do linker GNU e Xvfb. O core também roda no macOS.
  if [[ ${1:-} == render ]]; then
    echo 'O render de voz requer Linux com GNU ld e Xvfb.' >&2
    exit 1
  fi
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  core_link=-Wl,-dead_strip
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  cflags=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  ldflags=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a inc <<< "$cflags"
  read -r -a libs <<< "$ldflags"
  flags+=(-DNV_LINUX_DESKTOP "${inc[@]}")
  core_link=-Wl,--gc-sections
fi
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1
  export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
fi
"$CC" "${flags[@]}" -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
  tests/fluxo09_c5_voz_core.c src/farolvozui.c src/farolbuscaparse.c src/qr.c \
  "$core_link" "${libs[@]}" -lm -o "$FV_BUILD/core"
"$FV_BUILD/core"
[[ ${1:-} == render ]] || exit 0
: "${FV_STAGE:?informe a pasta de saída}"
: "${FV_BG:?informe o fundo limpo do Pencil}"
export NUVIO_DADOS="$FV_BUILD/dados"
mkdir -p "$NUVIO_DADOS"
flags+=(-DAJUSTES_TESTE -Wno-deprecated-declarations -Wno-macro-redefined)
if [[ ${FV_COM_C4:-0} == 1 ]]; then
  rg -q '^int companionui_busca_folha' src/companionui.c ||
    { echo 'FV_COM_C4=1 precisa da árvore com o receptor do C4.' >&2; exit 1; }
  flags+=(-DNV_FV_RENDER_C4)
fi
obj="$FV_BUILD/obj"
mkdir -p "$obj" "$FV_STAGE"
# Os mesmos módulos do app. O TU de Ajustes no harness expõe os controles de teste.
shopt -s nullglob
sources=(src/*.c src/dts/*.c)
export CC obj
printf '%s\0' "${flags[@]}" > "$obj/flags"
printf '%s\0' "${sources[@]}" | xargs -0 -P "${FV_JOBS:-8}" -I{} bash -ec '
  source_file=$1
  case "$source_file" in src/main.c|src/ajustes.c) exit 0 ;; esac
  target="$obj/${source_file//\//_}.o"
  if [[ $source_file == src/farolvozui.c && ( $target -ot src/farolvozestilo.h || $target -ot src/farolvozui.h || $target -ot src/farolvozmov.h ) ]]; then FV_REBUILD=1; fi
  if [[ -f $target && $target -nt $source_file && ${FV_REBUILD:-0} != 1 ]]; then exit 0; fi
  mapfile -d "" -t cflags < "$obj/flags"
  "$CC" "${cflags[@]}" -w -c "$source_file" -o "$target"
' _ '{}'
wrappers=(ajustes_animacoes_reduzidas perfis_item_ativo
  celular_disponivel texto_sistema_voz_pelo_teclado celular_abrir_digitar celular_fechar celular_estado celular_conectado celular_url celular_pegar
  st_voz_disponivel st_ime_disponivel st_voz_iniciar st_voz_teclado_inicial st_ime_abrir st_ime_tipo st_fechar
  st_evento st_aviso st_ler_valor farolbusca_pedir farolbusca_cancelar farolbusca_estado
  farolachaui_abrir_busca_geracao time)
if [[ ${FV_COM_C4:-0} == 1 ]]; then
  wrappers+=(companion_convidar_perfil companion_pegar_busca)
fi
wrap_flags=()
for sym in "${wrappers[@]}"; do wrap_flags+=("-Wl,--wrap=$sym"); done
"$CC" "${flags[@]}" -Wno-unused-function tests/fluxo09_c5_voz_render.c "$obj"/*.o \
  "${wrap_flags[@]}" "${libs[@]}" -ldl -pthread -lm -o "$FV_BUILD/render"
export LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy
if [[ ${SDL_VIDEODRIVER:-x11} == x11 ]]; then
  export SDL_VIDEODRIVER=x11
  xvfb-run -a -e /dev/stderr -s '-screen 0 1920x1080x24' "$FV_BUILD/render"
else
  "$FV_BUILD/render"
fi
