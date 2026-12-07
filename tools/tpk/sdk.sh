# Samsung ARM32 output; Apple Container runs an ARM64 cross compiler.
# Source after tools/ctr.sh. Keep Linux's existing Docker SDK and caches.
TPK_PLATFORM=linux/arm/v5
TPK_IMAGE=nuvio-tpk-sdk
TPK_DOCKERFILE=tools/tpk/Dockerfile
TPK_EXEC=()
TPK_CC=gcc
TPK_CXX=g++
TPK_AR=ar
TPK_RANLIB=ranlib
TPK_OBJDUMP=objdump
TPK_READELF=readelf
TPK_ZLIB=/usr/lib/arm-linux-gnueabi/libz.a
TPK_IMAGE_SUFFIX=

if [ "${NUVIO_TPK_GCC14:-0}" = 1 ]; then
  TPK_PLATFORM=linux/amd64
  TPK_IMAGE=nuvio-tpk-sdk-gcc14
  TPK_DOCKERFILE=tools/tpk/Dockerfile.gcc14
  TPK_IMAGE_SUFFIX=-gcc14
  TPK_CC=arm-webos-linux-gnueabi-gcc
  TPK_CXX=arm-webos-linux-gnueabi-g++
  TPK_AR=arm-webos-linux-gnueabi-ar
  TPK_RANLIB=arm-webos-linux-gnueabi-ranlib
  TPK_OBJDUMP=arm-webos-linux-gnueabi-objdump
  TPK_READELF=arm-webos-linux-gnueabi-readelf
  TPK_ZLIB=/opt/nuvio-zlib/lib/libz.a
  TPK_EXEC=(qemu-arm-static -L /opt/arm-webos-linux-gnueabi_sdk-buildroot/arm-webos-linux-gnueabi/sysroot)
fi
if [ "$NUVIO_CTR" = container ]; then
  if [ "${NUVIO_TPK_GCC14:-0}" = 1 ]; then
    TPK_PLATFORM=linux/arm64
    TPK_IMAGE=nuvio-tpk-sdk-gcc14-arm64
    TPK_DOCKERFILE=tools/tpk/Dockerfile.gcc14
  else
    TPK_PLATFORM=linux/arm64
    TPK_IMAGE=nuvio-tpk-sdk-arm64
    TPK_DOCKERFILE=tools/tpk/Dockerfile.arm64
    TPK_EXEC=(qemu-arm -L /)
  fi
fi

tpk_sdk() {
  ctr_check_system && { ctr_image_exists "$TPK_IMAGE" ||
    ctr_build --platform "$TPK_PLATFORM" -t "$TPK_IMAGE" -f "$TPK_DOCKERFILE" tools/tpk/; }
}
