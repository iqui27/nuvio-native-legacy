#!/bin/bash
# libnuviotail.so: o Tailscale (libtailscale, BSD-3) num arquivo que o app so abre quando a
# pessoa conecta (src/tailnet.c).
#   bash tools/tailnet/build.sh lg        docker + nuvio-webos-sdk  -> arm/
#   bash tools/tailnet/build.sh android   go + NDK                  -> arm64-v8a/ e armeabi-v7a/
#   bash tools/tailnet/build.sh linux     docker, para tools/tailnet/prova.sh
# Sai em ${NUVIO_TAILNET:-~/.cache/nuvio-tailnet}; arm.sh e android.sh levam de la.
set -euo pipefail
AQUI="$(cd "$(dirname "$0")" && pwd)"
S="${NUVIO_TAILNET:-$HOME/.cache/nuvio-tailnet}"; F="$S/fonte"
COMMIT=6e39932dde8ba75d13a79281cb0792d78e74e79f
mkdir -p "$S"
if [ "$(git -C "$F" rev-parse HEAD 2>/dev/null || true)" != "$COMMIT" ]; then
  rm -rf "$F"; mkdir "$F"; git -C "$F" init -q
  git -C "$F" fetch -q --depth 1 https://github.com/tailscale/libtailscale "$COMMIT"; git -C "$F" checkout -q FETCH_HEAD
fi
cp "$AQUI"/*.go "$F/"; cp "$F/LICENSE" "$S/LICENSE"
FLAGS="-buildvcs=false -trimpath -buildmode=c-shared"
case "${1:-}" in
  linux) mkdir -p "$S/linux"
    docker run --rm -v "$S:/s" -v "$S/gomod:/go/pkg/mod" -w /s/fonte "${GO_IMAGEM:-golang:1.27}" sh -c "go build $FLAGS -ldflags='-s -w' -o /s/linux/libnuviotail.so ." ;;
  lg) mkdir -p "$S/arm"
    if [ ! -x "$S/go/bin/go" ]; then c=$(docker create "${GO_IMAGEM:-golang:1.27}"); docker cp "$c:/usr/local/go" "$S/go"; docker rm "$c" >/dev/null; fi
    # A C9 (webOS 4) e softfp com glibc 2.24: compilador do SDK, sem instrucoes de VFP nas chamadas.
    docker run --rm --entrypoint sh -v "$S:/s" -w /s/fonte "${SDK_IMAGE:-nuvio-webos-sdk:latest}" -c "
      B=\$(ls -d /opt/arm-webos*/bin | head -1)/arm-webos-linux-gnueabi
      export PATH=/s/go/bin:\$PATH GOCACHE=/s/gocache GOMODCACHE=/s/gomod CGO_ENABLED=1 GOOS=linux GOARCH=arm GOARM=7,softfloat CC=\$B-gcc
      go build $FLAGS -ldflags='-s -w' -o /s/arm/libnuviotail.so .
      v=\$(\$B-objdump -T /s/arm/libnuviotail.so | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1); echo \"glibc pedida: \$v\"
      [ \"\$(printf 'GLIBC_2.24\n%s\n' \"\$v\" | sort -V | tail -1)\" = GLIBC_2.24 ]" ;;
  android)
    NDK="${ANDROID_NDK_HOME:-${ANDROID_HOME:-$HOME/Library/Android/sdk}/ndk/27.2.12479018}"
    B="$(ls -d "$NDK"/toolchains/llvm/prebuilt/*/bin | head -1)"
    # O lld alinha os LOAD pelo max-page-size, mas fecha o RELRO pelo common-page-size (4 KB por padrao):
    # sem os dois, num aparelho de 16 KB o RELRO protege o comeco do .data e a pagina fica so de leitura.
    for par in "arm64-v8a arm64 aarch64-linux-android" "armeabi-v7a arm armv7a-linux-androideabi"; do
      set -- $par; mkdir -p "$S/$1"
      (cd "$F" && CGO_ENABLED=1 GOOS=android GOARCH="$2" GOARM=7 CC="$B/${3}24-clang" CGO_LDFLAGS="-Wl,-z,max-page-size=16384,-z,common-page-size=16384" \
        go build $FLAGS -ldflags="-s -w -extldflags=-Wl,-soname,libnuviotail.so,-z,max-page-size=16384,-z,common-page-size=16384" -o "$S/$1/libnuviotail.so" .)
    done
    python3 - "$AQUI/../android-apk-pages.py" "$S/arm64-v8a/libnuviotail.so" <<'PY'
import importlib.util, sys
spec = importlib.util.spec_from_file_location('pages', sys.argv[1])
pages = importlib.util.module_from_spec(spec); spec.loader.exec_module(pages)
_, _, erros = pages.check_elf(open(sys.argv[2], 'rb').read(), 'arm64-v8a')
if erros: raise SystemExit(f'tailnet/build.sh: arm64-v8a fora de 16 KB: {erros}')
print('arm64-v8a: LOAD e RELRO em 16 KB')
PY
    ;;
  *) sed -n 2,8p "$0"; exit 2 ;;
esac
find "$S" -name libnuviotail.so -exec ls -la {} \;
