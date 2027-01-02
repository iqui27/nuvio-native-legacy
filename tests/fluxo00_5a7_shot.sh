#!/usr/bin/env bash
# Provas integradas do Fluxo 00 Lotes 5, 6 e 7 (movimento T1..T13, boot shader
# cheio+compacto, D64/D65 cliente) em 1920x1080, en, via container nuvio-build:2.1.
# NUNCA chama cap.py capture.
set -euo pipefail
cd "$(dirname "$0")/.."

sha="$(git rev-parse HEAD)"
lotes_dir="${NUVIO_LOTES_DIR:-/home/ubuntu/nuvio-pencil-lotes}"
saida="${1:-$lotes_dir/swarm-provas/track1-f00/$sha}"
mkdir -p "$saida/app" "$saida/lado"
saida="$(cd "$saida" && pwd)"

# 1) Testes unitarios rapidos de Fluxo 00 (Lote 1 logica + D64/QR)
bash tests/fluxo00_lote1.sh
read -r -a host_cf <<< "${FAROL_SHOT_CFLAGS:-}"
cc -O1 ${host_cf[@]+"${host_cf[@]}"} -Isrc src/parear.c src/qr.c src/js.c tests/fluxo00_parear_d64.c -o "$saida/.d64_test"
"$saida/.d64_test"
rm -f "$saida/.d64_test"

# 2) Compila e executa o harness GLES2 headless + gera lado/, pares.txt, grade.png, SHA256SUMS.txt
log="$saida/.run.log"
rm -f "$log" "$saida/motion.log"

rodar_container() {
  local ccache_dir="${TMPDIR:-/tmp}/nuvio-f00-ccache"
  mkdir -p "$ccache_dir"
  docker run --rm \
    -v "$PWD":/work \
    -v "$saida":/saida \
    -v "$lotes_dir":/lotes:ro \
    -v "$ccache_dir":/cache/ccache \
    -w /work --user "$(id -u):$(id -g)" \
    -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp -e CCACHE_DIR=/cache/ccache \
    -e FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:-}" \
    nuvio-build:2.1 bash -euo pipefail -c '
      unset SDL_VIDEODRIVER
      work=$(mktemp -d /tmp/nuvio-f00-5a7.XXXXXX)
      trap "rm -rf \"$work\"" EXIT
      export NUVIO_DADOS="$work/dados"
      mkdir -p "$NUVIO_DADOS" "$work/obj"
      read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
      read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
      fl=(-O1 -g -Isrc -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DRESOLVER_TESTE
          -Wno-deprecated-declarations "${cf[@]}" -DNV_LINUX_DESKTOP)
      if [ -n "${FAROL_SHOT_CFLAGS:-}" ]; then
        read -r -a extra_cf <<< "$FAROL_SHOT_CFLAGS"
        fl+=("${extra_cf[@]}")
      fi
      libs=("${lf[@]}" -lz -pthread -lm -ldl)
      ls src/*.c src/dts/*.c | grep -v "/main\.c$" > "$work/fontes"
      export objdir="$work/obj"
      printf "%s\0" "${fl[@]}" -w > "$work/flags"
      jobs="${FAROL_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
      xargs -P "$jobs" -I{} bash -c '\''
        f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$0"
        o="$objdir/$(echo "{}" | tr / _).o"
        cc "${f[@]}" -c "{}" -o "$o"'\'' "$work/flags" < "$work/fontes"
      cc "${fl[@]}" -Wall -Wextra -Wl,--wrap=SDL_GetTicks tests/fluxo00_5a7_shot.c "$work/obj"/*.o -o "$work/f00-5a7-shot" "${libs[@]}"
      xvfb-run -a -s "-screen 0 1920x1080x24" "$work/f00-5a7-shot" /saida/app /saida/motion.log
      python3 - /lotes /saida "'"$sha"'" <<'\''PY'\''
import hashlib, json, sys
from pathlib import Path
from PIL import Image

lotes = Path(sys.argv[1])
saida = Path(sys.argv[2])
sha = sys.argv[3]

specs = [
    ("L6/L5", "boot-fim-login-repouso", "l0neOt", lotes / "fluxo00-lote-6-boot/refs/l0neOt.png"),
    ("L5", "login-qr-renovando", "FcGTH", lotes / "fluxo00-lote-5-movimento/refs/FcGTH.png"),
    ("L5", "login-qr-erro-rede", "zUuc6", lotes / "fluxo00-lote-5-movimento/refs/zUuc6.png"),
    ("L5", "login-qr-trocando", "pRoie", lotes / "fluxo00-lote-5-movimento/refs/pRoie.png"),
    ("L5", "login-qr-pronto", "yRf5i", lotes / "fluxo00-lote-5-movimento/refs/yRf5i.png"),
    ("L5", "comecar-1-perfil", "a3a55", lotes / "fluxo00-lote-5-movimento/refs/a3a55.png"),
    ("L5", "comecar-2-trazer", "R9UXt", lotes / "fluxo00-lote-5-movimento/refs/R9UXt.png"),
    ("L5", "comecar-3-acompanhar", "W7Z9CN", lotes / "fluxo00-lote-5-movimento/refs/W7Z9CN.png"),
    ("L5", "comecar-4-pronto-vazio", "E8Py7", lotes / "fluxo00-lote-5-movimento/refs/E8Py7.png"),
    ("L5", "perfis-lista-cheia", "zm9BI", lotes / "fluxo00-lote-5-movimento/refs/zm9BI.png"),
    ("L5", "pin-vazio", "BYWAN", lotes / "fluxo00-lote-5-movimento/refs/BYWAN.png"),
    ("L5", "pin-errado", "P1xDF", lotes / "fluxo00-lote-5-movimento/refs/P1xDF.png"),
    ("L5", "gerenciar-add-cor", "qKulb", lotes / "fluxo00-lote-5-movimento/refs/qKulb.png"),
    ("L5", "gerenciar-remover-confirmar", "mXL4i", lotes / "fluxo00-lote-5-movimento/refs/mXL4i.png"),
    ("L7/r66vRF", "d64-aguardando", "vMPpw", lotes / "fluxo00-lote-7-d64-d65/refs/vMPpw.png"),
    ("L7/r66vRF", "d64-escaneado", "vf0rg", lotes / "fluxo00-lote-7-d64-d65/refs/vf0rg.png"),
    ("L7/r66vRF", "d64-expirado", "rpmCZ", lotes / "fluxo00-lote-7-d64-d65/refs/rpmCZ.png"),
    ("L7/ejD0q", "d65-entrada", "LZtEo", lotes / "fluxo00-lote-7-d64-d65/refs/LZtEo.png"),
    ("L7/ejD0q", "d65-destino", "ucEjR", lotes / "fluxo00-lote-7-d64-d65/refs/ucEjR.png"),
    ("L7/ejD0q", "d65-criando-sessao", "pOjZS", lotes / "fluxo00-lote-7-d64-d65/refs/pOjZS.png"),
    ("L7/ejD0q", "d65-falha", "N9yWWb", lotes / "fluxo00-lote-7-d64-d65/refs/N9yWWb.png"),
    ("L7/ejD0q", "d65-upgrade", "mN3cb", lotes / "fluxo00-lote-7-d64-d65/refs/mN3cb.png"),
]

pares_lines = [f"# Fluxo 00 Lotes 5-7 :: HEAD {sha}", "# lote | state | specId | ref | app | lado"]
thumbs = []
for lote, st, sid, ref_path in specs:
    app_path = saida / "app" / f"after-{st}.png"
    assert app_path.exists(), f"missing {app_path}"
    assert ref_path.exists(), f"missing {ref_path}"
    im_app = Image.open(app_path).convert("RGB")
    assert im_app.size == (1920, 1080), f"{app_path} size {im_app.size}"
    im_ref = Image.open(ref_path).convert("RGB").resize((1920, 1080))
    # Verifica safe zone (nenhum texto/CTA brilhante abaixo de y=1032)
    safe_max = max(hi for (_, hi) in im_app.crop((0, 1033, 1920, 1080)).getextrema())
    assert safe_max <= 64, f"{app_path} violou safe zone y>1032 (max_rgb={safe_max})"
    lado = Image.new("RGB", (1920 * 2, 1080), (16, 17, 20))
    lado.paste(im_ref, (0, 0))
    lado.paste(im_app, (1920, 0))
    lado_path = saida / "lado" / f"{sid}-{st}.png"
    lado.save(lado_path)
    thumbs.append(lado.resize((960, 270)))
    pares_lines.append(f"{lote} | {st} | {sid} | {ref_path.name} | app/{app_path.name} | lado/{lado_path.name}")

(saida / "pares.txt").write_text("\n".join(pares_lines) + "\n", encoding="utf-8")

# Contact sheet grade.png (2 colunas x 11 linhas de pares lado-a-lado)
cols = 2
rows = (len(thumbs) + cols - 1) // cols
tw, th = thumbs[0].size
grade = Image.new("RGB", (cols * tw, rows * th), (11, 11, 12))
for idx, im in enumerate(thumbs):
    grade.paste(im, ((idx % cols) * tw, (idx // cols) * th))
grade.save(saida / "grade.png")

# SHA256SUMS.txt
entries = []
for p in sorted(saida.rglob("*")):
    if p.is_file() and p.name not in ("SHA256SUMS.txt", ".run.log"):
        rel = p.relative_to(saida).as_posix()
        h = hashlib.sha256(p.read_bytes()).hexdigest()
        entries.append(f"{h}  {rel}\n")
(saida / "SHA256SUMS.txt").write_text("".join(entries), encoding="utf-8")
print(f"pares: {len(specs)}/22 gerados em {saida}")
PY
    ' | tee "$log"
}

rodar_container
grep -q '^fluxo00_5a7_shot: ok$' "$log" || { echo "fluxo00_5a7_shot.sh: FALHOU"; exit 1; }
! grep -q '^FAIL ' "$saida/motion.log" || { echo "fluxo00_5a7_shot.sh: motion FAIL"; exit 1; }
rm -f "$log"
echo "fluxo00_5a7_shot.sh: ok ($saida)"
