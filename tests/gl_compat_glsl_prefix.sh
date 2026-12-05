#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."

tmp=$(mktemp -d "$TMPDIR/nuvio-gl-compat-prefix.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/stub/GLES2"
cat > "$tmp/stub/GLES2/gl2.h" <<'EOF'
typedef unsigned int GLuint;
typedef unsigned int GLenum;
typedef int GLint;
typedef int GLsizei;
static inline void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h,
    GLint b, GLenum f, GLenum ty, const void *p) { (void)t;(void)l;(void)i;(void)w;(void)h;(void)b;(void)f;(void)ty;(void)p; }
static inline void glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y,
    GLsizei w, GLsizei h, GLenum f, GLenum ty, const void *p) { (void)t;(void)l;(void)x;(void)y;(void)w;(void)h;(void)f;(void)ty;(void)p; }
EOF

python3 - "$tmp/dump.c" <<'PY'
import re, sys

with open("src/gfx.c", "r", encoding="utf-8") as f:
    src = f.read()

def slice_block(start_pat, end_pat):
    m1 = re.search(start_pat, src, re.M)
    assert m1, f"start not found: {start_pat}"
    m2 = re.search(end_pat, src[m1.start():], re.M)
    assert m2, f"end not found: {end_pat}"
    return src[m1.start():m1.start() + m2.end()]

vs = slice_block(r'^static const char \*VS =', r'^  "\}\\n";')
fs_block = slice_block(r'^#define NV_DESF_W ', r'^\};')
vid = slice_block(r'^static const char \*VID_VS =', r'^  "\}\\n";\n\nstatic void vidLiberar')
# Strip trailing function signature line from vid slice
vid = vid[:vid.rfind("\nstatic void vidLiberar")]

out = """#include <stdio.h>
#include "gfx.h"
""" + vs + "\n" + fs_block + "\n" + vid + """
int main(void) {
  int n = (int)(sizeof(FS_CORPO) / sizeof(FS_CORPO[0]));
  int count = 0;
  printf("SHADER:VS\\n%s\\n<<<END>>>\\n", VS); count++;
  printf("SHADER:VID_VS\\n%s\\n<<<END>>>\\n", VID_VS); count++;
  printf("SHADER:VID_FS\\n%s\\n<<<END>>>\\n", VID_FS); count++;
  printf("SHADER:FS_HERO\\n%s#define HERO_CARD\\n%s%s%s\\n<<<END>>>\\n",
         FS_CABECA, FS_SDF, FS_COVER, FS_CORPO[0]); count++;
  for (int i = 0; i < n; i++) {
    if (!FS_CORPO[i]) continue;
    printf("SHADER:FS_CORPO_%d\\n%s%s%s%s\\n<<<END>>>\\n",
           i, FS_CABECA, FS_SDF, FS_COVER, FS_CORPO[i]);
    count++;
  }
  fprintf(stderr, "EXTRACTED=%d\\n", count);
  return 0;
}
"""
with open(sys.argv[1], "w", encoding="utf-8") as f:
    f.write(out)
PY

cc -I"$tmp/stub" -Isrc -DNV_GLES_NO_MAC -U_WIN32 -Wall -Wextra -Werror "$tmp/dump.c" -o "$tmp/dump"
"$tmp/dump" > "$tmp/shaders.txt"

python3 - "$tmp/shaders.txt" <<'PY'
import re, subprocess, sys

with open(sys.argv[1], "r", encoding="utf-8") as f:
    raw = f.read()

blocks = [b for b in raw.split("<<<END>>>\n") if b.strip()]
assert len(blocks) >= 60, f"unexpected shader count: {len(blocks)}"

def pp(src, defs):
    p = subprocess.run(
        ["cc", "-E", "-P", "-x", "c"] + defs + ["-"],
        input=src, check=True, capture_output=True, text=True
    )
    return p.stdout

# 1. Desktop-backed GLES2 wrappers without GL_ES (e.g. YaGL GLESv2): zero precision keywords allowed
for blk in blocks:
    name, src = blk.split("\n", 1)
    out = pp(src, [])
    hits = re.findall(r'\b(?:precision|lowp|mediump|highp)\b', out)
    assert not hits, f"{name} leaked GLSL ES qualifiers without GL_ES: {hits}"

# 2. Standard GLES2 without highp in fragment shaders
for blk in blocks:
    name, src = blk.split("\n", 1)
    out = pp(src, ["-DGL_ES"])
    assert "precision mediump float;" in out, f"{name} missing precision mediump float under GL_ES"
    if name.startswith("FS_CORPO_") or name == "FS_HERO":
        assert "varying mediump vec2 vUv;" in out, f"{name} lost mediump varying fallback"

# 3. GLES2 with GL_FRAGMENT_PRECISION_HIGH
for blk in blocks:
    name, src = blk.split("\n", 1)
    out = pp(src, ["-DGL_ES", "-DGL_FRAGMENT_PRECISION_HIGH"])
    assert "precision mediump float;" in out, f"{name} missing precision mediump float under highp GL_ES"
    if name.startswith("FS_CORPO_") or name == "FS_HERO":
        assert "varying highp vec2 vUv;" in out, f"{name} lost highp varying"

print(f"PASS: gl_compat_glsl_prefix verified {len(blocks)} shaders across 3 GLSL profiles")
PY
