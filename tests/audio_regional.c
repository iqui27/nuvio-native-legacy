/* #777: preferencia es-419 vs es-ES e pt-BR vs pt-PT na escolha automatica. */
#include "audioescolha.h"
#include "linguas.h"
#include "video_faixa_rotulo.h"
#include <stdio.h>
#include <string.h>

static int falhas;

static void espera(const char *rotulo, int veio, int quer) {
  if (veio != quer) {
    fprintf(stderr, "%s: esperava %d, veio %d\n", rotulo, quer, veio);
    falhas++;
  }
}

int main(void) {
  AudioCand c[4];
  memset(c, 0, sizeof c);
  c[0] = (AudioCand){ "es-ES", "eac3", "Castellano 5.1", 6, 0, 1, 0 };
  c[1] = (AudioCand){ "es-419", "eac3", "Latino 5.1", 6, 0, 1, 1 };
  c[2] = (AudioCand){ "es", "eac3", "Espanol", 6, 0, 1, 2 };
  c[3] = (AudioCand){ "en", "eac3", "English", 6, 0, 1, 3 };
  int o;
  int k = audioesc_escolher_com(c, 4, NULL, "es-419", NULL, NULL, &o);
  if (k != 1) {
    fprintf(stderr, "es-419 deveria escolher faixa 1, veio %d\n", k);
    return 1;
  }
  k = audioesc_escolher_com(c, 4, NULL, "es-es", NULL, NULL, &o);
  if (k != 0) {
    fprintf(stderr, "es-ES deveria escolher faixa 0, veio %d\n", k);
    return 1;
  }
  AudioCand dts[2];
  memset(dts, 0, sizeof dts);
  dts[0] = (AudioCand){ "es-ES", "dts", "Castellano DTS", 6, 1, 1, 0 };
  dts[1] = (AudioCand){ "es-419", "dts", "Latino DTS", 6, 1, 1, 1 };
  k = audioesc_escolher_com(dts, 2, NULL, "es-419", NULL, NULL, &o);
  if (k != 1) {
    fprintf(stderr, "es-419 com DTS deveria escolher faixa 1, veio %d\n", k);
    return 1;
  }
  AudioCand pt[2];
  memset(pt, 0, sizeof pt);
  pt[0] = (AudioCand){ "por", "eac3", "Portugues PT", 6, 0, 1, 0 };
  pt[1] = (AudioCand){ "pob", "eac3", "Portugues BR", 6, 0, 1, 1 };
  k = audioesc_escolher_com(pt, 2, NULL, "pt", NULL, NULL, &o);
  if (k != 0) {
    fprintf(stderr, "pt generico deveria manter a primeira faixa, veio %d\n", k);
    return 1;
  }
  const char *embEs[] = { "es-ES", "es-419" };
  if (ling_legenda_auto("es-419", embEs, 2, 1, NULL, 0, 1) != 1) {
    fprintf(stderr, "legenda embutida es-419 deveria escolher faixa 1\n");
    return 1;
  }
  const char *embPt[] = { "pt-BR", "pt-PT" };
  if (ling_legenda_auto("pt-pt", embPt, 2, 1, NULL, 0, 1) != 1) {
    fprintf(stderr, "legenda embutida pt-pt deveria escolher faixa 1\n");
    return 1;
  }
  if (!ling_opcao_codigo(ling_opcao_n() - 1) || strcmp(ling_opcao_codigo(ling_opcao_n() - 1), "es-es")) {
    fprintf(stderr, "es-es nao esta nas opcoes regionais\n");
    return 1;
  }

  /* Regressoes F48-r2: a variante regional so DESEMPATA dentro do idioma.
   * Sem a etiqueta exata, a mesma familia do idioma principal vence qualquer
   * preferencia secundaria; e preferencia sem variante nao reordena a lista. */
  { AudioCand r[2];
    memset(r, 0, sizeof r);
    r[0] = (AudioCand){ "eng", "aac", "English", 2, 0, 1, 0 };
    r[1] = (AudioCand){ "por", "aac", "Portugues", 2, 0, 1, 1 };
    espera("pt-br+en [eng,por]", audioesc_escolher_com(r, 2, NULL, "pt-br", "en", NULL, &o), 1);
    espera("pt-br+en [eng,por] origem", o == AUDIOESC_PREF1 ? 1 : -1, 1);
    r[1].idioma = "spa";
    espera("es-419+en [eng,spa]", audioesc_escolher_com(r, 2, NULL, "es-419", "en", NULL, &o), 1);
    espera("es-419+en [eng,spa] origem", o == AUDIOESC_PREF1 ? 1 : -1, 1);
    r[1].idioma = "es-ES";
    espera("es-419+en [eng,es-ES]", audioesc_escolher_com(r, 2, NULL, "es-419", "en", NULL, &o), 1);
    r[0].idioma = "eng"; r[1].idioma = "en";
    espera("en [eng,en]", audioesc_escolher_com(r, 2, NULL, "en", NULL, NULL, &o), 0);
    r[0].idioma = "pob"; r[1].idioma = "pt";
    espera("pt [pob,pt]", audioesc_escolher_com(r, 2, NULL, "pt", NULL, NULL, &o), 0);
    r[0].idioma = "spa"; r[1].idioma = "spa";
    espera("es-es so [spa]", audioesc_escolher_com(r, 2, NULL, "es-es", "en", NULL, &o), 0);
    espera("es-es so [spa] origem", o == AUDIOESC_PREF1 ? 1 : -1, 1);
  }
  /* Idem nas legendas: a afinidade so reordena quando a preferencia tem
   * variante — "en" com [eng,en] fica na primeira, na embutida, na
   * pre-busca e na escolha por idioma do addon. */
  { const char *embEn[] = { "eng", "en" };
    const int tipos[] = { LING_LEG_COMUM, LING_LEG_COMUM };
    espera("legenda embutida en [eng,en]",
           ling_legenda_auto_tipo2("en", "ja", 0, 1, embEn, tipos, 2, 1, NULL, 0, 1), 0);
    espera("legenda prebusca en [eng,en]", ling_legenda_auto("en", embEn, 2, 1, NULL, 0, 1), 0);
    espera("legenda addon en [eng,en]",
           ling_legenda_auto_tipo2("en", "ja", 0, 1, NULL, NULL, 0, 1, embEn, 2, 1), 0);
    const char *embPt[] = { "por", "pob" };
    espera("legenda prebusca pt [por,pob]", ling_legenda_auto("pt", embPt, 2, 1, NULL, 0, 1), 0);
    const char *embEs[] = { "spa" };
    espera("legenda embutida es-es so [spa]",
           ling_legenda_auto_tipo2("es-es", "ja", 0, 1, embEs, tipos, 1, 1, NULL, 0, 1), 0);
    const char *embLa[] = { "es-ES", "es-419" };
    espera("legenda embutida es-419 [es-ES,es-419]",
           ling_legenda_auto_tipo2("es-419", "ja", 0, 1, embLa, tipos, 2, 1, NULL, 0, 1), 1);
  }
  /* #777 — regiao so no NOME da faixa, etiqueta generica "spa": o nome
   * desempata acima da familia sem pista e abaixo da etiqueta exata. Os
   * exemplos sao os literais da issue. */
  { AudioCand nm[2];
    memset(nm, 0, sizeof nm);
    nm[0] = (AudioCand){ "spa", "eac3", "Espanhol [Castellano]", 6, 0, 1, 0 };
    nm[1] = (AudioCand){ "spa", "eac3", "Espanhol [Latinoamerica]", 6, 0, 1, 1 };
    espera("nome es-419 [Castellano,Latinoamerica]",
           audioesc_escolher_com(nm, 2, NULL, "es-419", NULL, NULL, NULL), 1);
    espera("nome es-es [Castellano,Latinoamerica]",
           audioesc_escolher_com(nm, 2, NULL, "es-es", NULL, NULL, NULL), 0);
    /* Ordem invertida nao muda o resultado. */
    AudioCand inv[2];
    inv[0] = nm[1]; inv[0].numero = 0; inv[1] = nm[0]; inv[1].numero = 1;
    espera("nome invertido es-419", audioesc_escolher_com(inv, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    espera("nome invertido es-es", audioesc_escolher_com(inv, 2, NULL, "es-es", NULL, NULL, NULL), 1);
  }
  { /* Grafia real com til: a faixa "España" esta DEPOIS de uma neutra —
     * se o reconhecimento falhar, a neutra anterior ganha por ordem e o
     * teste acusa. Idem ESPAÑA em caixa alta. */
    AudioCand es[3];
    memset(es, 0, sizeof es);
    es[0] = (AudioCand){ "spa", "eac3", "Espanol 5.1", 6, 0, 1, 0 };
    es[1] = (AudioCand){ "spa", "eac3", "España 5.1", 6, 0, 1, 1 };
    es[2] = (AudioCand){ "spa", "eac3", "Español [Latinoamérica]", 6, 0, 1, 2 };
    espera("Espana vence neutra anterior es-es", audioesc_escolher_com(es, 3, NULL, "es-es", NULL, NULL, NULL), 1);
    espera("Latinoamerica vence neutra anterior es-419", audioesc_escolher_com(es, 3, NULL, "es-419", NULL, NULL, NULL), 2);
    es[1] = (AudioCand){ "spa", "eac3", "ESPAÑA 5.1", 6, 0, 1, 1 };
    espera("ESPAÑA caixa alta vence neutra es-es", audioesc_escolher_com(es, 3, NULL, "es-es", NULL, NULL, NULL), 1);
  }
  { /* Conflito no MESMO nome e neutro, nas duas ordens — nunca a ordem em
     * que as palavras sao testadas no codigo. */
    AudioCand cf[2];
    memset(cf, 0, sizeof cf);
    cf[0] = (AudioCand){ "spa", "eac3", "Espanol 5.1", 6, 0, 1, 0 };
    cf[1] = (AudioCand){ "spa", "eac3", "Latino / Castellano", 6, 0, 1, 1 };
    espera("conflito latino+castellano es-419 ordem", audioesc_escolher_com(cf, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    espera("conflito latino+castellano es-es ordem", audioesc_escolher_com(cf, 2, NULL, "es-es", NULL, NULL, NULL), 0);
    cf[1] = (AudioCand){ "spa", "eac3", "Castellano y latino", 6, 0, 1, 1 };
    espera("conflito invertido es-419 ordem", audioesc_escolher_com(cf, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    espera("conflito invertido es-es ordem", audioesc_escolher_com(cf, 2, NULL, "es-es", NULL, NULL, NULL), 0);
  }
  { /* Pista de OUTRA familia ("Brasil" em faixa spa) e neutra, nao
     * contradicao — nas duas ordens. */
    AudioCand of[2];
    memset(of, 0, sizeof of);
    of[0] = (AudioCand){ "spa", "eac3", "Dublado Brasil", 6, 0, 1, 0 };
    of[1] = (AudioCand){ "spa", "eac3", "Espanol 5.1", 6, 0, 1, 1 };
    espera("familia alheia es-419 ordem", audioesc_escolher_com(of, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    espera("familia alheia es-es ordem", audioesc_escolher_com(of, 2, NULL, "es-es", NULL, NULL, NULL), 0);
    AudioCand of2[2];
    of2[0] = of[1]; of2[0].numero = 0; of2[1] = of[0]; of2[1].numero = 1;
    espera("familia alheia invertida es-419 ordem", audioesc_escolher_com(of2, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    espera("familia alheia invertida es-es ordem", audioesc_escolher_com(of2, 2, NULL, "es-es", NULL, NULL, NULL), 0);
  }
  { /* Pistas ambiguas ou inexistentes ficam NEUTRAS: vale a ordem do arquivo. */
    AudioCand ne[2];
    memset(ne, 0, sizeof ne);
    ne[0] = (AudioCand){ "spa", "eac3", "Espanol 5.1", 6, 0, 1, 0 };
    ne[1] = (AudioCand){ "spa", "eac3", "Latin Orchestra commentary", 6, 0, 1, 1 };
    espera("nome neutro es-419 ordem", audioesc_escolher_com(ne, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    espera("nome neutro es-es ordem", audioesc_escolher_com(ne, 2, NULL, "es-es", NULL, NULL, NULL), 0);
  }
  { /* Nome contraditorio perde para quem nao diz nada; etiqueta exata vence
     * qualquer nome; nome vence etiqueta da regiao errada. */
    AudioCand ct[3];
    memset(ct, 0, sizeof ct);
    ct[0] = (AudioCand){ "spa", "eac3", "Espanol Castellano", 6, 0, 1, 0 };
    ct[1] = (AudioCand){ "spa", "eac3", "Espanol 5.1", 6, 0, 1, 1 };
    ct[2] = (AudioCand){ "spa", "eac3", "Espanol Latino", 6, 0, 1, 2 };
    espera("nome contraditorio es-419", audioesc_escolher_com(ct, 3, NULL, "es-419", NULL, NULL, NULL), 2);
    espera("nome contraditorio es-es", audioesc_escolher_com(ct, 3, NULL, "es-es", NULL, NULL, NULL), 0);
  }
  { AudioCand tg[2];
    memset(tg, 0, sizeof tg);
    tg[0] = (AudioCand){ "spa", "eac3", "Espanol Latino", 6, 0, 1, 0 };
    tg[1] = (AudioCand){ "es-ES", "eac3", "Espanol 5.1", 6, 0, 1, 1 };
    espera("etiqueta exata vence nome es-es", audioesc_escolher_com(tg, 2, NULL, "es-es", NULL, NULL, NULL), 1);
    espera("nome vence etiqueta errada es-419", audioesc_escolher_com(tg, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    /* Preferencia generica nao e tocada pelo nome. */
    espera("pref es generica nome ordem", audioesc_escolher_com(tg, 2, NULL, "es", NULL, NULL, NULL), 0);
  }
  { /* Codigos regionais literais vistos em releases: es-MX conta como a
     * variante latino-americana; es-ES nao. A preferencia generica continua
     * neutra entre as duas. */
    AudioCand mx[2];
    memset(mx, 0, sizeof mx);
    mx[0] = (AudioCand){ "es-ES", "eac3", "Espanol 5.1", 6, 0, 1, 0 };
    mx[1] = (AudioCand){ "es-MX", "eac3", "Espanol 5.1", 6, 0, 1, 1 };
    espera("etiqueta es-MX vence es-419", audioesc_escolher_com(mx, 2, NULL, "es-419", NULL, NULL, NULL), 1);
    espera("etiqueta es-ES vence es-es", audioesc_escolher_com(mx, 2, NULL, "es-es", NULL, NULL, NULL), 0);
    espera("etiquetas regionais es generica ordem", audioesc_escolher_com(mx, 2, NULL, "es", NULL, NULL, NULL), 0);
  }
  { /* Portugues: mesmas regras nas duas ordens. Conflito "Brasil / Portugal"
     * e neutro; a pista certa vence neutra anterior. */
    AudioCand pt[3];
    memset(pt, 0, sizeof pt);
    pt[0] = (AudioCand){ "por", "eac3", "Portugues 5.1", 6, 0, 1, 0 };
    pt[1] = (AudioCand){ "por", "eac3", "Dublado Brasil", 6, 0, 1, 1 };
    pt[2] = (AudioCand){ "por", "eac3", "Portugal 5.1", 6, 0, 1, 2 };
    espera("Brasil vence neutra anterior pt-br", audioesc_escolher_com(pt, 3, NULL, "pt-br", NULL, NULL, NULL), 1);
    espera("Portugal vence neutra anterior pt-pt", audioesc_escolher_com(pt, 3, NULL, "pt-pt", NULL, NULL, NULL), 2);
    AudioCand cpt[2];
    memset(cpt, 0, sizeof cpt);
    cpt[0] = (AudioCand){ "por", "eac3", "Portugues 5.1", 6, 0, 1, 0 };
    cpt[1] = (AudioCand){ "por", "eac3", "Brasil / Portugal", 6, 0, 1, 1 };
    espera("conflito br/pt pt-br ordem", audioesc_escolher_com(cpt, 2, NULL, "pt-br", NULL, NULL, NULL), 0);
    espera("conflito br/pt pt-pt ordem", audioesc_escolher_com(cpt, 2, NULL, "pt-pt", NULL, NULL, NULL), 0);
    cpt[1] = (AudioCand){ "por", "eac3", "Portugal / Brasil", 6, 0, 1, 1 };
    espera("conflito invertido pt-br ordem", audioesc_escolher_com(cpt, 2, NULL, "pt-br", NULL, NULL, NULL), 0);
    espera("conflito invertido pt-pt ordem", audioesc_escolher_com(cpt, 2, NULL, "pt-pt", NULL, NULL, NULL), 0);
    /* Pistas misturadas de familias diferentes: cada familia ve a sua —
     * "Latino / Portugal" e portuguesa para pt-PT mesmo com "Latino" junto. */
    AudioCand mx[2];
    memset(mx, 0, sizeof mx);
    mx[0] = (AudioCand){ "por", "eac3", "Portugues 5.1", 6, 0, 1, 0 };
    mx[1] = (AudioCand){ "por", "eac3", "Latino / Portugal", 6, 0, 1, 1 };
    espera("mista latino+portugal pt-pt", audioesc_escolher_com(mx, 2, NULL, "pt-pt", NULL, NULL, NULL), 1);
    espera("mista latino+portugal pt-br neutra", audioesc_escolher_com(mx, 2, NULL, "pt-br", NULL, NULL, NULL), 0);
    AudioCand mx2[2];
    mx2[0] = mx[1]; mx2[0].numero = 0; mx2[1] = mx[0]; mx2[1].numero = 1;
    espera("mista invertida pt-pt", audioesc_escolher_com(mx2, 2, NULL, "pt-pt", NULL, NULL, NULL), 0);
    espera("mista invertida pt-br neutra", audioesc_escolher_com(mx2, 2, NULL, "pt-br", NULL, NULL, NULL), 1);
  }
  { /* CAMINHO DE PRODUTO: o rotulo e montado por nv_rotulo_faixa a partir do
     * nome da faixa do arquivo — o que o MKV entrega — e e esse texto que o
     * seletor recebe em AudioCand.rotulo (faixas.c/video.c copiam f->rotulo).
     * Aqui a mesma montagem alimenta a mesma escolha. */
    char rot0[112], rot1[112];
    nv_rotulo_faixa(rot0, sizeof rot0, "Español [Latinoamérica]", "Espanhol", "E-AC-3 5.1");
    nv_rotulo_faixa(rot1, sizeof rot1, "Español [Castellano]", "Espanhol", "E-AC-3 5.1");
    AudioCand pr[2];
    memset(pr, 0, sizeof pr);
    pr[0] = (AudioCand){ "spa", "eac3", rot0, 6, 0, 1, 0 };
    pr[1] = (AudioCand){ "spa", "eac3", rot1, 6, 0, 1, 1 };
    espera("produto rotulo es-419", audioesc_escolher_com(pr, 2, NULL, "es-419", NULL, NULL, NULL), 0);
    espera("produto rotulo es-es", audioesc_escolher_com(pr, 2, NULL, "es-es", NULL, NULL, NULL), 1);
  }
  if (falhas) return 1;
  printf("audio_regional: es-419/es-es/pt e legendas embutidas ok\n");
  return 0;
}
