#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

# Focused syntax gate for the three surfaces in this change; no link or full app build.
cc -fsyntax-only src/guia.c src/streams.c src/recenviar.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -Wno-deprecated-declarations -Wno-macro-redefined

# Guide setup and both drawers use the configured Glass leaf and retain an opaque path.
[ "$(rg -c 'materialPainelGuia\(p,' src/guia.c)" -eq 3 ]
rg -q 'if \(ajustes_vidro\(\)\) gfx_vidro_folha\(p, raio, a\)' src/guia.c
rg -q 'else gfx_cor\(p, raio, 0\.071f, 0\.075f, 0\.086f, 0\.98f \* a\)' src/guia.c

# The Sources sheet uses adjustable opacity/Frost in Glass mode and the shared
# opaque material when Glass is off. Send-to-friend rows use the poster-menu focus surface.
rg -q 'gfx_vidro_folha\(corpo,FOLHA_RAIO_IL/corpo.h,anim\)' src/streams.c
rg -q 'plrui_material_s\(corpo,FOLHA_RAIO_IL,0,anim,1\)' src/streams.c
rg -q '^  plrui_material\(p, RE_RAIO, 1, a\);' src/recenviar.c
rg -q 'gfx_vidro_painel\(b, 14\.0f / RE_COD_H, 0\.55f, a\)' src/recenviar.c
rg -q 'plrui_linha_foco\(r, h \* \.5f, k \* a\)' src/recenviar.c

# The row style/order menu uses the shared Glass leaf (follows glass opacity),
# with no opaque base under it; the solid island stays for Glass off.
rg -q '^    gfx_vidro_folha\(m, 30\.0f / m\.h, a\);' src/ctxmenu.c
rg -q '^  \} else ilhaCtx\(m, 30\.0f, a\);' src/ctxmenu.c

# Top chrome solid fallback uses the $solid-info token with no 1 px rim.
gfx_chrome_body=$(awk '/^void gfx_chrome\(/,/^}/' src/gfx.c)
printf '%s\n' "$gfx_chrome_body" | rg -q 'gfx_cor\(r, raio, GFX_TOK_RGB\(NV_C_SOLID_INFO\), a\);'
! printf '%s\n' "$gfx_chrome_body" | rg -q 'gfx_anel|0x1a'
rg -q 'NV_C_SOLID_INFO \(\$solid-info\), rimless' src/gfx.h
! rg -q 'gfx_chrome = .*1A1C21|gfx_chrome = .*1 px rim' src/gfx.h

echo 'glass surface contract: PASS'
