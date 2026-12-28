#!/bin/bash
# Corrida do QR percorrida pela TELA (abrir o formulario, Back) contra o
# sessao.c real e um servidor FALSO local. Ver o cabecalho de
# tests/login_corrida.c. Sem conta e sem credencial reais. Sem SDL no host,
# reexecuta no Docker nuvio-build:2.1 (NUVIO_SEM_DOCKER=1 desliga).
set -eu
cd "$(dirname "$0")/.."
if ! pkg-config --exists sdl2 2>/dev/null && ! command -v sdl2-config >/dev/null && [ -z "${NUVIO_SEM_DOCKER:-}" ] && command -v docker >/dev/null; then
  exec docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" -e NUVIO_SEM_DOCKER=1 -e TMPDIR=/tmp -e CASOS \
    nuvio-build:2.1 bash tests/login_corrida.sh
fi
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-login-corrida.XXXXXX")"
srv=""
trap '[ -n "$srv" ] && kill "$srv" 2>/dev/null; rm -rf "$dir"' EXIT
echo qr > "$dir/modo"
python3 tests/sessao_falso.py "$dir/modo" "$dir/pedidos" "$dir/porta" & srv=$!
for i in $(seq 50); do [ -s "$dir/porta" ] && break; sleep 0.1; done
porta=$(cat "$dir/porta")
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
flags=(-O1 -g -Isrc -pthread -Wall -Wno-deprecated-declarations -Wno-format-truncation
       "-DNV_SUPABASE_URL=\"http://127.0.0.1:$porta\"" "-DNV_SUPABASE_ANON_KEY=\"anon-falsa\""
       "-DNV_TV_LOGIN_BASE=\"http://127.0.0.1:$porta/tv\"" "-DNV_REC_URL=\"http://127.0.0.1:$porta\"")
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if pkg-config --exists sdl2 SDL2_image 2>/dev/null; then
  cf=$(pkg-config --cflags sdl2 SDL2_image)
  libs=$(pkg-config --libs sdl2)
  libdir=$(pkg-config --variable=libdir sdl2)
else
  cf="-I$(sdl2-config --prefix)/include $(sdl2-config --cflags)"
  libs=$(sdl2-config --libs)
  libdir=$(sdl2-config --prefix)/lib
fi
# No macOS com ASan o sdl2-compat busca a SDL3 ao lado do executável.
if [ "$(uname -s)" = Darwin ] && [ "${SANITIZE:-0}" = 1 ] && [ -f "$libdir/libSDL3.dylib" ]; then
  ln -s "$libdir/libSDL3.dylib" "$dir/libSDL3.dylib"
fi
cc "${flags[@]}" -ffunction-sections -fdata-sections $cf \
  tests/login_corrida.c src/qr.c src/sessao.c src/parear.c src/parearrede.c src/nuvem.c src/rede.c \
  src/redeurl.c src/js.c src/jsw.c tests/sessao_boundary_stub.c "$gc" -o "$dir/teste" \
  $libs -lm
for caso in ${CASOS:-ui_poll ui_back ui_signup ui_email_back ui_parear ui_estreia ui_signup_retry ui_codigo_retry ui_poll_prazo}; do
  echo qr > "$dir/modo"; : > "$dir/pedidos"; rm -f "$dir/portao" "$dir/recebido" "$dir/libera" "$dir/polls" "$dir/codigos" "$dir/parear" "$dir/trocas" "$dir/signups"
  d="$(mktemp -d "$dir/dados.XXXX")"
  NV_T_DIR="$d" NV_T_CTL="$dir" "$dir/teste" "$caso" > "$dir/saida" 2>&1 || { cat "$dir/saida"; echo "login_corrida.sh: FALHOU ($caso)"; exit 1; }
  grep -v '^\[' "$dir/saida"
  # NUNCA no log: e-mail, senha, token.
  if grep -E 'a@exemplo|senhaA|refresh-|eyJ' "$dir/saida"; then echo "login_corrida.sh: segredo no log ($caso)"; exit 1; fi
  # O 200 atrasado nunca vira troca: o servidor nao viu nenhum tv-logins-exchange.
  if grep -q tv-logins-exchange "$dir/pedidos"; then echo "login_corrida.sh: troca pedida ($caso)"; exit 1; fi
  echo "  servidor: nenhuma troca pedida                                     ok"
done
echo "login_corrida.sh: ok"
