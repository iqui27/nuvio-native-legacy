#!/bin/bash
# Focused Fluxo 05 1S contract harness. It is intentionally portable: the
# IBM/SDL build harness can compile the full UI, while this gate still catches
# missing state-machine contracts on developer machines without pkg-config.
set -euo pipefail
cd "$(dirname "$0")/.."
ui=src/guiav5ui.c
dock=src/guiav5_doca.inc
folhas=src/guiav5_folhas.inc
map=docs/fluxos/fluxo05/capture-map/CAPTURE-MAP.lote-1s-guia-recovery.json
atlas=docs/fluxos/fluxo05/atlas-fluxo05-1s.json
fail=0
check(){
  if grep -Fq -- "$1" "$2"; then printf 'PASS: %s\n' "$3";
  else printf 'FAIL: %s\n' "$3" >&2; fail=1; fi
}
check 'gd_canal_sub=1;focus=GD_CF_ID' "$ui" 'channel source picker is a Guide state'
check 'GD_CF_ID' "$folhas" 'channel source actions use stable IDs'
check 'pin_settings==3' "$ui" 'channel protection removal uses the PIN worker'
check 'if(!gd_perfil_pin())return 1;' "$ui" 'channel PIN needs a profile PIN first'
check 'gv_fonte_falha' "$ui" 'source failure keeps Guide recovery context'
check 'Sem programação' "$dock" 'no-program state has explicit copy'
check 'sources_options=0;gv_go("ajustes")' "$ui" 'Guide exposes the approved Ajustes route'
check 'J-24' "$map" 'approved J-24 capture is registered'
check 'J-37' "$map" 'approved J-37 capture is registered'
check 'materialRequested' "$map" 'capture map carries material contract'
check 'expectedFocusKey' "$map" 'capture map carries stable focus identity'
check 'J-24' "$atlas" 'supplemental atlas starts at J-24'
check 'J-37' "$atlas" 'supplemental atlas ends at J-37'
if ((fail)); then exit 1; fi
if command -v cc >/dev/null 2>&1; then
  cc -std=c11 -Wall -Wextra -Werror tests/f05_1s_guia_recovery.c -o "${TMPDIR:-/tmp}/f05-1s-contract"
  "${TMPDIR:-/tmp}/f05-1s-contract"
else
  printf 'SKIP: cc unavailable; IBM build must run the compiled harness\n'
fi
printf 'PASS: Fluxo 05 1S contract harness\n'
