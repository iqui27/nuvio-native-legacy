#!/bin/bash
# A correcao do alfa em dobro da LG: tests/alfareto.c. Janela GL com alfa (Linux: Xvfb + Mesa).
#   bash tests/alfareto.sh    NV_OBJ=<dir> guarda os objetos
# No fim o proprio teste e posto a prova: sem a divisao, com a nitidez depois dela e ligado onde nao foi medido ele tem de reprovar.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-alfareto-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
obj="${NV_OBJ:-$tmp/obj}"; mkdir -p "$obj" "$tmp/dados" "$tmp/so"
flags="-O1 -w -Isrc -DNV_ALFA_RETO=1 -DAJUSTES_TESTE"; runner=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=" -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
  runner=(env SDL_VIDEODRIVER=x11 SDL_VIDEO_X11_FORCE_EGL=1 xvfb-run -a -s "-screen 0 1920x1080x24")
fi
export flags obj
ls src/*.c src/dts/*.c tests/alfareto.c | grep -v -e '^src/main.c$' -e '^src/gpunivel.c$' | xargs -P "${J:-4}" -I{} bash -c \
  'o="$obj/$(echo {} | tr / _).o"; [ "$o" -nt {} ] || cc $flags -c {} -o "$o"'
# gl_compat.h troca glTexImage2D por uma funcao dele: aqui a troca e a do teste.
gpun() {  # <fonte> <objeto>
  sed 's/glCheckFramebufferStatus(/t_estado(/; s/glTexImage2D(/t_imagem(/; s/glCopyTexSubImage2D(/t_copia(/' "$1" > "$tmp/gpunivel_teste.c"
  cc $flags -include src/gl_compat.h -include tests/alfareto_gl.h -c "$tmp/gpunivel_teste.c" -o "$2"
}
gpun src/gpunivel.c "$tmp/gpunivel.o"
for v in 4.10.2 4.0.1 4.9.7 4.1.0 4.100.0 3.9.0 5.3.0 6.2.0 10.1.0; do printf '{"webos_release":"%s"}\n' "$v" > "$tmp/so/$v.json"; done
ligar() { cc $(ls "$obj"/*.o | grep -v "${3:-nada}") "$1" ${4:-} -o "$2" "${libs[@]}"; }
rodar() { HOME="$tmp/dados" NUVIO_DADOS="$tmp/dados" ${runner[@]+"${runner[@]}"} "$1" "$tmp/so"; }
ligar "$tmp/gpunivel.o" "$tmp/t"
rodar "$tmp/t"

reprova() {  # <nome> <binario>
  if rodar "$2" > "$tmp/mutante.log" 2>&1; then echo "FALHA: o teste passou $1"; exit 1; fi
  echo "reprova $1: $(grep -m1 -i assert "$tmp/mutante.log" | sed 's/.*Assertion//; s/.*Assertion failed://')"
}
# Mutante 1: o passe copia em vez de dividir.
sed 's/^#define RETO_CONTA(c) .*/#define RETO_CONTA(c) c/' src/gfx.c > "$tmp/gfx_mutante.c"
cmp -s src/gfx.c "$tmp/gfx_mutante.c" && { echo "mutante sem efeito"; exit 1; }
cc $flags -c "$tmp/gfx_mutante.c" -o "$tmp/gfx_mutante.o"
ligar "$tmp/gpunivel.o" "$tmp/m1" 'src_gfx\.c\.o$' "$tmp/gfx_mutante.o"
reprova "sem a divisao" "$tmp/m1"
# Mutantes 2 e 3: ligado em todo o webOS 4 e em toda versao a partir dele.
n=1
for regra in 'maior == 4' 'maior >= 4'; do
  n=$((n + 1)); inc="$tmp/inc$n"; mkdir -p "$inc"; cp src/*.h "$inc/"
  sed "s/maior == 4 && menor == 10/$regra/" src/alfareto.h > "$inc/alfareto.h"
  cmp -s src/alfareto.h "$inc/alfareto.h" && { echo "mutante sem efeito"; exit 1; }
  flags_ant="$flags"; flags="-I$inc $flags"; gpun src/gpunivel.c "$tmp/gpunivel_m$n.o"; flags="$flags_ant"
  ligar "$tmp/gpunivel_m$n.o" "$tmp/m$n"
  reprova "com a regra $regra" "$tmp/m$n"
done
# Mutante 4: divide antes da nitidez.
sed 's/if (retoAtiva && furo && !rcas) /if (retoAtiva \&\& furo) /' src/gpunivel.c > "$tmp/gpunivel_ordem.c"
cmp -s src/gpunivel.c "$tmp/gpunivel_ordem.c" && { echo "mutante sem efeito"; exit 1; }
gpun "$tmp/gpunivel_ordem.c" "$tmp/gpunivel_m4.o"
ligar "$tmp/gpunivel_m4.o" "$tmp/m4"
reprova "com a divisao antes da nitidez" "$tmp/m4"
# Mutante 5: dispensa o passe com a interface na tela.
sed 's/retoTerminar(furo && !dispensa)/retoTerminar(0)/' src/gpunivel.c > "$tmp/gpunivel_nu.c"
cmp -s src/gpunivel.c "$tmp/gpunivel_nu.c" && { echo "mutante sem efeito"; exit 1; }
gpun "$tmp/gpunivel_nu.c" "$tmp/gpunivel_m5.o"
ligar "$tmp/gpunivel_m5.o" "$tmp/m5"
reprova "sem o passe quando a interface aparece" "$tmp/m5"
echo "alfareto.sh: ok"
