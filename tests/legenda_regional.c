/* #777 — bancada sintetica da lacuna remanescente: a regiao so existe no NOME
 * da faixa de legenda (a etiqueta e generica, "spa"/"por"), para embutidas e
 * para addons. O audio ganhou este desempate no PR 1130; a legenda ainda nao.
 *
 * Cada bloco imprime o cenario e o veredito; falha e evidencia da lacuna,
 * nao regressao de comportamento ja coberto em audio_regional/legauto. */
#include "../src/legauto.c"
#include "../src/linguas.c"
#include <stdio.h>

uint64_t legsync_hash_url(const char *u) { uint64_t h = 1469598103934665603ull; while (*u) h = (h ^ (unsigned char)*u++) * 1099511628211ull; return h; }
const char *i18n(const char *t) { return t; }
int ajustes_legenda_evitar_sdh(void) { return 0; }

static int falhas;

static void espera(const char *rotulo, int veio, int quer) {
  if (veio != quer) {
    fprintf(stderr, "FALHA %s: esperava %d, veio %d\n", rotulo, quer, veio);
    falhas++;
  } else {
    printf("ok    %s -> %d\n", rotulo, veio);
  }
}

static Legenda L(const char *lang, const char *url, const char *arq, const char *rot) {
  Legenda l; memset(&l, 0, sizeof l);
  ling_normalizar(lang, l.idioma, sizeof l.idioma);
  snprintf(l.url, sizeof l.url, "%s", url);
  snprintf(l.arquivo, sizeof l.arquivo, "%s", arq);
  snprintf(l.rotulo, sizeof l.rotulo, "%s", rot);
  l.comExtras = 1;
  return l;
}

int main(void) {
  /* ---- ADDONS: duas genericas "spa", a regiao so no rotulo ---- */
  {
    Legenda v[2];
    v[0] = L("spa", "http://x/cast.srt", "Movie.2020.1080p.WEB", "Espanhol [Castellano]");
    v[1] = L("spa", "http://x/lat.srt",  "Movie.2020.1080p.WEB", "Espanhol [Latinoamerica]");
    espera("addon es-419 [Castellano,Latino] quer latina",
           legauto_escolher(v, 2, "es-419", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 1);
    espera("addon es-es [Castellano,Latino] quer castelhana",
           legauto_escolher(v, 2, "es-es", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 0);
  }
  /* Ordem invertida nao pode mudar o resultado. */
  {
    Legenda v[2];
    v[0] = L("spa", "http://x/lat.srt",  "Movie.2020.1080p.WEB", "Espanhol [Latinoamerica]");
    v[1] = L("spa", "http://x/cast.srt", "Movie.2020.1080p.WEB", "Espanhol [Castellano]");
    espera("addon es-419 invertido quer latina",
           legauto_escolher(v, 2, "es-419", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 0);
    espera("addon es-es invertido quer castelhana",
           legauto_escolher(v, 2, "es-es", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 1);
  }
  /* Portugues: Brasil x Portugal so no nome. */
  {
    Legenda v[2];
    v[0] = L("por", "http://x/pt.srt", "Movie.2020.1080p.WEB", "Portugues (Portugal)");
    v[1] = L("por", "http://x/br.srt", "Movie.2020.1080p.WEB", "Portugues (Brasil)");
    espera("addon pt-BR [Portugal,Brasil] quer Brasil",
           legauto_escolher(v, 2, "pt-BR", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 1);
    espera("addon pt-PT [Portugal,Brasil] quer Portugal",
           legauto_escolher(v, 2, "pt-PT", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 0);
  }
  /* Preferencia generica ("pt", "es"): NAO reordena — a primeira fica. */
  {
    Legenda v[2];
    v[0] = L("por", "http://x/pt.srt", "", "Portugues (Portugal)");
    v[1] = L("por", "http://x/br.srt", "", "Portugues (Brasil)");
    espera("addon pt generico mantem a primeira",
           legauto_escolher(v, 2, "pt", NULL, NULL, 0, 0), 0);
  }
  /* Nome contraditorio fica ABAIXO da neutra. */
  {
    Legenda v[2];
    v[0] = L("spa", "http://x/neu.srt",  "", "Espanhol");
    v[1] = L("spa", "http://x/cast.srt", "", "Espanhol [Castellano]");
    espera("addon es-419 neutra vence contraditoria",
           legauto_escolher(v, 2, "es-419", NULL, NULL, 0, 0), 0);
  }
  /* Etiqueta exata continua acima do nome. */
  {
    Legenda v[2];
    v[0] = L("es-419", "http://x/tag.srt", "", "Espanhol");
    v[1] = L("spa",    "http://x/lat.srt", "", "Espanhol [Latinoamerica]");
    espera("addon es-419 etiqueta exata vence nome",
           legauto_escolher(v, 2, "es-419", NULL, NULL, 0, 0), 0);
  }

  /* Pista que so existe no NOME DO FILME/VIDEO nao e variante da legenda:
   * "Brazil" (1985) e release "Movie.LATINO.1080p" nao podem distorcer. */
  {
    Legenda v[2];
    v[0] = L("por", "http://x/a.srt", "Brazil.1985.1080p.WEB", "Portugues  \xc2\xb7  Brazil.1985.1080p.WEB");
    v[1] = L("por", "http://x/b.srt", "Brazil.1985.1080p.WEB", "Portugues de Portugal");
    /* o "brazil" do titulo do filme esta descontado; manda o "Portugal" real */
    espera("addon pt-PT filme Brazil nao distorce",
           legauto_escolher(v, 2, "pt-PT", "Brazil.1985.1080p.WEB.x265-GRP.mkv", NULL, 0, 0), 1);
    espera("addon pt-BR filme Brazil cai na neutra/ordem",
           legauto_escolher(v, 2, "pt-BR", "Brazil.1985.1080p.WEB.x265-GRP.mkv", NULL, 0, 0), 0);
  }
  {
    Legenda v[2];
    v[0] = L("spa", "http://x/a.srt", "Movie.LATINO.1080p.WEB", "Espanhol  \xc2\xb7  Movie.LATINO.1080p.WEB");
    v[1] = L("spa", "http://x/b.srt", "Movie.LATINO.1080p.WEB", "Espanhol Castellano");
    /* o "latino" do release do video (marca do AUDIO) nao conta: a castelhana
     * de verdade nao perde para a neutra inflada */
    espera("addon es-es release latino do video nao infla neutra",
           legauto_escolher(v, 2, "es-es", "Movie.LATINO.1080p.WEB-GRP.mkv", NULL, 0, 0), 1);
  }
  /* #1096: a reserva sem extras nao vence a especifica do video MESMO com a
   * regiao certa no nome — a regra da reserva vem antes da pontuacao. */
  {
    Legenda v[2];
    v[0] = L("spa", "http://x/res.srt", "Espanhol Latino generico", "Espanhol [Latinoamerica]");
    v[0].comExtras = 0;
    v[1] = L("spa", "http://x/esp.srt", "Movie.2020.1080p.WEB", "Espanhol");
    v[1].comExtras = 1;
    espera("addon #1096 reserva latina nao vence especifica",
           legauto_escolher(v, 2, "es-419", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 1);
  }
  /* Idioma errado nunca entra, qualquer que seja o nome. */
  {
    Legenda v[2];
    v[0] = L("eng", "http://x/en.srt", "", "English [Latinoamerica]");
    v[1] = L("spa", "http://x/es.srt", "", "Espanhol");
    espera("addon es-419 idioma errado fora mesmo com nome",
           legauto_escolher(v, 2, "es-419", NULL, NULL, 0, 0), 1);
  }

  /* "Espanhol [Latinoamerica]" x neutra "Espanhol", nas DUAS ordens: a latina
   * vence a neutra para es-419 — e a neutra continua neutra para es-es. */
  {
    Legenda v[2];
    v[0] = L("spa", "http://x/neu.srt", "Movie.2020.1080p.WEB", "Espanhol");
    v[1] = L("spa", "http://x/lat.srt", "Movie.2020.1080p.WEB", "Espanhol [Latinoamerica]");
    espera("addon es-419 [neutra,latino] quer latina",
           legauto_escolher(v, 2, "es-419", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 1);
    espera("addon es-es [neutra,latino] prefere neutra a contraditoria",
           legauto_escolher(v, 2, "es-es", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 0);
  }
  {
    Legenda v[2];
    v[0] = L("spa", "http://x/lat.srt", "Movie.2020.1080p.WEB", "Espanhol [Latinoamerica]");
    v[1] = L("spa", "http://x/neu.srt", "Movie.2020.1080p.WEB", "Espanhol");
    espera("addon es-419 [latino,neutra] quer latina",
           legauto_escolher(v, 2, "es-419", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 0);
    espera("addon es-es [latino,neutra] prefere neutra",
           legauto_escolher(v, 2, "es-es", "Movie.2020.1080p.WEB.mkv", NULL, 0, 0), 1);
  }

  /* ---- EMBUTIDAS: a estrutura nem recebe o nome da faixa ----
   * ling_legenda_auto_fmt2 so ve o idioma; duas "spa" empatam sempre na
   * primeira, qualquer que seja o nome que o MKV traz. A evidencia da lacuna
   * e esta: com a preferencia regional nao ha como pedir a latina. */
  {
    const char *emb[] = { "spa", "spa" };
    const int tipos[] = { LING_LEG_COMUM, LING_LEG_COMUM };
    int r = ling_legenda_auto_fmt2("es-419", "ja", 0, 0, emb, tipos, NULL, 2, 1, NULL, 0, 1);
    printf("info  embutida fmt2 es-419 [spa,spa] -> %d (sem entrada para o nome: sempre a primeira)\n", r);
    espera("embutida fmt2 es-419 [spa,spa] nao diferencia", r, 0);
  }
  /* Com fmt3 (rotulos das embutidas), a latina/castelhana decide. */
  {
    const char *emb[] = { "spa", "spa" };
    const char *rot[] = { "Espanhol [Castellano]", "Espanhol [Latinoamerica]" };
    const int tipos[] = { LING_LEG_COMUM, LING_LEG_COMUM };
    espera("embutida fmt3 es-419 quer latina",
           ling_legenda_auto_fmt3("es-419", "ja", 0, 0, emb, tipos, NULL, rot, 2, 1, NULL, NULL, 0, 1, NULL), 1);
    espera("embutida fmt3 es-es quer castelhana",
           ling_legenda_auto_fmt3("es-es", "ja", 0, 0, emb, tipos, NULL, rot, 2, 1, NULL, NULL, 0, 1, NULL), 0);
    /* Invertida: o resultado segue o nome, nao a posicao. */
    { const char *ri[] = { "Espanhol [Latinoamerica]", "Espanhol [Castellano]" };
      espera("embutida fmt3 es-419 invertida",
             ling_legenda_auto_fmt3("es-419", "ja", 0, 0, emb, tipos, NULL, ri, 2, 1, NULL, NULL, 0, 1, NULL), 0);
      espera("embutida fmt3 es-es invertida",
             ling_legenda_auto_fmt3("es-es", "ja", 0, 0, emb, tipos, NULL, ri, 2, 1, NULL, NULL, 0, 1, NULL), 1); }
    /* Portugues so no nome, pref pt-BR. */
    { const char *ep[] = { "por", "por" };
      const char *rp[] = { "Portugues de Portugal", "Dublagem Brasil" };
      espera("embutida fmt3 pt-BR [Portugal,Brasil]",
             ling_legenda_auto_fmt3("pt-BR", "ja", 0, 0, ep, tipos, NULL, rp, 2, 1, NULL, NULL, 0, 1, NULL), 1); }
    /* Preferencia generica: ordem preservada mesmo com nome. */
    { const char *ri[] = { "Espanhol [Latinoamerica]", "Espanhol [Castellano]" };
      espera("embutida fmt3 es generico mantem a primeira",
             ling_legenda_auto_fmt3("es", "ja", 0, 0, emb, tipos, NULL, ri, 2, 1, NULL, NULL, 0, 1, NULL), 0); }
    /* O literal da issue: "Espanhol [Latinoamerica]" x neutra, nas duas ordens. */
    { const char *rn[] = { "Espanhol", "Espanhol [Latinoamerica]" };
      espera("embutida fmt3 es-419 [neutra,latino]",
             ling_legenda_auto_fmt3("es-419", "ja", 0, 0, emb, tipos, NULL, rn, 2, 1, NULL, NULL, 0, 1, NULL), 1);
      espera("embutida fmt3 es-es [neutra,latino] prefere neutra",
             ling_legenda_auto_fmt3("es-es", "ja", 0, 0, emb, tipos, NULL, rn, 2, 1, NULL, NULL, 0, 1, NULL), 0); }
    { const char *rl[] = { "Espanhol [Latinoamerica]", "Espanhol" };
      espera("embutida fmt3 es-419 [latino,neutra]",
             ling_legenda_auto_fmt3("es-419", "ja", 0, 0, emb, tipos, NULL, rl, 2, 1, NULL, NULL, 0, 1, NULL), 0);
      espera("embutida fmt3 es-es [latino,neutra] prefere neutra",
             ling_legenda_auto_fmt3("es-es", "ja", 0, 0, emb, tipos, NULL, rl, 2, 1, NULL, NULL, 0, 1, NULL), 1); }
    /* "none" continua desligando. */
    espera("embutida fmt3 none",
           ling_legenda_auto_fmt3("none", "ja", 0, 0, emb, tipos, NULL, rot, 2, 1, NULL, NULL, 0, 1, NULL), LING_AUTO_NADA);
  }
  /* #1289: "der" do MKV e deori, nao alemao. Com preferencia alema, uma
     legenda deori nao pode ser ligada como se fosse alema. */
  {
    const char *emb[] = { "der" };
    const int tipos[] = { LING_LEG_COMUM };
    espera("embutida deori (der) com pref de fica desligada",
           ling_legenda_auto_fmt3("de", "en", 0, 0, emb, tipos, NULL, NULL, 1, 1, NULL, NULL, 0, 1, NULL), LING_AUTO_NADA);
    const char *emb2[] = { "der", "ger" };
    const int tipos2[] = { LING_LEG_COMUM, LING_LEG_COMUM };
    espera("embutida [deori, alema] com pref de escolhe a alema",
           ling_legenda_auto_fmt3("de", "en", 0, 0, emb2, tipos2, NULL, NULL, 2, 1, NULL, NULL, 0, 1, NULL), 1);
  }
  if (falhas) { fprintf(stderr, "legenda_regional: %d falha(s)\n", falhas); return 1; }
  puts("legenda_regional: ok");
  return 0;
}
