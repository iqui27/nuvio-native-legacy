#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
fail=0
pass() { printf 'PASS: %s\n' "$1"; }
fail() { printf 'FAIL: %s\n' "$1"; exit 1; }
grep -Eq '^#define NV_MOTION_SETTINGS_SCENE_MS[[:space:]]+220([[:space:]]|$)' src/nv_tokens.h && pass 'settings scene duration is 220 ms' || fail 'settings scene duration drifted'
grep -Eq '^#define NV_MOTION_SETTINGS_DEPTH_MS[[:space:]]+320([[:space:]]|$)' src/nv_tokens.h && pass 'settings depth transition is 320 ms' || fail 'settings depth transition drifted'
grep -Eq '^#define AJ2_CONTROL_MIN_H[[:space:]]+56\.0f' src/ajustes_ux_v2.inc && pass 'interactive control minimum is 56 px' || fail 'interactive control minimum drifted'
grep -Eq 'fmaxf\(AJ2_CONTROL_MIN_H, 50\.0f \+ 8\.0f \* f\)' src/ajustes_ux_v2.inc && pass 'compact menu measurement clamps to the minimum height' || fail 'compact menu height clamp missing'
grep -Eq 'pgTroca = fminf\(1, pgTroca \+ dt \* 1000\.0f / \(red \? PG_RED_MS : \(float\)NV_MOTION_SETTINGS_SCENE_MS\)\);' src/ajustes_tri_pagina.inc && pass 'scene transition reads the token' || fail 'scene transition is hard-coded'
grep -Eq 'NV_MOTION_SETTINGS_DEPTH_MS / 1000\.0f' src/ajustes_tri.inc && pass 'depth transition reads the token' || fail 'depth transition is hard-coded'
grep -Eq 'return triBladeLayout\(\) \? TRI_P_TOPO \+ TRI_P_H : NV_VTELA_H - 80\.0f;' src/ajustes_tri_desenho.inc && pass 'island base keeps the bottom safe area' || fail 'island base safe area drifted'
grep -Eq '^#define PG_RED_MS \(\(float\)NV_MOTION_FADE_REDUCED_MS\)' src/ajustes_tri_pagina.inc && grep -Eq 'if \(red\) \{ pgP = \(float\)pgDest; pgPV = 0; pgListaA = pgRampa\(pgListaA, pgP, dt, PG_RED_MS\); \}' src/ajustes_tri_pagina.inc && pass 'reduced motion still uses the shared transition policy' || fail 'reduced motion transition policy missing'
grep -Eq 'PG_W[[:space:]]+\(5\.2f / TRI_SETTINGS_DEPTH_SEC\)' src/ajustes_tri_pagina.inc && grep -Eq 'if \(fabsf\(x - alvo\) < 0\.003f && fabsf\(\*v\) < 0\.06f\) \{ x = alvo; \*v = 0; \}' src/ajustes_tri_pagina.inc && pass 'depth transition reaches the exact endpoint' || fail 'depth transition endpoint is hard-coded'
python3 -c "
import json,collections,sys
s=json.load(open('docs/fluxo08/spec-nodes.json',encoding='utf-8'))['specs']
l=json.load(open('docs/fluxo08/status-ledger.json',encoding='utf-8'))
c=collections.Counter(x['family'] for x in s)
ok=len(s)==167 and c=={'N':24,'P':27,'I':84,'S':32} and len({x['specId'] for x in s})==167
ok=ok and [x['specId'] for x in l['states']]==[x['specId'] for x in s] and all(x['status'] in l['statuses'] for x in l['states'])
ok=ok and all(x['status']!='approved' or x['evidence'] for x in l['states'])
sys.exit(0 if ok else 1)" && pass 'ledger covers all 167 atlas states with valid statuses' || fail 'status ledger drifted from atlas'
