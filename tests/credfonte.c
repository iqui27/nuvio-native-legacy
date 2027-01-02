// Ordem das fontes do inicio dos creditos e a leitura de capitulo do MKV
// (ChapterTimeStart em ns passa de 32 bits aos 4,29 s).
#include "../src/credfonte.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define main mkv_main_nao_usado
#include "../src/mkv.c"
#undef main
int main(void) {
  CredEntrada e; int f; double s;
  memset(&e, 0, sizeof e); e.dur = 1500;
  assert(cred_escolher(&e, &f) == 0.0 && f == CRED_FONTE_NENHUMA);
  e.aprendidoResto = 100; s = cred_escolher(&e, &f);
  assert(f == CRED_FONTE_APRENDIDO && s == 1400);
  e.vizInicio = 1300; e.vizDur = 1400;          // vizinho: faltavam 100 s... mesmo
  e.vizInicio = 1250; s = cred_escolher(&e, &f);  // faltavam 150 -> 1350
  assert(f == CRED_FONTE_VIZINHO && s == 1350);
  e.introdb = 1346; s = cred_escolher(&e, &f);
  assert(f == CRED_FONTE_INTRODB && s == 1346);
  // AniSkip: mesma prioridade do introdb, mas o rotulo e o da fonte real.
  { CredEntrada a; memset(&a, 0, sizeof a); a.dur = 1500; a.aniskip = 1340;
    s = cred_escolher(&a, &f);
    assert(f == CRED_FONTE_ANISKIP && s == 1340 && !strcmp(cred_fonte_nome(f), "aniskip"));
    assert(!strcmp(cred_fonte_nome(CRED_FONTE_INTRODB), "introdb")); }
  e.capitulo = 1380; s = cred_escolher(&e, &f);
  assert(f == CRED_FONTE_CAPITULO && s == 1380);
  // "Credits" chapter that starts after the file ends (Task S1E2: 7131.5 s of
  // 3569 s). Bad chapter only when something confirms the duration.
  { CredEntrada p; memset(&p, 0, sizeof p); p.dur = 3569; p.capitulo = 7131.5;
    // Nothing confirms it: the chapter stays (the duration may be the wrong one).
    s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 7131.5 && !cred_capitulo_alem_do_fim(&p));
    // TheIntroDB inside the file confirms it: TheIntroDB decides.
    p.introdb = 3441; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_INTRODB && s == 3441 && cred_capitulo_alem_do_fim(&p));
    // A TheIntroDB value past the end confirms nothing.
    p.introdb = 7000; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 7131.5);
    // AniSkip inside the file confirms it too.
    p.introdb = 0; p.aniskip = 3440; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_ANISKIP && s == 3440);
    // A PREVIEW (no credits marker) inside the file confirms nothing: the
    // chapter stays, from TheIntroDB or AniSkip alike.
    p.soPrevia = 1; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 7131.5 && !cred_capitulo_alem_do_fim(&p));
    p.aniskip = 0; p.introdb = 3530; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 7131.5 && !cred_capitulo_alem_do_fim(&p));
    // ...but the catalogue still can, and then the preview times Up next.
    p.catDur = 3540; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_INTRODB && s == 3530 && cred_capitulo_alem_do_fim(&p));
    p.soPrevia = 0; p.introdb = 0; p.catDur = 0;
    // Catalogue runtime the file matches (>= 80%): the next source decides...
    p.aniskip = 0; p.catDur = 3540; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_NENHUMA && s == 0.0 && cred_capitulo_alem_do_fim(&p));
    p.aprendidoResto = 46; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_APRENDIDO && s == 3523);
    // ...just over 80% still matches (3569 of 4461 s); under it, it does not.
    p.aprendidoResto = 0; p.catDur = 4461; assert(cred_capitulo_alem_do_fim(&p));
    p.catDur = 4470; s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 7131.5);
    // 76955e36f: 536 s reported, credits at 1335 s, ~24 min episode. The chapter
    // stays, so the reported duration cannot finish the episode.
    memset(&p, 0, sizeof p); p.dur = 536; p.capitulo = 1335; p.catDur = 1440;
    s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 1335);
    // A chapter inside the file is untouched by any of this.
    memset(&p, 0, sizeof p); p.dur = 3569; p.capitulo = 3450; p.introdb = 3441; p.catDur = 3540;
    s = cred_escolher(&p, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 3450 && !cred_capitulo_alem_do_fim(&p)); }
  // "Ultimo capitulo" (capitulos sem nome) fica ABAIXO das fontes: log da C9 de
  // 04/11, o ED casado em 1320 perdia para o toco em 1420 (cartao com 1 s).
  { CredEntrada u; memset(&u, 0, sizeof u); u.dur = 1421; u.introdb = 1320; u.capituloUltimo = 1400;
    s = cred_escolher(&u, &f);
    assert(f == CRED_FONTE_INTRODB && s == 1320);
    u.capitulo = 1380; s = cred_escolher(&u, &f);
    assert(f == CRED_FONTE_CAPITULO && s == 1380);   // nomeado ainda acima de tudo
    u.capitulo = 0; u.introdb = 0; u.aniskip = 1322; s = cred_escolher(&u, &f);
    assert(f == CRED_FONTE_ANISKIP && s == 1322);
    u.aniskip = 0; u.vizInicio = 1300; s = cred_escolher(&u, &f);
    assert(f == CRED_FONTE_ULTIMO && s == 1400 && !strcmp(cred_fonte_nome(f), "mkv-last-chapter")); }
  // derivado fora da metade final nao vale
  memset(&e, 0, sizeof e); e.dur = 1500; e.aprendidoResto = 1000;
  assert(cred_escolher(&e, &f) == 0.0);
  // cache de 404
  assert(!cred_404_visto("tt1:1:2", 1, 2, 100));
  cred_404_marcar("tt1", 1, 2, 100);
  assert(cred_404_visto("tt1:1:2", 1, 2, 200) && !cred_404_visto("tt1", 1, 3, 200));
  assert(!cred_404_visto("tt1", 1, 2, 100 + 3600));
  { double a, b; cred_viz_guardar("tt9", 2, 2000, 2200);
    assert(cred_viz_ler("tt9:2:1", 2, &a, &b) && a == 2000 && b == 2200 && !cred_viz_ler("tt9", 3, &a, &b)); }
  // capitulo: 7405 s em ns = 7.405e12 (estoura 32 bits)
  { unsigned char c[8]; uint64_t ns = 7405ULL * 1000000000ULL; int i;
    for (i = 0; i < 8; i++) c[i] = (unsigned char)(ns >> (56 - 8 * i));
    assert((double)lerUint(c, 8) / 1e9 == 7405.0); }
  puts("credfonte: ok");
  return 0;
}
