#!/usr/bin/env bash
# Capturas IBM do caminho de produção, em árvore temporária e sem rede.
# Uso: bash tests/fluxo09_c5_overlay.sh [antes|depois|ambos] [raiz privada do lote]
set -euo pipefail
umask 077
repo=$(cd -- "$(dirname -- "$0")/.." && pwd)
raiz=$(realpath "${2:-/home/ubuntu/nuvio-capturas-privado/f09-lote-c5}")
saida="$raiz/overlay"
base=cb5a6136
fonte=tests/fluxo09_c5_overlay.c
mkdir -p "$saida"
modo=${1:-ambos}
case "$modo" in antes|depois|ambos) ;; *) exit 2 ;; esac

executar() (
  alvo=$1
  temporario=$(mktemp -d /tmp/nuvio-f09-c5-overlay.XXXXXXXX)
  trap 'rm -rf -- "$temporario"' EXIT
  arvore="$temporario/work"
  insumos="$temporario/inputs"
  prova="$temporario/out"
  mkdir -p "$arvore" "$insumos" "$prova"
  git -C "$repo" archive "$base" src deploy/app tests/{farol_shot.sh,fluxo00_shot_common.h,sense_acao.c,sense_acao.sh} |
    tar -x -C "$arvore"
  for f in src/senseacao.c src/senseui.c src/senseui.h; do
    git -C "$repo" show "$base:$f" > "$arvore/$f"
  done
  cp "$repo/$fonte" "$arvore/$fonte"
  cp "$raiz/refs/assets/"{BPG9N-limpo.png,arrival-hero.jpg,arrival-poster.jpg,andor-poster.jpg,blade-runner-2049-poster.jpg,dune-part-two-poster.jpg,interstellar-poster.jpg,nope-poster.jpg} "$insumos/"
  if [[ -s $raiz/refs/assets/arrival-catalogo-pt.jpg ]]; then
    cp "$raiz/refs/assets/arrival-catalogo-pt.jpg" "$insumos/"
  else
    # Arte de catálogo em PT simulada com o pôster oficial e um título localizado.
    python3 - "$insumos" <<'PY'
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont
p = Path(sys.argv[1]); im = Image.open(p / 'arrival-poster.jpg').convert('RGB')
d = ImageDraw.Draw(im)
y = int(im.height * 0.88)
d.rectangle((0, y, im.width, im.height), fill='#071018')
f = ImageFont.truetype('DejaVuSans-Bold.ttf', max(12, im.width // 10))
d.text((im.width / 2, (y + im.height) / 2), 'A CHEGADA', font=f, anchor='mm', fill='white')
im.save(p / 'arrival-catalogo-pt.jpg', quality=95)
PY
  fi
  defs=-DNV_SHOT_HOOKS
  if [[ $alvo == depois ]]; then
    cp "$repo"/src/{senseui.c,senseui.h,senseacao.c,senseoverlay*.h,sensepalco.h} "$arvore/src/"
    defs+=' -DF09_OVERLAY_DEPOIS'
    cp "$saida/i18n.json" "$insumos/i18n.json"
    python3 "$repo/tests/fluxo09_c5_overlay_check.py" i18n "$arvore/src" "$insumos/i18n.json"
  fi
  git -C "$repo" rev-parse "$base" > "$prova/revisao.txt"
  (cd "$arvore" && sha256sum src/senseui.c src/senseacao.c "$fonte" tests/fluxo00_shot_common.h) >> "$prova/revisao.txt"
  (cd "$insumos" && sha256sum ./*.png ./*.jpg) >> "$prova/revisao.txt"
  docker run --rm --network none --user "$(id -u):$(id -g)" \
    --tmpfs /tmp:rw,exec,mode=1777 \
    -e CCACHE_DISABLE=1 -e LIBGL_ALWAYS_SOFTWARE=1 -e SDL_VIDEODRIVER=x11 \
    -e SDL_AUDIODRIVER=dummy -e LC_ALL=C.UTF-8 -e TMPDIR=/tmp \
    -e FAROL_SHOT_FONTE="$fonte" -e FAROL_SHOT_DEFS="$defs" \
    -e FAROL_SHOT_JOBS="${FAROL_SHOT_JOBS:-5}" -e F09_OVERLAY_MODO="$alvo" \
    -v "$arvore:/work:ro" -v "$insumos:/inputs:ro" -v "$prova:/out" -w /work \
    nuvio-build:2.1 bash -ec '
      mkdir /tmp/clang-shim
      ln -s /usr/bin/clang /tmp/clang-shim/cc
      export PATH="/tmp/clang-shim:/usr/bin:/bin" CC=cc
      export HOME=/tmp XDG_CACHE_HOME=/tmp/mesa-cache
      cc --version
      [[ $(cc --version) == *"clang version 18.1.3"* ]]
      [[ $(readlink "$(command -v cc)") == /usr/bin/clang && $(stat -fc %T /tmp) == tmpfs ]]
      if [[ $F09_OVERLAY_MODO == depois ]]; then bash tests/sense_acao.sh; fi
      bash tests/farol_shot.sh /out
    ' > "$prova/build.log" 2>&1 || {
      rg -n 'error:|fatal:|Killed|Assertion|Aborted|^cc:|^/usr/bin/ld:' "$prova/build.log" >&2 || true
      tail -35 "$prova/build.log" >&2
      exit 1
    }
  python3 "$repo/tests/fluxo09_c5_overlay_check.py" criadas "$alvo" "$prova"
  mkdir -p "$saida/$alvo"
  cp "$prova"/* "$saida/$alvo/"
)

if [[ $modo != depois ]]; then executar antes; fi
if [[ $modo != antes ]]; then executar depois; fi
if [[ -f $saida/antes/estados.tsv && -f $saida/depois/estados.tsv ]]; then
  python3 "$repo/tests/fluxo09_c5_overlay_check.py" comparar "$raiz"
fi
