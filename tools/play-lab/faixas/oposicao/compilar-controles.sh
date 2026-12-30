#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0
for v in base nova; do
  for a in desktop webos tpk; do
    case "$a" in
      desktop) def=-DNV_LINUX_DESKTOP ;;
      tpk) def=-DNV_TPK ;;
      webos) def=-DNV_WEBOS ;;
    esac
    nice -n 19 cc -O1 -std=gnu11 -fdata-sections -ffunction-sections -pthread "$def" \
       -I"$v" -I"$v/src" -I"$v/tests" $(pkg-config --cflags sdl2) legmem_oposicao.c \
       -Wl,--gc-sections -lm -o "$v/$a"
    if nm -u "$v/$a" | grep -E ' (socket|connect|getaddrinfo|curl_|sendto)'; then
      echo "Importação de rede inesperada." >&2;exit 1
    fi
    "$v/$a" uf fu 0 eng 1 normal |grep '^OP'
  done
done
