#!/bin/bash
# Fluxo 06 (Onda 2): suíte headless autossuficiente de capturas 1920x1080
# (Xvfb + Mesa GLES2, sem conta/rede real, fixtures sintéticas determinísticas).
#
# Uso: bash tests/f06_shot_all.sh [dir-saida]
#   OBJCACHE=<dir>  (opcional) reutiliza objetos .o já compilados de src/*.c
set -euo pipefail
cd "$(dirname "$0")/.."

OUT="${1:-/tmp/f06-onda2-shots}"
mkdir -p "$OUT"
OUT_ABS="$(cd "$OUT" && pwd)"

work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f06-shot.XXXXXX")"
xvfb_pid=""
cleanup() {
  if [ -n "$xvfb_pid" ]; then kill "$xvfb_pid" 2>/dev/null || true; fi
  rm -rf "$work"
}
trap cleanup EXIT

cc="${CC:-clang}"
if ! command -v "$cc" >/dev/null 2>&1; then cc=cc; fi

objdir="${OBJCACHE:-$work/obj}"
mkdir -p "$objdir" "$work/dados"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c) continue;; esac
  sources+=("$source")
done

deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
read -r -a dep_cflags <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a dep_libs <<< "$(pkg-config --libs "${deps[@]}")"

flags=(
  -O1 -g -std=gnu11
  -Isrc -DNV_LINUX_DESKTOP
  -DNV_SUPABASE_URL='""' -DNV_SUPABASE_ANON_KEY='""' -DNV_TV_LOGIN_BASE='""'
  -DNV_TRAKT_CLIENT_ID='"chave-shot-f06"' -DNV_TRAKT_CLIENT_SECRET='""'
  -DNV_SIMKL_CLIENT_ID='""' -DNV_SIMKL_APP='""' -DNV_TMDB_API_KEY='""'
  -Wno-deprecated-declarations -Wno-macro-redefined
  "${dep_cflags[@]}"
)

jobs="$(nproc 2>/dev/null || echo 4)"

python3 - "$cc" "$objdir" "$work" "$jobs" "${flags[@]}" -- "${sources[@]}" -- tests/f06_shot_all.c <<'PY'
import concurrent.futures, os, subprocess, sys
cc, objdir, work, jobs = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
rest = sys.argv[5:]
sep1 = rest.index("--")
cflags = rest[:sep1]
rest2 = rest[sep1 + 1:]
sep2 = rest2.index("--")
srcs, test_srcs = rest2[:sep2], rest2[sep2 + 1:]

def build(item):
    src, outdir, force = item
    obj = f"{outdir}/{src.replace('/', '__').replace('.', '_')}.o"
    if not force and os.path.exists(obj) and os.path.getmtime(obj) >= os.path.getmtime(src):
        return 0, src, ""
    r = subprocess.run([cc, *cflags, "-c", src, "-o", obj], capture_output=True, text=True)
    return r.returncode, src, r.stderr

items = [(s, objdir, False) for s in srcs] + [(s, work, True) for s in test_srcs]
with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
    for rc, src, err in ex.map(build, items):
        if rc != 0:
            print(f"FAIL {src}:\n{err}", file=sys.stderr)
            sys.exit(rc)
PY

wraps=(
  -Wl,--wrap=trakt_ativo
  -Wl,--wrap=trakt_recusada
  -Wl,--wrap=extras_mdblist_tem_chave
  -Wl,--wrap=ajustes_animacoes_reduzidas
  -Wl,--wrap=desc_watchlist_estado
  -Wl,--wrap=desc_repetir_silencioso
  -Wl,--wrap=desc_vertudo_n
  -Wl,--wrap=desc_vertudo_n_bruto
  -Wl,--wrap=desc_vertudo_item
  -Wl,--wrap=desc_vertudo_carregando
  -Wl,--wrap=desc_vertudo_fim
  -Wl,--wrap=desc_vertudo_erro
  -Wl,--wrap=desc_vertudo_revisao
  -Wl,--wrap=desc_vertudo_filtro_desde
  -Wl,--wrap=desc_vertudo_fonte_desde
  -Wl,--wrap=desc_vertudo_mais
  -Wl,--wrap=recomenda_ativo
  -Wl,--wrap=recomenda_aparecer
  -Wl,--wrap=recomenda_alcance
  -Wl,--wrap=recomenda_pedir_agora
  -Wl,--wrap=recomenda_feed_pedir
  -Wl,--wrap=recomenda_contatos
  -Wl,--wrap=recomenda_n_itens
  -Wl,--wrap=recomenda_item
  -Wl,--wrap=recomenda_n_pedidos
  -Wl,--wrap=recomenda_pedido
  -Wl,--wrap=recomenda_n_sugestoes
  -Wl,--wrap=recomenda_sugestao
  -Wl,--wrap=agenda_montar
  -Wl,--wrap=agenda_atualizar_seguidas
  -Wl,--wrap=agenda_n
  -Wl,--wrap=agenda_lista
  -Wl,--wrap=agenda_versao
  -Wl,--wrap=lst_pedir
  -Wl,--wrap=lst_abrir
  -Wl,--wrap=lst_buscar
  -Wl,--wrap=lst_itens_carregando
  -Wl,--wrap=desc_genero_opcoes
  -Wl,--wrap=avisos_marcar_lidos
)

objs=()
for src in "${sources[@]}"; do
  objs+=("$objdir/${src//\//__}")
done
objs=("${objs[@]//./_}")
objs=("${objs[@]/%/.o}")
objs+=("$work/tests__f06_shot_all_c.o")

"$cc" -O1 -g "${objs[@]}" "${wraps[@]}" "${dep_libs[@]}" -ldl -pthread -lm -o "$work/f06_shot_all"

if [ -z "${DISPLAY:-}" ]; then
  disp=98
  while [ -S "/tmp/.X11-unix/X$disp" ]; do disp=$((disp + 1)); done
  Xvfb ":$disp" -screen 0 1920x1080x24 -ac +extension GLX +render -noreset >"$work/xvfb.log" 2>&1 &
  xvfb_pid=$!
  for _ in $(seq 50); do [ -S "/tmp/.X11-unix/X$disp" ] && break; sleep 0.1; done
  export DISPLAY=":$disp"
fi

export LIBGL_ALWAYS_SOFTWARE=1
export SDL_VIDEODRIVER=x11
export SDL_AUDIODRIVER=dummy
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/tmp}"

NUVIO_DADOS="$work/dados" "$work/f06_shot_all" "$OUT_ABS"

(
  cd "$OUT_ABS"
  LC_ALL=C sha256sum *.png > SHA256SUMS.txt
  sha256sum -c SHA256SUMS.txt >/dev/null
)

echo "f06_shot_all.sh: $(ls -1 "$OUT_ABS"/*.png | wc -l) PNGs gerados e SHA256SUMS.txt verificado em $OUT_ABS"
