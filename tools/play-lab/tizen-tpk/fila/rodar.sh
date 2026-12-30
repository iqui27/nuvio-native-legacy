#!/usr/bin/env bash
# Na raiz do projeto, em Linux com Clang, SDL2 e Bubblewrap.
set -euo pipefail
umask 077
lab=$(cd "$(dirname "$0")" && pwd)
test -f src/app.c && test -f tests/stalker_scheduler.c
base=$(mktemp -d "${TMPDIR:-/tmp}/play-fila.XXXXXXXX")
trap 'rm -r -- "$base"' EXIT
# Substitui apenas dois dublês da fixture. src/app.c é incluído sem mudança.
python3 -B -E - "$base/fixture.inc" <<'PY'
from pathlib import Path
import sys
p = Path("tests/stalker_scheduler.c").read_text()
for antes, depois in (
    ("(void)sessao; return stream_primeira_boa(tentativas);",
     "(void)sessao; dSonda(); return stream_primeira_boa(tentativas);"),
    ("void debrid_contexto_sair(void) {}", "void debrid_contexto_sair(void) { dFechar(); }"),
    ("int main(void) {", "int controles_originais(void) {"),
):
    if p.count(antes) != 1:
        raise SystemExit("A fixture do agendador mudou.")
    p = p.replace(antes, depois)
Path(sys.argv[1]).write_text(p)
PY

flags=(-O1 -ffunction-sections -fdata-sections -Wno-deprecated-declarations)
if [[ "${SANITIZE:-0}" == 1 ]]; then
    flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
"${CC:-clang}" "${flags[@]}" "$lab/fila.c" src/cwordem.c src/cwretido.c src/fonteantecipa.c \
    -I"$base" -Itests -Isrc -I/usr/include/SDL2 -Wl,--gc-sections \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -lGL -pthread -lm -o "$base/fila"

# O teste isolado recebe apenas as bibliotecas, o executável e um /tmp vazio.
timeout 10 bwrap --unshare-net --die-with-parent --clearenv \
    --ro-bind /usr /usr --symlink usr/lib /lib --symlink usr/bin /bin \
    --ro-bind-try /usr/lib64 /lib64 --proc /proc --dev /dev --tmpfs /tmp \
    --ro-bind "$base/fila" /fila --chdir /tmp \
    --setenv ASAN_OPTIONS detect_leaks=1:halt_on_error=1 \
    --setenv UBSAN_OPTIONS halt_on_error=1 /fila
