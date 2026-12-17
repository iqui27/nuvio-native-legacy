#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Proxy de TS da Live TV (src/proxyts.c) contra o servidor Xtream falso do
# diagnostico. Precisa de python3, ffmpeg e curl.
#   SANITIZE=thread bash tests/proxyts.sh  (TSan: regressao da corrida do
#   cancelamento — o proxy escreve a bandeira por __atomic_store_n de outro
#   fio enquanto a rede a le; uma leitura crua aborta o teste)
#   SANITIZE=1      bash tests/proxyts.sh  (ASan/UBSan)
set -eu
cd "$(dirname "$0")/.."
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip -Wl,-undefined,dynamic_lookup); else flags+=(-Wl,--gc-sections); fi
sdl=(-L/opt/homebrew/lib -lSDL2)
case "${SANITIZE:-0}" in
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer) ;;
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
esac
if [ "${SANITIZE:-0}" != 0 ]; then
  # Nada destas unidades usa simbolo da SDL; sob TSan/ASan o dyld do macOS
  # enforcada no inicializador dela antes do main, entao o link some.
  sdl=()
fi
if [ "${TPK:-0}" = 1 ]; then flags+=(-DNV_TPK); fi
command -v ffmpeg >/dev/null || { echo "sem ffmpeg: pulado"; exit 0; }
M=$(mktemp -d ${TMPDIR:-/tmp}/nuvio-proxyts.XXXXXX)
mkdir -p "$M/hls"
ffmpeg -loglevel error -y -f lavfi -i testsrc2=size=1280x720:rate=25 -f lavfi -i sine -t 12 \
  -c:v libx264 -preset ultrafast -b:v 3M -c:a aac -f mpegts "$M/h264.ts"
ffmpeg -loglevel error -y -i "$M/h264.ts" -c copy -f hls -hls_time 4 -hls_list_size 0 \
  -hls_segment_filename "$M/hls/seg%d.ts" "$M/hls/media.m3u8"
# VOD cifrado (#1087): os mesmos segmentos com AES-128 — a chave fica em
# hlsc/k.bin e a playlist declara o EXT-X-KEY como um CDN faria.
mkdir -p "$M/hlsc"
python3 -c "import sys; open('$M/hlsc/k.bin','wb').write(bytes(range(16)))"
printf 'k.bin\n%s/hlsc/k.bin\n' "$M" > "$M/keyinfo"
ffmpeg -loglevel error -y -i "$M/h264.ts" -c copy -f hls -hls_time 4 -hls_list_size 0 \
  -hls_key_info_file "$M/keyinfo" \
  -hls_segment_filename "$M/hlsc/seg%d.ts" "$M/hlsc/media.m3u8"
# VOD com audio separado: master com EXT-X-MEDIA, video e audio em playlists
# proprias (v0/ e a0/), como os HLS de filme dos addons.
mkdir -p "$M/hlss/v0" "$M/hlss/a0"
ffmpeg -loglevel error -y -f lavfi -i testsrc2=size=1280x720:rate=25 -f lavfi -i sine -t 12 \
  -map 0:v -map 1:a -c:v libx264 -preset ultrafast -b:v 3M -c:a aac \
  -var_stream_map "v:0,agroup:aud a:0,agroup:aud" \
  -f hls -hls_time 4 -hls_list_size 0 -master_pl_name master.m3u8 \
  -hls_segment_filename "$M/hlss/%v/seg%d.ts" "$M/hlss/%v/index.m3u8"
cp tests/livetvdiag_servidor.py "$M/servidor.py"
python3 "$M/servidor.py" 8765 & SRV=$!
trap 'kill $SRV 2>/dev/null; rm -rf "$M"' EXIT
sleep 0.5
cc ${flags[@]+"${flags[@]}"} -Wall src/rede.c src/redeurl.c src/stream_parse.c src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c src/badges.c tests/proxyts.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  ${sdl[@]+"${sdl[@]}"} -lz -o "${TMPDIR:-/tmp}/nuvio-proxyts" -Wno-deprecated-declarations
"${TMPDIR:-/tmp}/nuvio-proxyts"
