#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

seleciona_env() (
  export NUVIO_CTR="$1" NUVIO_TPK_GCC14="$2"
  uname() { printf '%s\n' "$3"; }
  ctr_check_system() { :; }
  ctr_image_exists() { return 1; }
  ctr_build() { printf 'BUILD:%s\n' "$*"; }
  source tools/tpk/sdk.sh
  tpk_sdk
  printf 'SUFFIX=%s|OBJDUMP=%s|READELF=%s|EXEC=%s\n' "$TPK_IMAGE_SUFFIX" "$TPK_OBJDUMP" "$TPK_READELF" "${TPK_EXEC[0]:-}"
)
out=$(seleciona_env docker 0 x86_64)
grep -qxF 'BUILD:--platform linux/arm/v5 -t nuvio-tpk-sdk -f tools/tpk/Dockerfile tools/tpk/' <<<"$out"
grep -qxF 'SUFFIX=|OBJDUMP=objdump|READELF=readelf|EXEC=' <<<"$out"

out=$(seleciona_env container 0 arm64)
grep -qxF 'BUILD:--platform linux/arm64 -t nuvio-tpk-sdk-arm64 -f tools/tpk/Dockerfile.arm64 tools/tpk/' <<<"$out"
grep -qxF 'SUFFIX=|OBJDUMP=objdump|READELF=readelf|EXEC=qemu-arm' <<<"$out"

out=$(seleciona_env docker 1 x86_64)
grep -qxF 'BUILD:--platform linux/amd64 -t nuvio-tpk-sdk-gcc14 -f tools/tpk/Dockerfile.gcc14 tools/tpk/' <<<"$out" || {
  echo 'GCC 14 opt-in nao selecionou a imagem amd64' >&2; exit 1;
}
grep -qxF 'SUFFIX=-gcc14|OBJDUMP=arm-webos-linux-gnueabi-objdump|READELF=arm-webos-linux-gnueabi-readelf|EXEC=qemu-arm-static' <<<"$out"

out=$(seleciona_env container 1 arm64)
grep -qxF 'BUILD:--platform linux/arm64 -t nuvio-tpk-sdk-gcc14-arm64 -f tools/tpk/Dockerfile.gcc14 tools/tpk/' <<<"$out"
grep -qxF 'SUFFIX=-gcc14|OBJDUMP=arm-webos-linux-gnueabi-objdump|READELF=arm-webos-linux-gnueabi-readelf|EXEC=qemu-arm-static' <<<"$out"

cat > "$T/readelf" <<'MOCK'
#!/bin/sh
if [ "$GLIBC_FIXTURE" = PRIVATE ]; then
  printf 'Version needs section\n  Name: GLIBC_PRIVATE\n'
else
  printf 'Version needs section\n  Name: GLIBC_%s\n' "$GLIBC_FIXTURE"
fi
MOCK
chmod +x "$T/readelf"
touch "$T/lib.so"
for version in 2.3.4 2.4 2.12 2.30 PRIVATE; do
  GLIBC_FIXTURE="$version" READELF="$T/readelf" tools/tpk/check-glibc.sh "$T/lib.so" >/dev/null
done
for version in 2.30.1 2.31 2.34 3.0 10.1; do
  if GLIBC_FIXTURE="$version" READELF="$T/readelf" tools/tpk/check-glibc.sh "$T/lib.so" >/dev/null 2>&1; then
    echo "aceitou GLIBC_$version" >&2
    exit 1
  fi
done

# Ensure host loop in tools/tpk.sh does not reference container-only /work or L40.
if awk '/^echo "\[2\/3\]/{flag=1} flag' tools/tpk.sh | grep -qE '(/work/tools/tpk/check-glibc\.sh|\$L40)'; then
  echo 'tools/tpk.sh usa /work ou $L40 fora do container' >&2; exit 1
fi
grep -q 'sh /work/tools/tpk/check-glibc.sh "\$L40"' tools/tpk.sh
grep -q 'prefix\${TPK_IMAGE_SUFFIX}' tools/tpk.sh
grep -q 'prefix-dts\${TPK_IMAGE_SUFFIX}' tools/tpk.sh

# Default buster container path (OBJDUMP/READELF unset) must work under sh -e.
env -u OBJDUMP -u READELF sh -ec '
  OBJDUMP="${OBJDUMP:-objdump}"
  READELF="${READELF:-readelf}"
  command -v "$OBJDUMP" >/dev/null
  command -v "$READELF" >/dev/null
'

# Dockerfile.gcc14 must not shadow host /usr/bin tools with ARM binaries in /usr/local/bin.
if grep -qE '/usr/local/bin/(gcc|g\+\+|ar|ranlib|objdump|readelf|strip)' tools/tpk/Dockerfile.gcc14; then
  echo 'Dockerfile.gcc14 sobrescreve ferramentas nativas em /usr/local/bin' >&2; exit 1
fi
grep -q 'NUVIO_TPK_HOST=arm-webos-linux-gnueabi' tools/tpk/Dockerfile.gcc14
grep -q 'NUVIO_TPK_CROSS_PREFIX=arm-webos-linux-gnueabi-' tools/tpk/Dockerfile.gcc14
grep -q 'CPPFLAGS="-I/opt/nuvio-zlib/include"' tools/tpk/Dockerfile.gcc14
grep -q 'FLAGS="\$CFLAGS \${CPPFLAGS:-}' tools/tpk.sh
echo 'PASS: selecao SDK GCC 14, isolamento de cache e limite GLIBC_2.30'
