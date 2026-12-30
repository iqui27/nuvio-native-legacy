#!/bin/bash
# Compila a interface de TV do Nuvio como Nuvio.exe nativo do Windows (roda no WSL). win-tv.sh [ref]  (padrao: HEAD)
set -euo pipefail
W=/mnt/c/Users/henri/Nuvio; R=$W/nuvio-2.1-player-novo; REF=${1:-HEAD}; S=~/nv-win; OUT=~/nv-win-out; O=~/obj-win; OPT=${OPT:--O2}
mkdir -p $S $OUT $O ~/shim
command -v 7zz >/dev/null || ln -sf "$(command -v 7z || command -v 7za)" /usr/local/bin/7zz
command -v ditto >/dev/null || { printf '#!/bin/bash\nmkdir -p "$(dirname "$2")"\nif [ -d "$1" ]; then mkdir -p "$2"; cp -r "$1/." "$2/"; else cp "$1" "$2"; fi\n' > /usr/local/bin/ditto; chmod +x /usr/local/bin/ditto; }
rm -rf $S.novo; mkdir $S.novo; tar xf $W/_tmp/live.tar -C $S.novo
find $S.novo/tools $S.novo/deploy \( -name '*.sh' -o -name '*.py' -o -name '*.json' -o -name '*.txt' \) -exec sed -i 's/\r$//' {} +
rsync -rc --delete $S.novo/ $S/; rm -rf $S.novo; tr -d '\r' < $R/local.properties > $S/local.properties
cd $S; export NUVIO_DESKTOP_OUT=$OUT NUVIO_PROPERTIES=$S/local.properties
source tools/desktop-deps.sh; sdl_deps windows; mpv_windows_deps
fetch https://curl.se/windows/dl-8.23.0_6/curl-8.23.0_6-win64-mingw.zip e8219337f2e556e8d5a69e58fc22c4bd3d86381608d4984096aafd7a8849b71f
unzip -qo "$DESKTOP_CACHE/curl-8.23.0_6-win64-mingw.zip" -d "$DESKTOP_CACHE"; CURL="$DESKTOP_CACHE/curl-8.23.0_6-win64-mingw"
desktop_env $O/env.h.novo; cmp -s $O/env.h.novo $O/env.h && rm $O/env.h.novo || { mv $O/env.h.novo $O/env.h; rm -f $O/*.o; }
P=$OUT/Nuvio-TV-win64; rm -rf $P; mkdir -p $P; I=(); L=()
for s in SDL2-2.32.10 SDL2_image-2.8.8 SDL2_ttf-2.24.0; do p=$DESKTOP_CACHE/$s/x86_64-w64-mingw32; I+=(-I$p/include -I$p/include/SDL2); L+=(-L$p/lib); cp $p/bin/*.dll $P/; done
# Sem NV_DESKTOP_UI/NV_TOUCH_UI: e a tela de TV, nao a do computador.
export O F="$OPT -std=gnu11 -DNV_DESKTOP_RELEASE -DNV_DESKTOP_MPV -DSDL_MAIN_HANDLED -include tools/windows-compat/platform.h -Itools/windows-compat -I$MPV_WINDOWS/include ${I[*]} -I$CURL/include -include $O/env.h -Isrc -w -Wno-incompatible-pointer-types -Wno-int-conversion"
echo "$F" | cmp -s - $O/flags || { rm -f $O/*.o; echo "$F" > $O/flags; }
for x in $O/*.o; do b=$(basename $x .c.o); f=src/${b#src_}.c; [ -f "$f" ] || [ -f "src/dts/${b#src_dts_}.c" ] || rm -f $x $x.d; done
ls src/*.c src/dts/*.c | xargs -P $(nproc) -I{} bash -c 'x=$O/$(echo {}|tr / _).o; if [ -f $x ] && [ -f $x.d ] && ! find $(sed "s/^[^:]*://;s/\\\\$//" $x.d) -newer $x 2>/dev/null | grep -q .; then exit 0; fi; /opt/llvm-mingw/bin/x86_64-w64-mingw32-clang $F -MMD -MF $x.d -c {} -o $x || { echo "FALHOU {}"; exit 1; }'
/opt/llvm-mingw/bin/x86_64-w64-mingw32-clang $O/*.o -o $P/Nuvio.exe "${L[@]}" -lSDL2 -lSDL2_image -lSDL2_ttf $MPV_WINDOWS/libmpv.dll.a $CURL/lib/libz.a -lws2_32 -lbcrypt -lopengl32 -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic
fetch https://github.com/libsdl-org/SDL_image/releases/download/release-2.8.8/SDL2_image-2.8.8-win32-x64.zip 740d6c7fe40087db01e0d7bd636e3eaebe4bffbde58b595bf0c3b7c359a43033
unzip -qoj "$DESKTOP_CACHE/SDL2_image-2.8.8-win32-x64.zip" "optional/libwebp*.dll" "optional/libsharpyuv*.dll" -d $P 2>/dev/null || true
cp $CURL/bin/libcurl-x64.dll $MPV_WINDOWS/libmpv-2.dll "$VULKAN_WINDOWS" $P/
/opt/llvm-mingw/bin/llvm-objdump -p $P/Nuvio.exe | awk '/DLL Name:/{print $3}' | tr '\n' ' '; echo
desktop_art $P
D=$W/${DEST:-NuvioTV}; mkdir -p $D; rsync -rlt --delete --exclude dados $P/ $D/; ls $D | tr '\n' ' '; echo; echo WIN_OK
