#!/bin/sh
# Ferramentas de compilação do SDL2 apenas. Nenhuma biblioteca do Debian
# entra no aplicativo nem substitui uma biblioteca do sysroot do SDK.
set -eu
arch=$1
case "$arch" in
  armel) abi=arm-linux-gnueabi ;;
  amd64) abi=x86_64-linux-gnu ;;
  *) exit 2 ;;
esac
if [ "$(dpkg --print-architecture)" != "$arch" ]; then
  dpkg --add-architecture "$arch"
fi
apt-get -qq update
mkdir -p /opt/nuvio-pulse
cd /opt/nuvio-pulse
apt-get download "libpulse-dev:$arch" "libpulse0:$arch"
for pacote in ./*.deb; do dpkg-deb -x "$pacote" .; done
ln -s "usr/lib/$abi" lib
test -f usr/include/pulse/pulseaudio.h
test -f lib/libpulse.so.0
rm -f ./*.deb
rm -rf /var/lib/apt/lists/*
