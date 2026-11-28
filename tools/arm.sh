#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Compila para ARM e instala na TV por COPIA DIRETA. Ciclo completo (~30s).
#
#   bash tools/arm.sh            # compila, copia, confere e lanca
#   bash tools/arm.sh --build    # so compila
#   bash tools/arm.sh --ipk      # tambem gera o .ipk (para distribuir)
#   bash tools/arm.sh --ipk --build
#                                # gera o .ipk e PARA: nao toca na TV. E o modo
#                                # para empacotar uma variante (webos3, alto
#                                # cache) sem derrubar o que esta instalado.
#   bash tools/arm.sh --high-cache [--ipk|--build]   (--alto-cache ainda vale)
#                                # variante ALTO CACHE: orcamento de texturas
#                                # cravado em 300 MB (NV_TEX_MB_FIXO), para TV
#                                # com muita RAM. O .ipk sai com sufixo
#                                # -highcache e o titulo carimbado diz "high
#                                # cache". A build comum decide o orcamento no
#                                # arranque pela RAM (ver orcamentoMB em
#                                # src/tex_cache.c).
#
# NAO usa o appInstallService, e a razao esta escrita no ponto do envio: ele
# responde sucesso e nao troca o binario.
#
# A imagem vem de tools/Dockerfile:
#   docker build --platform linux/arm64 -t nuvio-webos-sdk tools/
#
# -ldl e obrigatorio: video.c abre libluna-service2 por dlopen. A linha de
# compilacao do runbook antigo nao tinha, e o link falhava em 'dlsym@@GLIBC_2.4'.
#
# NAO acrescente -lcurl. rede.c abre libcurl por dlopen em execucao, tentando
# so.5 e depois so.4. Linkar curl cria dependencia rigida na libcurl.so.4 do
# SDK, e a TV so tem /usr/lib/libcurl.so.5 — o binario nem inicia, com
# "libcurl.so.4 => not found" e nenhuma mensagem visivel na tela.
set -e
cd "$(dirname "$0")/.." && source tools/ctr.sh

TV_IP="${NUVIO_TV_IP:-192.168.1.32}"
TV_PASS="${NUVIO_TV_PASS:-alpine}"
APP_ID="space.nuvio.native.legacy"
ARES="${NUVIO_ARES_PACKAGE:-../NuvioWeb-0.3.38-beta/node_modules/.bin/ares-package}"
# Use ctr_run / ctr_build helpers instead (see tools/ctr.sh)
BUILD_PLATFORM="${NUVIO_BUILD_PLATFORM:-linux/arm64}"
SDK_IMAGE="${NUVIO_SDK_IMAGE:-nuvio-webos-sdk}"
# DTS (PR #259): o FFmpeg mora na IMAGEM. Por padrao a build exige a
# conversao e falha se o FFmpeg estiver ausente; reconstrua a imagem nesse caso.
# NUVIO_DTS_FFMPEG=0 compila sem conversao; auto consulta a imagem e permite
# compilar sem ela quando o FFmpeg nao estiver disponivel.
DTS_ENABLED="${NUVIO_DTS_FFMPEG:-1}"
case "$DTS_ENABLED" in 0|1|auto) ;; *) echo 'NUVIO_DTS_FFMPEG deve ser 0, 1 ou auto' >&2; exit 2;; esac
if [ "$DTS_ENABLED" = auto ]; then
  if ctr_run --rm --platform "$BUILD_PLATFORM" "$SDK_IMAGE" \
       sh -c 'test -f "${NUVIO_DTS_ROOT:-/opt/nuvio-dts}/include/libavcodec/avcodec.h"' 2>/dev/null; then
    DTS_ENABLED=1
  else
    DTS_ENABLED=0
    echo "==> ATENCAO: a imagem $SDK_IMAGE nao tem o FFmpeg do DTS; build SEM a conversao de DTS"
    echo "    (docker build --platform linux/arm64 -t $SDK_IMAGE tools/  para incluir)"
  fi
fi

# --high-cache pode vir antes ou depois de --build/--ipk. So muda uma -D e os
# nomes; o codigo e o mesmo — e por isso a variante nao precisa de branch.
VARIANTE=""
if [ "$1" = "--alto-cache" ] || [ "$1" = "--high-cache" ]; then shift; VARIANTE="highcache"; fi
if [ "$2" = "--alto-cache" ] || [ "$2" = "--high-cache" ]; then set -- "$1"; VARIANTE="highcache"; fi
if [ "$3" = "--alto-cache" ] || [ "$3" = "--high-cache" ]; then set -- "$1" "$2"; VARIANTE="highcache"; fi
if [ "$VARIANTE" = "highcache" ]; then
  export NUVIO_EXTRA_CFLAGS="${NUVIO_EXTRA_CFLAGS:-} -DNV_TEX_MB_FIXO=300"
  echo "==> variante ALTO CACHE (300 MB de texturas)"
fi

# Diagnostic build only: NUVIO_BUFFER_DIAG=1 adds -DNV_HTTP_BUFFER_DIAG
# for sampled [range-diag] network lines. Off by default. Saved buffer/RAM
# controls and the GREEN shortcut work in ordinary webOS release builds.
if [ "${NUVIO_BUFFER_DIAG:-0}" = 1 ]; then
  export NUVIO_EXTRA_CFLAGS="${NUVIO_EXTRA_CFLAGS:-} -DNV_HTTP_BUFFER_DIAG"
  echo "==> variante DIAG DE BUFFER (NV_HTTP_BUFFER_DIAG)"
fi

echo "==> compilando para ARM"
# A configuracao do servidor entra por VARIAVEL DE AMBIENTE e os -D sao montados
# dentro do container. Passa-los na linha de `sh -c` exigiria aspas dentro de
# aspas e o erro seria MUDO: a macro chega vazia, o binario compila, instala,
# abre — e a tela de login diz "pacote montado sem servidor". Foi o que
# aconteceu no primeiro deploy desta funcionalidade.
# Uma limpeza SO, com tudo dentro: `trap` nao acumula — um segundo `trap ... EXIT`
# substitui o primeiro, e o arquivo com a chave anonima ficaria para tras em
# /tmp toda vez que o modo --ipk fosse usado.
LIXO=""
limpar() { [ -n "$LIXO" ] && rm -rf $LIXO; }
trap limpar EXIT
# All ARM modes share the soft-float Rust core; =0 retains the C parser.
RUST_MKVCORE="${NUVIO_RUST_MKVCORE:-1}"
RUST_VOL=()
if [ "$RUST_MKVCORE" = 1 ]; then
  RUST_PERSONALITY=0
  if [ "${NUVIO_DV7:-1}" = 1 ] && [ "$DTS_ENABLED" = 1 ]; then RUST_PERSONALITY=1; fi
  RUST_LIB=$(NUVIO_RUST_EXTERNAL_PERSONALITY="$RUST_PERSONALITY" CARGO_NET_OFFLINE=true bash tools/rust-mkvcore.sh armv7-unknown-linux-gnueabi)
  RUST_VOL=(-v "$RUST_LIB:/tmp/libmkvcore.a:ro")
  # The container has no cargo: build the DV7 converter here with the same toolchain.
  if [ "$RUST_PERSONALITY" = 1 ]; then
    (export RUSTUP_HOME="${RUSTUP_HOME:-/Volumes/ExternalSSD/rust/rustup}" CARGO_HOME="${CARGO_HOME:-/Volumes/ExternalSSD/rust/cargo}"
     export PATH="$CARGO_HOME/bin:$PATH" NUVIO_DV7_TARGET=armv7-unknown-linux-gnueabi
     bash tools/build-dv7.sh >&2)
  fi
  export NUVIO_EXTRA_CFLAGS="${NUVIO_EXTRA_CFLAGS:-} -DNV_RUST_MKVCORE"
fi
ENVF=$(mktemp "${TMPDIR:-/tmp}/nuvio-arm-env.XXXXXXXX"); LIXO="$LIXO $ENVF"
tools/env.sh --env-file "$ENVF"
# NUVIO_EXTRA_CFLAGS: bandeiras a mais para uma build de teste, sem tocar no
# codigo. Nasceu para o -DNV_PEDIR_4K do issue #28, que so existe para uma
# pessoa medir numa TV que nao temos aqui.
#
# VAI POR -e E NAO PELO ENV-FILE. O env-file e lido pela conferencia logo
# abaixo, que exige encontrar o VALOR de cada chave dentro do binario — e uma
# bandeira de compilacao nao e uma string do binario. Posta la, ela derrubava a
# build com "ABORTADO: NUVIO_EXTRA_CFLAGS nao entrou no binario ARM", que e a
# guarda funcionando sobre a coisa errada.
# Motor P2P embutido (src/p2pmotor.h): a pasta <raiz>/arm e a de trabalho de
# tools/p2p-motor/build-arm.sh (nuvio-engine + libtorrent + OpenSSL ja
# compilados para ARM), achada por tools/p2p-motor/pasta.sh (NUVIO_P2P_MOTOR,
# ou a pasta padrao; =none compila sem). Incompleta = erro.
. tools/p2p-motor/pasta.sh
nv_p2p_resolver arm
P2P_VOL=""
[ -n "$NV_P2P_DIR" ] && P2P_VOL="-v $NV_P2P_DIR:/p2p"
DTS_ENV=()
if [ -n "${NUVIO_DTS_ROOT:-}" ]; then DTS_ENV=(-e "NUVIO_DTS_ROOT=$NUVIO_DTS_ROOT"); fi
ctr_run --rm --platform "$BUILD_PLATFORM" --env-file "$ENVF" \
  -e NUVIO_P2P_MOTOR="${NV_P2P_DIR:+1}" $P2P_VOL \
  -e NUVIO_BUILD_JOBS="${NUVIO_BUILD_JOBS:-3}" \
  -e NUVIO_RUST_MKVCORE="$RUST_MKVCORE" "${RUST_VOL[@]}" \
  -e NUVIO_SDK_ID="$(ctr_image_inspect "$SDK_IMAGE"):$NV_P2P_DIR" \
  -e CCACHE_DIR=/work/build/ccache-arm \
  -e NUVIO_EXTRA_CFLAGS="${NUVIO_EXTRA_CFLAGS:-}" \
  -e NUVIO_ASS_LIBASS="${NUVIO_ASS_LIBASS:-1}" \
  -e NUVIO_DTS_FFMPEG="$DTS_ENABLED" \
  -e NUVIO_DV7="${NUVIO_DV7:-1}" \
  "${DTS_ENV[@]}" \
  -v "$PWD":/work:z "$SDK_IMAGE" bash -c '
  set -e
  SR=$NUVIO_SYSROOT
  RUST_LIBS=""
  if [ "$NUVIO_RUST_MKVCORE" = 1 ]; then RUST_LIBS=/tmp/libmkvcore.a; fi
  ASS=$NUVIO_ASS_ROOT
  ASS_CFLAGS=""
  ASS_LIBS=""
  if [ "${NUVIO_ASS_LIBASS:-1}" = "1" ]; then
    [ -f "$ASS/include/ass/ass.h" ] || { echo "libass ARM ausente na imagem; reconstrua tools/Dockerfile ou use NUVIO_ASS_LIBASS=0" >&2; exit 2; }
    # -DNV_ASS_NOVO: the new subtitle engine (src/assperf.h), as on the .tpk.
    # It wants the hybrid libass (ASS_NV_API); an image built before
    # 25/11/2026 still has stock 0.17.5 and gets the engine without the NEON
    # engine, blur threads, dialogue opacity or split render.
    ASS_CFLAGS="-DNV_ASS_LIBASS -DNV_ASS_NOVO -I$ASS/include"
    if [ ! -f "$ASS/lib/.libass-hybrid" ]; then
      echo "==> ATENCAO: libass da imagem nao e o hibrido (tools/Dockerfile de 25/11/2026); reconstrua: docker build --platform linux/arm64 -t nuvio-webos-sdk tools/" >&2
    fi
    ASS_LIBS="-L$ASS/lib -Wl,--start-group -lass -lharfbuzz -lfribidi -lfreetype -Wl,--end-group"
  fi
  DTS_CFLAGS=""
  DTS_LIBS=""
  if [ "${NUVIO_DTS_FFMPEG:-1}" = "1" ]; then
    DTS=${NUVIO_DTS_ROOT:-/opt/nuvio-dts}
    [ -f "$DTS/include/libavcodec/avcodec.h" ] || { echo "FFmpeg DTS ausente; reconstrua tools/Dockerfile ou use NUVIO_DTS_FFMPEG=0" >&2; exit 2; }
    # Headers alone also accept old SDKs missing the DV audio decoders.
    # Fail even in auto mode once FFmpeg was found; never silently drop DV.
    sh tools/check-dts-ffmpeg.sh "$DTS"
    DTS_CFLAGS="-DNV_DTS_FFMPEG -DNV_DTS_WEBOS_RECOVERY -I$DTS/include"
    DTS_LIBS="-L$DTS/lib -Wl,--start-group -lavformat -lavcodec -lswresample -lavutil -Wl,--end-group -lz -lpthread -lm"
  fi
  DV7_LIBS=""
  if [ "${NUVIO_DV7:-1}" = 1 ] && [ "${NUVIO_DTS_FFMPEG:-1}" = 1 ]; then
    export NUVIO_DV7_TARGET=armv7-unknown-linux-gnueabi
    [ -f build/dv7/libnuvio_dv7.a ] || bash tools/build-dv7.sh
    DTS_CFLAGS="$DTS_CFLAGS -DNV_DV7_CONVERSION -DNV_MP4_BD_TEST"
    DV7_LIBS="build/dv7/libnuvio_dv7.a -ldl -lpthread -lm -lrt -Wl,-Bstatic -latomic -Wl,-Bdynamic -static-libgcc"
  fi
  # -DNV_WEBOS: a identidade do alvo tem que vir daqui, porque o compilador
  # webos define __linux__ igual a qualquer Linux e a toolchain nao tem macro
  # propria (src/ajustes.c separa o locale da TV por ela, como NV_TPK e
  # NV_ANDROID fazem nos outros alvos).
  P2P_CFLAGS=""
  P2P_LIBS=""
  if [ "${NUVIO_P2P_MOTOR:-}" = "1" ]; then
    P2P_CFLAGS="-DNV_P2P_MOTOR -I/p2p/nuvio-engine/include"
    # C++, libatomic e libgcc estaticos: o firmware da TV tem libstdc++ de outra
    # versao (ou nenhuma), e libatomic.so.1 nao e garantida.
    P2P_LIBS="/p2p/build-arm/libnuvio_engine.a /p2p/build-arm/_deps/nuvio_libtorrent-build/libtorrent-rasterbar.a $SR/usr/lib/libssl.a $SR/usr/lib/libcrypto.a -static-libgcc -Wl,-Bstatic -lstdc++ -latomic -Wl,-Bdynamic -lrt -Wl,--gc-sections"
  fi
  # #297: p2pmotor.c vai num objeto proprio com -D_FILE_OFFSET_BITS=64. O webOS
  # e ARM de 32 bits: sem a flag o lstat/readdir falham (EOVERFLOW) num arquivo
  # de torrent acima de 2 GB e o cache nunca era contado nem apagado. So este
  # arquivo: o header dele so expoe tipos de largura fixa (uint64_t), entao o
  # resto do binario segue sem a flag. O _Static_assert do .c barra o esquecimento.
  CC="arm-webos-linux-gnueabi-gcc"
  if command -v ccache >/dev/null 2>&1; then CC="ccache $CC"; fi
  $CC -c src/p2pmotor.c -o /tmp/p2pmotor.o -O2 -DNV_WEBOS -D_FILE_OFFSET_BITS=64 $NUVIO_EXTRA_CFLAGS $P2P_CFLAGS \
    -I$SR/usr/include -I$SR/usr/include/SDL2
  printf "%s\n" -O2 -DNV_WEBOS $NUVIO_EXTRA_CFLAGS $ASS_CFLAGS $P2P_CFLAGS $DTS_CFLAGS \
    -I$SR/usr/include -I$SR/usr/include/SDL2 > /tmp/arm-flags
  for k in NV_SUPABASE_URL NV_SUPABASE_ANON_KEY NV_TV_LOGIN_BASE NV_TRAKT_CLIENT_ID \
           NV_TRAKT_CLIENT_SECRET NV_SIMKL_CLIENT_ID NV_SIMKL_APP NV_TMDB_API_KEY NV_SEEKR_API_KEY \
           NV_REC_URL NV_LOGLINK_TOKEN NV_DISCORD_CLIENT_ID NV_VERSAO; do
    v=${!k:-}
    v=$(printf "%s" "$v" | sed "s/[\\\\\"]/\\\\&/g")
    printf "%s\n" "\"-D$k=\\\"$v\\\"\""
  done >> /tmp/arm-flags
  KEY=$( { cat /tmp/arm-flags; sha256sum tools/arm.sh tools/native-objects.mk; printf "%s" "$NUVIO_SDK_ID"; } | sha256sum | cut -d" " -f1)
  OBJDIR="build/arm-objects/$KEY"
  SOURCES=$(ls src/*.c src/dts/*.c | grep -v "^src/p2pmotor\.c$")
  make -s -f tools/native-objects.mk -j "$NUVIO_BUILD_JOBS" CC="$CC" \
    OBJDIR="$OBJDIR" SOURCES="$SOURCES" NATIVE_FLAGS=@/tmp/arm-flags
  if command -v ccache >/dev/null 2>&1; then ccache -s; fi
  OBJECTS=()
  for f in $(ls src/*.c | grep -v "^src/p2pmotor\.c$") src/dts/*.c; do
    OBJECTS+=("$OBJDIR/${f%.c}.o")
  done
  arm-webos-linux-gnueabi-gcc "${OBJECTS[@]}" /tmp/p2pmotor.o -o nuvio-proto.arm -O2 -DNV_WEBOS $NUVIO_EXTRA_CFLAGS $ASS_CFLAGS $P2P_CFLAGS $DTS_CFLAGS \
    -DNV_SUPABASE_URL="\"$NV_SUPABASE_URL\"" \
    -DNV_SUPABASE_ANON_KEY="\"$NV_SUPABASE_ANON_KEY\"" \
    -DNV_TV_LOGIN_BASE="\"$NV_TV_LOGIN_BASE\"" \
    -DNV_TRAKT_CLIENT_ID="\"$NV_TRAKT_CLIENT_ID\"" \
    -DNV_TRAKT_CLIENT_SECRET="\"$NV_TRAKT_CLIENT_SECRET\"" \
    -DNV_SIMKL_CLIENT_ID="\"$NV_SIMKL_CLIENT_ID\"" \
    -DNV_SIMKL_APP="\"$NV_SIMKL_APP\"" \
    -DNV_TMDB_API_KEY="\"$NV_TMDB_API_KEY\"" \
    -DNV_SEEKR_API_KEY="\"$NV_SEEKR_API_KEY\"" \
    -DNV_REC_URL="\"$NV_REC_URL\"" \
    -DNV_LOGLINK_TOKEN="\"${NV_LOGLINK_TOKEN:-}\"" \
    -DNV_DISCORD_CLIENT_ID="\"${NV_DISCORD_CLIENT_ID:-}\"" \
    -DNV_VERSAO="\"$NV_VERSAO\"" \
    -I$SR/usr/include -I$SR/usr/include/SDL2 \
    $RUST_LIBS -lSDL2 -lSDL2_image -lSDL2_ttf -lGLESv2 -lEGL $P2P_LIBS -ldl -lpthread -lz -lm $ASS_LIBS $DTS_LIBS $DV7_LIBS \
    -Wl,--export-dynamic-symbol=pthread_create -Wl,--exclude-libs,ALL
  bash tools/webos-abi-check.sh nuvio-proto.arm
  # #317: --exclude-libs,ALL tira da tabela dinamica tudo o que vem de arquivo
  # .a (FreeType/harfbuzz do libass, libstdc++ do P2P, FFmpeg). Sem ele o ld
  # exportava 178 FT_* (+ TT_RunIns/TT_New_Context) do nosso FreeType 2.13,
  # porque a libfreetype.so do sistema define os mesmos nomes. No webOS 4.0 o
  # SDL_ttf da LG carrega a FreeType 2.6.5 do sistema por dlsym, e as chamadas
  # internas dela (FT_Add_Default_Modules, FT_New_Library...) caiam nas NOSSAS:
  # face com FT_Face_Internal de 2.6.5 (refcount=1 em +0x34) lida pelo nosso
  # tt_glyph_load como incremental_interface -> SIGSEGV addr=0x1 na partida.
  # O pthread_create acima vem de objeto nosso, nao de .a, e segue exportado.
  # src/dts/rt_shim.c: the LG audio sink (KADP_OSA_CreateThread) must bind to
  # our pthread_create, which retries its real-time thread with default
  # attributes instead of letting the firmware crash on EINVAL (LG C9 core).
  rm -rf deploy/app/licenses/dv7
  if [ -n "$DV7_LIBS" ]; then
    mkdir -p deploy/app/licenses/dv7
    cp build/dv7/licenses/* build/dv7/SOURCE.txt build/dv7/Cargo.lock deploy/app/licenses/dv7/
  fi
  mkdir -p deploy/app/lib
  find deploy/app/lib -maxdepth 1 -type f -name "dts-starfish-webos*.so" -delete
  if [ -d deploy/app/licenses/dts ]; then
    find deploy/app/licenses/dts -maxdepth 1 -type f \
      \( -name "COPYING.LGPLv2.1" -o -name "SOURCE.txt" \) -delete
  fi
  if [ "${NUVIO_DTS_FFMPEG:-1}" = "1" ]; then
    bash tools/build-dts-pipeline.sh --in-container --output deploy/app/lib
    mkdir -p deploy/app/licenses/dts
    cp "$DTS/COPYING.LGPLv2.1" "$DTS/SOURCE.txt" deploy/app/licenses/dts/
  fi'

# CONFERE que a configuracao entrou MESMO no binario. Sem isto o unico sintoma
# e a tela de login dizendo que o pacote saiu sem servidor, ja na TV.
# A conferencia checa CADA chave, lendo os VALORES DO ENV-FILE.
#
# Ela ja leu do ambiente do SHELL, e isso a tornava inutil sem parecer: as
# variaveis so existem DENTRO do container (o --env-file as injeta la), entao
# no host todas davam vazias, cada uma caia no "aviso: vazio" e a checagem era
# PULADA. Uma guarda que se auto-desliga e pior que guarda nenhuma, porque
# tranquiliza.
while IFS='=' read -r NOME VALOR; do
  [ -z "$NOME" ] && continue
  if [ -z "$VALOR" ]; then
    echo "    aviso: $NOME vazio em local.properties"
    continue
  fi
  # `--` antes do padrao: um valor comecando por "-" viraria opcao do grep
  # ("grep: unknown --devices option" foi como isso apareceu).
  if ! strings nuvio-proto.arm 2>/dev/null | grep -qF -- "$VALOR"; then
    echo "    ABORTADO: $NOME nao entrou no binario ARM"
    exit 1
  fi
done < "$ENVF"

cp nuvio-proto.arm deploy/app/nuvio-proto

# O .ipk so interessa para DISTRIBUIR (instalar em outra TV, publicar). O ciclo
# de desenvolvimento nao passa por ele — ver a nota abaixo.
#
# EMPACOTA DE UMA COPIA LIMPA, nunca de deploy/app direto. Motivo concreto:
# `ares-package deploy/app` leva a pasta INTEIRA, e art/ tem credencial de
# PESSOA — o token do Trakt, as URLs de addon com a chave do debrid embutida, a
# chave do TMDB e a do mdblist (esta ate com modo 0600, de tao secreta). Um
# .ipk gerado assim entrega tudo isso para quem instalar. Ate a versao com
# login isso nao tinha como ser diferente, porque o app dependia dos arquivos;
# agora ele nao depende mais, e continuar embarcando-os seria so descuido.
#
# ajustes.txt sai pelo mesmo motivo, com dano menor: e a preferencia de LAYOUT
# de quem montou, e ela chegaria como se fosse a de quem instalou.
#
# debrid.txt e a CHAVE de debrid digitada na TV do dono (Ajustes > Integracoes >
# Debrid): "alldebrid=<chave>", "torbox=<chave>"... Credencial de conta paga —
# quem instalasse tocaria torrent na assinatura do dono. fanart.txt (chave
# pessoal) e p2p.txt (IP da rede do dono) tinham a mesma sina e tambem nao
# estavam na lista.
ARQ_DE_PESSOA="trakt.txt addons.txt tmdb.txt mdblist.txt ajustes.txt
               progresso.txt nuvem.txt sessao.txt perfil.txt cliente.txt
               listas.txt guia-fav.txt debrid.txt fanart.txt p2p.txt seekr.txt seekr.txt.tmp"

# UM POR PERFIL, entao o nome nao e fixo: stalker-p1.txt, stalker-p2.txt...
# Estes guardam o MAC do portal IPTV, que autentica a assinatura de quem
# configurou — credencial, do mesmo grau do trakt.txt. A lista acima e por NOME
# e por isso nao os alcanca; um glob proprio alcanca. Ver a licao registrada
# quando o collections.json vazou: lista de exclusao por nome envelhece, e a
# conferencia tem de ser sobre o que NAO PODE SAIR.
# trakt-p*/trakt-fluxo*/simkl*: o vinculo do Trakt e do Simkl passou a ser um
# arquivo POR PERFIL (traktauth.c, simklauth.c) — o trakt.txt da lista de nomes
# acima deixou de alcancar o token quando a pasta de dados cai na da arte.
GLOB_DE_PESSOA="srvidx-p*.txt srvidx-p*.txt.tmp livetv-contas-p*.txt epg-conta-*.* m3u-p*.txt m3u-cache-p*.txt stalker-p*.txt xtream-p*.txt listas-p*.txt trakt-p*.txt trakt-fluxo*.txt simkl*.txt conta-*.txt conta-*.txt.tmp discord-p*.txt discord-p*.txt.tmp jellyfin-p*.txt jellyfin-p*.txt.tmp emby-p*.txt emby-p*.txt.tmp plex-p*.txt plex-p*.txt.tmp debrid-*.txt provider-scope-*.txt fontefalha*.txt* fontesmortas-*.txt catalogo-*.bin catalogo-*.bin.tmp* guia-*-p*.txt* guia-cache*.bin* epg-extra.* epg-extra-p*.* epg-extra-m3u-p*.* recomendacoes*.txt recomendacoes*.json amigos-vistos*.txt"

# O ACERVO DE QUEM EMPACOTOU, que nao e credencial de login e vaza igual.
#
# collections.json E CREDENCIAL, apesar da extensao. Cada fonte de pasta guarda
# a URL do addon do dono, e nessas URLs a chave viaja no CAMINHO
# ("https://host/manifest/<pid>/<jwt>"). Um .ipk publicado com esse arquivo
# entrega a instalacao de addon do dono a todo mundo que instalar. A lista de
# .txt acima nunca o pegou porque ele nao termina em .txt — e a conferencia
# tambem nao, porque ela so procurava aquela lista. Isto e o mesmo defeito que
# ja custou o vazamento de art/trakt.txt uma vez, com outra extensao.
#
# collections/ sao 165 MB de quadros de animacao do catalogo CURADO do dono:
# quem instalasse veria a colecao de outra pessoa como se fosse sua. Era
# pendencia conhecida deste .ipk (tools/tizen-art.sh ja a recusa no .wgt e diz
# isso por escrito) e sai agora.
#
# NAO E PERDA DE FUNCIONALIDADE: sem collections.json o app nao tem pasta LOCAL
# nenhuma e as colecoes passam a vir so da CONTA, que e exatamente como o alvo
# Tizen ja funciona. A arte editorial embarcada tambem so era usada por pastas
# locais (col_definir_json reaproveita arte apenas do que tem `local`), e as
# chaves dela sao os ids das colecoes DO DONO — para outra conta ela nunca
# casaria.
#
# catalogo-rede.bin CONTINUA NA LISTA, e agora tambem o .tmp dele.
#
# O cache do catalogo passou a ser gravado em dados_dir() e nao mais na pasta da
# arte (ver a nota em caminhoCache, src/catalogo.c), o que em quase todo
# aparelho ja o tira daqui sozinho. "Quase" nao serve para uma conferencia de
# credencial: dados_iniciar tem `dirArte` como ULTIMO candidato, entao num
# aparelho onde nenhuma outra pasta aceita escrita o arquivo volta a nascer
# exatamente aqui. Alem disso qualquer .ipk montado de uma copia antiga do
# deploy/ ainda tem o arquivo velho no lugar velho.
#
# O .tmp e novo na lista e nao e zelo excessivo: cat_gravar_cache escreve num
# temporario e renomeia, e uma escrita interrompida deixa um
# catalogo-rede.bin.tmp com as fileiras — e portanto com a `base` de cada
# catalogo, que no Xperience leva um JWT dentro do CAMINHO. A conferencia casa
# nome exato ("art/$f$"), entao o .tmp precisava do proprio item; foi assim que
# collections.json escapou uma vez.
ACERVO_DE_PESSOA="collections.json catalogo-rede.bin catalogo-rede.bin.tmp"
DIR_DE_PESSOA="collections"

if [ "$1" = "--ipk" ]; then
  echo "==> empacotando (sem credenciais)"
  PALCO=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-arm-pacote.XXXXXXXX"); LIXO="$LIXO $PALCO"
  cp -R deploy/app "$PALCO/app"
  # cache/ e cache de EXECUCAO, nao arte do pacote: sao megabytes de imagem
  # baixada que o app rebaixa sozinho.
  rm -rf "$PALCO/app/art/cache"
  for f in $ARQ_DE_PESSOA $ACERVO_DE_PESSOA; do rm -f "$PALCO/app/art/$f"; done
  for g in $GLOB_DE_PESSOA; do rm -f "$PALCO"/app/art/$g; done
  for d in $DIR_DE_PESSOA; do rm -rf "$PALCO/app/art/$d"; done
  # MODO DO BINARIO: o ares-package copia o modo do arquivo, e o `cp` la de cima
  # SOBRESCREVE um deploy/app/nuvio-proto existente mantendo o modo ANTIGO dele.
  # A 1.7.1 saiu assim com -rwx---r--: o app roda como uid 5152, que nao e dono
  # nem grupo, entao sem x para "outros" o webOS nao executa e o app fecha ao
  # abrir em toda TV (#224, #225). A C9 do dono nao pegou porque la o binario e
  # trocado com chmod 755 a mao.
  chmod 755 "$PALCO/app/nuvio-proto"

  IPK_OUT="${NUVIO_RELEASE_OUT:-$PWD}"
  mkdir -p "$IPK_OUT"
  # ares sempre gera o nome normal: palco isolado evita sobrescrever outra variante.
  "$ARES" "$PALCO/app" -o "$PALCO"
  IPK=$(ls "$PALCO"/*.ipk)
  # A variante ganha o nome no ARQUIVO: dois .ipk com o mesmo nome e md5
  # diferente e exatamente o que ja publicou build errada uma vez.
  if [ -n "$VARIANTE" ]; then
    NOVO="${IPK%.ipk}-$VARIANTE.ipk"
    mv -f "$IPK" "$NOVO"; IPK="$NOVO"
  fi

  IPK_DEST="$IPK_OUT/$(basename "$IPK")"

  # CONFERE o pacote PRONTO, e nao a pasta de onde ele saiu. A lista de
  # exclusao acima e uma intencao; o teste abaixo e o fato.
  #
  # ARMADILHA MEDIDA: o .ipk e um pacote Debian (arquivo `ar` com
  # debian-binary + control.tar.gz + data.tar.gz). `tar tzf pacote.ipk` LISTA,
  # sem erro nenhum, apenas esses tres nomes — nunca os arquivos do app. Uma
  # conferencia escrita assim passa sempre, inclusive quando o segredo esta
  # dentro. Tem de desempacotar o `ar` e listar o data.tar.gz.
  LISTA=$(cd "$PALCO" && ar x "$IPK" 2>/dev/null && tar tzf data.tar.gz 2>/dev/null)
  if [ -z "$LISTA" ]; then
    echo "    ABORTADO: nao consegui LER o pacote para conferir; nao vou dizer que esta limpo"
    rm -f "$IPK"
    exit 1
  fi
  VAZOU=""
  for f in $ARQ_DE_PESSOA $ACERVO_DE_PESSOA; do
    printf '%s\n' "$LISTA" | grep -q "art/$f$" && VAZOU="$VAZOU $f"
  done
  # POR PREFIXO, e nao por nome: os arquivos por perfil sao stalker-p1.txt,
  # stalker-p2.txt e assim por diante, e a lista acima so casa nome exato. Um
  # prefixo cobre qualquer numero de perfil, inclusive os que ainda nao existem.
  for pre in m3u-p stalker-p xtream-p listas-p trakt-p trakt-fluxo-p simkl-p; do
    printf '%s\n' "$LISTA" | grep -qE "art/$pre[0-9]+\.txt$" && VAZOU="$VAZOU $pre*.txt"
  done
  printf '%s\n' "$LISTA" | grep -qE "art/(trakt-fluxo|simkl)\.txt$" && VAZOU="$VAZOU trakt-fluxo.txt/simkl.txt"
  printf '%s\n' "$LISTA" | grep -qE '(^|/)(livetv-contas-|epg-conta-|m3u-|debrid|provider-scope|fontefalha|fontesmortas|catalogo-|guia-(fav|modo|preview|cache|addons|lembretes|categorias)|epg-extra|recomendacoes|amigos-vistos)[^/]*\.(txt|json|bin|ts|id)(\.tmp[^/]*)?$' && VAZOU="$VAZOU private profile files"
  printf '%s\n' "$LISTA" | grep -qE '(^|/)conta-[^/]*\.txt(\.tmp)?$' && VAZOU="$VAZOU conta-*.txt/conta-*.txt.tmp"
  printf '%s\n' "$LISTA" | grep -qE '(^|/)discord-p[^/]*\.txt(\.tmp)?$' && VAZOU="$VAZOU discord profile tokens"
  printf '%s\n' "$LISTA" | grep -qE '(^|/)(jellyfin|emby|plex|srvidx)-p[^/]*\.txt(\.tmp)?$' && VAZOU="$VAZOU media-server profile tokens"
  # Diretorio: qualquer caminho DENTRO dele conta como vazamento, nao so a
  # entrada da pasta — o tar pode listar os arquivos sem listar o diretorio.
  for d in $DIR_DE_PESSOA; do
    printf '%s\n' "$LISTA" | grep -q "art/$d/" && VAZOU="$VAZOU $d/"
  done
  if [ -n "$VAZOU" ]; then
    echo "    ABORTADO: o pacote leva credencial ->$VAZOU"
    rm -f "$IPK"
    exit 1
  fi
  # O chmod acima e a intencao; o modo DENTRO do pacote e o fato (#224).
  MODO=$(cd "$PALCO" && tar tvzf data.tar.gz 2>/dev/null | awk '/\/nuvio-proto$/ {print $1}')
  if [ "$MODO" != "-rwxr-xr-x" ]; then
    echo "    ABORTADO: nuvio-proto no pacote com modo '${MODO:-ausente}', esperado -rwxr-xr-x (o webOS nao executa)"
    rm -f "$IPK"
    exit 1
  fi
  # DTS: com a conversao, os dois adaptadores e o aviso LGPL do FFmpeg TEM de
  # estar no pacote; sem ela, nenhum (um adaptador sem o FFmpeg no binario e
  # lixo, e o aviso sem o FFmpeg e mentira).
  for f in lib/dts-starfish-webos3.so lib/dts-starfish-webos4.so licenses/dts/COPYING.LGPLv2.1 licenses/dts/SOURCE.txt; do
    if printf '%s\n' "$LISTA" | grep -qE "(^|/)$f$"; then tem=1; else tem=0; fi
    if [ "$tem" != "$DTS_ENABLED" ]; then
      echo "    ABORTADO: DTS=$DTS_ENABLED e o pacote $([ $tem = 1 ] && echo leva || echo nao leva) $f"; rm -f "$IPK"; exit 1
    fi
  done
  echo "    DTS: $([ "$DTS_ENABLED" = 1 ] && echo 'conversao incluida (adaptadores + aviso LGPL)' || echo 'sem conversao')"
  # AVISOS DE LICENCA do motor (libtorrent, Boost, OpenSSL, nuvio-engine).
  printf '%s\n' "$LISTA" | grep -qE 'licencas/p2p-avisos\.txt$' || {
    echo "    ABORTADO: o pacote nao leva licencas/p2p-avisos.txt"; rm -f "$IPK"; exit 1; }
  # MOTOR P2P: pasta achada = o binario DENTRO do pacote tem de te-lo (marca "Nuvio Engine/", simbolos da API sao ocultos). A guarda
  # fica no arquivo pronto, nao no flag que se passou ao compilador.
  if [ -n "$NV_P2P_DIR" ]; then
    mkdir -p "$PALCO/x" && tar xzf "$PALCO/data.tar.gz" -C "$PALCO/x" 2>/dev/null
    MOT=$(find "$PALCO/x" -name nuvio-proto -type f | head -1)
    if [ -z "$MOT" ] || [ "$(strings "$MOT" | grep -c 'Nuvio Engine/')" -lt 1 ]; then
      echo "    ABORTADO: o nuvio-proto do pacote nao tem o motor P2P (marca "Nuvio Engine/")"; rm -f "$IPK"; exit 1
    fi
    echo "    motor P2P dentro do nuvio-proto do pacote"
  else
    echo "    ATENCAO: pacote SEM motor P2P (NUVIO_P2P_MOTOR=none ou sem pasta)"
  fi
  mv -f "$IPK" "$IPK_DEST"; IPK="$IPK_DEST"
  echo "    $IPK ($(du -h "$IPK" | cut -f1)) — sem art/{$(echo $ARQ_DE_PESSOA $GLOB_DE_PESSOA $ACERVO_DE_PESSOA $DIR_DE_PESSOA | tr ' ' ',')}"
fi

if [ "$1" = "--build" ] || [ "$2" = "--build" ]; then exit 0; fi

# A TV ESTA ROOTEADA: copia direta, sem passar pelo instalador.
#
# O appInstallService responde `"returnValue": true` e `statusValue: 264`
# (instalado) e NAO SUBSTITUI O BINARIO — escreve art/, deixa nuvio-proto e
# appinfo.json intactos. Perdi tres deploys achando que tinha subido: o app na
# TV ficou 2h30 rodando uma versao antiga enquanto o log dizia sucesso.
#
# Com root nao ha motivo para o intermediario. scp + mv + chmod faz o mesmo em
# dois segundos, e o md5 no fim PROVA que subiu — a licao real e essa: deploy
# sem verificacao e torcida, nao entrega.
#
# ares-install tambem nao serve aqui: ele espera prisoner@<ip>:9922 do Developer
# Mode, e esta TV nao roda o Developer Mode — e root na 22 com senha alpine.
APPDIR=/media/developer/apps/usr/palm/applications/$APP_ID
# NUVIO_SSH_OPTS: o ~/.ssh/config manda a TV por ProxyJump zimaos (Tailscale);
# com o Tailscale parado o salto morre em "Operation timed out" e a TV parece
# fora. Na mesma LAN: NUVIO_SSH_OPTS="-o ProxyJump=none" vai direto.
SSH="sshpass -p $TV_PASS ssh -o StrictHostKeyChecking=no ${NUVIO_SSH_OPTS:-}"
SCP="sshpass -p $TV_PASS scp -o StrictHostKeyChecking=no -q ${NUVIO_SSH_OPTS:-}"

# O DIRETORIO PODE NAO EXISTIR: o dono pode ter desinstalado o app pela TV, e
# ai todo scp abaixo falha com "No such file or directory" — que foi exatamente
# o que aconteceu. Criar antes torna o deploy capaz de REINSTALAR, nao so
# atualizar.
$SSH "root@$TV_IP" "mkdir -p $APPDIR"

DTS_PAYLOAD=()
if [ "$DTS_ENABLED" = 1 ]; then
  DTS_PAYLOAD=(lib/dts-starfish-webos3.so lib/dts-starfish-webos4.so
               licenses/dts/COPYING.LGPLv2.1 licenses/dts/SOURCE.txt)
  echo "==> enviando adaptadores DTS e avisos de licenca"
  $SSH "root@$TV_IP" "mkdir -p $APPDIR/lib $APPDIR/licenses/dts"
  for arquivo in "${DTS_PAYLOAD[@]}"; do
    $SCP "deploy/app/$arquivo" "root@$TV_IP:$APPDIR/$arquivo.novo"
    # Existing processes retain their mapped adapter until the app restarts.
    $SSH "root@$TV_IP" "mv -f $APPDIR/$arquivo.novo $APPDIR/$arquivo && chmod 644 $APPDIR/$arquivo"
  done
fi

echo "==> enviando binario para $TV_IP"
$SCP nuvio-proto.arm "root@$TV_IP:$APPDIR/nuvio-proto.novo"
# Renomear em vez de sobrescrever: se o app estiver rodando, o executavel esta
# mapeado e a escrita direta falha com ETXTBSY. O rename troca o inode.
$SSH "root@$TV_IP" "cd $APPDIR && mv -f nuvio-proto.novo nuvio-proto && chmod 755 nuvio-proto"

# A ARTE muda pouco, mas quando muda (icone novo, fonte) tem de ir junto.
# CARIMBO DE BUILD NO TITULO.
#
# "ainda e build antiga" nao tem como ser respondido olhando a tela: o md5 do
# binario prova o que esta no DISCO, nao o que foi LANCADO, e a TV tem dois apps
# Nuvio (este e o web "Nuvio TV") — abrir o tile errado da exatamente o mesmo
# sintoma. Com os 8 primeiros digitos do md5 no titulo, o launcher responde
# sozinho qual build esta ali.
echo "==> carimbando titulo com a build"
STAMP=$(md5 -q nuvio-proto.arm 2>/dev/null || md5sum nuvio-proto.arm | cut -d' ' -f1)
STAMP=${STAMP:0:8}
[ -n "$VARIANTE" ] && STAMP="$STAMP high cache"
# CARIMBO POR ACRESCIMO, e nao por substituicao de "(BUILD)".
#
# O titulo do pacote publicado e so "Nuvio Legacy" — e o nome que a pessoa ve na TV, e
# nele nao cabe nome de build. Mas a INSTALACAO DE DESENVOLVIMENTO precisa dizer
# qual binario esta ali, entao o carimbo entra ao lado do nome so no caminho do
# deploy por ssh: "Nuvio Legacy (08cd72a3)". O pacote de release nunca passa por aqui.
#
# A conferencia de verdade continua sendo /proc/<pid>/exe: o app manager cacheia
# o appinfo ate reinstalar, e ja aconteceu de o titulo mostrar a build anterior.
sed "s/\(\"title\": \"[^\"]*\)\"/\1 ($STAMP)\"/" deploy/app/appinfo.json > ${TMPDIR:-/tmp}/appinfo.stamped.json
cp ${TMPDIR:-/tmp}/appinfo.stamped.json deploy/app/appinfo.json.stamped

$SCP ${TMPDIR:-/tmp}/appinfo.stamped.json "root@$TV_IP:$APPDIR/appinfo.json"

echo "==> sincronizando arte"
# --exclude art/cache: e CACHE DE EXECUCAO, nao arte do pacote. Com ele o tar
# passava de 49 MB (27 MB so de posteres baixados no Mac) e a extracao no
# busybox da TV morria no meio — e o que vinha DEPOIS de "cache/" na ordem
# alfabetica, "marcas/" inclusive, sumia em silencio. Foi assim que o wordmark
# do Trakt "subiu" tres vezes sem nunca chegar la.
#
# Sem o cache o tar cai para poucos MB. A TV reconstroi o dela sozinha, e nao
# herda mais o uid do Mac — a mesma armadilha que o chown abaixo remedia.
#
# 2>&1 e nao 2>/dev/null: erro de tar escondido foi exatamente o que fez o
# deploy mentir. A licao ja estava escrita aqui para o binario (o md5 no fim) e
# a arte tinha ficado de fora dela.
# O filtro do ruido de xattr fica no MAC: a sh da TV e busybox ash e nao tem
# PIPESTATUS — tentar usar la dava "bad substitution" e derrubava o deploy.
#
# E o status vem de um `set -o pipefail` local em torno do pipe, nao de indices
# de PIPESTATUS, que ficam ambiguos assim que se acrescenta um `|| true`.
if ! ( set -o pipefail
       tar czf - -C deploy/app --exclude 'art/cache' \
           --exclude 'appinfo.json.stamped' \
           art fonts icon.png icon-large.png icon-20.png icon-large-20.png splash.png \
         | $SSH "root@$TV_IP" "tar xzf - -C $APPDIR" ) 2>&1 \
     | grep -v 'unknown extended header keyword'; then
  :
fi
if ! $SSH "root@$TV_IP" "test -f $APPDIR/art/marcas/trakt.png && test -f $APPDIR/art/marcas/logo-novo-marca.png && test -f $APPDIR/art/marcas/abertura.jpg && test -f $APPDIR/art/marcas/login-fundo.jpg"; then
  echo "    FALHOU: a arte nao chegou na TV"; exit 1
fi
rm -f deploy/app/appinfo.json.stamped
# O `core` de um crash antigo fica no diretorio do app e pesa 118 MB numa
# particao de 4,2 G. Nao serve para nada depois que o relatorio foi gerado.
$SSH "root@$TV_IP" "rm -f $APPDIR/core; rm -f /tmp/nuvio-shot-req /tmp/nuvio-shot.bmp" || true

# DONO DA PASTA DE CACHE. O tar e feito no Mac e extraido como ROOT na TV, entao
# art/cache herda o uid do Mac (13888160) com modo 755. O app roda como uid 5152
# e NAO CONSEGUE GRAVAR ali: toda imagem baixada era descartada em silencio, e os
# dois fios de decode ficavam rebaixando o que nunca poderia ser guardado.
#
# MEDIDO: 91 "decode falhou" no log com ZERO erro de rede. Depois do chown, 15 —
# e as texturas subiram de 87 para 99. Sem esta linha o defeito volta a cada
# deploy, e o sintoma e "poster que nao aparece", que ja custou meia sessao.
$SSH "root@$TV_IP" "mkdir -p $APPDIR/art/cache && chown -R 5152:5000 $APPDIR/art && chmod -R u+rwX $APPDIR/art"

echo "==> conferindo"
LOCAL=$(md5 -q nuvio-proto.arm 2>/dev/null || md5sum nuvio-proto.arm | cut -d' ' -f1)
REMOTO=$($SSH "root@$TV_IP" "md5sum $APPDIR/nuvio-proto | cut -d' ' -f1" 2>/dev/null | tr -d '\r')
if [ "$LOCAL" != "$REMOTO" ]; then
  echo "    FALHOU: local $LOCAL != TV $REMOTO"
  exit 1
fi
echo "    ok ($LOCAL)"
for arquivo in "${DTS_PAYLOAD[@]}"; do
  LOCAL=$(md5 -q "deploy/app/$arquivo" 2>/dev/null || md5sum "deploy/app/$arquivo" | cut -d' ' -f1)
  REMOTO=$($SSH "root@$TV_IP" "md5sum $APPDIR/$arquivo | cut -d' ' -f1" | tr -d '\r')
  if [ "$LOCAL" != "$REMOTO" ]; then
    echo "    FALHOU: $arquivo local $LOCAL != TV $REMOTO"; exit 1
  fi
  echo "    ok ($arquivo)"
done

# launch NAO reinicia um app que ja esta rodando: so o traz para frente (ver
# FERRAMENTAS.md). Dois deploys desta tarde foram lidos no log de um processo
# antigo por isso. Matar antes; o SAM relanca o binario novo.
PID=$($SSH "root@$TV_IP" "pidof nuvio-proto" 2>/dev/null | tr -d "\r")
if [ -n "$PID" ]; then
  echo "==> encerrando processo antigo ($PID)"
  $SSH "root@$TV_IP" "kill $PID"
  for _ in 1 2 3 4 5 6 7 8 9 10; do
    sleep 1
    NPID=$($SSH "root@$TV_IP" "pidof nuvio-proto" 2>/dev/null | tr -d "\r")
    [ -z "$NPID" ] && break
  done
  sleep 4
fi
echo "==> lancando"
( sleep 2
  printf 'luna-send -n 1 -f luna://com.webos.applicationManager/launch '"'"'{"id":"%s"}'"'"'\n' "$APP_ID"
  sleep 3
  printf 'exit\n'
) | nc -w20 "$TV_IP" 23 | LC_ALL=C tr -d '\0' | grep -a returnValue
# LC_ALL=C no tr, e grep -a: a resposta do telnet traz bytes fora de UTF-8 e,
# com o locale do Mac, o tr morre com "Illegal byte sequence" DEPOIS de o app
# ja ter sido lancado — o deploy saia como falho com a TV rodando a build nova.
# Medido em 18/09.
