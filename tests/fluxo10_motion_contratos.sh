#!/bin/bash
# Pure C99 (-std=c99 -Wall -Wextra -Werror -pedantic, zero SDL) + protocol/motor
# contract tests for Fluxo 10 Onda 0.5 (S0 normal & S1 SANITIZE=1 ASan+UBSan).
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-motion.XXXXXX")
trap 'rm -rf "$work"' EXIT

ccbin="${CC:-clang}"
c99_flags=(-std=c99 -Wall -Wextra -Werror -pedantic -O1 -g -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then
  c99_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

# 1. Pure C99 pedantic zero-SDL motion & contract suite (juntos_mov.h + juntos_regras.h)
"$ccbin" "${c99_flags[@]}" tests/fluxo10_motion_contratos.c -lm -o "$work/motion_contratos"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/motion_contratos"

# 2. Pure protocol & motor extensions test (infantil dispatch guard, controleEm,
#    proximoAnf, jsp_moderar/jsm_moderar, qrGen stale rejection, N05 vs N02 deadlines)
cat << 'EOF' > "$work/proto_motor_f10.c"
#include "juntosmotor.h"
#include "juntosproto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static char lastSent[512];
static int sentCount;

static double pPos(void *u, double *t) { (void)u; *t = 0.0; return 0.0; }
static int pToc(void *u) { (void)u; return 0; }
static int pPro(void *u) { (void)u; return 1; }
static unsigned pBuf(void *u) { (void)u; return 0u; }
static double pDur(void *u) { (void)u; return 3600.0; }
static void pPau(void *u, int p) { (void)u; (void)p; }
static void pBus(void *u, double s) { (void)u; (void)s; }
static void pVel(void *u, int c) { (void)u; (void)c; }
static int envFn(void *u, const char *j) {
  (void)u;
  sentCount++;
  snprintf(lastSent, sizeof lastSent, "%s", j ? j : "");
  return 0;
}

int main(void) {
  static JsMotor m;
  JsPlayer jp = { pPos, pToc, pPro, pBuf, pDur, pPau, pBus, pVel, NULL };
  char buf[256], nome[64], qid[96];
  uint64_t seg = 0u;
  int paraMim = 0;
  JsEvento ev;

  /* 1. jsp_moderar validation & serialization */
  assert(jsp_moderar(buf, sizeof buf, "remover", "u-rafa") > 0);
  assert(strstr(buf, "\"t\":\"moderar\"") && strstr(buf, "\"acao\":\"remover\"") && strstr(buf, "\"quem\":\"u-rafa\""));
  assert(jsp_moderar(buf, sizeof buf, "anfitriao", "u-rafa") > 0);
  assert(jsp_moderar(buf, sizeof buf, "invalido", "u-rafa") == -1);
  assert(jsp_moderar(buf, sizeof buf, "remover", "") == -1);

  /* 2. Motor: parse infantil, controleEm, proximoAnf, N05 & N02 deadlines */
  jsm_iniciar(&m, "u-eu", "linux", "2.1", 'A', &jp, envFn, NULL);
  jsm_conectou(&m, 1000.0);
  jsm_receber(&m,
    "{\"t\":\"sala\",\"seq\":1,\"s\":10000,\"controle\":\"anfitriao\",\"controleEm\":34000,"
    "\"proximoAnf\":\"u-rafa\",\"max\":5,"
    "\"rel\":{\"ep\":\"tt1\",\"estado\":\"esperando\",\"pos0\":10,\"t0\":10000,\"esperando\":[\"u-bia\"],\"prazo\":30000},"
    "\"membros\":["
      "{\"id\":\"u-eu\",\"nome\":\"Ana\",\"st\":\"pronto\",\"anf\":true,\"on\":true},"
      "{\"id\":\"u-rafa\",\"nome\":\"Rafa\",\"st\":\"pronto\",\"anf\":false,\"on\":true},"
      "{\"id\":\"u-bia\",\"nome\":\"Bia\",\"st\":\"carregando\",\"anf\":false,\"on\":true,\"infantil\":true}"
    "]}", 1000.0);

  assert(m.sala.n == 3 && m.sala.m[2].infantil == 1 && m.sala.m[0].infantil == 0);
  assert(m.sala.controleEm == 34000.0 && strcmp(m.sala.proximoAnf, "u-rafa") == 0);
  assert(jsm_sucessor_confirmado(&m, nome, sizeof nome) == 1 && strcmp(nome, "Rafa") == 0);
  assert(jsm_n05_ativo(&m, 1000u, &seg, qid, sizeof qid, nome, sizeof nome) == 1);
  assert(seg == 20u && strcmp(qid, "u-bia") == 0 && strcmp(nome, "Bia") == 0);
  assert(jsm_n02_ativo(&m, 1000u, &seg, nome, sizeof nome, &paraMim) == 1 && seg == 24u && paraMim == 0);
  assert(jsm_n02_posse_confirmada(&m) == 0);

  /* N13/N14 moderation from host works for other members, refuses self */
  sentCount = 0;
  assert(jsm_moderar(&m, "remover", "u-eu") == 0 && sentCount == 0);
  assert(jsm_moderar(&m, "remover", "u-rafa") == 1 && sentCount == 1);
  assert(jsm_moderar(&m, "anfitriao", "u-rafa") == 1 && sentCount == 2);

  /* Kids profile dispatch guard in jsm_frase */
  sentCount = 0;
  jsm_definir_infantil(&m, 1);
  assert(jsm_sou_infantil(&m) == 1);
  assert(jsm_frase(&m, "ja_volto") == 0 && sentCount == 0);
  assert(jsm_reacao(&m, "coracao") == 1 && sentCount == 1);
  jsm_definir_infantil(&m, 0);
  assert(jsm_frase(&m, "ja_volto") == 1 && sentCount == 2);

  /* QR generation stale response rejection */
  while (jsm_evento(&m, &ev)) {}
  assert(jsm_pedir_celular(&m, 1) == 1);
  {
    unsigned curGen = m.qrGen;
    char staleJson[128], freshJson[128];
    snprintf(staleJson, sizeof staleJson, "{\"t\":\"celular\",\"codigo\":\"OLD12345\",\"gen\":%u}", curGen - 1u);
    snprintf(freshJson, sizeof freshJson, "{\"t\":\"celular\",\"codigo\":\"NEW98765\",\"gen\":%u}", curGen);
    jsm_receber(&m, staleJson, 2000.0);
    assert(jsm_evento(&m, &ev) == 0);
    jsm_receber(&m, freshJson, 2100.0);
    assert(jsm_evento(&m, &ev) == 1 && ev.tipo == JSV_CELULAR && strcmp(ev.k, "NEW98765") == 0);
  }

  /* N02 ownership confirmation */
  jsm_receber(&m, "{\"t\":\"aviso\",\"k\":\"anfitriao\",\"quem\":\"u-eu\"}", 3000.0);
  assert(jsm_n02_posse_confirmada(&m) == 1);

  puts("OK: proto_motor_f10 (infantil, controleEm, proximoAnf, moderar, qrGen, N05/N02).");
  return 0;
}
EOF

"$ccbin" "${c99_flags[@]}" -D_DEFAULT_SOURCE \
  "$work/proto_motor_f10.c" src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c \
  -lm -o "$work/proto_motor_f10"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/proto_motor_f10"

echo "fluxo10_motion_contratos: PASS"
