#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

seleciona() (
  export NUVIO_CTR="$1" NUVIO_TPK_GCC14="$2"
  uname() { printf '%s\n' "$3"; }
  ctr_check_system() { :; }
  ctr_image_exists() { return 1; }
  ctr_build() { printf '%s\n' "$*"; }
  source tools/tpk/sdk.sh
  tpk_sdk
)
[ "$(seleciona docker 0 x86_64)" = '--platform linux/arm/v5 -t nuvio-tpk-sdk -f tools/tpk/Dockerfile tools/tpk/' ]
[ "$(seleciona container 0 arm64)" = '--platform linux/arm64 -t nuvio-tpk-sdk-arm64 -f tools/tpk/Dockerfile.arm64 tools/tpk/' ]
[ "$(seleciona docker 1 x86_64)" = '--platform linux/amd64 -t nuvio-tpk-sdk-gcc14 -f tools/tpk/Dockerfile.gcc14 tools/tpk/' ] || {
  echo 'GCC 14 opt-in nao selecionou a imagem amd64' >&2; exit 1;
}
[ "$(seleciona container 1 arm64)" = '--platform linux/arm64 -t nuvio-tpk-sdk-gcc14-arm64 -f tools/tpk/Dockerfile.gcc14 tools/tpk/' ]

cat > "$T/readelf" <<'MOCK'
#!/bin/sh
printf 'Version needs section\n  Name: GLIBC_%s\n' "$GLIBC_FIXTURE"
MOCK
chmod +x "$T/readelf"
touch "$T/lib.so"
for version in 2.12 2.30; do
  GLIBC_FIXTURE="$version" READELF="$T/readelf" tools/tpk/check-glibc.sh "$T/lib.so" >/dev/null
done
for version in 2.31 2.34; do
  if GLIBC_FIXTURE="$version" READELF="$T/readelf" tools/tpk/check-glibc.sh "$T/lib.so" >/dev/null 2>&1; then
    echo "aceitou GLIBC_$version" >&2
    exit 1
  fi
done
echo 'PASS: selecao SDK GCC 14 e limite GLIBC_2.30'
