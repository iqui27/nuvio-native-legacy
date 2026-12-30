#!/usr/bin/env bash
# Linux lab only. No playback device, account, profile data or external network.
set -euo pipefail
umask 077
ulimit -c 0
lab=tools/play-lab/webos-preparo
cd "$(dirname "$0")/../../.."
if [[ "${1:-}" != --isolado ]]; then
  exec bwrap --die-with-parent --unshare-net --unshare-pid \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --dev /dev --proc /proc --tmpfs /tmp --file 3 /etc/hosts \
    --ro-bind "$PWD/src" /lab/src --ro-bind "$PWD/$lab" "/lab/$lab" \
    --chdir /lab --clearenv --setenv HOME /tmp --setenv TMPDIR /tmp \
    --setenv PATH /usr/bin:/bin --setenv LC_ALL C --setenv NO_PROXY '*' \
    -- /bin/bash "/lab/$lab/rodar.sh" --isolado "${1:-1}" 3<<<'127.0.0.1 localhost'
fi
[[ "$PWD" == /lab && "$2" =~ ^[1-9][0-9]*$ ]]
tmp=$(mktemp -d /tmp/webos-preparo.XXXXXXXX)
trap 'rm -r -- "$tmp"' EXIT
cc -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-misleading-indentation -Isrc \
  -DNV_DTS_FFMPEG -DNV_DTS_WEBOS_RECOVERY src/moviebuffer.c src/fonteantecipa.c \
  src/dts/dts_engine.c src/rede.c src/redeurl.c "$lab/ensaio.c" \
  -Wl,--wrap=rede_baixar_trecho64_final -Wl,--start-group -lavformat -lavcodec \
  -lswresample -lavutil -Wl,--end-group -lz -lm -lpthread -ldl -o "$tmp/ensaio"
python3 -B "$lab/servidor.py" "$tmp/ensaio" "$2"
