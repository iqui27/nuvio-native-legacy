#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-hub-contratos.XXXXXX")
trap 'rm -rf "$work"' EXIT

cc_bin="${CC:-cc}"
extra_flags=(-O1 -g -Isrc)
link_flags=(-pthread -lm)
if [ "$(uname -s)" = "Darwin" ]; then
  gc_flags=(-ffunction-sections -fdata-sections -Wl,-dead_strip)
else
  gc_flags=(-ffunction-sections -fdata-sections -Wl,--gc-sections)
fi
if [ "${SANITIZE:-0}" = "1" ]; then
  san_flags=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
else
  san_flags=()
fi

# Strictly validate pure ISO C11 compliance (-std=c11 -Wall -Wextra -Werror -pedantic)
# for src/aiohub_mov.h, src/aiohub_regras.h, src/aiostreams.h, src/aiopair.h and tests.
"$cc_bin" -std=c11 -Wall -Wextra -Werror -pedantic "${extra_flags[@]}" "${san_flags[@]}" \
  -c tests/hub_aiostreams_contratos.c -o "$work/contratos.o"

# Compile core C units linked by the contract tests.
"$cc_bin" -std=gnu11 -Wall -Wextra -Werror "${extra_flags[@]}" "${san_flags[@]}" \
  -c src/aiostreams.c -o "$work/aiostreams.o"
"$cc_bin" -std=gnu11 -Wall -Wextra -Werror "${extra_flags[@]}" "${san_flags[@]}" \
  -c src/aiojson.c -o "$work/aiojson.o"
"$cc_bin" -std=gnu11 -Wall -Wextra -Werror "${extra_flags[@]}" "${san_flags[@]}" \
  -c src/js.c -o "$work/js.o"
"$cc_bin" -std=gnu11 -Wall -Wextra -Werror "${extra_flags[@]}" "${san_flags[@]}" \
  -c src/jsw.c -o "$work/jsw.o"
"$cc_bin" -std=gnu11 -Wall -Wextra -Werror "${extra_flags[@]}" "${san_flags[@]}" \
  -c src/aiopair.c -o "$work/aiopair.o"

"$cc_bin" "${extra_flags[@]}" "${san_flags[@]}" "${gc_flags[@]}" \
  "$work/contratos.o" "$work/aiostreams.o" "$work/aiojson.o" \
  "$work/js.o" "$work/jsw.o" "$work/aiopair.o" \
  "${link_flags[@]}" -o "$work/hub_contratos"

"$work/hub_contratos" > "$work/out.log"
if grep -qE 'synthetic-password|sample-uuid|Authorization:|TOP_SECRET_NNTP_PW|USER_SECRET_KEY|TMPL_SECRET_KEY' "$work/out.log"; then
  echo "FAIL: contract test output leaked sensitive data"
  cat "$work/out.log"
  exit 1
fi
cat "$work/out.log"
