#!/usr/bin/env bash
# "Ir para a cena" e "O que eu perdi?" usam o nome depois que mtvCapitulo retorna.
# Executa as rotinas reais com uma lista MKV em memória, sem SDL, janela ou rede.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-momentos.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT

sed -n '/^static int capitulosDoArquivo(/,/^}/p
        /^static int capituloEm(/,/^}/p
        /^static const char \*capituloNome(/,/^}/p' src/player.c > "$tmp/caps.inc"
sed -n '/^static const char \*mtvCapitulo(/,/^}/p' src/player_momentos_tv.inc >> "$tmp/caps.inc"
sed -n '/snprintf(b, sizeof b, .*tm, cap\[0\].*, cap);/p' src/player_momentos_tv.inc > "$tmp/linha.inc"
test "$(wc -l < "$tmp/linha.inc")" -eq 1

cat > "$tmp/test.c" <<'C'
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mkv.h"
#include "perdi.h"

static MkvCap caps[] = { { 10, "" }, { 40, "Café à noite" }, { 70, "" } };
static int total = 3;
static const int duracaoReal = 1;
static const double duracaoSeg = 120.0;
static int capitulosLigadosAqui(void) { return 1; }
static int ehCanal(void) { return 0; }
static const char *i18n(const char *s) { return s; }
static int capmkv_lista(MkvCap *out, int max) {
  assert(total <= max);
  memcpy(out, caps, total * sizeof *out);
  return total;
}
#include "caps.inc"

static int gravou(char *b, size_t t) {
  memset(b, '?', t);
  // Descartar o retorno é essencial na versão com o defeito. Só lemos o destino.
  (void)mtvCapitulo(10, b, t);
  return !memcmp(b, caps[0].nome, sizeof caps[0].nome);
}

static int linhaInteira(const char *cap) {
  char tm[16] = "123456789012345", b[96], esperado[96] = "123456789012345 · ";
  strcat(esperado, cap);
#include "linha.inc"
  return !strcmp(b, esperado);
}

int main(void) {
  char a[64], b[96], curto[8] = ".......";
  // 63 bytes de nome. O é cruza o antigo corte após o byte 60.
  memset(caps[0].nome, 'x', 59);
  memcpy(caps[0].nome + 59, "éç", sizeof "éç");
  assert(strlen(caps[0].nome) == 63);
  int aok = gravou(a, sizeof a), bok = gravou(b, sizeof b);
  int linha = linhaInteira(caps[0].nome);
  printf("momentos: nome64=%d nome96=%d linha=%d\n", aok, bok, linha);
  if (!aok || !bok || !linha) return 1;

  const char *primeiro = mtvCapitulo(10, a, sizeof a);
  const char *segundo = mtvCapitulo(40, b, sizeof b);
  assert(primeiro == a && segundo == b);
  assert(!strcmp(primeiro, caps[0].nome) && !strcmp(segundo, "Café à noite"));
  assert(mtvCapitulo(70, a, sizeof a) == a && !strcmp(a, "Capítulo 3"));
  assert(!strcmp(segundo, "Café à noite"));

  assert(mtvCapitulo(40, curto, 5) == curto && !strcmp(curto, "Caf") && curto[5] == '.');
  assert(mtvCapitulo(40, curto, 6) == curto && !strcmp(curto, "Café") && curto[6] == '.');
  assert(mtvCapitulo(70, curto, 1) == curto && !curto[0] && curto[1] == 'a');
  assert(!mtvCapitulo(40, NULL, 0)[0]);
  assert(!mtvCapitulo(1, a, sizeof a)[0]);
  total = 1;
  assert(!mtvCapitulo(40, b, sizeof b)[0]);
  total = 0;
  assert(!mtvCapitulo(40, b, sizeof b)[0]);
  puts("player_momentos_capitulo: ok");
  return 0;
}
C
flags=(-std=gnu11 -O1 -g -Isrc)
if [[ ${SANITIZE:-1} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
"${CC:-cc}" "${flags[@]}" "$tmp/test.c" src/perdi.c src/js.c src/jsw.c -lm -o "$tmp/test"
"$tmp/test"
