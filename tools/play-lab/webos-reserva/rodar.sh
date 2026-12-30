#!/usr/bin/env bash
# Linux. One compiler at a time, no profile, no TV or network.
set -euo pipefail
umask 077
ulimit -c 0
cd "$(dirname "$0")/../../.."
lab=tools/play-lab/webos-reserva
if [[ "${1:-}" != --isolado ]]; then
  mode=${1:-plain}
  [[ "$mode" == plain || "$mode" == --sanitizers ]] || exit 2
  exec bwrap --die-with-parent --unshare-net --unshare-pid \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --dev /dev --proc /proc --tmpfs /tmp \
    --ro-bind "$PWD/src" /lab/src \
    --ro-bind "$PWD/tests/video_acb_lg.c" /lab/tests/video_acb_lg.c \
    --ro-bind "$PWD/tests/video_acb_lg.sh" /lab/tests/video_acb_lg.sh \
    --ro-bind "$PWD/tests/video_servicos_webos.h" /lab/tests/video_servicos_webos.h \
    --ro-bind "$PWD/$lab" "/lab/$lab" --chdir /lab --clearenv \
    --setenv PATH /usr/bin:/bin --setenv HOME /tmp --setenv TMPDIR /tmp \
    --setenv LC_ALL C --setenv MODE "$mode" -- /bin/bash "/lab/$lab/rodar.sh" --isolado
fi
[[ "$PWD" == /lab ]]
tmp=$(mktemp -d /tmp/webos-reserva.XXXXXXXX)
trap 'rm -r -- "$tmp"' EXIT
cp -R src tests "$tmp/"
cd "$tmp"
lab="/lab/$lab"
read -r -a sdl <<< "$(pkg-config --cflags --libs sdl2)"
flags=(-std=c11 -D_GNU_SOURCE -O1 -g -ffunction-sections -fdata-sections -Isrc)
units=(src/js.c src/linguas.c src/lsregistro.c src/audioinfo.c src/audioescolha.c
       src/webosver.c src/cacheboost.c src/farolanel.c src/farolerro.c src/fontesonda.c)
preprocess() {
  cc "${flags[@]}" -E -P tests/video_acb_lg.c "${sdl[@]}" -o "$1"
}
# Maintain the original fixture and compare the disabled translation unit exactly.
preprocess base.i
# Keep fixture output and unrelated compiler warnings off the test report.
# Show compiler messages on failure or if the patch adds new warnings.
build() {
  local log=$1
  shift
  if ! "$@" 2>"$log"; then cat "$log" >&2; exit 1; fi
}
build base.log bash tests/video_acb_lg.sh >/dev/null
patch --batch --forward --fuzz=0 -s -p1 <"$lab/reserva.patch"
preprocess off.i
cmp base.i off.i
# The app's full render pump imports unrelated services the ACB test doesn't
# link. Check its production callsite and exercise the hook itself below.
[[ $(grep -c '^  reservaBombear();$' src/video.c) == 1 ]]
sed -n '/^void video_bombear(void) {$/,/^}$/p' src/video.c |
  grep -x '  reservaBombear();' >/dev/null
echo "PASS pristine ACB fixture and identical preprocessor output with diagnostics off"

# In a disposable copy, wrap only the cache stubs and the mock mutex hook.
sed -e 's/^int moviebuffer_\(url\|url_inicio\|info\)(/int fixture_moviebuffer_\1(/' \
    -e '/^static int fake_lock(pthread_mutex_t \*mutex) {$/a\  labBeforeLock(mutex);' \
    tests/video_acb_lg.c >tests/reserva-harness.c
[[ $(grep -c '^int fixture_moviebuffer_' tests/reserva-harness.c) == 3 ]]
grep -q '^  labBeforeLock(mutex);' tests/reserva-harness.c
compile() {
  cc "${flags[@]}" -DNV_HTTP_BUFFER_DIAG -Itests "$1" "${units[@]}" \
    -Wl,--gc-sections -o "$2" "${sdl[@]}" -ldl -pthread -lm
}
build patched.log compile tests/video_acb_lg.c acb
warnings() {
  awk '/warning:/{sub(/^.*warning: /,"");print}' "$1" | sort
}
diff -u <(warnings base.log) <(warnings patched.log)
./acb >/dev/null
echo "PASS unmodified ACB fixture with diagnostics enabled"
if [[ "$MODE" == --sanitizers ]]; then
  flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  echo "ASan and UBSan enabled for the event test"
fi
build fixture.log compile "$lab/ensaio.c" reserva
comm -13 <(warnings base.log) <(warnings fixture.log) >&2
for run in 1 2 3; do
  ./reserva | python3 -B "$lab/conferir.py"
done
