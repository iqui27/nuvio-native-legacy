#!/usr/bin/env bash
# Sem argumentos: guarda estrutural e matemática. Em macOS, gl/metal via ANGLE.
# Em Linux, EGL_PLATFORM=surfaceless bash tests/gfx_curvas.sh egl.
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-}" in
  "") exec python3 -I -B tests/gfx_curvas.py ;;
  gl|metal|egl) via=$1 ;;
  *) echo "uso: bash tests/gfx_curvas.sh [gl|metal|egl]" >&2; exit 2 ;;
esac
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-curvas.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 -I -B tests/gfx_curvas.py --incluir "$work/gfx_curvas.inc"
flags=(-std=c11 -O1 -Wall -Wextra -Werror -Isrc -I"$work")
libs=(-lEGL -lGLESv2 -lm)
if [[ $(uname -s) = Darwin ]]; then
  android="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Library/Android/sdk}}"
  angle="${NV_ANGLE_DIR:-$android/emulator/lib64/gles_angle}"
  includes=("$android"/ndk/*/toolchains/llvm/prebuilt/*/sysroot/usr/include)
  ndk="${NV_NDK_INCLUDE:-${includes[${#includes[@]}-1]}}"
  if [[ ! -f "$angle/libGLESv2.dylib" || ! -f "$angle/libEGL.dylib" || ! -d "$ndk" ]]; then
    echo "ANGLE/NDK ausente. Confira NV_ANGLE_DIR e NV_NDK_INCLUDE." >&2
    exit 2
  fi
  for d in EGL GLES2 KHR; do ln -s "$ndk/$d" "$work/$d"; done
  flags+=(-DNV_GLES_NO_MAC -Wno-macro-redefined -L"$angle" -Wl,-rpath,"$angle" -Wl,-headerpad_max_install_names)
fi
"${CC:-cc}" "${flags[@]}" tests/gfx_curvas.c "${libs[@]}" -o "$work/curvas"
if [[ $(uname -s) = Darwin ]]; then
  for lib in libEGL libGLESv2; do
    if otool -L "$work/curvas" | grep -F "./$lib.dylib " >/dev/null; then
      install_name_tool -change "./$lib.dylib" "$angle/$lib.dylib" "$work/curvas"
    fi
  done
  codesign -f -s - "$work/curvas"
fi
"$work/curvas" "$via"
