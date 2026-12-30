#!/usr/bin/env bash
# Compile relocatable objects only. The SDK must already be on the Linux host.
set -euo pipefail
umask 077
[[ $(uname) == Linux ]] || { echo "Linux host required" >&2; exit 2; }
cd "$(dirname "$0")/../../.."
lab=tools/play-lab/webos-reserva
sdk=$(docker image inspect nuvio-webos-sdk:latest --format '{{.Id}}')
echo "SDK $sdk"
tmp=$(mktemp -d /tmp/webos-reserva-arm.XXXXXXXX)
trap 'rm -r -- "$tmp"' EXIT
mkdir "$tmp/src"
cp src/video.c "$tmp/src/"
patch -d "$tmp" --batch --forward --fuzz=0 -s -p1 <"$lab/reserva.patch"
sha256sum src/streams.c src/streams.h src/fontepref.c src/video.c "$lab/reserva.patch"
pin=()
if [[ -n "${NV_LAB_CPU:-}" ]]; then pin=(--cpuset-cpus="$NV_LAB_CPU"); fi
docker run --pull=never --rm -i --network none --read-only --cap-drop=ALL \
  --security-opt no-new-privileges --pids-limit 60 "${pin[@]}" \
  --user "$(id -u):$(id -g)" --tmpfs /tmp:rw,noexec,nosuid,nodev,mode=1777,size=300m \
  --workdir /work --mount "type=bind,source=$PWD/src,target=/work/src,readonly" \
  --mount "type=bind,source=$tmp/src/video.c,target=/lab/video.c,readonly" \
  --entrypoint /usr/bin/nice "$sdk" -n 17 /bin/bash -s <<'ARM'
set -euo pipefail
export LC_ALL=C
SR=$NUVIO_SYSROOT
tool=arm-webos-linux-gnueabi
flags=(-O2 -DNV_WEBOS -DNV_RUST_MKVCORE -DNV_ASS_LIBASS -I/opt/nuvio-ass/include
       -DNV_DTS_FFMPEG -DNV_DTS_WEBOS_RECOVERY -I/opt/nuvio-dts/include
       -DNV_DV7_CONVERSION -DNV_MP4_BD_TEST -I"$SR/usr/include" -I"$SR/usr/include/SDL2")
"$tool-gcc" --version | head -1
echo | "$tool-gcc" -dM -E - > /tmp/abi
grep -x '#define __ARM_ARCH 7' /tmp/abi
grep -x '#define __ARM_PCS 1' /tmp/abi
grep -x '#define __ARM_EABI__ 1' /tmp/abi
inspect() {
  "$tool-readelf" -hA "$1" > /tmp/attrs
  grep -E 'Class: +ELF32$' /tmp/attrs
  grep -E 'Machine: +ARM$' /tmp/attrs
  grep 'Version5 EABI' /tmp/attrs
  grep 'Tag_CPU_arch: v7$' /tmp/attrs
  if grep -q 'Tag_ABI_VFP_args: VFP registers' /tmp/attrs; then exit 1; fi
  sha256sum "$1"
}
for name in streams fontepref; do
  "$tool-gcc" -c "src/$name.c" -MD -MF "/tmp/$name.d" -o "/tmp/$name.o" "${flags[@]}"
  grep -q 'src/streams\.h' "/tmp/$name.d"
  inspect "/tmp/$name.o"
done
"$tool-ld" -r /tmp/streams.o /tmp/fontepref.o -o /tmp/pair.o
inspect /tmp/pair.o
echo "PASS production streams and fontepref, partial link"

# Preserve the same input filename and include search paths for both objects.
cd /tmp
mkdir src
cp /work/src/video.c src/
"$tool-gcc" -c src/video.c -o base.o "${flags[@]}" -I/work/src
cp /lab/video.c src/
"$tool-gcc" -c src/video.c -o off.o "${flags[@]}" -I/work/src
cmp base.o off.o
inspect base.o
echo "PASS byte-identical ARM video object with flag off"
"$tool-gcc" -c src/video.c -o diag.o "${flags[@]}" -I/work/src -DNV_HTTP_BUFFER_DIAG
inspect diag.o
grep -aqF '[webos-reserva]' diag.o
if grep -aqF '[webos-reserva]' base.o; then exit 1; fi
echo "PASS ARM video with opt-in diagnostics"
ARM
