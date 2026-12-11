#!/bin/bash
# Provas deterministicas 1920x1080 da Home (Fluxo 01 Lotes 2, 3, 4, 7 + Auditoria
# itens 11-14 e Fluxo 00 Lote 8 Home CW CvhTB), sem rede e sem cap.py capture.
#
#   bash tests/fluxo01_home_shot.sh [saida_dir]
#
# Quando chamado no host fora do container nuvio-build:2.1 (ex.: por run-gates.py),
# reexecuta automaticamente dentro de nuvio-build:2.1 sob xvfb-run 1920x1080x24.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO_ROOT"

HEAD_SHA="${NV_HEAD_SHA:-$(git rev-parse HEAD 2>/dev/null || echo unknown)}"
LOTES_ROOT="${NV_LOTES_ROOT:-/home/ubuntu/nuvio-pencil-lotes}"
DEFAULT_OUT="$LOTES_ROOT/swarm-provas/track2a-home/$HEAD_SHA"
SAIDA="${1:-$DEFAULT_OUT}"
shift || true

if [ -z "${NV_IN_DOCKER:-}" ] && [ ! -f /.dockerenv ] && command -v docker >/dev/null 2>&1; then
  mkdir -p "$SAIDA"
  SAIDA_ABS="$(cd "$SAIDA" && pwd)"
  MOUNTS=(-v "$REPO_ROOT:$REPO_ROOT")
  if [ -d "$LOTES_ROOT" ]; then
    MOUNTS+=(-v "$LOTES_ROOT:$LOTES_ROOT")
  fi
  case "$SAIDA_ABS" in
    "$REPO_ROOT"*|"$LOTES_ROOT"*) ;;
    *) MOUNTS+=(-v "$SAIDA_ABS:$SAIDA_ABS") ;;
  esac
  GIT_COMMON="$(git rev-parse --git-common-dir 2>/dev/null || true)"
  if [ -n "$GIT_COMMON" ] && [ -d "$GIT_COMMON" ]; then
    GIT_COMMON_ABS="$(cd "$GIT_COMMON" && pwd)"
    case "$GIT_COMMON_ABS" in
      "$REPO_ROOT"*) ;;
      *) MOUNTS+=(--mount "type=bind,src=$GIT_COMMON_ABS,dst=$GIT_COMMON_ABS,readonly") ;;
    esac
  fi
  # ATENCAO: o entrypoint do container NAO pode ser o xvfb-run — como PID 1 ele
  # trava no `wait` (o SIGUSR1 de pronto do Xvfb nunca destrava a shell, foi o
  # que encalhou o agente anterior). Bash primeiro, xvfb-run filho dentro, no
  # mesmo padrao de tests/fluxo01_ilha_shot.sh e tests/fluxo02_3a6.sh. E NADA de
  # montar /tmp: um bind por cima quebraria o /tmp/.X11-unix do Xvfb.
  exec docker run --rm \
    -u "$(id -u):$(id -g)" \
    -e NV_IN_DOCKER=1 \
    -e NV_HEAD_SHA="$HEAD_SHA" \
    -e NV_LOTES_ROOT="$LOTES_ROOT" \
    -e NV_F01_ARTE="${NV_F01_ARTE:-}" \
    -e NV_CFLAGS="${FAROL_SHOT_CFLAGS:-${NV_CFLAGS:-}}" \
    -e LIBGL_ALWAYS_SOFTWARE=1 \
    -e HOME=/tmp \
    "${MOUNTS[@]}" \
    -w "$REPO_ROOT" \
    nuvio-build:2.1 \
    bash "$REPO_ROOT/tests/fluxo01_home_shot.sh" "$SAIDA_ABS" "$@"
fi

if [ -z "${DISPLAY:-}" ] && [ "$(uname -s)" != "Darwin" ] && command -v xvfb-run >/dev/null 2>&1; then
  # Sem `exec`: no container esta bash e o PID 1, e o xvfb-run como PID 1
  # trava no `wait` (ver aviso acima). Como filho ele funciona sempre.
  xvfb-run -a -s "-screen 0 1920x1080x24" bash "$REPO_ROOT/tests/fluxo01_home_shot.sh" "$SAIDA" "$@"
  exit $?
fi

if [ -z "${NV_F01_ARTE:-}" ] && [ -d "$LOTES_ROOT/fluxo01-lote-1-foco-familia/assets" ]; then
  export NV_F01_ARTE="$LOTES_ROOT/fluxo01-lote-1-foco-familia/assets"
fi

mkdir -p "$SAIDA/app" "$SAIDA/lado"

# A imagem nuvio-build exporta SDL_VIDEODRIVER=dummy, que nao abre GL: a janela
# precisa do X do xvfb-run (mesma correcao de tests/farol_shot.sh).
if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi

build="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f01-home-build.XXXXXX")"
cleanup() { rm -rf "$build"; }
trap cleanup EXIT

bin="${NV_F01_HOME_BIN:-}"
if [ -z "$bin" ]; then
  sources=()
  for source in src/*.c src/dts/*.c; do
    [ "$source" = "src/main.c" ] && continue
    sources+=("$source")
  done
  sources+=(tests/fluxo01_home_shot.c)
  case "$(uname -s)" in
    Darwin)
      libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
      incs=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
      defs=(-DNV_SHOT_HOOKS)
      wraps=()
      ;;
    *)
      libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl)
      incs=($(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
      defs=(-DNV_LINUX_DESKTOP -DNV_SHOT_HOOKS)
      wraps=(-Wl,--wrap=trakt_ativo -Wl,--wrap=trakt_watchlist_tipo -Wl,--wrap=trakt_watchlist_tipo_autoria -Wl,--wrap=trakt_operacao_estado -Wl,--wrap=trakt_conta_assinatura -Wl,--wrap=farolsinal_recomendar -Wl,--wrap=recomenda_ativo)
      ;;
  esac
  jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
  if ! printf '%s\n' "${sources[@]}" | xargs -P "$jobs" -I{} sh -c \
      'o="$1/$(echo "$2" | tr / _).o"; shift 2; cc -c "$0" -o "$o" "$@"' {} "$build" {} \
      -Isrc "${incs[@]}" ${defs[@]+"${defs[@]}"} -O1 -g ${NV_CFLAGS:-} \
      -Wno-deprecated-declarations -Wno-macro-redefined \
      >"$build/build.log" 2>&1 ||
     ! cc "$build"/*.o -o "$build/shot" "${wraps[@]}" "${libs[@]}" >>"$build/build.log" 2>&1; then
    cat "$build/build.log" >&2
    exit 1
  fi
  bin="$build/shot"
fi

run_mode() {
  local modo="$1"
  shift || true
  local dados
  dados="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f01-shot.XXXXXX")"
  NUVIO_DADOS="$dados" "$bin" "$SAIDA/app" "$modo" "$@" >"$dados/out.log" 2>"$dados/err.log"
  echo "$?" > "$dados/rc"
  echo "$dados" > "${build}/mode-$modo.dir"
}

aguarda_mode() {
  local modo="$1"
  local dados
  dados="$(cat "${build}/mode-$modo.dir" 2>/dev/null || true)"
  [ -n "$dados" ] || return 1
  local rc
  rc="$(cat "$dados/rc" 2>/dev/null || echo 1)"
  if [ "$rc" != 0 ]; then
    echo "[f01-home] FALHA no modo $modo" >&2
    cat "$dados/out.log" "$dados/err.log" >&2
    rm -rf "$dados"
    return 1
  fi
  grep '^\[f01\]' "$dados/out.log" || true
  rm -rf "$dados"
}

# Os modos rodam em processos paralelos sobre o MESMO X do xvfb-run (um X aceita
# quantos clientes precisar). Cada modo tem NUVIO_DADOS proprio e nomes de
# captura disjuntos; em serie esta prova levava ~1 h em CPU software.
run_mode lote2 &
run_mode akq49 &
run_mode lote3 &
run_mode lote4 &
run_mode f00l8 &
run_mode back &
run_mode motion "$SAIDA/motion.log" &
wait
falha=0
for modo in lote2 akq49 lote3 lote4 f00l8 back motion; do
  aguarda_mode "$modo" || falha=1
done
[ "$falha" = 0 ] || exit 1

python3 - "$SAIDA" "$LOTES_ROOT" "$HEAD_SHA" <<'PY'
import json
import math
import os
import sys
from PIL import Image, ImageDraw

saida, lotes_root, head_sha = sys.argv[1], sys.argv[2], sys.argv[3]
app_dir = os.path.join(saida, "app")
lado_dir = os.path.join(saida, "lado")

maps = [
    ("fluxo01-lote-2-dinamica", os.path.join(lotes_root, "fluxo01-lote-2-dinamica")),
    ("fluxo01-lote-3-menu-rowstyle", os.path.join(lotes_root, "fluxo01-lote-3-menu-rowstyle")),
    ("fluxo01-lote-4-social", os.path.join(lotes_root, "fluxo01-lote-4-social")),
    ("fluxo00-lote-8-home-cw", os.path.join(lotes_root, "fluxo00-lote-8-home-cw")),
]

pares_lines = [
    f"# Pares Pencil x App — track2a-home @ {head_sha} — 1:1 specId -> state -> locale -> foco esperado",
    "# specId  state  locale  expectedFocus  captureSlot  ref  app  lado",
]
thumbs = []
total_specs = 0

for lote_nome, lote_dir in maps:
    cmap_path = os.path.join(lote_dir, "CAPTURE-MAP.json")
    with open(cmap_path, "r", encoding="utf-8") as f:
        cmap = json.load(f)
    for entry in cmap["entries"]:
        spec = entry["specId"]
        slot = entry.get("captureSlot", "teste")
        app_rel = os.path.join("app", entry["expectedAppFile"])
        app_path = os.path.join(saida, app_rel)
        ref_path = os.path.join(lote_dir, entry["refFile"])
        lado_rel = os.path.join("lado", f"{spec}.png")
        lado_path = os.path.join(saida, lado_rel)

        if not os.path.isfile(app_path):
            raise SystemExit(f"FALTA captura obrigatoria: {spec} -> {app_path}")
        with Image.open(app_path) as im_app:
            if im_app.size != (1920, 1080):
                raise SystemExit(f"Resolucao invalida em {app_path}: {im_app.size}")
            app_rgb = im_app.convert("RGB")

        if os.path.isfile(ref_path):
            with Image.open(ref_path) as im_ref:
                ref_rgb = im_ref.convert("RGB")
                if ref_rgb.size != (1920, 1080):
                    ref_rgb = ref_rgb.resize((1920, 1080), Image.Resampling.LANCZOS)
            lado = Image.new("RGB", (3840, 1080))
            lado.paste(ref_rgb, (0, 0))
            lado.paste(app_rgb, (1920, 0))
            lado.save(lado_path, optimize=False)
        else:
            app_rgb.save(lado_path, optimize=False)

        thumb = app_rgb.resize((320, 180), Image.Resampling.LANCZOS)
        thumbs.append((f"{spec} ({slot})", thumb))
        pares_lines.append(
            "%-8s -> %-58s -> locale=%s -> %s | slot=%s ref=%s app=%s lado=%s"
            % (spec, entry["state"], entry.get("locale", "en"), entry["expectedFocus"],
               slot, entry["refFile"], app_rel, lado_rel))
        total_specs += 1

extras = [
    ("BACK14", "auditoria-14-back-raiz", "teste", "after-home-back-raiz-aviso-saida.png"),
    ("SOC_SEM_ATIV", "fluxo01-lote-4-social", "teste", "after-social-vazio-sem-atividade-recente.png"),
    ("SOC_ROWSTYLE", "fluxo01-lote-4-social", "conta-sintetico", "after-social-row-style-ok-longo.png"),
    ("MOT_FOCO_NORM", "fluxo01-lote-7-motion", "teste", "after-motion-normal-foco-60ms.png"),
    ("MOT_FOCO_RED", "fluxo01-lote-7-motion", "teste", "after-motion-reduzido-foco-60ms.png"),
    ("MOT_ABC_3BRI", "fluxo01-lote-7-motion", "teste", "after-motion-abc-3-brilhos.png"),
    ("MOT_DIN_RED", "fluxo01-lote-7-motion", "teste", "after-motion-dinamica-reduzido-60ms.png"),
    ("MOT_DESCIDA", "fluxo01-lote-7-motion", "teste", "after-motion-descida-fileiras-meio.png"),
    ("MOT_MENU_RED", "fluxo01-lote-7-motion", "teste", "after-motion-menu-reduzido-60ms.png"),
]
for code, lote_nome, slot, fname in extras:
    app_rel = os.path.join("app", fname)
    app_path = os.path.join(saida, app_rel)
    if not os.path.isfile(app_path):
        raise SystemExit(f"FALTA captura extra: {code} -> {app_path}")
    with Image.open(app_path) as im_app:
        if im_app.size != (1920, 1080):
            raise SystemExit(f"Resolucao invalida em {app_path}: {im_app.size}")
        thumb = im_app.convert("RGB").resize((320, 180), Image.Resampling.LANCZOS)
    thumbs.append((code, thumb))
    pares_lines.append(
        "%-8s -> %-58s -> locale=en -> diagnostico | slot=%s ref=- app=%s lado=-"
        % (code, lote_nome, slot, app_rel))

with open(os.path.join(saida, "pares.txt"), "w", encoding="utf-8") as f:
    f.write("\n".join(pares_lines) + "\n")

cols = 6
rows = math.ceil(len(thumbs) / cols)
cell_w, cell_h = 336, 210
grade = Image.new("RGB", (cols * cell_w + 16, rows * cell_h + 16), (12, 13, 16))
draw = ImageDraw.Draw(grade)
for idx, (label, th) in enumerate(thumbs):
    gx = 8 + (idx % cols) * cell_w + 8
    gy = 8 + (idx // cols) * cell_h + 6
    grade.paste(th, (gx, gy))
    draw.text((gx + 4, gy + 183), label, fill=(235, 237, 242))
grade.save(os.path.join(saida, "grade.png"))
print(f"[f01-home] pares={total_specs} extras={len(extras)} grade={grade.size[0]}x{grade.size[1]}")
PY

(
  cd "$SAIDA"
  find app lado -maxdepth 1 -type f -name '*.png' | LC_ALL=C sort | xargs sha256sum
  sha256sum pares.txt motion.log grade.png
) > "$SAIDA/SHA256SUMS.txt"

echo "[f01-home] OK saida=$SAIDA"
