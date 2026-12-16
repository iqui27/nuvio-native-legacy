#!/bin/bash
# #637: o ajuste de negrito vale para o arabe como para o latim, no fluxo real
# (plainass_document -> ass_carregar -> ass_plain_style_locked) — ver
# tests/arabe_negrito_libass.c. Usa o libass do sistema quando ha; a validacao
# com o libass hibrido de producao (o mesmo do .tpk e do .apk) fica registrada
# na evidencia da correcao.
set -eu
cd "$(dirname "$0")/.."
if ! command -v pkg-config >/dev/null 2>&1 || ! pkg-config --exists libass; then
  echo "arabe_negrito_libass: libass ausente (teste ignorado)"
else
  cc -DNV_ASS_LIBASS -include tests/ass_pisca_gl.h -Isrc tests/arabe_negrito_libass.c \
    src/assperf.c src/asspeso.c src/assfios.c src/plainass.c src/bidi.c src/fontefamilias.c \
    -o "${TMPDIR:-/tmp}/nuvio-arabe-negrito-libass" \
    $(pkg-config --cflags --libs libass fribidi) -lm -lpthread
  "${TMPDIR:-/tmp}/nuvio-arabe-negrito-libass"
fi

# CONTRATO ESTATICO do caminho Android (a regressao original da #637 era um
# Android sem o motor libass inteiro — 2.0.7): o motor tem de estar na build,
# as fontes no pacote e a extracao no host.
grep -q 'NV_ASS_LIBASS' android/app/src/main/cpp/CMakeLists.txt ||
  { echo "arabe_negrito_libass: Android sem NV_ASS_LIBASS"; exit 1; }
grep -q 'cp deploy/app/fonts/\* "\$EST/assets/fonts/"' tools/android.sh ||
  { echo "arabe_negrito_libass: fonts fora do pacote do apk"; exit 1; }
[ -f deploy/app/fonts/NotoNaskhArabic-Bold.ttf ] ||
  { echo "arabe_negrito_libass: NotoNaskhArabic-Bold.ttf ausente de deploy/app/fonts"; exit 1; }

# O desenho corrigido (#637): nenhum peso forcado na troca de fonte — nem no
# documento simples nem na marcacao de authored. O peso vem do estilo (o
# ajuste da pessoa) e do \b explicito, como no latim.
grep -q '\\\\fnNoto Naskh Arabic\\\\b1' src/plainass.c &&
  { echo "arabe_negrito_libass: plainass voltou a forcar peso no arabe"; exit 1; }
grep -q '\\\\fnNoto Naskh Arabic\\\\fscx150' src/plainass.c ||
  { echo "arabe_negrito_libass: plainass sem a troca de fonte do arabe"; exit 1; }
grep -qF 'bt[] = "{\\b1}"' src/plainass.c ||
  { echo "arabe_negrito_libass: plainass sem o \\b1 do negrito explicito do cue"; exit 1; }
grep -q 'assNaskhBold ?' src/assrender.c &&
  { echo "arabe_negrito_libass: assrender voltou a forcar peso no arabe"; exit 1; }
grep -q 'plainass_arabic_bold' src/plainass.c src/plainass.h src/assrender.c &&
  { echo "arabe_negrito_libass: a chave morta plainass_arabic_bold voltou"; exit 1; }
echo "arabe_negrito_libass: contrato do caminho Android ok"
