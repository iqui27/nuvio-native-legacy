#!/usr/bin/env bash
set -euo pipefail

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

TMP=$(mktemp -d "${TMPDIR:-/tmp}/tokens-gen-ci-XXXXXX")
trap 'rm -rf "$TMP"' EXIT

expect_rc() {
  local expected=$1 actual=0 output
  shift
  output=$("$@" 2>&1) || actual=$?
  if [[ "$actual" != "$expected" ]]; then
    printf 'ERRO: rc=%s, esperado rc=%s em %s\n%s\n' "$actual" "$expected" "$*" "$output" >&2
    return 1
  fi
  printf '%s\n' "$output"
}

echo "[1/5] gen-nv-tokens.py --check no repo + adulteracao de 1 byte + libMd5 opcional"
python3 -I tools/tokens/gen-nv-tokens.py --check

SYN_SRC="$TMP/pencil-vars.json"
SYN_OUT="$TMP/nv_tokens.h"
cp tools/tokens/pencil-vars.json "$SYN_SRC"
cp src/nv_tokens.h "$SYN_OUT"
python3 -I tools/tokens/gen-nv-tokens.py --check --src "$SYN_SRC" --out "$SYN_OUT"

# Adultera exatamente 1 byte do header sintetico e confirma que --check falha (rc=1).
python3 -I - "$SYN_OUT" <<'PY'
import sys
from pathlib import Path
p = Path(sys.argv[1])
data = bytearray(p.read_bytes())
idx = data.index(b"0x24262CFFu")
data[idx + 2] = ord("3")
p.write_bytes(bytes(data))
PY
if python3 -I tools/tokens/gen-nv-tokens.py --check --src "$SYN_SRC" --out "$SYN_OUT" >/dev/null 2>&1; then
  echo "ERRO: gen-nv-tokens.py --check deveria falhar com 1 byte adulterado" >&2
  exit 1
fi

# Testa libMd5 opcional no JSON sem quebrar JSON sem ele.
MD5_SRC="$TMP/pencil-vars-md5.json"
MD5_OUT="$TMP/nv_tokens_md5.h"
EXPECTED_LIB_MD5=$(python3 -I -c 'import hashlib; print(hashlib.md5(b"nuvio-tokens-lib-test").hexdigest())')
python3 -I - "$SYN_SRC" "$MD5_SRC" "$EXPECTED_LIB_MD5" <<'PY'
import json, sys
from pathlib import Path
data = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
data["libMd5"] = sys.argv[3]
Path(sys.argv[2]).write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
PY
MD5_MISSING=$(expect_rc 1 python3 -I tools/tokens/gen-nv-tokens.py --require-lib-md5 --src "$SYN_SRC" --out "$MD5_OUT")
printf '%s\n' "$MD5_MISSING" | grep -q 'libMd5'
test ! -e "$MD5_OUT"
python3 -I tools/tokens/gen-nv-tokens.py --require-lib-md5 --src "$MD5_SRC" --out "$MD5_OUT" >/dev/null
python3 -I tools/tokens/gen-nv-tokens.py --check --require-lib-md5 --src "$MD5_SRC" --out "$MD5_OUT" >/dev/null
cc -std=c99 -Wall -Wextra -Wpedantic -Werror -I"$TMP" -DEXPECTED_LIB_MD5="\"$EXPECTED_LIB_MD5\"" -x c -o "$TMP/md5_check" - <<'C'
#include <assert.h>
#include <string.h>
#include "nv_tokens_md5.h"
int main(void) {
  assert(strcmp(nv_tokens_lib_md5(), EXPECTED_LIB_MD5) == 0);
  return 0;
}
C
"$TMP/md5_check"

mkdir "$TMP/src"
cat > "$TMP/src/colisoes.h" <<'C'
#define nv_tokens_lib_md5() "metadado local"
typedef enum { NV_MAT_CHROME, NV_MAT_COUNT } NvMaterialId;
typedef struct { unsigned cor; } NvMaterialSpec;
const NvMaterialSpec* nv_material_spec(NvMaterialId id);
C
COLLISIONS=$(expect_rc 1 python3 -I tools/tokens/gen-nv-tokens.py --out "$TMP/src/nv_tokens.h")
for name in NV_MAT_CHROME NV_MAT_COUNT NvMaterialId NvMaterialSpec nv_material_spec nv_tokens_lib_md5; do
  printf '%s\n' "$COLLISIONS" | grep -Fxq "$name"
done
cat > "$TMP/src/colisoes.h" <<'C'
const NvMaterialSpec *material_atual(void) { return nv_material_spec(NV_MAT_CHROME); }
const char *metadado(void) { return nv_tokens_lib_md5(); }
C
python3 -I tools/tokens/gen-nv-tokens.py --out "$TMP/src/nv_tokens.h" >/dev/null

echo "[2/5] Contrato C da tabela estatica de materiais (6 superficies)"
cc -std=c99 -Wall -Wextra -Wpedantic -Werror -Isrc -x c -o "$TMP/mat_check" - <<'C'
#include <assert.h>
#include <math.h>
#include <string.h>
#include "nv_tokens.h"

int main(void) {
  assert(NV_MAT_COUNT == 6);
  assert(strcmp(nv_tokens_lib_md5(), "") == 0);
  const NvMaterialSpec *chrome = nv_material_spec(NV_MAT_CHROME);
  const NvMaterialSpec *ilha = nv_material_spec(NV_MAT_ILHA);
  const NvMaterialSpec *modal = nv_material_spec(NV_MAT_MODAL);
  const NvMaterialSpec *painel = nv_material_spec(NV_MAT_PAINEL);
  const NvMaterialSpec *chip = nv_material_spec(NV_MAT_CHIP);
  const NvMaterialSpec *botao = nv_material_spec(NV_MAT_BOTAO);

  assert(strcmp(chrome->nome, "chrome") == 0);
  assert(chrome->vidro_cor == NV_C_GLASS_ISLAND);
  assert(chrome->vidro_desfoque == NV_BLUR_CAPSULE);
  assert(chrome->solido_cor == NV_C_SOLID_INFO);
  assert(chrome->vidro_borda == 0u);
  assert(chrome->solido_borda == 0u);
  assert(fabsf(chrome->vidro_densidade - (204.0f / 255.0f)) < 0.0001f);

  assert(strcmp(ilha->nome, "ilha") == 0);
  assert(ilha->vidro_cor == NV_C_GLASS_ISLAND);
  assert(ilha->solido_cor == NV_C_ISLAND_SOLID_FILL);
  assert(ilha->vidro_borda == 0u);
  assert(ilha->solido_borda == 0u);

  assert(strcmp(modal->nome, "modal") == 0);
  assert(modal->vidro_cor == NV_C_GLASS_MODAL);
  assert(modal->vidro_desfoque == NV_BLUR_SURFACE);
  assert(modal->solido_cor == NV_C_ISLAND_SOLID_FILL_MODAL);
  assert(modal->vidro_borda == 0u);
  assert(modal->solido_borda == 0u);

  assert(strcmp(painel->nome, "painel") == 0);
  assert(painel->vidro_cor == NV_C_GLASS_ISLAND);
  assert(painel->vidro_desfoque == NV_BLUR_SURFACE);
  assert(painel->solido_cor == NV_C_SOLID_INFO);
  assert(painel->vidro_borda == 0u);
  assert(painel->solido_borda == 0u);

  assert(strcmp(chip->nome, "chip") == 0);
  assert(chip->vidro_cor == NV_C_GLASS_CHIP);
  assert(chip->solido_cor == NV_C_SOLID_CHIP);
  assert(chip->vidro_borda == NV_C_STROKE_SOFT);
  assert(chip->solido_borda == NV_C_STROKE_SOFT);

  assert(strcmp(botao->nome, "botao") == 0);
  assert(botao->vidro_cor == NV_C_GLASS_CHIP);
  assert(botao->solido_cor == NV_C_SOLID_CHIP);
  assert(botao->vidro_borda == NV_C_STROKE_SOFT);
  assert(botao->solido_borda == NV_C_STROKE_SOFT);

  assert(nv_material_spec((NvMaterialId)999) == ilha);
  return 0;
}
C
"$TMP/mat_check"

# Prepara repositorio sintetico com dezenas de numeros soltos pre-existentes.
REPO="$TMP/repo"
mkdir -p "$REPO/src" "$REPO/tests"
git -C "$REPO" init -q
git -C "$REPO" config user.email "ci@test.local"
git -C "$REPO" config user.name "CI Test"

python3 -I - "$REPO/src/legado.c" <<'PY'
import sys
from pathlib import Path
lines = ["/* Arquivo legado cheio de cores antigas pre-existentes */", "void desenhar_legado(void) {"]
for idx in range(15):
    lines.append(f"  unsigned cor_hex_{idx} = 0x1A1C{idx:02X}FFu;")
    lines.append(f"  gfx_cor(r, 0.5f, 0x1a / 255.0f, 0x1c / 255.0f, 0x21 / 255.0f, a);")
    lines.append(f"  gfx_anel(r, 0.5f, 1.0f, 0.14f, 0.15f, 0.17f, a);")
    lines.append(f"  gfx_vidro_ou_solido(r, 0.5f, 0.80f, a, 0.071f, 0.075f, 0.086f, 0.98f);")
lines.append("}")
Path(sys.argv[1]).write_text("\n".join(lines) + "\n", encoding="utf-8")
PY
cp src/nv_tokens.h "$REPO/src/nv_tokens.h"
git -C "$REPO" add src/legado.c src/nv_tokens.h
git -C "$REPO" commit -q -m "base legado"
git -C "$REPO" branch -M base_ref
git -C "$REPO" checkout -q -b pr_branch

echo "[3/5] check-diff-cores.py falha em linhas NOVAS com hex, 0x/255.0f ou floats soltos"
check_diff() {
  python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref "$@"
}

cat >> "$REPO/src/legado.c" <<'C'
const char *css = "#1A1C21";
unsigned novaCor = 0x1A1C21FFu;
float canal = 0x1A / 255.0f;
void nova_funcao(void) {
  unsigned selected = gfx_material_rgba(
      0x112233FFu) & mask;
  unsigned bg = enabled && 0x445566FFu;
  gfx_cor(r, 0.5f, 0.141f, 0.149f, 0.173f, a);
  gfx_anel(r, 0.5f, 1.0f, 0.22f, 0.23f, 0.26f, a);
  gfx_vidro_ou_solido(r, 0.5f, 0.80f, a, 0.071f, 0.075f, 0.086f, 0.98f);
}
// [mestre:UNmlY]
static unsigned desenhar_mestre(
    int estado)
{
  if (estado) return 0x223344FFu;
  return 0;
} unsigned checksum = 0x12345678u;
C
CHECK_OUT=$(expect_rc 1 check_diff)
for literal in '#1A1C21' 0x1A1C21FFu 0x112233FFu 0x223344FFu 0x445566FFu; do
  printf '%s\n' "$CHECK_OUT" | grep -Fq "[raw-hex] $literal ->"
done
test "$(printf '%s\n' "$CHECK_OUT" | grep -c '\[raw-hex\]')" -eq 5
printf '%s\n' "$CHECK_OUT" | grep -Fq '[hex-div-255] 0x1A / 255.0f'
test "$(printf '%s\n' "$CHECK_OUT" | grep -c '\[loose-rgb-floats\]')" -eq 3
git -C "$REPO" checkout -- src/legado.c

echo "[4/5] check-diff-cores.py PASSA (rc=0) com 60 linhas legadas fora do diff + codigo novo limpo"
cat >> "$REPO/src/legado.c" <<'C'
/* Comentario citando #1A1C21 e 0x1a / 255.0f nao dispara erro */
void nova_limpa(GfxRect r, float a, unsigned mask_in) {
  unsigned byte_ok = mask_in & 0x000000FFu;
  (void)byte_ok;
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
  gfx_anel(r, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_STROKE_SOFT), a);
  gfx_vidro_ou_solido(r, 0.5f, 0.80f, a, GFX_TOK_RGB(NV_C_GLASS_SOLID), 1.0f);
  gfx_cor(r, 0.0f, 0, 0, 0, 0.55f * a);
  gfx_anel(r, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
}
C
cat >> "$REPO/src/legado.c" <<'C'
#define EBML_SEGMENT 0x18538067u
#define IDIOMA_CODIGO 0x22B59Cu
static unsigned ids_ebml[] = {
  0x1F43B675u, 0x1549A966u, 0x1043A770u, 0x1941A469u,
  0x1254C367u, 0x1A45DFA3u, 0x22B59C, 0x22B59D,
};
unsigned core = 0x811C9DC5u, record = 0x01000193, format = 0xEDB88320u;
unsigned hash = 0x9E3779B9u, egl = 0x000031D7, tamanho = 0x100000;
unsigned color_mask = 0xFFFFFFFFu, color_limit = 0x7FFFFFFF;
unsigned color_sign = 0x80000000u, color_max = 0x00FFFFFFu;
unsigned color_unicode = 0x10FFFF;
unsigned bit_flags(unsigned bg) {
  glClear(0x00004000);
  bg &= (0x0FFFFFFFu);
  bg |= 0x11000000u;
  return ((bg << 0x100000) ^ 0x221122FFu) & ~0x12345678u;
}
const char *msg = "Texto descritivo com exemplo #deadbeef para fins de depuracao";
const char *escaped_hex = "unsigned cor = 0x1A1C21FFu;";
// [mestre:sem_cor]
static unsigned flags(unsigned bg) {
  bg &=
      (0x112233FFu);
  return (0x223344FFu) | 0xFFFFFFFFu;
}
C
# Move e reindenta uma chamada legada entre hunks do mesmo arquivo.
python3 -I - "$REPO/src/legado.c" <<'PYTHON'
import sys
from pathlib import Path
p = Path(sys.argv[1])
text = p.read_text(encoding="utf-8")
legacy = "  gfx_anel(r, 0.5f, 1.0f, 0.14f, 0.15f, 0.17f, a);\n"
text = text.replace(legacy, "", 1)
text += "void mover_legado(void) {\n    " + legacy.lstrip() + "}\n"
p.write_text(text, encoding="utf-8")
PYTHON
# Alteracoes em tests/, vendor/ e headers gerados ficam fora do check.
printf 'const char *cor = "#ABCDEF";\n' > "$REPO/tests/cor_teste.c"
printf '\nconst char *cor = "#ABCDEF";\n' >> "$REPO/src/nv_tokens.h"
printf 'const char *cor = "#ABCDEF";\n' > "$REPO/src/idioma_fixture.h"
mkdir "$REPO/src/vendor"
printf 'const char *cor = "#ABCDEF"; float canal = 0x1A / 255.0f;\n' > "$REPO/src/vendor/amalgam.c"
git -C "$REPO" add src tests
git -C "$REPO" commit -q -m "adiciona codigo limpo em arquivo legado"

check_diff

# Uma remocao compensa uma unica adicao, mesmo que haja duplicatas legadas.
printf '\nvoid duplicar_legado(void) {\n  gfx_anel(r, 0.5f, 1.0f, 0.14f, 0.15f, 0.17f, a);\n}\n' >> "$REPO/src/legado.c"
DUPLICATE=$(expect_rc 1 check_diff)
test "$(printf '%s\n' "$DUPLICATE" | grep -c '\[loose-rgb-floats\]')" -eq 1
git -C "$REPO" checkout -- src/legado.c

echo "[5/5] --head usa o merge-base do alvo, inclusive quando diverge do checkout"
git -C "$REPO" checkout -q base_ref
printf 'const char *cor_base = "#1A1C21";\n' > "$REPO/src/base.c"
git -C "$REPO" add src/base.c
git -C "$REPO" commit -qm "cor anterior ao head alternativo"
git -C "$REPO" checkout -q -b outro_head
printf 'int nova_flag = 1;\n' >> "$REPO/src/base.c"
git -C "$REPO" commit -qam "alteracao limpa no head alternativo"
git -C "$REPO" checkout -q pr_branch
check_diff --head outro_head

echo "tokens_gen_ci: PASS"
