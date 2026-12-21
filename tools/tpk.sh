#!/bin/bash
# Nuvio como .tpk para Samsung Tizen 6+ (TVs 2021 em diante).
#
#   bash tools/tpk.sh          # compila libnuvio.so e gera o .tpk em build/tpk/
#
# O C do Nuvio vira libnuvio.so (src/*.c src/dts/*.c + src/tpk.c, -DNV_TPK) e um host .NET
# (tizen-tpk/NuvioTpk) abre o GLWindow e a chama a cada quadro. Por que assim, e
# nao um executavel C: ver src/tpk.h. O spike que provou cada peca (.so propria,
# fios, GLWindow) esta em tizen-tpk-spike/.
#
# Tizen 4/5 (2018-2020): pacote NuvioTpk40, com uma libnuvio.so PROPRIA
# (-DNV_TPK40). La a UEP barra o dlopen de arquivo e o host carrega a .so por
# memfd ou por um carregador de ELF proprio (tizen-tpk/NuvioTpk40/Program40.cs),
# que nao monta TLS de compilador e resolve simbolos por DT_HASH. Por isso essa
# .so e compilada a parte, sem _Thread_local (src/rede.c) e com
# --hash-style=both, e o script FALHA se ela sair com PT_TLS, relocacao de TLS
# ou sem DT_HASH (#137, #180). A .so dos hosts Tizen 6+ e a de sempre.
#
# NIVEL DE GPU FORCADO (canario de comparacao, src/gpunivel.h):
#
#   NV_TPK_NIVEL=1 bash tools/tpk.sh   # efeitos leves, 1080p nativo
#   NV_TPK_NIVEL=2 bash tools/tpk.sh   # efeitos leves + desenho interno 720p
#
# vira -DNV_TPK_NIVEL_FORCADO=N nas duas .so (4/5 e 6+) e, alem de build/tpk/,
# os .tpk sao copiados para build/tpk/canary-gpu-<efeitos|720p>/ com o sufixo
# -canary-gpu-<efeitos|720p>. Sem a variavel e o caminho da release: nivel
# ADAPTATIVO (mede a home e desce sozinho so se a GPU nao der conta).
#
# Primeira vez: dependencias estaticas (SDL2 com video dummy, SDL2_image com
# stb, SDL2_ttf com freetype embutido) em ~/.cache/nuvio-tpk/prefix, feitas por
# tools/tpk/deps.sh na imagem tools/tpk/Dockerfile.
set -euo pipefail
# Explicit experimental Tizen 4/5 DTS build; never emit release/update artifacts.
if [ "${NV_TPK40_DTS_EXPERIMENTAL:-}" = 1 ]; then
  [ "${NUVIO_TPK_TEXTO:-}" != 1 ] || {
    echo 'Experimental DTS does not support NUVIO_TPK_TEXTO (texto never applies to NuvioTpk40)' >&2; exit 1;
  }
  [ "${NV_TPK_PACOTES:-}" = NuvioTpk40 ] && [ "${NV_TPK_SEM_DTS:-}" != 1 ] && [ "${NUVIO_TPK_ARCH:-}" != x86_64 ] || {
    echo 'Experimental DTS requires NV_TPK_PACOTES=NuvioTpk40, ARM and FFmpeg enabled' >&2; exit 1;
  }
fi
# Emulator-only build; keep every command in the default ARM path unchanged.
if [ "${NUVIO_TPK_ARCH:-}" = x86_64 ]; then
  exec bash "$(dirname "$0")/tpk/x64.sh"
fi
cd "$(dirname "$0")/.." && source tools/ctr.sh
source tools/tpk/sdk.sh
: "${TPK_IMAGE_SUFFIX:=}"
# Match the selected SDK, even when the caller requests GCC 14 and requires armel.
if [ "$TPK_IMAGE_SUFFIX" = -gcc14 ]; then
  export NUVIO_TPK_GCC14=1
else
  export NUVIO_TPK_GCC14=0
fi
RAIZ="$PWD"
CACHE="${NUVIO_TPK_CACHE:-$HOME/.cache/nuvio-tpk}"
TPK_PREFIX_REL="prefix${TPK_IMAGE_SUFFIX}"
TPK_PREFIX="$CACHE/$TPK_PREFIX_REL"
DTS_PREFIX_REL="prefix-dts${TPK_IMAGE_SUFFIX}"
DTS_PREFIX="$CACHE/$DTS_PREFIX_REL"
SAIDA="build/tpk"
[ "${NV_TPK40_DTS_EXPERIMENTAL:-}" != 1 ] || SAIDA="$SAIDA/experimental-dts"
mkdir -p "$SAIDA" "$CACHE"

# Em alguns compartilhamentos do Colima o sed -i falha ao renomear arquivos.
# NUVIO_TPK_CACHE_VOLUME=1 compila as dependências num volume anônimo do Docker.
# Só o prefixo instalado volta ao cache local. --rm libera o volume no fim.
# cp -a, não cp -R: sem a data original, configure fica mais novo que
# configure.ac e o make da libwebp chama o automake, que a imagem não tem.
tpk_compilar_deps() {
  local prefixo="$1" script="$2"
  shift 2
  if [ "${NUVIO_TPK_CACHE_VOLUME:-}" != 1 ] || [ "$NUVIO_CTR" != docker ]; then
    ctr_run --rm --platform "$TPK_PLATFORM" -v "$CACHE:/w" "$@" "$TPK_IMAGE" sh -ec "$script"
    return
  fi
  ctr_run --rm --platform "$TPK_PLATFORM" -v "$CACHE:/cache" -v /w "$@" "$TPK_IMAGE" sh -ec '
    prefixo=$1
    if [ -n "${NUVIO_DTS_SRC:-}" ]; then
      mkdir -p /w/src
      cp -a "/cache/src/${NUVIO_DTS_SRC##*/}" /w/src/
      cp /cache/build-dts-ffmpeg.sh /w/
    else
      cp -a /cache/src /w/
      cp /cache/deps.sh /w/
      if [ -d "/cache/$prefixo" ]; then cp -a "/cache/$prefixo" /w/; fi
    fi
    sh -ec "$2"
    # Um erro de cópia não pode deixar um cache marcado como pronto.
    case "$prefixo" in
      prefix-dts*) carimbo=.carimbo ;;
      *) carimbo=lib/.libass-nv ;;
    esac
    mv "/w/$prefixo/$carimbo" /w/carimbo
    mkdir -p "/cache/$prefixo"
    rm -f "/cache/$prefixo/$carimbo"
    cp -R "/w/$prefixo/." "/cache/$prefixo/"
    cp /w/carimbo "/cache/$prefixo/$carimbo"
  ' tpk-deps "$prefixo" "$script"
}

# WHICH PACKAGES TO BUILD. Default is all four, as it always was. `NV_TPK_PACOTES`
# exists for the Tizen 4/5 target, which is the one being built right now:
#
#   NV_TPK_PACOTES=NuvioTpk40 bash tools/tpk.sh
#
# Two reasons, and the second is what forces the variable to exist. (1) time:
# each package copies the art and runs a dotnet build. (2) NuvioTpk (API11) uses
# the `net6.0-tizen8.0` TFM, which needs the Samsung WORKLOAD — and that workload
# only accepts Tizen >= 8.0 (see tizen-tpk-spike/README.md). Without the
# workload, that loop iteration dies under `set -e` and takes the WHOLE script
# down, even though the three `tizenNN` packages were already built and their
# .tpk are on disk. So without this variable there is no way to package the 40 on
# a bench that does not have the workload. The three `tizenNN` (40/80/90) use the
# old SDK through NuGet (Tizen.NET.Sdk) and need NO workload at all.
PACOTES="${NV_TPK_PACOTES:-NuvioTpk40 NuvioTpk60 NuvioTpk65 NuvioTpk}"

CANARIO=""
case "${NV_TPK_NIVEL:-}" in
  "") ;;
  1) CANARIO=canary-gpu-efeitos ;;
  2) CANARIO=canary-gpu-720p ;;
  *) echo "NV_TPK_NIVEL=$NV_TPK_NIVEL: use 1 (efeitos leves) ou 2 (720p)" >&2; exit 1 ;;
esac
if [ -n "$CANARIO" ]; then
  NUVIO_EXTRA_CFLAGS="${NUVIO_EXTRA_CFLAGS:-} -DNV_TPK_NIVEL_FORCADO=$NV_TPK_NIVEL"
  echo "[canario] nivel de GPU forcado em $NV_TPK_NIVEL ($CANARIO)"
fi

# O SDK anterior gerava libSDL2.a sem o subsistema de áudio.
TPK_IMAGE="$TPK_IMAGE:sdl-audio"
tpk_sdk

# libass PATCHED for the TV (tools/tpk/libass-nv/patches): ARMv7 NEON bitmap
# engine, blur threads, dialogue opacity. The patches are applied HERE, on the host (the
# build image has no `patch`), to a fresh copy of the 0.17.5 tarball in
# $CACHE/src/libass-nv; deps.sh builds a copy of that tree. The stamp is the
# hash of the patches: change a patch and libass (only libass) is rebuilt.
# Extra CFLAGS for libass only (tools/tpk/libass-nv/cflags, plan Step 2) are part of the stamp.
NV_ASS_STAMP=$(cat tools/tpk/libass-nv/patches/*.patch tools/tpk/libass-nv/cflags | { sha256sum 2>/dev/null || shasum -a 256; } | cut -d' ' -f1)
if [ "$(cat "$CACHE/src/libass-nv/.nv-stamp" 2>/dev/null)" != "$NV_ASS_STAMP" ]; then
  echo "[deps] libass 0.17.5 + tools/tpk/libass-nv/patches"
  mkdir -p "$CACHE/src"
  [ -f "$CACHE/src/libass-0.17.5.tar.xz" ] ||
    { curl -fsSL https://github.com/libass/libass/releases/download/0.17.5/libass-0.17.5.tar.xz -o "$CACHE/src/libass-0.17.5.tar.xz.tmp" &&
      mv "$CACHE/src/libass-0.17.5.tar.xz.tmp" "$CACHE/src/libass-0.17.5.tar.xz"; }
  rm -rf "$CACHE/src/libass-nv"; mkdir -p "$CACHE/src/libass-nv"
  tar xJf "$CACHE/src/libass-0.17.5.tar.xz" -C "$CACHE/src/libass-nv" --strip-components=1
  for p in tools/tpk/libass-nv/patches/*.patch; do
    patch -d "$CACHE/src/libass-nv" -p1 -s --forward < "$p" || { echo "libass patch falhou: $p" >&2; exit 1; }
  done
  tr -d '\n' < tools/tpk/libass-nv/cflags > "$CACHE/src/libass-nv/.nv-cflags"
  printf "%s" "$NV_ASS_STAMP" > "$CACHE/src/libass-nv/.nv-stamp"
fi

if [ ! -f "$TPK_PREFIX/lib/libSDL2.a" ] || [ ! -f "$TPK_PREFIX/lib/libSDL2_ttf.a" ] ||
   [ ! -f "$TPK_PREFIX/lib/.sdl-pulse-dinamico" ] ||
   [ ! -f "$TPK_PREFIX/lib/libwebp.a" ] || [ ! -f "$TPK_PREFIX/lib/.sdlimage-webp" ] ||
   [ ! -f "$TPK_PREFIX/lib/libass.a" ] || [ ! -f "$TPK_PREFIX/lib/.ttf-freetype-externo" ] ||
   [ "$(cat "$TPK_PREFIX/lib/.libass-nv" 2>/dev/null)" != "$NV_ASS_STAMP" ]; then
  echo "[deps] SDL2/SDL2_image/SDL2_ttf estaticos (demora na primeira vez)"
  mkdir -p "$CACHE/src"
  for u in https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.tar.gz \
           https://github.com/libsdl-org/SDL_image/releases/download/release-2.8.2/SDL2_image-2.8.2.tar.gz \
           https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.22.0/SDL2_ttf-2.22.0.tar.gz \
           https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.4.0.tar.gz; do
    d="$CACHE/src/$(basename "$u" .tar.gz)"
    [ -d "$d" ] || curl -fsSL "$u" | tar xz -C "$CACHE/src"
  done
  # libass e as suas dependencias (mesmas versoes do webOS, tools/build-ass-arm.sh): .tar.xz
  for u in https://download-mirror.savannah.gnu.org/releases/freetype/freetype-2.13.3.tar.xz \
           https://github.com/fribidi/fribidi/releases/download/v1.0.16/fribidi-1.0.16.tar.xz \
           https://github.com/harfbuzz/harfbuzz/releases/download/10.4.0/harfbuzz-10.4.0.tar.xz \
           https://github.com/libass/libass/releases/download/0.17.5/libass-0.17.5.tar.xz; do
    d="$CACHE/src/$(basename "$u" .tar.xz)"
    [ -d "$d" ] || curl -fsSL "$u" | tar xJ -C "$CACHE/src"
  done
  cp tools/tpk/deps.sh "$CACHE/deps.sh"
  tpk_compilar_deps "$TPK_PREFIX_REL" 'sh /w/deps.sh' -e NUVIO_TPK_PREFIX="/w/$TPK_PREFIX_REL"
fi

# DTS/TrueHD -> Dolby Digital 5.1 (docs/features/dts/README.md): FFmpeg 7.1.5
# estatico, LGPL, com os componentes do tools/build-dts-ffmpeg.sh (alvo tpk).
# Por padrao entra apenas nos hosts 6+; no experimento tambem entra no TPK40,
# sujeito as verificacoes de TLS. O tarball e baixado e conferido aqui e
# compilado uma vez no nuvio-tpk-sdk; o carimbo e o hash do script: mudou o script, recompila.
# NV_TPK_SEM_DTS=1 gera sem conversao. Experimento isolado 4/5:
# NV_TPK_PACOTES=NuvioTpk40 NV_TPK40_DTS_EXPERIMENTAL=1 bash tools/tpk.sh
# Nao comprovado em TV; arquivo marcado experimental, sem anexo de atualizacao.
sha256_de() { if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1"; else shasum -a 256 "$1"; fi | cut -d' ' -f1; }
DTS_VOL=""
if [ "${NV_TPK_SEM_DTS:-}" != 1 ]; then
  DTS_VER=$(sed -n 's/^VERSION=//p' tools/build-dts-ffmpeg.sh)
  DTS_SHA=$(sed -n 's/^SHA256=//p' tools/build-dts-ffmpeg.sh)
  DTS_CARIMBO=$(sha256_de tools/build-dts-ffmpeg.sh)
  if [ ! -f "$DTS_PREFIX/lib/libavcodec.a" ] || [ "$(cat "$DTS_PREFIX/.carimbo" 2>/dev/null)" != "$DTS_CARIMBO" ]; then
    echo "[deps] FFmpeg $DTS_VER estatico para DTS/TrueHD -> AC3 (demora na primeira vez)"
    mkdir -p "$CACHE/src"
    ARQ="$CACHE/src/ffmpeg-$DTS_VER.tar.xz"
    if [ ! -f "$ARQ" ]; then
      curl -fsSL "https://ffmpeg.org/releases/ffmpeg-$DTS_VER.tar.xz" -o "$ARQ.tmp"
      mv "$ARQ.tmp" "$ARQ"
    fi
    if [ "$(sha256_de "$ARQ")" != "$DTS_SHA" ]; then
      rm -f "$ARQ"; echo "ffmpeg-$DTS_VER.tar.xz com sha256 errado (apagado; rode de novo)" >&2; exit 1
    fi
    rm -rf "$CACHE/src/ffmpeg-$DTS_VER"
    tar xJf "$ARQ" -C "$CACHE/src"
    cp tools/build-dts-ffmpeg.sh "$CACHE/build-dts-ffmpeg.sh"
    # O container roda como root e o prefixo e dele: num host Linux (o CI do
    # GitHub) o usuario do host nao apaga nem escreve la. Apagar o velho e gravar
    # o carimbo (por ultimo: so build completo vale) ficam dentro do container.
    tpk_compilar_deps "$DTS_PREFIX_REL" \
      'rm -rf "$NUVIO_DTS_ROOT" && sh /w/build-dts-ffmpeg.sh && printf "%s" "$NUVIO_DTS_CARIMBO" > "$NUVIO_DTS_ROOT/.carimbo"' \
      -e NUVIO_DTS_TARGET=tpk -e NUVIO_DTS_SRC="/w/src/ffmpeg-$DTS_VER" -e NUVIO_DTS_ROOT="/w/$DTS_PREFIX_REL" \
      -e NUVIO_DTS_BUILD=/tmp/nuvio-dts-build -e NUVIO_DTS_JOBS="${NUVIO_BUILD_JOBS:-6}" \
      -e NUVIO_DTS_CARIMBO="$DTS_CARIMBO"
  fi
  DTS_VOL="-v $DTS_PREFIX:/dts"
fi

echo "[1/3] libnuvio.so (ARMv7 softfp, glibc <= 2.28)"
ENVF=$(mktemp "${TMPDIR:-/tmp}/nuvio-tpk-env.XXXXXXXX"); trap 'rm -f "$ENVF"' EXIT
tools/env.sh --env-file "$ENVF"
# Motor P2P (<raiz>/tpk de tools/p2p-motor/build-tpk.sh, achada por tools/p2p-motor/pasta.sh): liga o motor P2P
# embutido (src/p2pmotor.h) SO na libnuvio.so dos hosts 6+, por dlopen
# (-DNV_P2P_MOTOR_DLOPEN: sem NEEDED, a auto-atualizacao de uma libnuvio.so
# num pacote sem o motor continua abrindo), e poe a libnuvio_engine.so no
# lib/ desses pacotes. O NuvioTpk40 (Tizen 4/5) nunca leva motor.
. tools/p2p-motor/pasta.sh
nv_p2p_resolver tpk
P2P_VOL=""
[ -n "$NV_P2P_DIR" ] && P2P_VOL="-v $NV_P2P_DIR:/p2p"
ctr_run --rm --platform "$TPK_PLATFORM" --env-file "$ENVF" $P2P_VOL $DTS_VOL \
  -e NUVIO_TPK_SAIDA="$SAIDA" -e NUVIO_BUILD_JOBS="${NUVIO_BUILD_JOBS:-6}" \
  -e NUVIO_TPK_ZLIB="$TPK_ZLIB" \
  -e OBJDUMP="$TPK_OBJDUMP" -e READELF="$TPK_READELF" \
  -e NUVIO_SDK_ID="$(ctr_image_inspect "$TPK_IMAGE"):$TPK_PREFIX:$NV_P2P_DIR" \
  -e NUVIO_P2P_MOTOR="${NV_P2P_DIR:+1}" -e NV_TPK40_DTS_EXPERIMENTAL="${NV_TPK40_DTS_EXPERIMENTAL:-}" \
  -e NUVIO_EXTRA_CFLAGS="${NUVIO_EXTRA_CFLAGS:-}" -e NV_TPK_SEM_ASS="${NV_TPK_SEM_ASS:-}" \
  -e NUVIO_TPK_GCC14="$NUVIO_TPK_GCC14" \
  -v "$RAIZ":/work -v "$TPK_PREFIX":/deps -w /work "$TPK_IMAGE" sh -c '
  set -e
  OBJDUMP="${OBJDUMP:-objdump}"
  READELF="${READELF:-readelf}"
  export OBJDUMP READELF
  command -v "$OBJDUMP" >/dev/null || { echo "OBJDUMP nao encontrado: $OBJDUMP" >&2; exit 1; }
  command -v "$READELF" >/dev/null || { echo "READELF nao encontrado: $READELF" >&2; exit 1; }
  # ASS pelo libass (#ass-tpk): o mesmo backend do webOS (src/assrender.c). NV_TPK_SEM_ASS=1
  # volta ao texto simples (diagnostico). O libass e estatico, com FreeType/HarfBuzz/FriBidi.
  ASS_CFLAGS="-DNV_ASS_LIBASS"; ASS_LIBS="-lass -lharfbuzz -lfribidi -lfreetype"
  if [ "${NV_TPK_SEM_ASS:-}" = 1 ]; then ASS_CFLAGS=""; ASS_LIBS="-lfreetype"; fi
  # As -D vao num arquivo de resposta do gcc (@/tmp/flags): assim o xargs -P
  # abaixo compila em paralelo sem reabrir o problema de aspas das chaves.
  # A LISTA DE CHAVES E FECHADA, e nao "tudo o que o env.sh imprimir": o que
  # nao estiver aqui simplesmente nao chega ao compilador, e o sintoma e um
  # "undefined reference" no link (nao um erro no -D). Ao acrescentar uma chave
  # nova ao env.sh, acrescente-a aqui TAMBEM.
  for k in NV_SUPABASE_URL NV_SUPABASE_ANON_KEY NV_TV_LOGIN_BASE NV_TRAKT_CLIENT_ID \
           NV_TRAKT_CLIENT_SECRET NV_SIMKL_CLIENT_ID NV_SIMKL_APP NV_TMDB_API_KEY NV_SEEKR_API_KEY \
           NV_REC_URL NV_LOGLINK_TOKEN NV_DISCORD_CLIENT_ID NV_VERSAO; do
    eval "v=\${$k:-}"
    # No arquivo de resposta o gcc tira aspas e barras como o shell: a aspa
    # da string C tem de ir escapada (-DX=\"valor\").
    v=$(printf "%s" "$v" | sed "s/[\\\\\"]/\\\\&/g")
    printf "%s\n" "-D$k=\\\"$v\\\""
  done > /tmp/flags
  # p2pmotor_motor.c usa dladdr (Dl_info), que o glibc so declara com _GNU_SOURCE, e o
  # -include src/tpk.h puxa os headers antes de qualquer #define do proprio arquivo:
  # o -D tem de ir na linha de comando, SO para esse arquivo.
  P2P_CFLAGS=""
  [ "${NUVIO_P2P_MOTOR:-}" = "1" ] && P2P_CFLAGS="-DNV_P2P_MOTOR -DNV_P2P_MOTOR_DLOPEN -I/p2p/include"
  FLAGS="$CFLAGS ${CPPFLAGS:-} -DNV_TPK $ASS_CFLAGS -include src/tpk.h -fvisibility=hidden -Wno-unused-result $NUVIO_EXTRA_CFLAGS"
  MOTOR_FLAGS=-D_GNU_SOURCE
  if [ "${NUVIO_TPK_GCC14:-0}" = 1 ]; then
    # GCC 14 rejects implicit strcasestr() and -include src/tpk.h pulls <string.h>
    # before file-local #define _GNU_SOURCE directives (e.g. fontesonda.c).
    FLAGS="$FLAGS -D_GNU_SOURCE="
    MOTOR_FLAGS=""
  fi
  # DTS/TrueHD -> AC3: o FFmpeg montado em /dts (bloco [deps] acima; ausente com
  # NV_TPK_SEM_DTS=1). -DNV_DTS_FFMPEG entra na .so dos hosts 6+ e, so com
  # NV_TPK40_DTS_EXPERIMENTAL=1, tambem nos objetos tpk40; o 1b/3 recompila
  # sem ele todo .c que o cita quando a flag esta desligada. Por isso NV_DTS_FFMPEG so pode
  # aparecer em .c, nunca em .h.
  DTS_CFLAGS=""; DTS_LIBS=""
  if [ -f /dts/include/libavcodec/avcodec.h ]; then
    DTS_CFLAGS="-DNV_DTS_FFMPEG -I/dts/include"
    DTS_LIBS="-L/dts/lib -Wl,--start-group -lavformat -lavcodec -lswresample -lavutil -Wl,--end-group"
  fi
  if grep -l NV_DTS_FFMPEG src/*.h src/dts/*.h >/dev/null 2>&1; then
    echo "NV_DTS_FFMPEG num .h: o NuvioTpk40 herdaria o FFmpeg (use so em .c)" >&2; exit 1; fi
  KEY=$( { cat /tmp/flags; sha256sum tools/tpk.sh tools/native-objects.mk; printf "%s" "$NUVIO_SDK_ID|$FLAGS|$P2P_CFLAGS|$DTS_CFLAGS|${NV_TPK40_DTS_EXPERIMENTAL:-}"; } | sha256sum | cut -d" " -f1)
  O="$NUVIO_TPK_SAIDA/objects/$KEY/common"; O40="$NUVIO_TPK_SAIDA/objects/$KEY/tpk40"
  SOURCES=$(ls src/*.c src/dts/*.c | grep -v "src/video_tizen.c")
  make -s -f tools/native-objects.mk -j "$NUVIO_BUILD_JOBS" CC="${CC:-gcc}" OBJDIR="$O" SOURCES="$SOURCES" \
    NATIVE_FLAGS="$FLAGS $P2P_CFLAGS $DTS_CFLAGS @/tmp/flags -I/deps/include -I/deps/include/SDL2" MOTOR_FLAGS="$MOTOR_FLAGS"
  # Preserva a ordem original de link (basename alfabetico), inclusive dts/.
  ORDER=$(for f in $SOURCES; do echo "$(basename "$f") $f"; done | sort | cut -d" " -f2)
  OBJECTS=""
  for f in $ORDER; do OBJECTS="$OBJECTS $O/${f%.c}.o"; done
  # SDL e zlib ESTATICOS: a TV nao tem libSDL2 garantida, e a libz entra junto
  # para nao depender da versao do aparelho. GLES/EGL/dl/pthread/m sao do
  # sistema (API nativa publica do Tizen). libwebp tambem estatica (o Tizen nao
  # a expoe a apps; o SDL_image decodifica WebP com ela). curl e libjpeg continuam
  # por dlopen em execucao, como na LG (rede.c, jpegrapido.c, webp.c).
  "${CC:-gcc}" -shared -o /work/$NUVIO_TPK_SAIDA/libnuvio.so $OBJECTS -Wl,--no-undefined \
    -Wl,-soname,libnuvio.so -Wl,--exclude-libs,ALL \
    -L/deps/lib -lSDL2_ttf -lSDL2_image -lwebpdemux -lwebp -lsharpyuv -lSDL2 $ASS_LIBS $DTS_LIBS "$NUVIO_TPK_ZLIB" \
    -lGLESv2 -ldl -lpthread -lm -lrt
  echo "  $(ls -la /work/$NUVIO_TPK_SAIDA/libnuvio.so | awk "{print \$5}") bytes"
  if [ -n "$DTS_LIBS" ]; then echo "  DTS/TrueHD -> AC3: FFmpeg ligado (avcodec $(sed -n "s/^#define LIBAVCODEC_VERSION_MAJOR *//p" /dts/include/libavcodec/version_major.h))"
  else echo "  DTS/TrueHD -> AC3: SEM FFmpeg (NV_TPK_SEM_DTS=1): DTS/TrueHD seguem mudos"; fi
  "$OBJDUMP" -T /work/$NUVIO_TPK_SAIDA/libnuvio.so | grep -oE "GLIBC_[0-9.]+" | sort -uV | tail -1 | sed "s/^/  glibc minima: /"
  sh /work/tools/tpk/check-glibc.sh /work/$NUVIO_TPK_SAIDA/libnuvio.so
  "$OBJDUMP" -p /work/$NUVIO_TPK_SAIDA/libnuvio.so | grep NEEDED
  "$OBJDUMP" -T /work/$NUVIO_TPK_SAIDA/libnuvio.so | grep -E " nv_tpk_" | awk "{print \"  exporta \" \$NF}"
  "$READELF" -V /work/$NUVIO_TPK_SAIDA/libnuvio.so >/dev/null
  # Todo [DllImport("libnuvio.so")] do host tem de estar EXPORTADO (-fvisibility=hidden
  # esconde o que nao leva visibility("default"): EntryPointNotFoundException em
  # "apps-init" em 8 TVs da 1.7.4).
  for f in $(grep -rhoE "DllImport\(\"libnuvio.so\"\)\] static extern [a-z]+ nv_[a-z0-9_]+" tizen-tpk/*.cs tizen-tpk/NuvioTpk40/*.cs | awk "{print \$NF}" | sort -u); do
    "$OBJDUMP" -T /work/$NUVIO_TPK_SAIDA/libnuvio.so | grep -qE " $f\$" || { echo "libnuvio.so nao exporta $f (falta visibility default?)" >&2; exit 1; }
  done

  echo "[1b/3] libnuvio-tpk40.so (Tizen 4/5: -DNV_TPK40, sem TLS, com DT_HASH)"
  # So as unidades que citam NV_TPK40 sao recompiladas; as demais sao os MESMOS
  # objetos da .so de cima. O link ganha --hash-style=both para o carregador
  # de ELF do Program40.cs achar o DT_HASH (o padrao do gcc daqui e so GNU_HASH).
  # p2pmotor_motor.c entra sempre aqui: o 4/5 NUNCA leva o motor (a UEP barra
  # .so de arquivo), entao ele e recompilado SEM -DNV_P2P_MOTOR (sem P2P_CFLAGS).
  # Quem cita NV_DTS_FFMPEG tambem: por padrao sai sem ele; o experimento o habilita.
  # Sources using rede_teto expand to rede_teto_ptr() under NV_TPK40 to avoid TLS.
  SOURCES40=$({ grep -lE "NV_TPK40|NV_DTS_FFMPEG|rede_teto" src/*.c src/dts/*.c; echo src/p2pmotor_motor.c; } | sort -u | grep -v "src/video_tizen.c")
  DTS40_CFLAGS=""; DTS40_LIBS=""
  if [ "${NV_TPK40_DTS_EXPERIMENTAL:-}" = 1 ]; then
    [ -n "$DTS_LIBS" ] || { echo "Experimental TPK40 requires FFmpeg" >&2; exit 1; }
    DTS40_CFLAGS="$DTS_CFLAGS -DNV_TPK40_DTS_EXPERIMENTAL"; DTS40_LIBS="$DTS_LIBS"
  fi
  make -s -f tools/native-objects.mk -j "$NUVIO_BUILD_JOBS" CC="${CC:-gcc}" OBJDIR="$O40" SOURCES="$SOURCES40" \
    NATIVE_FLAGS="$FLAGS -DNV_TPK40 $DTS40_CFLAGS @/tmp/flags -I/deps/include -I/deps/include/SDL2"
  OBJ40=""
  for f in $ORDER; do
    if printf "%s\n" "$SOURCES40" | grep -qxF "$f"; then OBJ40="$OBJ40 $O40/${f%.c}.o"; else OBJ40="$OBJ40 $O/${f%.c}.o"; fi
  done
  "${CC:-gcc}" -shared -o /work/$NUVIO_TPK_SAIDA/libnuvio-tpk40.so $OBJ40 -Wl,--no-undefined \
    -Wl,-soname,libnuvio.so -Wl,--exclude-libs,ALL -Wl,--hash-style=both \
    -L/deps/lib -lSDL2_ttf -lSDL2_image -lwebpdemux -lwebp -lsharpyuv -lSDL2 $ASS_LIBS $DTS40_LIBS "$NUVIO_TPK_ZLIB" \
    -lGLESv2 -ldl -lpthread -lm -lrt
  echo "  $(ls -la /work/$NUVIO_TPK_SAIDA/libnuvio-tpk40.so | awk "{print \$5}") bytes"
  # CONFERENCIA que o carregador de ELF do host exige (ele recusa o contrario):
  L40=/work/$NUVIO_TPK_SAIDA/libnuvio-tpk40.so
  if "$READELF" -lW "$L40" | grep -qE "^\s*TLS\s"; then
    echo "libnuvio-tpk40.so tem segmento PT_TLS: sobrou _Thread_local em algum lugar" >&2; exit 1; fi
  if "$READELF" -rW "$L40" | grep -qE "R_ARM_TLS_"; then
    echo "libnuvio-tpk40.so tem relocacao de TLS:" >&2; "$READELF" -rW "$L40" | grep -E "R_ARM_TLS_" | head >&2; exit 1; fi
  if "$READELF" -sW --dyn-syms "$L40" | grep -q "__tls_get_addr"; then
    echo "libnuvio-tpk40.so ainda chama __tls_get_addr" >&2; exit 1; fi
  if ! "$READELF" -dW "$L40" | grep -qE "\(HASH\)"; then
    echo "libnuvio-tpk40.so sem DT_HASH (o link ignorou --hash-style=both?)" >&2; exit 1; fi
  echo "  sem PT_TLS, sem R_ARM_TLS_*, sem __tls_get_addr, com DT_HASH: ok"
  sh /work/tools/tpk/check-glibc.sh "$L40"
  "$READELF" -rW "$L40" | grep -oE "R_ARM_[A-Z0-9_]+" | sort | uniq -c | sed "s/^/  reloc /"
  # O carregador ELF (Program40.cs, ContaRelocs) aplica SO estes tipos e recusa a lib inteira
  # por qualquer outro: numa TV em que o memfd falha, o app nem abriria.
  RUIM=$("$READELF" -rW "$L40" | grep -oE "R_ARM_[A-Z0-9_]+" | sort -u | grep -vxE "R_ARM_(NONE|ABS32|GLOB_DAT|JUMP_SLOT|RELATIVE)" || true)
  if [ -n "$RUIM" ]; then
    echo "libnuvio-tpk40.so tem relocacao que o carregador ELF do 4/5 nao aplica: $(echo $RUIM)" >&2
    echo "(se veio do FFmpeg: NV_TPK40_DTS_EXPERIMENTAL=0 gera o 4/5 sem ele)" >&2; exit 1; fi
  echo "  relocacoes: so os tipos que o carregador ELF aplica: ok"
  if "$READELF" -dW "$L40" | grep -qE "\(TEXTREL\)"; then echo "  aviso: libnuvio-tpk40.so tem DT_TEXTREL"; else echo "  sem DT_TEXTREL"; fi
  # O QUE O FFMPEG PEDE A MAIS DA LIBC DA TV. A libc do Tizen 4/5 e anterior a 2.27 (nao tem
  # memfd_create: Program40.cs chama a syscall), a daqui e a 2.28, e o carregador ELF resolve
  # simbolo por NOME: funcao que so existe em libc nova nao se resolve la e o app nao abre.
  # Para comparar, a mesma lib e ligada SEM o FFmpeg (como foi para as TVs ate 11/2026), so
  # para ler o que ela importa. O que o FFmpeg soma e listado, e a build FALHA se algo for de
  # GLIBC_2.25 em diante. Excecao: as cinco de matematica que a 2.27 so reversionou (o nome
  # existe desde sempre, e o carregador ELF nao olha versao).
  if [ -n "$DTS40_LIBS" ]; then
    O40S=/tmp/o40s
    SEMFF=$(grep -lE "NV_DTS_FFMPEG" src/*.c src/dts/*.c | sort -u)
    make -s -f tools/native-objects.mk -j "$NUVIO_BUILD_JOBS" CC="${CC:-gcc}" OBJDIR="$O40S" SOURCES="$SEMFF" \
      NATIVE_FLAGS="$FLAGS -DNV_TPK40 @/tmp/flags -I/deps/include -I/deps/include/SDL2"
    OBJS=""
    for f in $ORDER; do
      if printf "%s\n" "$SEMFF" | grep -qxF "$f"; then OBJS="$OBJS $O40S/${f%.c}.o"
      elif printf "%s\n" "$SOURCES40" | grep -qxF "$f"; then OBJS="$OBJS $O40/${f%.c}.o"
      else OBJS="$OBJS $O/${f%.c}.o"; fi
    done
    "${CC:-gcc}" -shared -o /tmp/libnuvio-tpk40-semff.so $OBJS -Wl,--no-undefined \
      -Wl,-soname,libnuvio.so -Wl,--exclude-libs,ALL -Wl,--hash-style=both \
      -L/deps/lib -lSDL2_ttf -lSDL2_image -lwebpdemux -lwebp -lsharpyuv -lSDL2 $ASS_LIBS "$NUVIO_TPK_ZLIB" \
      -lGLESv2 -ldl -lpthread -lm -lrt
    "$READELF" --dyn-syms -W /tmp/libnuvio-tpk40-semff.so | awk "\$7 == \"UND\" && \$8 != \"\" {print \$8}" | sort -u > /tmp/imp-sem
    "$READELF" --dyn-syms -W "$L40" | awk "\$7 == \"UND\" && \$8 != \"\" {print \$8}" | sort -u > /tmp/imp-com
    NOVOS=$(comm -13 /tmp/imp-sem /tmp/imp-com)
    echo "  sem FFmpeg a lib do 4/5 teria $(ls -la /tmp/libnuvio-tpk40-semff.so | awk "{print \$5}") bytes e $(grep -c . /tmp/imp-sem) importacoes; libc mais nova pedida: $(grep -oE "GLIBC_[0-9.]+" /tmp/imp-sem | sort -uV | tail -1)"
    echo "  com FFmpeg: $(grep -c . /tmp/imp-com) importacoes; libc mais nova pedida: $(grep -oE "GLIBC_[0-9.]+" /tmp/imp-com | sort -uV | tail -1)"
    echo "  o FFmpeg soma $(printf "%s\n" "$NOVOS" | grep -c . || true) importacao(oes):"
    printf "%s\n" "$NOVOS" | grep . | sed "s/^/    + /" || true
    RUINS=""
    for s in $NOVOS; do
      case "$s" in *@GLIBC_*) ;; *) continue ;; esac
      n=${s%%@*}; v=${s##*@GLIBC_}
      case "$n" in powf|expf|logf|exp2f|log2f) echo "    aviso: $s (so reversionada; o nome existe na libc antiga)"; continue ;; esac
      if [ "$(printf "%s\n%s\n" "$v" 2.24 | sort -V | tail -1)" != 2.24 ]; then RUINS="$RUINS $s"; fi
    done
    if [ -n "$RUINS" ]; then
      echo "o FFmpeg faz a libnuvio-tpk40.so pedir funcao de libc mais nova que a das TVs Tizen 4/5:$RUINS" >&2
      echo "(NV_TPK40_DTS_EXPERIMENTAL=0 gera o 4/5 sem ele)" >&2; exit 1; fi
    echo "  o FFmpeg nao pede funcao de libc mais nova que a das TVs 4/5: ok"
  fi
  "$OBJDUMP" -T "$L40" | grep -E " nv_tpk" | awk "{print \"  exporta \" \$NF}"
  # Todo [DllImport("libnuvio.so")] do host tem de estar EXPORTADO (-fvisibility=hidden
  # esconde o que nao leva visibility("default"): EntryPointNotFoundException em
  # "apps-init" em 8 TVs da 1.7.4).
  for f in $(grep -rhoE "DllImport\(\"libnuvio.so\"\)\] static extern [a-z]+ nv_[a-z0-9_]+" tizen-tpk/*.cs tizen-tpk/NuvioTpk40/*.cs | awk "{print \$NF}" | sort -u); do
    "$OBJDUMP" -T "$L40" | grep -qE " $f\$" || { echo "libnuvio-tpk40.so nao exporta $f (falta visibility default?)" >&2; exit 1; }
  done
'

echo "[2/3] host .NET + pacotes"
export DOTNET_ROOT="${DOTNET_ROOT:-$HOME/.dotnet}" PATH="$HOME/.dotnet:$PATH" DOTNET_CLI_TELEMETRY_OPTOUT=1
VER=$(sed -n 's/^NV_VERSAO=//p' "$ENVF")
# A arte e a mesma reduzida do .wgt (tools/tizen-art.sh); fonts/ fica ao lado
# de art/, que e onde o main.c procura.
ARTE=$(bash tools/tizen-art.sh)
rm -f "$SAIDA"/*.tpk
for p in $PACOTES; do
  H=tizen-tpk/$p
  rm -rf "$H/lib" "$H/res"
  mkdir -p "$H/lib" "$H/res" "$H/shared/res"
  # O NuvioTpk40 leva a .so propria (1b/3); o nome dentro do pacote e o mesmo.
  if [ "$p" = NuvioTpk40 ]; then cp "$SAIDA/libnuvio-tpk40.so" "$H/lib/libnuvio.so"
  else
    cp "$SAIDA/libnuvio.so" "$H/lib/"
    # Motor P2P (6+): a .so ao lado da libnuvio.so, aberta por dlopen.
    [ -n "$NV_P2P_DIR" ] && cp "$NV_P2P_DIR/libnuvio_engine.so" "$H/lib/"
  fi
  cp -R "$ARTE" "$H/res/art"
  # Versao EMPACOTADA para a auto-atualizacao (tizen-tpk/Carga.cs): o host so
  # aplica uma libnuvio.so encenada em data/ se ela for mais nova que isto.
  printf '%s' "$VER" > "$H/res/versao.txt"
  cp -R deploy/app/fonts "$H/res/fonts"
  # Avisos de licenca de terceiros (libtorrent, Boost, OpenSSL, nuvio-engine).
  cp -R deploy/app/licencas "$H/res/licencas"
  # FFmpeg do DTS -> AC3 (LGPL): texto da licenca e a procedencia exata, so nos 6+.
  if [ -n "$DTS_VOL" ] && { [ "$p" != NuvioTpk40 ] || [ "${NV_TPK40_DTS_EXPERIMENTAL:-}" = 1 ]; }; then
    mkdir -p "$H/res/licencas/dts"
    cp "$DTS_PREFIX/COPYING.LGPLv2.1" "$DTS_PREFIX/SOURCE.txt" "$H/res/licencas/dts/"
  fi
  # Clipe mudo do canario de audio (#137, Video.PrimeAudio); so o host 6+ usa.
  [ "$p" = NuvioTpk40 ] || cp tizen-tpk/silencio.mp4 "$H/res/"
  cp deploy/app/tizen/icon.png "$H/shared/res/$p.png"
  # Manifesto gerado fora da arvore versionada, tambem em falhas/interrupcoes.
  mkdir -p "$SAIDA/manifests/$p"
  MAN="$RAIZ/$SAIDA/manifests/$p/tizen-manifest.xml"
  sed "s/ version=\"[^\"]*\">/ version=\"$VER\">/" "$H/tizen-manifest.xml" > "$MAN"
  FLAG_TEXTO=""
  if [ "${NUVIO_TPK_TEXTO:-}" = 1 ] && [ "$p" != NuvioTpk40 ]; then
    sed -i.bak "s|<privilege>http://tizen.org/privilege/internet</privilege>|&<privilege>http://tizen.org/privilege/recorder</privilege>|" "$MAN"
    rm -f "$MAN.bak"
    FLAG_TEXTO="-p:NvTextoCanario=1"
  fi
  HOUT="$H/bin/Release"; OUTPUT_FLAG=""; SUFFIX=""
  if [ "${NV_TPK40_DTS_EXPERIMENTAL:-}" = 1 ]; then
    HOUT="$RAIZ/$SAIDA/dotnet"; OUTPUT_FLAG="-p:OutputPath=$HOUT/"; SUFFIX="-experimental-dts"
  fi
  [ ! -d "$HOUT" ] || find "$HOUT" -type f -name '*.tpk' -delete
  dotnet build "$H/$p.csproj" -c Release -nologo -v q -p:TizenManifestFile="$MAN" ${OUTPUT_FLAG:+"$OUTPUT_FLAG"} $FLAG_TEXTO
  TPK=$(find "$HOUT" -name '*.tpk' | head -1)
  [ -n "$TPK" ] || { echo "$p: dotnet nao gerou .tpk" >&2; exit 1; }
  cp "$TPK" "$SAIDA/Nuvio-$VER-$p$SUFFIX${NUVIO_TPK_TEXTO:+-texto}.tpk"
done

echo "[3/3] conferindo"
for T in "$SAIDA"/*.tpk; do
  L=$(unzip -l "$T")
  # Consumir a lista inteira: grep -q fecha cedo e SIGPIPE mascara o match
  # sob pipefail quando o pacote tem muitas entradas.
  if unzip -Z1 "$T" | grep -E '(^|/)(conta-[^/]*|discord-p[^/]*|jellyfin-p[^/]*|emby-p[^/]*|plex-p[^/]*|srvidx-p[^/]*)\.txt(\.tmp)?$' >/dev/null; then
    echo "tpk.sh: $T leva arquivo privado da conta — abortado" >&2; exit 1
  fi
  grep -qE " lib/libnuvio.so$" <<<"$L" || { echo "$T sem lib/libnuvio.so" >&2; exit 1; }
  grep -qE " res/art/" <<<"$L" || { echo "$T sem res/art" >&2; exit 1; }
  for f in abertura.jpg login-fundo.jpg login-veus.jpg login-logo.png logo-novo-marca.png logo-classico.png; do
    grep -qE " res/art/marcas/$f$" <<<"$L" || { echo "$T sem res/art/marcas/$f" >&2; exit 1; }
  done
  grep -qE " res/licencas/p2p-avisos.txt$" <<<"$L" || { echo "$T sem res/licencas/p2p-avisos.txt" >&2; exit 1; }
  # Com FFmpeg ligado, todo 6+ leva o aviso LGPL dele; o 4/5, nunca.
  case "$T" in
    *-NuvioTpk40.tpk|*-NuvioTpk40-experimental-dts.tpk) if [ "${NV_TPK40_DTS_EXPERIMENTAL:-}" = 1 ]; then
        for f in COPYING.LGPLv2.1 SOURCE.txt; do
          grep -qE " res/licencas/dts/$f$" <<<"$L" || { echo "$T sem aviso FFmpeg $f" >&2; exit 1; }
        done
      else
        ! grep -qE " res/licencas/dts/" <<<"$L" || { echo "$T leva aviso FFmpeg sem FFmpeg" >&2; exit 1; }
      fi ;;
    *) if [ -n "$DTS_VOL" ]; then
         grep -qE " res/licencas/dts/COPYING.LGPLv2.1$" <<<"$L" || { echo "$T sem res/licencas/dts/COPYING.LGPLv2.1 (FFmpeg ligado)" >&2; exit 1; }
       fi ;;
  esac
  # Motor pedido (pasta achada) => TODO .tpk 6+ tem de levar a .so dele; o 4/5, nunca.
  case "$T" in
    *-NuvioTpk40.tpk|*-NuvioTpk40-experimental-dts.tpk) ! grep -qE " lib/libnuvio_engine.so$" <<<"$L" || { echo "$T leva o motor P2P (o 4/5 nao pode)" >&2; exit 1; } ;;
    *) if [ -n "$NV_P2P_DIR" ]; then
         grep -qE " lib/libnuvio_engine.so$" <<<"$L" || { echo "$T sem lib/libnuvio_engine.so (motor P2P configurado)" >&2; exit 1; }
       fi ;;
  esac
  echo "  $T ($(du -h "$T" | cut -f1))"
done
# O NuvioTpk40 tem de levar a .so SEM TLS, e os outros a de sempre (bytes iguais).
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tpk-stage.XXXXXXXX"); trap 'rm -rf "$D" "$ENVF"' EXIT
for T in "$SAIDA"/*.tpk; do
  unzip -qo "$T" lib/libnuvio.so -d "$D/$(basename "$T" .tpk)"
  case "$T" in
    *-NuvioTpk40.tpk|*-NuvioTpk40-experimental-dts.tpk) cmp -s "$D/$(basename "$T" .tpk)/lib/libnuvio.so" "$SAIDA/libnuvio-tpk40.so" || { echo "$T nao leva a libnuvio-tpk40.so" >&2; exit 1; } ;;
    *) cmp -s "$D/$(basename "$T" .tpk)/lib/libnuvio.so" "$SAIDA/libnuvio.so" || { echo "$T nao leva a libnuvio.so comum" >&2; exit 1; } ;;
  esac
done
echo "  NuvioTpk40 leva a libnuvio-tpk40.so; os outros a libnuvio.so comum"
if [ -n "$CANARIO" ]; then
  mkdir -p "$SAIDA/$CANARIO"
  rm -f "$SAIDA/$CANARIO"/*.tpk
  for T in "$SAIDA"/*.tpk; do
    cp "$T" "$SAIDA/$CANARIO/$(basename "$T" .tpk)-$CANARIO.tpk"
  done
  ls -la "$SAIDA/$CANARIO"
fi

if [ "${NV_TPK40_DTS_EXPERIMENTAL:-}" = 1 ]; then
  echo "Experimental TPK40 artifacts: $SAIDA (no update attachments generated)"
  exit 0
fi

# ANEXO DA AUTO-ATUALIZACAO. A release publica ESTA .so (mesma dos quatro
# pacotes) com o sufixo que src/atualizacao.c (acharSo) procura; o GitHub anexa
# o `digest` sha256, que e a barreira de seguranca do staging. Sem este anexo na
# release, o app simplesmente nao oferece a auto-atualizacao (cai na pagina).
cp "$SAIDA/libnuvio.so" "$SAIDA/libnuvio-$VER-tpk-arm.so"
echo "  $SAIDA/libnuvio-$VER-tpk-arm.so (anexo de auto-atualizacao; suba na release)"
# O 4/5 roda a lib SEM TLS (libnuvio-tpk40.so): anexo proprio, que so o host
# 4/5 procura (atualizacao.c com NV_TPK40). Baixar a comum ali quebraria o
# carregador ELF, que recusa PT_TLS.
cp "$SAIDA/libnuvio-tpk40.so" "$SAIDA/libnuvio-$VER-tpk40-arm.so"
echo "  $SAIDA/libnuvio-$VER-tpk40-arm.so (anexo de auto-atualizacao do 4/5)"
