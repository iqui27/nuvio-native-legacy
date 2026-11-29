#!/bin/sh
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Minimal static LGPL FFmpeg: DTS decode, stereo AAC and AC3 5.1 encode (no GPL/nonfree). No FFmpeg
# network/TLS protocols enter the TV executable. Software video decoders only for the seek-bar
# thumbnails made on the TV (src/miniatura*.c): h264/hevc decoders (keyframes only, one at a
# time), the mjpeg encoder (320x180 tiles) and the mpegts demuxer (.m2ts / .ts remuxes) — the
# .tpk and webOS targets below.
#
# NUVIO_DTS_TARGET picks the build:
#   webos (default) cross build with the LG SDK (tools/Dockerfile); output unchanged.
#   tpk             Samsung .tpk (tools/tpk.sh). ARM32 build inside the selected SDK
#                   container, from the source tree tpk.sh already downloaded and checked on the
#                   host (NUVIO_DTS_SRC; the container has no curl). Adds what the Samsung loopback
#                   converter needs: TrueHD/MLP
#                   decoders, mpegts/matroska/mp4 muxers, mlp/ac3 parsers, truehd_core; and for the
#                   seek-bar thumbnails made on the TV (src/miniatura*.c): h264/hevc decoders
#                   (keyframes only, decoded one at a time), the mjpeg encoder (320x180 tiles) and
#                   the mpegts demuxer (.m2ts / .ts remuxes). The webOS target gets the same
#                   thumbnail components.
#                   Audio from another source (src/dts/doador_tpk.c) adds the decoders
#                   of the audio a donor carries (AC3, E-AC3, AAC, Opus, FLAC, Vorbis,
#                   MP3/MP2) and their parsers: the automatic match decodes both
#                   versions to compare them, a PAL version is converted at its
#                   speed, FLAC can be converted.
#                   The opus parser: Matroska-laced Opus without DefaultDuration
#                   (mkvmerge) only has a timestamp on each block's first frame;
#                   the parser gives every frame its length, so FFmpeg fills
#                   the rest (without it 15 of 100 packets per 2 s: no sound).
#                   Original audio with TorBox burn-in (src/dts/tbaudio_tpk.c): the adts
#                   muxer (the MPEG-TS muxer wraps copied AAC with it). TorBox's
#                   segments are stripped by hand (tba_ts_sem_audio), never demuxed.
set -eu
VERSION=7.1.5
SHA256=de668509caf9e35e3cd162473441fdb29538c6d96ed080292b3cf9e6fc5d558f
PREFIX=${NUVIO_DTS_ROOT:-/opt/nuvio-dts}
BUILD=${NUVIO_DTS_BUILD:-${TMPDIR:-/tmp}/nuvio-dts-build}
TARGET=${NUVIO_DTS_TARGET:-webos}
DECODERS=dca,dvdsub,pgssub,ass,ssa,subrip,movtext,webvtt
ENCODERS=aac,ac3
MUXERS=
DEMUXERS=matroska,mov
PARSERS=dca,h264,hevc,aac
DEMUXERS=matroska,mov
if [ "$TARGET" = webos ]; then
  # Donor audio: native formats pass through; the others convert to AAC/AC3.
  DECODERS=$DECODERS,aac,ac3,eac3,truehd,mlp,opus,flac,vorbis,mp3
  PARSERS=$PARSERS,ac3,mlp,opus,flac,vorbis,mpegaudio
  DEMUXERS=$DEMUXERS,avi,mpegts
  # Seek-bar thumbnails made on the TV (src/miniatura*.c): h264/hevc decoders
  # and the mjpeg encoder; the mpegts demuxer is already there for donor audio.
  DECODERS=$DECODERS,h264,hevc
  ENCODERS=$ENCODERS,mjpeg
fi
BSFS=h264_mp4toannexb,hevc_mp4toannexb,dca_core
# Donor AAC from MPEG-TS arrives ADTS-framed; the TV is told raw AAC.
if [ "$TARGET" = webos ]; then BSFS=$BSFS,aac_adtstoasc; fi
# zlib handles Matroska ContentCompression (mkvmerge's default for PGS/VobSub)
# and compressed MP4 headers (cmov). Without it the PGS decoder skips the
# compressed segments during converted playback (Dolby Vision, DTS).
# webOS already links libz via tools/arm.sh (-lz), and .tpk links the SDK's
# static libz.a via tools/tpk.sh.
ZLIB=--enable-zlib
mkdir -p "$BUILD" "$PREFIX"
if [ "$TARGET" = tpk ]; then
  SRC=${NUVIO_DTS_SRC:?tools/tpk.sh passes the extracted ffmpeg-$VERSION source}
  CC=${CC:-gcc}
  DECODERS=$DECODERS,truehd,mlp,ac3,eac3,aac,opus,flac,vorbis,mp3float,mp2float,h264,hevc
  # PCM (Matroska A_PCM/INT, MP4 lpcm/sowt/twos): the donor server serves a
  # file's PCM track as lossless FLAC in fMP4 (owner 17/11; PCM has no normal
  # HLS carrier) and the audio match can read it.
  DECODERS=$DECODERS,pcm_s16le,pcm_s24le,pcm_s32le,pcm_s16be,pcm_s24be,pcm_s32be
  # eac3: the donor server pads a copied E-AC3 rendition with E-AC3 silence
  # where the donor's audio has not started yet (owner 18/11: an empty first
  # segment kept the TV player from starting).
  ENCODERS=$ENCODERS,flac,eac3,mjpeg
  MUXERS=mpegts,matroska,mp4,adts
  # mpegts demuxer: thumbnails for Blu-ray remuxes kept as .m2ts / .ts (miniatura_motor.c).
  DEMUXERS=$DEMUXERS,mpegts
  PARSERS=$PARSERS,mlp,ac3,opus,flac,vorbis,mpegaudio
  BSFS=$BSFS,truehd_core
  # Out of tree: the source stays clean in the host cache.
  mkdir -p "$BUILD/obj"
  cd "$BUILD/obj"
  set -- --cc="$CC"
  if [ "${NUVIO_TPK_CROSS:-0}" = 1 ]; then
    set -- "$@" --enable-cross-compile --arch=arm --target-os=linux \
      --cross-prefix=arm-linux-gnueabi-
  fi
else
  # LG webOS: seek-bar thumbnails made on the TV (src/miniatura*.c), like the
  # .tpk: h264/hevc decoders (keyframes only), the mjpeg encoder (320x180
  # tiles) and the mpegts demuxer (.m2ts / .ts remuxes).
  DECODERS=$DECODERS,h264,hevc
  ENCODERS=$ENCODERS,mjpeg
  DEMUXERS=$DEMUXERS,mpegts
  if [ "${NUVIO_WEBOS_HLS:-0}" = 1 ]; then
    MUXERS=mpegts,mp4
    PARSERS=$PARSERS,ac3
    DECODERS=$DECODERS,ac3,eac3,aac
  fi
  if [ "${NUVIO_DV_TRUEHD:-1}" = 1 ]; then
    # Support high-definition Dolby audio and transcoding donor audio on webOS.
    # A reduced SDK can opt out with NUVIO_DV_TRUEHD=0.
    DECODERS=$DECODERS,truehd,ac3,eac3
    PARSERS=$PARSERS,mlp,ac3
    # Audio from another version (external audio test): the dub of a WEB-DL
    # is often AAC at 44.1 kHz, Opus, FLAC, Vorbis or MP3, converted like DTS.
    DECODERS=$DECODERS,aac,opus,flac,mlp,vorbis,mp3
    PARSERS=$PARSERS,opus,flac,vorbis,mpegaudio
    # Small AVI and TS releases also carry dubs and voice-overs (owner, 07/11).
    DEMUXERS=$DEMUXERS,avi
  fi
  CC=${CC:-arm-webos-linux-gnueabi-gcc}
  archive="$BUILD/ffmpeg-$VERSION.tar.xz"
  [ -f "$archive" ] || curl -fsSL "https://ffmpeg.org/releases/ffmpeg-$VERSION.tar.xz" -o "$archive"
  printf '%s  %s\n' "$SHA256" "$archive" | sha256sum -c -
  tar -xf "$archive" -C "$BUILD"
  SRC=.
  cd "$BUILD/ffmpeg-$VERSION"
  # NUVIO_DTS_HOST=1 builds the identical components for fixture tests.
  if [ "${NUVIO_DTS_HOST:-0}" = 1 ]; then
    set -- --cc="$CC" --disable-x86asm
  else
    set -- --enable-cross-compile --arch=arm --target-os=linux \
      --cross-prefix="${CC%-gcc}-" --cc="$CC" --sysroot="${NUVIO_SYSROOT:?SDK sysroot required}"
  fi
fi
# --enable-muxer must come AFTER --disable-everything and --enable-zlib after
# --disable-autodetect (configure applies them in order). MUXERS is unquoted on
# purpose: it is empty for webOS.
"$SRC/configure" "$@" --prefix="$PREFIX" --disable-everything ${MUXERS:+--enable-muxer=$MUXERS} \
  --disable-autodetect $ZLIB --disable-shared --enable-static --enable-pic \
  --disable-programs --disable-doc --disable-debug --disable-network \
  --disable-avdevice --disable-avfilter --disable-swscale --disable-postproc \
  --enable-avcodec --enable-avformat --enable-avutil --enable-swresample \
  --enable-decoder="$DECODERS" --enable-encoder="$ENCODERS" \
  --enable-demuxer="$DEMUXERS" --enable-parser="$PARSERS" \
  --enable-bsf="$BSFS" \
  --extra-cflags="${CFLAGS:--O2}"
make -j"${NUVIO_DTS_JOBS:-2}"
make install
if [ "$TARGET" = webos ]; then
  # Record configure's resolved components, not merely the requested flags.
  # arm.sh refuses stale SDK images that cannot retain selected DV audio.
  grep -E '^CONFIG_(DCA_DECODER|TRUEHD_DECODER|AC3_DECODER|EAC3_DECODER|AAC_ENCODER|AC3_ENCODER)=' \
    ffbuild/config.mak > "$PREFIX/nuvio-audio-config"
fi
# Include license text and pin provenance for redistribution of static LGPL libs.
cp "$SRC/COPYING.LGPLv2.1" "$PREFIX/"
printf 'FFmpeg %s\nhttps://ffmpeg.org/releases/ffmpeg-%s.tar.xz\nSHA256 %s\n' "$VERSION" "$VERSION" "$SHA256" > "$PREFIX/SOURCE.txt"
if [ "$TARGET" = tpk ]; then
  # Exact configure line next to the source pin: what a relink needs to rebuild the same libs.
  printf 'configure: ' >> "$PREFIX/SOURCE.txt"
  sed -n 's/^FFMPEG_CONFIGURATION=//p' ffbuild/config.mak >> "$PREFIX/SOURCE.txt"
fi
