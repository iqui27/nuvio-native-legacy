#!/bin/bash
# Exercita os dois caminhos de cache do build Samsung com um SDK local mínimo.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tpk-volume.XXXXXX")
trap 'rm -rf "$work"' EXIT
CACHE="$work/cache"
TPK_IMAGE=fixture
TPK_PLATFORM=linux/arm/v7
NUVIO_CTR=docker
NUVIO_TPK_CACHE_VOLUME=1
mkdir -p "$CACHE/src/ffmpeg-test" "$CACHE/prefix/lib"
touch "$CACHE/src/ffmpeg-test/configure" "$CACHE/prefix/lib/antigo.a"
# Datas antigas: a cópia para o volume tem de preservá-las (cp -a).
touch -t 202001010000 "$CACHE/src/ffmpeg-test/configure" "$CACHE/prefix/lib/antigo.a"
cat > "$CACHE/deps.sh" <<'DEPS'
set -eu
test -e "$NUVIO_TPK_PREFIX/lib/antigo.a"
test -z "$(find "$NUVIO_TPK_PREFIX/lib/antigo.a" "$NUVIO_TPK_PREFIX/../src/ffmpeg-test/configure" -newermt 2021-01-01)"
echo ok > "$NUVIO_TPK_PREFIX/lib/novo.a"
echo novo > "$NUVIO_TPK_PREFIX/lib/.libass-nv"
DEPS
cat > "$CACHE/build-dts-ffmpeg.sh" <<'DTS'
set -eu
test -e "$NUVIO_DTS_SRC/configure"
test -z "$(find "$NUVIO_DTS_SRC/configure" -newermt 2021-01-01)"
mkdir -p "$NUVIO_DTS_ROOT/lib"
echo audio > "$NUVIO_DTS_ROOT/lib/libavcodec.a"
echo dts > "$NUVIO_DTS_ROOT/.carimbo"
DTS

# Executa o shell real do contêiner com os dois pontos de montagem em diretórios temporários.
ctr_run() (
  [ "$1 $2 $3" = "--rm --platform $TPK_PLATFORM" ]
  shift 3
  [ "$1 $2 $3 $4" = "-v $CACHE:/cache -v /w" ]
  shift 4
  vol=$(mktemp -d "$work/vol.XXXXXX")
  while [ "$1" = -e ]; do export "${2//\/w\//$vol/}"; shift 2; done
  [ "$1 $2 $3" = "$TPK_IMAGE sh -ec" ]
  local script="${4//\/cache\//$CACHE/}"
  script="${script//\/w\//$vol/}"
  sh -ec "$script" "$5" "$6" "${7//\/w\//$vol/}"
)
sed -n '/^tpk_compilar_deps() {$/,/^}$/p' tools/tpk.sh > "$work/func.sh"
source "$work/func.sh"
tpk_compilar_deps prefix 'sh /w/deps.sh' -e NUVIO_TPK_PREFIX=/w/prefix
test "$(cat "$CACHE/prefix/lib/.libass-nv")" = novo
test "$(cat "$CACHE/prefix/lib/novo.a")" = ok
tpk_compilar_deps prefix-dts 'sh /w/build-dts-ffmpeg.sh' \
  -e NUVIO_DTS_SRC=/w/src/ffmpeg-test -e NUVIO_DTS_ROOT=/w/prefix-dts
test "$(cat "$CACHE/prefix-dts/.carimbo")" = dts
test "$(cat "$CACHE/prefix-dts/lib/libavcodec.a")" = audio
if tpk_compilar_deps prefix 'exit 1'; then exit 1; fi
test "$(cat "$CACHE/prefix/lib/.libass-nv")" = novo
echo 'PASS: cache TPK isolado, SDL e FFmpeg, falha sem publicar prefixo parcial'
