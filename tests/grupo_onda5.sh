#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

OUT_DIR="${OUT_DIR:-/tmp/grupo-onda5-build}"
mkdir -p "$OUT_DIR"

SAN_FLAGS=""
if [ "${SANITIZE:-0}" = "1" ]; then
  SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}"
fi

SDL_CFLAGS="$(sdl2-config --cflags)"
CFLAGS_BASE="-std=gnu99 -O1 -g -Wall -Wextra -Werror -Wno-unused-parameter -Isrc $SDL_CFLAGS $SAN_FLAGS"
JUNTOS_URL_VAL="https://nuvio.app"

echo "[1/5] Verificando compilacao estrita -Werror (grupo.c puro, grupo.c desktop, grupoui.c)..."
gcc $CFLAGS_BASE -DGRUPO_MOTOR_PURO -c src/grupo.c -o "$OUT_DIR/grupo_puro.o"
gcc $CFLAGS_BASE -DNV_LINUX_DESKTOP -D_GNU_SOURCE -DJUNTOS_URL="\"$JUNTOS_URL_VAL\"" -c src/grupo.c -o "$OUT_DIR/grupo_desk.o"
gcc $CFLAGS_BASE -DNV_LINUX_DESKTOP -D_GNU_SOURCE -c src/grupoui.c -o "$OUT_DIR/grupoui_desk.o"

echo "[2/5] Compilando e rodando suite pura (-DGRUPO_MOTOR_PURO)..."
gcc $CFLAGS_BASE -DGRUPO_MOTOR_PURO \
  tests/grupo_onda5.c src/grupo.c src/js.c src/jsw.c \
  -lm -o "$OUT_DIR/grupo_onda5_puro"
ASAN_OPTIONS="detect_leaks=${SANITIZE:-0}" "$OUT_DIR/grupo_onda5_puro"

echo "[3/5] Verificando troca de grupo e perfil com rede simulada..."
gcc $CFLAGS_BASE -DGRUPO_TESTE_SESSAO -DJUNTOS_URL='"https://grupo.invalid"' \
  tests/grupo_onda5.c src/js.c src/jsw.c \
  -lm -pthread -o "$OUT_DIR/grupo_onda5_sessao"
"$OUT_DIR/grupo_onda5_sessao"

if [ "$(uname -s)" = "Linux" ]; then
  echo "[4/5] Compilando e rodando suite UI + GLES2 (1920x1080)..."
  JOBS="$(nproc 2>/dev/null || echo 8)"
  export OUT_DIR SDL_CFLAGS SAN_FLAGS CFLAGS_BASE JUNTOS_URL_VAL
  compile_one() {
    set -e
    src="$1"
    base="${src//\//_}"
    obj="$OUT_DIR/${base%.c}.o"
    if [ "$src" = "src/grupo.c" ] || [ "$src" = "src/grupoui.c" ]; then
      gcc $CFLAGS_BASE -DNV_LINUX_DESKTOP -D_GNU_SOURCE -DJUNTOS_URL="\"$JUNTOS_URL_VAL\"" -c "$src" -o "$obj"
    else
      gcc -std=gnu99 -O1 -g -w -Isrc $SDL_CFLAGS -DNV_LINUX_DESKTOP -DJUNTOS_URL="\"$JUNTOS_URL_VAL\"" $SAN_FLAGS -c "$src" -o "$obj"
    fi
  }
  export -f compile_one

  printf '%s\n' src/*.c src/dts/*.c | grep -v '^src/main\.c$' | \
    xargs -P "$JOBS" -I{} bash -c 'compile_one "$1"' _ {}

  OBJS=$(printf '%s\n' src/*.c src/dts/*.c | grep -v '^src/main\.c$' | \
    sed 's/\//_/g; s/\.c$/.o/' | awk -v d="$OUT_DIR" '{print d "/" $0}')

  gcc $CFLAGS_BASE -DNV_LINUX_DESKTOP -D_GNU_SOURCE -DJUNTOS_URL="\"$JUNTOS_URL_VAL\"" -c tests/grupo_onda5.c -o "$OUT_DIR/test_ui.o"
  gcc $SAN_FLAGS "$OUT_DIR/test_ui.o" $OBJS \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lGLESv2 -lcurl -lcrypto -lssl -lz -lm -lpthread -ldl \
    -o "$OUT_DIR/grupo_onda5_ui"

  DISP_NUM=98
  for d in 98 97 96 95 94; do
    if [ ! -e "/tmp/.X11-unix/X$d" ] && [ ! -e "/tmp/.X${d}-lock" ]; then
      DISP_NUM="$d"
      break
    fi
  done
  XVFB_PID=""
  limpar_xvfb() {
    if [ -n "$XVFB_PID" ]; then
      kill "$XVFB_PID" 2>/dev/null || true
      wait "$XVFB_PID" 2>/dev/null || true
    fi
  }
  trap limpar_xvfb EXIT

  Xvfb ":$DISP_NUM" -screen 0 1920x1080x24 -ac +extension GLX +render -noreset >/tmp/xvfb_grupo.log 2>&1 &
  XVFB_PID="$!"
  for i in $(seq 1 30); do
    [ -S "/tmp/.X11-unix/X$DISP_NUM" ] && break
    sleep 0.1
  done

  DISPLAY=":$DISP_NUM" SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy \
    LIBGL_ALWAYS_SOFTWARE=1 ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" \
    "$OUT_DIR/grupo_onda5_ui"
  limpar_xvfb
  trap - EXIT
else
  echo "[4/5] Pulado fora do Linux ($(uname -s))."
fi

echo "[5/5] Conferindo ausencia de jargao tecnico na UI..."
python3 - <<'PY'
import re, sys
txt = open("src/grupoui.c", encoding="utf-8").read()
# Remove comments
txt = re.sub(r'/\*.*?\*/', '', txt, flags=re.S)
txt = re.sub(r'//[^\n]*', '', txt)
bad = re.compile(r'WebSocket|Durable|GR_MONTANDO|GR_VOTANDO|GR_MATCH|GR_DESEMPATE|fallback|Onda 5|JSON|ws://|wss://')
for m in re.finditer(r'"((?:\\.|[^"\\])*)"', txt):
    s = m.group(1)
    if bad.search(s):
        sys.stderr.write(f"ERRO string tecnica em src/grupoui.c: {s!r}\n")
        sys.exit(1)
print("OK zero jargao tecnico nas strings de src/grupoui.c")
PY

echo "OK tests/grupo_onda5.sh concluido (SANITIZE=${SANITIZE:-0})"
