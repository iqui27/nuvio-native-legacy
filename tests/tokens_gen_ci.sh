#!/usr/bin/env bash
set -euo pipefail

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

TMP=$(mktemp -d "${TMPDIR:-/tmp}/tokens-gen-ci-XXXXXX")
trap 'rm -rf "$TMP"' EXIT

echo "[1/4] gen-nv-tokens.py --check no repo + adulteracao de 1 byte + libMd5 opcional"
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
python3 -I - "$SYN_SRC" "$MD5_SRC" <<'PY'
import json, sys
from pathlib import Path
data = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
data["libMd5"] = "616722bdb3b9b4b4e8d5b13513d9118a"
Path(sys.argv[2]).write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
PY
python3 -I tools/tokens/gen-nv-tokens.py --src "$MD5_SRC" --out "$MD5_OUT" >/dev/null
python3 -I tools/tokens/gen-nv-tokens.py --check --src "$MD5_SRC" --out "$MD5_OUT" >/dev/null
grep -q '#define NV_TOKENS_LIB_MD5 "616722bdb3b9b4b4e8d5b13513d9118a"' "$MD5_OUT"

echo "[2/4] Contrato C da tabela estatica de materiais (6 superficies)"
cc -std=c99 -Wall -Wextra -Wpedantic -Werror -Isrc -x c -o "$TMP/mat_check" - <<'C'
#include <assert.h>
#include <math.h>
#include <string.h>
#include "nv_tokens.h"

int main(void) {
  assert(NV_MAT_COUNT == 6);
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
  assert(fabsf(chrome->vidro_densidade - (204.0f / 255.0f)) < 0.0001f);

  assert(strcmp(ilha->nome, "ilha") == 0);
  assert(ilha->vidro_cor == NV_C_GLASS_ISLAND);
  assert(ilha->solido_cor == NV_C_ISLAND_SOLID_FILL);

  assert(strcmp(modal->nome, "modal") == 0);
  assert(modal->vidro_cor == NV_C_GLASS_MODAL);
  assert(modal->vidro_desfoque == NV_BLUR_SURFACE);
  assert(modal->solido_cor == NV_C_ISLAND_SOLID_FILL_MODAL);

  assert(strcmp(painel->nome, "painel") == 0);
  assert(painel->vidro_cor == NV_C_GLASS_ISLAND);
  assert(painel->vidro_desfoque == NV_BLUR_SURFACE);
  assert(painel->solido_cor == NV_C_GLASS_SOLID);

  assert(strcmp(chip->nome, "chip") == 0);
  assert(chip->vidro_cor == NV_C_GLASS_CHIP);
  assert(chip->solido_cor == NV_C_SOLID_CHIP);

  assert(strcmp(botao->nome, "botao") == 0);
  assert(botao->vidro_cor == NV_C_GLASS_CTA_BASE);
  assert(botao->solido_cor == NV_C_SOLID_KEY);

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

echo "[3/4] check-diff-cores.py falha em linhas NOVAS com hex, 0x/255.0f ou floats soltos"
# Caso 3a: hex literal novo
printf '\nunsigned nova_cor = 0x1A1C21FFu;\n' >> "$REPO/src/legado.c"
OUT_A=$(python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref 2>&1 || true)
if python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref >/dev/null 2>&1; then
  echo "ERRO: deveria falhar para hex literal novo" >&2
  exit 1
fi
printf '%s\n' "$OUT_A" | grep -q '\[raw-hex\]'
git -C "$REPO" checkout -- src/legado.c

# Caso 3b: 0x../255.0f novo
printf '\nfloat canal = 0x1a / 255.0f;\n' >> "$REPO/src/legado.c"
OUT_B=$(python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref 2>&1 || true)
if python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref >/dev/null 2>&1; then
  echo "ERRO: deveria falhar para 0x../255.0f novo" >&2
  exit 1
fi
printf '%s\n' "$OUT_B" | grep -q '\[hex-div-255\]'
git -C "$REPO" checkout -- src/legado.c

# Caso 3c: gfx_cor / gfx_anel / gfx_vidro_ou_solido com 3 floats soltos novos
cat >> "$REPO/src/legado.c" <<'C'
void nova_funcao(void) {
  gfx_cor(r, 0.5f, 0.14f, 0.15f, 0.17f, a);
  gfx_anel(r, 0.5f, 1.0f, 0.22f, 0.23f, 0.26f, a);
  gfx_vidro_ou_solido(r, 0.5f, 0.80f, a, 0.071f, 0.075f, 0.086f, 0.98f);
}
C
OUT_C=$(python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref 2>&1 || true)
if python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref >/dev/null 2>&1; then
  echo "ERRO: deveria falhar para floats soltos em gfx_cor/gfx_anel/gfx_vidro_ou_solido" >&2
  exit 1
fi
test "$(printf '%s\n' "$OUT_C" | grep -c '\[loose-rgb-floats\]')" -eq 3
git -C "$REPO" checkout -- src/legado.c

echo "[4/4] check-diff-cores.py PASSA (rc=0) com 60 linhas legadas fora do diff + codigo novo limpo"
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
# Alteracoes em tests/ e src/nv_tokens.h sao excluidas do check de cor solta.
printf 'unsigned teste_hex = 0xABCDEF12u;\n' > "$REPO/tests/cor_teste.c"
git -C "$REPO" add src/legado.c tests/cor_teste.c
git -C "$REPO" commit -q -m "adiciona codigo limpo em arquivo legado"

python3 -I tools/tokens/check-diff-cores.py --repo "$REPO" --base base_ref

echo "tokens_gen_ci: PASS"
