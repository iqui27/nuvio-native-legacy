# Samsung ARM32 output; Apple Container runs an ARM64 cross compiler.
# Source after tools/ctr.sh. Keep Linux's existing Docker SDK and caches.
TPK_PLATFORM=linux/arm/v5
TPK_IMAGE=nuvio-tpk-sdk
TPK_DOCKERFILE=tools/tpk/Dockerfile
# O Docker armel executa sem prefixo. Um elemento vazio permite expandir
# ${TPK_EXEC[*]} com set -u no Bash 3.2, que trata () como variável ausente.
TPK_EXEC=("")
TPK_OBJDUMP=objdump
TPK_READELF=readelf
TPK_ZLIB=/usr/lib/arm-linux-gnueabi/libz.a
TPK_IMAGE_SUFFIX=

_tpk_use_gcc14=0
if [ "${NUVIO_TPK_GCC14:-0}" = 1 ] && [ "${TPK_SDK_REQUIRE_ARMEL:-0}" != 1 ]; then
  _tpk_use_gcc14=1
fi

if [ "$_tpk_use_gcc14" = 1 ]; then
  if [ -n "${NUVIO_TPK_PLATFORM:-}" ]; then
    TPK_PLATFORM="$NUVIO_TPK_PLATFORM"
  elif [ "$NUVIO_CTR" = container ]; then
    TPK_PLATFORM=linux/arm64
  else
    case "$(uname -m)" in
      aarch64|arm64) TPK_PLATFORM=linux/arm64 ;;
      *) TPK_PLATFORM=linux/amd64 ;;
    esac
  fi
  case "$TPK_PLATFORM" in
    linux/arm64|linux/arm64/*) TPK_IMAGE=nuvio-tpk-sdk-gcc14-arm64 ;;
    *) TPK_IMAGE=nuvio-tpk-sdk-gcc14 ;;
  esac
  TPK_DOCKERFILE=tools/tpk/Dockerfile.gcc14
  TPK_IMAGE_SUFFIX=-gcc14
  TPK_OBJDUMP=arm-webos-linux-gnueabi-objdump
  TPK_READELF=arm-webos-linux-gnueabi-readelf
  TPK_ZLIB=/opt/nuvio-zlib/lib/libz.a
  TPK_EXEC=(qemu-arm-static -L /opt/arm-webos-linux-gnueabi_sdk-buildroot/arm-webos-linux-gnueabi/sysroot)
elif [ "$NUVIO_CTR" = container ]; then
  TPK_PLATFORM=linux/arm64
  TPK_IMAGE=nuvio-tpk-sdk-arm64
  TPK_DOCKERFILE=tools/tpk/Dockerfile.arm64
  TPK_EXEC=(qemu-arm -L /)
elif [ "$NUVIO_CTR" = docker ] && [ "${NUVIO_TPK_PLATFORM:-}" = linux/arm/v7 ]; then
  # Colima pode executar o SDK armel em ARMv7 mesmo sem o runtime ARMv5.
  # Nunca aplicar uma plataforma amd64/arm64 do GCC 14 ao SDK armel.
  TPK_PLATFORM=linux/arm/v7
fi
unset _tpk_use_gcc14

tpk_sdk() {
  ctr_check_system && { ctr_image_exists "$TPK_IMAGE" ||
    ctr_build --platform "$TPK_PLATFORM" -t "$TPK_IMAGE" -f "$TPK_DOCKERFILE" tools/tpk/; }
}
