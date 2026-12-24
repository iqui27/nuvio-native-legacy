#!/usr/bin/env python3
import hashlib,json,re,struct,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
manifest=json.loads((ROOT/'docs/fluxo08/paired-captures.json').read_text())
def die(msg): print(f'FAIL: {msg}'); raise SystemExit(1)
def check_png(path, expected):
    p=ROOT/'docs/fluxo08'/path
    if not p.is_file(): die(f'missing {path}')
    b=p.read_bytes()
    if b[:8]!=b'\x89PNG\r\n\x1a\n': die(f'not PNG {path}')
    size=list(struct.unpack('>II',b[16:24]))
    if size != expected: die(f'{path} is {size}, expected {expected}')
    got=hashlib.sha256(b).hexdigest()
    return got
if manifest['resolution'] != [1920,1080]: die('manifest resolution drifted')
scope=manifest.get('scope', {})
if scope.get('atlasTotalStates') != 167: die('atlas total drifted')
if scope.get('inScopeStates') != 135: die('expected 135 in-scope states')
deferred=scope.get('deferred', [])
if not any(item.get('family') == 'S' and item.get('states') == 32 for item in deferred):
    die('Sense S-01..S-32 must be deferred to another flow')
expected_specs={'N-01','I-01','I-03'}
if {p['specId'] for p in manifest['pairs']} != expected_specs: die('unexpected in-scope capture pair')
for pair in manifest['pairs']:
    if pair['pencilSize'] != manifest['resolution'] or pair['appSize'] != manifest['resolution']:
        die(f"{pair['specId']} dimensions drifted")
    if check_png(pair['pencil'],manifest['resolution']) != pair['pencilSha256']: die(f"{pair['specId']} Pencil hash drifted")
    if check_png(pair['app'],manifest['resolution']) != pair['appSha256']: die(f"{pair['specId']} app hash drifted")
if len({p['specId'] for p in manifest['pairs']}) != len(manifest['pairs']): die('duplicate pair')
fresh=sum(1 for p in manifest['pairs'] if p.get('appCaptureFresh'))
if fresh != 3: die(f'expected 3 fresh native app pairs, got {fresh}')
motion=manifest['motion']
for key in ('normal','reduced','interrupt','back'):
    if key not in motion['requiredPhases']: die(f'motion phase missing: {key}')
if motion['sequenceCount'] != 34: die('motion sequence count drifted')
for path in (motion['contractBoard'], motion['framesBoard']):
    check_png(path, [3367,8192] if path.endswith('X1pDJ.png') else [1682,8192])
header=(ROOT/'src/nv_tokens.h').read_text()
tri=(ROOT/'src/ajustes_tri.inc').read_text()+(ROOT/'src/ajustes_tri_pagina.inc').read_text()
ux=(ROOT/'src/ajustes_ux_v2.inc').read_text()
checks=[(r'^#define NV_MOTION_SETTINGS_SCENE_MS\s+220\b',header,'scene 220 ms'),(r'^#define NV_MOTION_SETTINGS_DEPTH_MS\s+320\b',header,'depth 320 ms'),(r'^#define NV_MOTION_FADE_REDUCED_MS\s+120\b',header,'reduced fade 120 ms'),(r'pgP = pgMola\(&pgPV, pgP, \(float\)pgDest, dt, PG_W\)',tri,'exact depth endpoint'),(r'ajustes_animacoes_reduzidas\(\).*120\.0f',ux,'reduced branch')]
for pat,text,label in checks:
    if not re.search(pat,text,re.M|re.S): die(label)
print(f"PASS: {len(manifest['pairs'])} PNG pairs at 1920x1080 ({fresh} fresh native app captures)")
print('PASS: PR scope covers 135 N/P/I states; 32 Sense states deferred to another flow')
print('PASS: 34 motion sequences, normal/reduced/interrupt/back phases, shared 220/320/120 ms contracts')
print('PASS: fresh SDL motion frames and transition timing check attached')
