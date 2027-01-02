#!/usr/bin/env python3
"""Check native PNG output and create reviewable mock | app comparisons."""
import itertools, json, os, pathlib, struct, subprocess, sys, zlib
root = pathlib.Path(sys.argv[1])
mock = pathlib.Path('/Volumes/ExternalSSD/tmp/servidores-polish')
files = sorted(root.glob('*-app.png'))
assert files, 'No app captures'
for app in files:
    b = app.read_bytes()
    assert b[:8] == b'\x89PNG\r\n\x1a\n'
    assert struct.unpack('>II', b[16:24]) == (1920, 1080)
    data = bytearray(); i = 8
    while i < len(b):
        n = struct.unpack('>I', b[i:i+4])[0]
        if b[i+4:i+8] == b'IDAT': data.extend(b[i+8:i+8+n])
        i += n+12
    raw = zlib.decompress(data)
    assert len(set(raw)) > 32 and len(b) > 15000, f'Blank capture: {app}'
    if app.name == 'detalhe-chip-app.png':
        proof = json.loads((root / 'detalhe-chip-rects.json').read_text())
        rects = proof['rects']
        if not proof.get('capsules', 1):
            # TV (TL-01): servers sit in the metadata line and in the "..." menu.
            assert rects == [], f'TV hero must not draw server capsules: {rects}'
            assert proof['navigation_ok'], 'D-pad must go from actions straight to the sections'
            print('PASS: TV hero without server capsules; D-pad enters the sections')
        else:
            assert len(rects) == 4, f'Expected friends, Vai tocar and two servers, without ratings: {rects}'
            overlaps = []
            for a, b in itertools.combinations(rects, 2):
                if (max(a[0], b[0]) < min(a[0]+a[2], b[0]+b[2]) and
                        max(a[1], b[1]) < min(a[1]+a[3], b[1]+b[3])):
                    overlaps.append((a, b))
            assert not overlaps, f'Overlapping detail rectangles: {overlaps}'
            assert all(w > 0 and h > 0 and x >= 0 and y >= 0 and
                       x+w <= 1920 and y+h <= 1080 for x, y, w, h in rects)
            assert proof['navigation_ok'], 'D-pad must follow actions, servers, friends, sections in both directions'
            friends, next_play, plex, jellyfin = rects
            assert next_play[0] + next_play[2] < plex[0] < jellyfin[0]
            assert all(abs(next_play[1] + next_play[3]/2 - p[1] - p[3]/2) < 1
                       for p in (plex, jellyfin)), 'Playback chip must align with sources'
            assert friends[1] > plex[1] + plex[3], 'Recommendation must follow source row'
            print('PASS: four detail rectangles do not overlap; source row and D-pad follow visual order')
    ref = mock / app.name.replace('-app.png', '.png')
    if ref.exists():
        trio = os.getenv('NUVIO_SHOT_TRIOS')
        out = root / app.name.replace('-app.png', '-tri.png' if trio else '-side-by-side.png')
        images = [str(ref)]
        if trio:
            material = 'glass' if os.getenv('NUVIO_SHOT_VIDRO') == '1' else 'solid'
            # Round 3 retains the approved 2.0.8 reference in its middle column.
            images.extend(['(', '/Volumes/ExternalSSD/tmp/rev/diretor21/21-j2/round3/' +
                           f'setup-pronto-100-{material}-tri.png', '-crop',
                           '1920x1080+1920+0', '+repage', ')'])
        subprocess.run(['magick', '-limit', 'thread', '1', *images, str(app),
                        '+append', '-define', 'png:compression-level=1', str(out)], check=True)
print(f'{len(files)} nonblank 1920x1080 app captures checked')
