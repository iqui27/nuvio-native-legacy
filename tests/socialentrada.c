// O MODELO DO SOCIAL SO REFAZ QUANDO ALGO QUE ENTRA NELE MUDOU (socialvis.c,
// 23/12/2026) — e o que ele mostra e o mesmo de quando refazia sempre.
//
// So a API publica, com o servico, os perfis e o relogio de mentira: o mesmo
// arquivo liga com uma copia antiga de socialvis.c, e com NUVIO_DUMP=1 cada
// passo imprime a impressao digital do modelo. As duas saidas tem de ser iguais
// (menos as linhas "medida").
#include "../src/socialvis.h"
#include "../src/catalogo.h"
#include "../src/recomenda.h"
#include "../src/simkl.h"
#include "../src/progresso.h"
#include "../src/dados.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// --- o servico de mentira ------------------------------------------------------
static RecEvento feedF[SV_EVENTOS_MAX]; static int nFeedF, leuFeed;
static RecContato cttF[8]; static int nCttF;
static RecItem recF[6]; static int nRecF;
static unsigned ger, relogio = 1000;
static time_t hora = 1766000000;
time_t time(time_t *t) { if (t) *t = hora; return hora; }
static const char *frase = "Voce vai gostar";
int recomenda_ativo(void) { return 1; }
int recomenda_n(void) { return nRecF; }
unsigned recomenda_geracao(void) { return ger; }
int recomenda_item(int i, RecItem *s) { if (i < 0 || i >= nRecF) return 0; *s = recF[i]; return 1; }
int recomenda_contatos(RecContato *s, int max) {
  int n = nCttF < max ? nCttF : max;
  memcpy(s, cttF, sizeof *s * (size_t)n); return n;
}
int recomenda_feed_unido(RecEvento *s, int max, const CatItem *t, const long long *q, int nT) {
  int n = nFeedF < max ? nFeedF : max;
  (void)q; leuFeed++;
  memcpy(s, feedF, sizeof *s * (size_t)n);
  // O que rec_evento_de_trakt le do item: se a copia perder um campo, aparece.
  for (int i = 0; i < nT && n < max; i++) {
    RecEvento *e = &s[n++];
    memset(e, 0, sizeof *e);
    e->fonte = REC_FONTE_TRAKT;
    e->acao = !strcmp(t[i].socialAcao, "avaliou") ? REC_ACAO_NOTA : REC_ACAO_FIM;
    snprintf(e->pessoa, sizeof e->pessoa, "trakt:%s", t[i].socialSlug);
    snprintf(e->pessoaNome, sizeof e->pessoaNome, "%s", t[i].socialNome);
    snprintf(e->pessoaAvatar, sizeof e->pessoaAvatar, "%.200s", t[i].socialAvatar);
    snprintf(e->imdb, sizeof e->imdb, "%.20s", t[i].imdb);
    snprintf(e->midia, sizeof e->midia, "%.7s", t[i].tipo);
    snprintf(e->titulo, sizeof e->titulo, "%s", t[i].titulo);
    snprintf(e->poster, sizeof e->poster, "%s", t[i].poster);
    e->temporada = t[i].temporada; e->episodio = t[i].episodio;
  }
  return n;
}
const char *rec_frase(const RecItem *r) { return r->modelo >= 0 ? frase : r->texto; }
int recomenda_amigo_atividades(const char *i, RecAtivAmigo *s, int m) { (void)i; (void)s; (void)m; return 0; }
int recomenda_amigo_pedir(const char *i) { (void)i; return 0; }
int recomenda_amigo_estado(void) { return REC_SOC_NADA; }
int recomenda_amigo(RecAmigo *s) { (void)s; return 0; }
int recomenda_alcance(void) { return 1; }
Uint32 SDL_GetTicks(void) { return relogio; }
int perfis_ativo(void) { return 1; }
int ajustes_social_perfil(int p) { (void)p; return 1; }
int ajustes_fonte_biblioteca(void) { return 0; }
int ajustes_idioma(void) { return 1; }
unsigned simkl_vistos_revisao(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *s, int max) { (void)s; (void)max; return 0; }
int prog_gravar_local_video(const char *i, int t, int e, double p, double d, int k, const char *v) {
  (void)i; (void)t; (void)e; (void)p; (void)d; (void)k; (void)v; return 1;
}
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar_leve(const char *n, const char *c) { (void)n; (void)c; return 1; }
int ajustes_relogio_12h(void) { return 0; }
int simkl_vistos_perfil(int p, SimklVisto *s, int m) { (void)p; (void)s; (void)m; return 0; }

static unsigned impr(unsigned h, const char *s) {
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return (h ^ 255u) * 16777619u;
}
static unsigned imprEv(unsigned h, const SvEvento *e) {
  char n[200];
  h = impr(impr(impr(h, e->pessoaId), e->pessoaNome), e->pessoaAvatar);
  h = impr(impr(impr(impr(h, e->imdb), e->tipo), e->titulo), e->poster);
  h = impr(impr(impr(h, e->arte), e->com), e->texto);
  snprintf(n, sizeof n, "%d %d %d %d %d %d %d %lld %d %d", e->fonte, e->acao, e->reacao, e->temporada,
           e->episodio, e->pct, e->restanteMin, e->quando, e->nota, e->eps);
  return impr(h, n);
}
static unsigned modelo(void) {
  unsigned h = 2166136261u; char n[64];
  for (int i = 0; i < socialvis_n_brutos(); i++) h = imprEv(h, socialvis_bruto(i));
  h = impr(h, "|");
  for (int i = 0; i < socialvis_n_eventos(); i++) h = imprEv(h, socialvis_evento(i));
  for (int i = 0; i < socialvis_n_amigos(); i++) {
    const SvAmigo *a = socialvis_amigo(i);
    h = impr(impr(impr(impr(impr(h, a->id), a->nome), a->avatar), a->apelido), a->selo);
    snprintf(n, sizeof n, "%d %d %d %d", a->fonte, a->agora, a->novo, a->nTit); h = impr(h, n);
    for (int j = 0; j < a->nTit; j++) h = imprEv(h, &a->tit[j]);
  }
  return h;
}

static int dump, passos;
static void passo(const char *o) {
  relogio += 1001;
  socialvis_atualizar();
  passos++;
  if (dump) printf("%d %s rev=%u n=%d/%d/%d cat=%d %08x\n", passos, o, socialvis_revisao(), socialvis_n_brutos(),
                   socialvis_n_eventos(), socialvis_n_amigos(), cat_n(), modelo());
}

static void evento(RecEvento *e, long long agora) {
  memset(e, 0, sizeof *e);
  int p = rand() % 9;
  e->fonte = REC_FONTE_NUVIO; e->acao = REC_ACAO_INICIO + rand() % 7;
  snprintf(e->pessoa, sizeof e->pessoa, "nuvio:p%d", p);
  snprintf(e->pessoaNome, sizeof e->pessoaNome, "Pessoa %d", p);
  snprintf(e->imdb, sizeof e->imdb, rand() % 8 ? "tt%d" : "kitsu:%d", rand() % 60);
  snprintf(e->midia, sizeof e->midia, "%s", rand() & 1 ? "movie" : "series");
  snprintf(e->titulo, sizeof e->titulo, "Titulo %s", e->imdb);
  if (rand() & 1) snprintf(e->poster, sizeof e->poster, "http://c/%d", rand() % 100);
  e->temporada = rand() % 3; e->episodio = rand() % 5; e->pct = rand() % 100;
  e->quando = rand() % 5 ? agora - rand() % 400000 - 20000 : 0;
  e->reacao = rand() % 3 - 1; e->nota = rand() % 101; e->eps = rand() % 4;
  if (e->acao == REC_ACAO_FIM && rand() % 3 == 0) { e->temReacFim = 1; e->reacFim = 1; }
}

static void catalogo(int n) {
  static CatItem v[80]; CatFileira f;
  memset(v, 0, sizeof v); memset(&f, 0, sizeof f);
  for (int i = 0; i < n; i++) {
    snprintf(v[i].imdb, sizeof v[i].imdb, "tt%d", 100 - i * 2);
    snprintf(v[i].tipo, sizeof v[i].tipo, "movie");
    snprintf(v[i].titulo, sizeof v[i].titulo, "Cat %d", i);
    snprintf(v[i].poster, sizeof v[i].poster, "http://cat/p%d", i);
    snprintf(v[i].backdrop, sizeof v[i].backdrop, "http://cat/b%d-%d", i, n);
    if (i >= n - 6) {
      snprintf(v[i].socialSlug, sizeof v[i].socialSlug, i & 1 ? "nuvio:x%d" : "amigo%d", i);
      snprintf(v[i].socialNome, sizeof v[i].socialNome, "Amigo %d", i);
      snprintf(v[i].socialAvatar, sizeof v[i].socialAvatar, "http://av/%d", i);
      snprintf(v[i].socialAcao, sizeof v[i].socialAcao, i % 4 ? "assistiu" : "avaliou");
      v[i].temporada = i; v[i].episodio = i + 1;
    }
  }
  snprintf(f.chave, sizeof f.chave, "social_activity"); f.ini = n - 6; f.n = 6; f.socialGeracao = ger;
  cat_definir_tudo(v, n, &f, 1);
}

int main(void) {
  long long agora = (long long)hora;
  dump = getenv("NUVIO_DUMP") != NULL;
  srand(11);
  catalogo(30);
  nFeedF = 40; for (int i = 0; i < nFeedF; i++) evento(&feedF[i], agora);
  nCttF = 3;
  for (int i = 0; i < nCttF; i++) { snprintf(cttF[i].id, 96, "nuvio:p%d", i * 5); snprintf(cttF[i].nome, 64, "Contato %d", i); }
  nRecF = 2;
  for (int i = 0; i < nRecF; i++) {
    snprintf(recF[i].de, 96, "nuvio:p1"); snprintf(recF[i].imdb, 24, "tt%d", 40 + i);
    snprintf(recF[i].tipo, 8, "movie"); recF[i].modelo = i ? -1 : 0; recF[i].criado = agora - i;
    snprintf(recF[i].texto, 72, "livre");
  }
  passo("primeira"); passo("segunda");
  for (int i = 1; i < socialvis_n_brutos(); i++) {         // ao vivo, mais novo primeiro, sem hora no fim
    const SvEvento *a = socialvis_bruto(i - 1), *b = socialvis_bruto(i);
    assert((a->acao == SV_AGORA) > (b->acao == SV_AGORA) ||
           ((a->acao == SV_AGORA) == (b->acao == SV_AGORA) && a->quando >= b->quando));
  }
  assert(socialvis_n_brutos() > 30 && socialvis_n_amigos() > 5);
  // Titulo do feed que o catalogo nao tinha: entrou, com a arte da capa.
  for (int i = 0; i < socialvis_n_brutos(); i++)
    if (!strncmp(socialvis_bruto(i)->imdb, "tt", 2)) {
      assert(cat_indice_por_imdb(socialvis_bruto(i)->imdb) >= 0);
      assert(socialvis_bruto(i)->arte[0] && socialvis_bruto(i)->poster[0]);
    }
  { unsigned r = socialvis_revisao(), m = modelo(); int l = leuFeed;
    const SvEvento *p = socialvis_bruto(0);
    passo("parado"); passo("parado");
    assert(r == socialvis_revisao() && m == modelo() && leuFeed == l + 2 && p == socialvis_bruto(0)); }
  // Cada entrada, uma a uma, chega ao modelo na passada seguinte.
#define MUDA(o, faz) { unsigned m_ = modelo(); faz; passo(o); assert(modelo() != m_); passo(o); }
  MUDA("poster do feed", snprintf(feedF[0].poster, 64, "http://novo"); feedF[0].acao = REC_ACAO_FIM);
  MUDA("nome do contato", snprintf(cttF[1].nome, 64, "Outro"));
  MUDA("texto recebido", snprintf(recF[1].texto, 72, "mudou"));
  MUDA("idioma da frase", frase = "You will like it");
  MUDA("catalogo", catalogo(44));
  MUDA("comecou agora", feedF[1].acao = REC_ACAO_INICIO; feedF[1].quando = agora - 100);
  MUDA("o agora venceu", hora += 15 * 60);              // so o relogio andou
  { const char *id = NULL; unsigned r;
    for (int i = 0; i < socialvis_n_amigos(); i++) if (socialvis_amigo(i)->novo) id = socialvis_amigo(i)->id;
    assert(id); r = socialvis_revisao();
    socialvis_marcar_visto(id); passo("visto");
    assert(socialvis_revisao() != r); }                 // quem guarda copia fica sabendo
  for (int i = 0; i < 400; i++) {
    switch (rand() % 8) {
      case 0: catalogo(10 + rand() % 60); break;
      case 1: nFeedF = rand() % SV_EVENTOS_MAX; break;
      case 2: case 3: evento(&feedF[rand() % SV_EVENTOS_MAX], agora); break;
      case 4: cttF[rand() % 3].avatar[0] = (char)('a' + rand() % 3); break;
      case 5: recF[rand() % 2].criado = agora - rand() % 90000; break;
      case 6: if (rand() % 6 == 0) { ger++; catalogo(20); } break;
      default: break;                                    // nada mudou
    }
    passo("sorteio"); cat_quadro();
  }
  { struct timespec a, b; int n = 2000;
    passo("fim"); passo("fim");
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (int i = 0; i < n; i++) { relogio += 1001; socialvis_atualizar(); }
    clock_gettime(CLOCK_MONOTONIC, &b);
    printf("medida: passada sem mudanca %.1f us\n", ((b.tv_sec - a.tv_sec) * 1e6 + (b.tv_nsec - a.tv_nsec) / 1e3) / n);
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (int i = 0; i < 300; i++) { feedF[0].pct ^= 1; relogio += 1001; socialvis_atualizar(); }
    clock_gettime(CLOCK_MONOTONIC, &b);
    printf("medida: passada com o feed mudado %.1f us\n", ((b.tv_sec - a.tv_sec) * 1e6 + (b.tv_nsec - a.tv_nsec) / 1e3) / 300); }
  { double t = 0; struct timespec a, b;
    for (int i = 0; i < 100; i++) {
      catalogo(80); relogio += 1001;
      clock_gettime(CLOCK_MONOTONIC, &a); socialvis_atualizar(); clock_gettime(CLOCK_MONOTONIC, &b);
      t += (b.tv_sec - a.tv_sec) * 1e6 + (b.tv_nsec - a.tv_nsec) / 1e3; cat_quadro();
    }
    printf("medida: passada depois de catalogo novo %.1f us\n", t / 100); }
  printf("socialentrada: ok (%d passos)\n", passos);
  return 0;
}
