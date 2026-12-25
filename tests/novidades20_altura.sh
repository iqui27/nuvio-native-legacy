#!/bin/sh
# A altura dos destaques do Guia fica guardada; os botoes do capitulo saem dela.
# Trocar a fonte da interface muda a quebra de linha e precisa medir de novo.
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-n20-altura.XXXXXX")
trap 'rm -rf "$D"' EXIT
sed -n -e '/^static float capAltura/p' -e '/^static float alturaCap(/,/^}/p' src/novidades20.c > "$D/altura.inc"
grep -q 'alturaCap' "$D/altura.inc"
cat > "$D/t.c" <<'C'
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define N20_NCAP 11
typedef struct { int n; } Cap;
static const Cap CAP[N20_NCAP];
static int idiomaAtual, familiaAtual, medidas;
static float altura = 400.0f;
static int ajustes_idioma(void) { return idiomaAtual; }
static int txt_fonte_interface(void) { return familiaAtual; }
static float colunaCap(const Cap *C, float x, float y, float w, float a) {
  (void)C; (void)x; (void)y; (void)w; (void)a; medidas++; return altura;
}
#include "altura.inc"
int main(void) {
  assert(alturaCap(2) == 400.0f && alturaCap(2) == 400.0f && medidas == 1);
  familiaAtual = 3; altura = 466.0f;
  assert(alturaCap(2) == 466.0f && alturaCap(2) == 466.0f && medidas == 2);
  idiomaAtual = 1; altura = 444.0f;
  assert(alturaCap(2) == 444.0f && medidas == 3);
  puts("novidades20_altura: tudo ok");
  return 0;
}
C
"${CC:-cc}" -std=gnu11 -Wall -Wno-unused-parameter -I"$D" "$D/t.c" -o "$D/t"
"$D/t"
# A fonte importada troca de arquivo sem trocar de familia: abrir o Guia zera.
sed -n '/^void novidades20_abrir(int n) {/,/^}/p' src/novidades20.c | grep -q 'memset(capAltura' ||
  { echo "novidades20_abrir nao zera as alturas guardadas" >&2; exit 1; }
