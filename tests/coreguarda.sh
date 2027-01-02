#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

if [ "$(uname -s)" != Linux ]; then
  echo "coreguarda: pulado — a poda de cores so existe no build Linux/webOS"
  exit 0
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/app"
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -DNV_WEBOS \
  -Isrc tests/coreguarda.c src/coreguarda.c -o "$work/test"
"$work/test" "$work/app" > "$work/out"
grep -E '^\[coreguard\] core files disabled \(RLIMIT_CORE was soft=[^ ]+ hard=[^ ]+\); removed 1 old crash dump file\(s\), 0\.0 MB$' "$work/out"
grep -Fx '[coreguard] test: data written before _exit' "$work/out"

# Full storage, end to end: with the disk filled by dumps, the early cleanup
# lets dados_iniciar keep the preferred data folder. Needs a size-limited
# filesystem (tmpfs through sudo); skipped where that cannot be mounted.
if ! sudo -n true 2>/dev/null || ! command -v mount >/dev/null; then
  echo "coreguarda: full-storage check skipped (no sudo to mount a tmpfs)"
  exit 0
fi
tv="$work/tv"
mkdir "$tv" "$work/home"
if ! sudo -n mount -t tmpfs -o "size=2m,uid=$(id -u),gid=$(id -g),mode=755" tmpfs "$tv" 2>/dev/null; then
  echo "coreguarda: full-storage check skipped (this environment cannot mount a tmpfs)"
  exit 0
fi
trap 'sudo -n umount "$tv" 2>/dev/null || true; rm -rf "$work"' EXIT
mkdir "$tv/app" "$tv/dados"
cc -std=gnu11 -Wall -DNV_WEBOS -Isrc tests/coreguarda_cheio.c src/coreguarda.c src/dados.c \
  -lpthread -o "$work/cheio"
# ELF core headers (ET_CORE at byte 16) padded with zeros until the disk is full
n=0
while printf '\177ELF\001\001\001\000\000\000\000\000\000\000\000\000\004\000' > "$tv/app/core.$((7000 + n))" 2>/dev/null &&
      head -c 262144 /dev/zero >> "$tv/app/core.$((7000 + n))" 2>/dev/null; do n=$((n + 1)); done
while head -c 4096 /dev/zero >> "$tv/app/enchimento" 2>/dev/null; do :; done   # the rest: not a dump
(cd "$tv/app" && HOME="$work/home" NUVIO_DADOS="$tv/dados" "$work/cheio" sem) > "$work/out-sem"
grep -Fx '[coreguard] full storage, no early cleanup: preferred data folder refused' "$work/out-sem"
(cd "$tv/app" && HOME="$work/home" NUVIO_DADOS="$tv/dados" "$work/cheio" cedo) > "$work/out-cedo"
grep -Fx '[coreguard] full storage: preferred data folder kept' "$work/out-cedo"
