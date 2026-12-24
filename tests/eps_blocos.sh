#!/bin/bash
# Faixas de episodio em blocos do heap, contra um modelo. Ver tests/eps_blocos.c.
#   bash tests/eps_blocos.sh                  (ASan + UBSan, o padrao)
#   SANITIZE=thread bash tests/eps_blocos.sh  (TSan)
#   SANITIZE=0 bash tests/eps_blocos.sh       (so os asserts)
set -eu
cd "$(dirname "$0")/.."
# Ponteiro e quantidade em duas leituras: outro fio publica no meio e o leitor
# passa do fim do bloco. Quem percorre a lista usa cat_episodios.
if grep -rnE '^([^/]|/[^/])*cat_episodio *\([^()]*, *0 *\).*cat_n_episodios *\(' src; then
  echo 'eps_blocos: ponteiro e quantidade lidos separados; use cat_episodios' >&2; exit 1
fi
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-eps-blocos.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
flags=(-fsanitize=address,undefined -fno-omit-frame-pointer)
[ "${SANITIZE:-1}" = 0 ] && flags=()
[ "${SANITIZE:-1}" = thread ] && flags=(-fsanitize=thread)
montar() {
  cc ${flags[@]+"${flags[@]}"} "$@" src/catalogo.c src/js.c tests/eps_blocos.c tests/catalogo_boundary_stub.c \
    -Isrc -O1 -g -Wall -Wno-deprecated-declarations -pthread
}
if [ "${SANITIZE:-1}" = 1 ]; then   # o caso reproduz de fato: as duas leituras estouram
  montar -DEPS_DUAS_LEITURAS -Wno-unused-function -o "$tmp/duas"
  if "$tmp/duas" >"$tmp/duas.log" 2>&1 || ! grep -q heap-buffer-overflow "$tmp/duas.log"; then
    echo 'eps_blocos: as duas leituras nao estouraram; o caso deixou de reproduzir' >&2
    cat "$tmp/duas.log" >&2; exit 1
  fi
fi
montar -o "$tmp/t"
"$tmp/t"
