#!/bin/bash
# Regressao dos caminhos de plataforma que o CI Linux nao linka:
# - proxy TS nos modos webOS/TPK/TPK40 (drift const ** dos cabecalhos);
# - folha desktop de fontes (aridade de arquivoDesenhar) e declaracao de
#   isxdigit no cache, com compilacao real quando ha SDL2 na maquina e
#   contratos textuais sempre.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-plataforma-ifdefs.XXXXXX")
# O Bash 3.2 pode chamar EXIT com status zero ao abortar por uma variável ausente.
concluiu=0
trap 'rm -rf "$work"; [[ $concluiu == 1 ]] || exit 1' EXIT
ccbin=${CC:-cc}

# proxyts.c nao usa SDL, mas src/tpk.h sim. O minimo abaixo e so para o
# preprocessador do -include; nao emula nem valida a TV.
mkdir -p "$work/SDL2"
cat > "$work/SDL2/SDL.h" <<'H'
#ifndef SDL_H
#define SDL_H
typedef int SDL_GLattr;
typedef void *SDL_GLContext;
typedef struct SDL_Window SDL_Window;
#endif
H
common=(-std=gnu11 -O0 -fsyntax-only -Wall -Werror=incompatible-pointer-types
  -Werror=implicit-function-declaration -Werror=int-conversion -Werror=return-type
  -I"$work" -Isrc)
for mode in host webos tpk tpk40; do
  flags=("${common[@]}")
  case "$mode" in
    webos) flags+=(-DNV_WEBOS);;
    tpk) flags+=(-DNV_TPK -include src/tpk.h);;
    tpk40) flags+=(-DNV_TPK -DNV_TPK40 -include src/tpk.h);;
  esac
  "$ccbin" "${flags[@]}" src/proxyts.c
  echo "proxyts $mode: assinatura de cabecalhos ok"
done

python3 - <<'PY'
import re
streams = open('src/streams.c', encoding='utf-8').read()
desktop = open('src/streams_desktop.inc', encoding='utf-8').read()
sig = re.search(r'static\s+void\s+arquivoDesenhar\s*\(([^)]*)\)', streams)
call = re.search(r'arquivoDesenhar\((file(?:.|\n)*?)\)\s*;', desktop)
assert sig, 'arquivoDesenhar nao achado em src/streams.c'
assert call, 'chamada desktop de arquivoDesenhar nao achada'
def split_top(s):
    out, cur, depth = [], '', 0
    for ch in s:
        if ch in '([{': depth += 1
        elif ch in ')]}': depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip()); cur = ''
        else:
            cur += ch
    if cur.strip(): out.append(cur.strip())
    return out
want = len(split_top(sig.group(1)))
got = len(split_top(call.group(1)))
assert got == want, f'arquivoDesenhar: desktop passa {got} argumento(s), assinatura tem {want}'
print(f'arquivoDesenhar desktop: aridade {got}/{want} ok')
PY

# Compilacao de verdade da folha desktop em host Linux/SDL. Isto nao emula
# macOS; cobre o drift de C da implementacao compartilhada NV_DESKTOP_UI.
sdl_flags=()
if [ -f "$HOME/.cache/nuvio-android/src/SDL2-2.30.9/include/SDL_events.h" ]; then
  mkdir -p "$work/sdlinc"
  ln -s "$HOME/.cache/nuvio-android/src/SDL2-2.30.9/include" "$work/sdlinc/SDL2"
  sdl_flags=(-I"$work/sdlinc")
elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  # shellcheck disable=SC2207
  sdl_flags=($(pkg-config --cflags sdl2))
elif command -v sdl2-config >/dev/null 2>&1; then
  read -r -a sdl_flags < <(sdl2-config --cflags)
  # Os fontes incluem <SDL2/SDL.h> e o Homebrew só informa a subpasta SDL2.
  sdl_flags+=(-I"$(sdl2-config --prefix)/include")
fi
if [ ${#sdl_flags[@]} -gt 0 ]; then
  keys=(
    '-DNV_SUPABASE_URL="x"' '-DNV_SUPABASE_ANON_KEY="x"' '-DNV_TV_LOGIN_BASE="x"'
    '-DNV_TRAKT_CLIENT_ID="x"' '-DNV_TRAKT_CLIENT_SECRET="x"' '-DNV_SIMKL_CLIENT_ID="x"'
    '-DNV_SIMKL_APP="x"' '-DNV_TMDB_API_KEY="x"' '-DNV_SEEKR_API_KEY="x"'
    '-DNV_REC_URL="x"' '-DNV_LOGLINK_TOKEN="x"' '-DNV_DISCORD_CLIENT_ID="x"' '-DNV_VERSAO="x"'
  )
  cflags=(
    -std=gnu11 -O0 -fsyntax-only -Wall -Wextra
    -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -Wno-missing-field-initializers -Wno-misleading-indentation
    -Wformat -Werror=format -Werror=implicit-function-declaration
    -Werror=incompatible-pointer-types -Werror=int-conversion -Werror=return-type
    -D_GNU_SOURCE -Isrc "${sdl_flags[@]}" "${keys[@]}"
  )
  "$ccbin" "${cflags[@]}" -DNV_DESKTOP_RELEASE -DNV_DESKTOP_UI -DNV_TOUCH_UI src/streams.c
  echo "streams desktop: compilacao sintatica $(uname -s)/SDL ok"
  if printf '#include <SDL2/SDL_image.h>\n' | "$ccbin" -fsyntax-only -x c - "${sdl_flags[@]}" >/dev/null 2>&1; then
    "$ccbin" "${cflags[@]}" src/tex_cache.c
    echo "tex_cache host: isxdigit declarado e sintaxe ok"
  else
    python3 - <<'PY2'
from pathlib import Path
s = Path("src/tex_cache.c").read_text()
assert "#include <ctype.h>" in s[:s.index("isxdigit")], "isxdigit sem ctype.h"
print("tex_cache host: contrato ctype ok; SDL_image ausente")
PY2
  fi
else
  echo "streams desktop: SDL2 ausente; so contrato textual"
fi

python3 - <<'PY'
import re
from pathlib import Path

env = Path('tools/env.sh').read_text(encoding='utf-8')
keys = list(dict.fromkeys(re.findall(r'-D(NV_[A-Z0-9_]+)=', env)))
assert 'NV_LOGLINK_TOKEN' in keys, 'ferramenta de ambiente sem NV_LOGLINK_TOKEN'

def cmake_keys(path):
    txt = Path(path).read_text(encoding='utf-8')
    m = re.search(r'set\(NV_KEYS([^)]*)\)', txt, re.S)
    assert m, f'{path}: lista NV_KEYS nao achada'
    return re.findall(r'NV_[A-Z0-9_]+', m.group(1))

def shell_key_loop(path):
    txt = Path(path).read_text(encoding='utf-8')
    m = re.search(r'for k in\s+((?:NV_[A-Z0-9_]+|[\\\n\r\t ])+?); do', txt)
    assert m, f'{path}: laco de chaves nao achado'
    return re.findall(r'NV_[A-Z0-9_]+', m.group(1))

alvos = {
    'android': ('android/app/src/main/cpp/CMakeLists.txt', cmake_keys),
    'ios': ('ios/CMakeLists.txt', cmake_keys),
    'tpk': ('tools/tpk.sh', shell_key_loop),
    'webos': ('tools/arm.sh', shell_key_loop),
}
for nome, (path, ler) in alvos.items():
    achadas = ler(path)
    faltam = sorted(set(keys) - set(achadas))
    extras = sorted(set(achadas) - set(keys))
    assert not faltam and not extras, f'{nome}: chaves divergentes; faltam={faltam} extras={extras}'
print('chaves NV_*: android/ios/tpk/webos cobrem as 13 chaves de tools/env.sh')
PY

echo "plataforma ifdefs: tudo ok"
concluiu=1
