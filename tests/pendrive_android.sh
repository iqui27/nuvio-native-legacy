#!/bin/bash
# O30 Android: o lado C (permissao, raiz, pasta Android, file://, retirada), com o
# Java de mentira, e o que o manifesto nao pode pedir.
#   bash tests/pendrive_android.sh
set -eu
cd "$(dirname "$0")/.."
if pkg-config --exists sdl2 2>/dev/null; then
  work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-pa-t.XXXXXX")
  trap 'rm -rf "$work" /tmp/nuvio-pa.??????' EXIT
  ${CC:-cc} -DNV_ANDROID -O1 -g -Isrc -Wall -Werror=implicit-function-declaration $(pkg-config --cflags sdl2) \
    tests/pendrive_android.c src/usbvideos.c src/usbmedia.c -o "$work/test" $(pkg-config --libs sdl2) -lpthread
  "$work/test"
else
  echo "pendrive_android: sem SDL2 neste host; parte em C pulada"
fi
m=android/app/src/main/AndroidManifest.xml
if [ -f "$m" ]; then
  if grep -E 'uses-permission.*(MANAGE_EXTERNAL|WRITE_EXTERNAL|READ_MEDIA_(AUDIO|IMAGES))' "$m"; then echo "FAIL: permissao alem de ler video"; exit 1; fi
  for p in READ_EXTERNAL_STORAGE READ_MEDIA_VIDEO READ_MEDIA_VISUAL_USER_SELECTED; do
    grep -q "android.permission.$p\"" "$m" || { echo "FAIL: falta $p"; exit 1; }
  done
  echo "PASS: manifesto pede so leitura de video"
fi
