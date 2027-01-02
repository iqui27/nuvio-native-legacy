// Regressao #851: cat_id_stream sem vid publicado escolhe o formato do
// fallback pelo SINAL VERIFICAVEL — os videos irmaos que o /meta publicou.
// Nada muda para: ids publicados, anime (conhecido), contratos desconhecidos
// (sem irmao com id), ids opacos.
#include "catalogo.h"
int ajustes_cw_concluido(void) { return 80; }
#include "progresso.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int prog_ler(ProgRegistro *out, int max) { (void)out; (void)max; return 0; }
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return "idstream-fallback"; }
const char *desc_genero_pt(const char *s) { return s; }

static void titulo(const char *imdb, CatEp *eps, int n) {
  CatItem c = {0};
  snprintf(c.imdb, sizeof c.imdb, "%s", imdb);
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, "X");
  cat_definir_tudo(&c, 1, NULL, 0);
  cat_definir_episodios(0, eps, n);
}
static CatEp ep(int t, int e, const char *vid) {
  CatEp x = {0}; x.temporada = t; x.episodio = e;
  if (vid) snprintf(x.vid, sizeof x.vid, "%s", vid);
  return x;
}
static CatEp ep2(int t, int e, const char *vid) {
  CatEp x = ep(t, e, vid);
  x.vidFormatoConflito = 1;
  return x;
}

int main(void) {
  char vid[96];

  // 1. ANIME: irmaos no formato absoluto — comportamento inalterado
  { CatEp v[] = {ep(1, 4, "kitsu:41370:4"), ep(1, 5, NULL)};   // e5 sem vid
    titulo("kitsu:41370", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("1 anime irmao publicado:  %s\n", vid);
    assert(!strcmp(vid, "kitsu:41370:5")); }

  // 2. SINAL DE TEMPORADA+EPISODIO: irmao publicado "base:t:e" — o episodio
  //    sem vid herda o formato comprovado (antes saia "kartoons:abc123:5")
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:1:4"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("2 cartoon irmao t:e:      %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:1:5")); }

  // 3. SINAL DE EPISODIO ABSOLUTO: irmao "base:e" mesmo sem ser anime —
  //    o sinal verificavel manda, nao o palpite
  { CatEp v[] = {ep(1, 4, "cnc:toon99:4"), ep(1, 5, NULL)};
    titulo("cnc:toon99", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("3 irmao absoluto:         %s\n", vid);
    assert(!strcmp(vid, "cnc:toon99:5")); }

  // 4. CONTRATO DESCONHECIDO: nenhum irmao com id — comportamento anterior
  { titulo("kartoons:xyz", NULL, 0);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("4 sem sinal (anterior):   %s\n", vid);
    assert(!strcmp(vid, "kartoons:xyz:5")); }

  // 5. IRMAO OPACO: id que nao e "<base>:<num>..." nao e sinal
  { CatEp v[] = {ep(1, 4, "zz-opaco-sem-numeros"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("5 irmao opaco (anterior): %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }

  // 6. VID PUBLICADO no proprio episodio: intacto, nunca passa no fallback
  { CatEp v[] = {ep(1, 5, "kartoons:abc123:1:5")};
    titulo("kartoons:abc123", v, 1);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    assert(!strcmp(vid, "kartoons:abc123:1:5")); }

  // 7. COERENCIA: irmao "base:99:88" em t1e4 NAO comprova formato -> anterior
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:99:88"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("7 coordenadas incoerentes:%s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }

  // 8/9. CONFLITO nas DUAS ordens: misturar "base:4" e "base:1:3" -> anterior
  { CatEp v[] = {ep(1, 3, "kartoons:abc123:1:3"), ep(1, 4, "kartoons:abc123:4"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 3);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("8 conflito t:e primeiro:  %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:4"), ep(1, 3, "kartoons:abc123:1:3"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 3);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("9 conflito abs primeiro:  %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }

  // 10. COERENTE de verdade: irmao t1e4 publicado "base:1:4" -> t:e
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:1:4"), ep(2, 1, "kartoons:abc123:2:1"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 3);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("10 irmaos coerentes t:e:  %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:1:5")); }

  // 11. ABREVIACAO DA BASE: vid que compartilha so prefixo parcial nao e sinal
  { CatEp v[] = {ep(1, 4, "kartoons:abc:1:4"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("11 base abreviada:        %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }

  // 11b. GRAFIA NAO CANONICA: "01:004" tem zeros a esquerda — o que o servidor
  // espera pode ser a grafia exata; nao e evidencia do formato textual.
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:01:004"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("11b zeros a esquerda:     %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }

  // 11c. NUMERO NAO REPRESENTAVEL: estoura int — ambiguo, comportamento anterior
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:999999999999:1"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("11c numero irrepresentavel:%s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }

  // 11d. SUFIXO OPACO com zeros ("1:004-extra") NAO derruba sinal valido de
  // outro irmao — a cauda e lixo, ambiguo, nem sinal nem conflito.
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:1:4"), ep(1, 2, "kartoons:abc123:1:004-extra"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 3);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("11d sufixo opaco+zeros:   %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:1:5")); }

  // 11e. ID COMPLETO de 63 bytes (sem clipagem — vidClipado limpo) E evidencia
  // normal: cabe inteiro no buffer. A serie precisa de base longa para o vid
  // canonico chegar a 63 chars.
  { char base59[80] = "kartoons:";
    while (strlen(base59) < 59) strcat(base59, "x");   // base de 59 chars
    char completo[80];
    snprintf(completo, sizeof completo, "%s:1:4", base59);   // 63 chars exatos
    assert(strlen(completo) == 63);
    CatEp v[] = {ep(1, 4, completo), ep(1, 5, NULL)};
    titulo(base59, v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("11e completo 63 bytes:    %s\n", vid);
    char esperado[80]; snprintf(esperado, sizeof esperado, "%s:1:5", base59);
    assert(!strcmp(vid, esperado)); }

  // 11e2. VID CLIPADO (vidClipado=1 — o parser mediu o original maior) nao e
  // evidencia nem conflito: comportamento anterior, mesmo com cara canonica.
  { char base59[80] = "kartoons:";
    while (strlen(base59) < 59) strcat(base59, "x");
    char cortado[80];
    snprintf(cortado, sizeof cortado, "%s:1:4", base59);   // cara canonica...
    CatEp c1 = ep(1, 4, cortado);
    c1.vidClipado = 1;                                     // ...mas e um corte
    CatEp v[] = {c1, ep(1, 5, NULL)};
    titulo(base59, v, 2);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("11e2 clipado com cara:    %s\n", vid);
    char esperado2[80]; snprintf(esperado2, sizeof esperado2, "%s:5", base59);
    assert(!strcmp(vid, esperado2)); }

  // 11f. TRUNCAMENTO: base longa demais para o buffer de destino — o fallback
  // falha (0) em vez de devolver id cortado que escolheria outro episodio.
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:1:4"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 2);
    char curto[15];   // "kartoons:abc123:1:5" precisa de 20 bytes: nao cabe
    int okc = cat_id_stream(0, 1, 5, curto, sizeof curto);
    printf("11f buffer curto:         ok=%d vid='%s'\n", okc, okc ? curto : "-");
    assert(!okc);   // sem caber inteiro nao se devolve nada — truncado escolheria outro ep
    // e com buffer suficiente o mesmo caso continua funcionando
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    assert(!strcmp(vid, "kartoons:abc123:1:5"));
  }

  // 11g. CONTRADICAO publicada no mesmo par (o parser marca vidFormatoConflito):
  // o irmao contraditorio derruba a inferencia — comportamento anterior,
  // mesmo havendo OUTRO irmao coerente.
  { CatEp v[] = {ep(1, 4, "kartoons:abc123:1:4"), ep2(1, 2, "kartoons:abc123:1:2"), ep(1, 5, NULL)};
    titulo("kartoons:abc123", v, 3);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    printf("11g par contraditorio:    %s\n", vid);
    assert(!strcmp(vid, "kartoons:abc123:5")); }

  // 12. IMDb inalterado; especial nao-imdb continua sem invencao; filme inteiro
  { titulo("tt1234567", NULL, 0);
    assert(cat_id_stream(0, 1, 5, vid, sizeof vid));
    assert(!strcmp(vid, "tt1234567:1:5")); }
  { titulo("kartoons:abc123", NULL, 0);
    assert(!cat_id_stream(0, 0, 1, vid, sizeof vid)); }
  { CatItem c = {0};
    snprintf(c.imdb, sizeof c.imdb, "kartoons:filme123");
    snprintf(c.tipo, sizeof c.tipo, "movie");
    snprintf(c.titulo, sizeof c.titulo, "F");
    cat_definir_tudo(&c, 1, NULL, 0);
    assert(cat_id_stream(0, -1, 0, vid, sizeof vid));
    assert(!strcmp(vid, "kartoons:filme123")); }

  puts("cat_idstream_fallback: PASS");
  return 0;
}
