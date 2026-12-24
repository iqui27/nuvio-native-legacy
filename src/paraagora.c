// EXPLORAR DA TV — ver paraagora.h.
//
// Medidas da base 1920 x 1080 tiradas do prototipo Explorar-interativo.html e
// de Explorar-viagem.css (Fluxo 04, pranchas F-04 a F-51).
#include "paraagora.h"
#include "catalogo.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "fusao.h"
#include "focovivo.h"
#include "movfoco.h"
#include "revela.h"
#include "ajustes.h"
#include "idioma.h"
#include "idbase.h"
#include "idiomacod.h"
#include "farolacha.h"
#include "mapa.h"
#include "modal21.h"
#include "descoberta.h"
#include "teclavoltar.h"
#include "ponteiro.h"
#include "nv_tokens.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "farol.h"
#include "faroltexto.h"
#include "horafmt.h"
#include "redesaude.h"
#include "salvos.h"
#include "sensemix.h"
#include "sensepolitica.h"
#include "senseluz.h"
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define XP_MAX      160        // capacidade da grade (Salvos chega a 160)
#define XP_DOZE     12         // resultados, Mix e Para agora
#define XP_PILHA    12         // niveis para Voltar
#define XP_ABAS     7
#define XP_X        86.0f      // coluna de texto
#define XP_GX       664.0f     // grade: seis colunas de 175, vao 24
#define XP_CW       175.0f
#define XP_CH       262.0f
#define XP_PASSO    199.0f
#define XP_TOPO     185.0f
#define XP_AGORA_Y  638.0f
#define XP_CLIMA_W  420.5f
#define XP_CLIMA_H  168.0f
#define XP_FICHA    ((GfxRect){ 86.0f, 187.0f, 416.0f, 624.0f })
#define XP_DESFAZER 10000u

enum { AB_PERGUNTAS, AB_CURTO, AB_NAO_VI, AB_SURPRESA, AB_MIX, AB_AGORA, AB_SALVOS };
enum { P_CLIMAS, P_CLIMA, P_TRILHA, P_RESULTADOS, P_MIX, P_AGORA, P_SALVOS, P_RESPOSTA, P_FICHA };
enum { R_NADA, R_BARRA, R_TIPO, R_ACAO, R_GRADE };
enum { AC_NADA, AC_VOLTAR, AC_TENTAR, AC_FICHA, AC_LIMITE, AC_LIMPAR, AC_AGORA, AC_SORTEAR, AC_FIXAR,
       AC_SALVAR, AC_ASSISTIR, AC_CONEXOES };

typedef struct { MapaObra o; int min, novo, episodio, t, e; unsigned rev; } XpItem;
typedef struct { char tit[160]; int ini, n; } XpSecao;
// Um lugar do Explorar: a pagina, o que ela mostra e onde estava o foco.
typedef struct {
  int pag, aba;              // aba acesa na barra; -1 = nenhuma
  int clima;                 // P_CLIMA: id editorial
  int limite;                // resultados com "Ate 30 min"
  unsigned semente;
  MapaObra obra; int obraMin, obraEp, obraT, obraE;   // P_TRILHA, P_FICHA
  char fio[48]; int fioGenero; long fioId;            // selo do Farol
  int reg, pos;              // foco
  int cur;                   // ultima capa em foco: a do destaque e do cenario
  char id[64];               // obra em foco na grade (a lista pode mudar)
  float rolY, rolX;
} XpEstado;

static int ativo;
static XpEstado est, pil[XP_PILHA];
static int nPil;
static XpItem grade[XP_MAX];
static int nGrade;
static XpSecao sec[MAPA_VIZ_GRUPOS + 1];
static int nSec;
static float itY[XP_MAX]; static int itCol[XP_MAX], itLin[XP_MAX], nLin;
static unsigned gradeRev;
static MapaClimas climas; static unsigned climasRev;
static int climaFundo;       // o clima cujo cenario fica quando o foco sobe a barra
static MapaVizinhos viz; static unsigned vizRev;
static int trilhaFalhou, trilhaBuscando, trilhaLocal;
static struct { char de[64]; char tit[160]; int n, total; XpItem it[3]; } lig;   // as obras ligadas, na ficha
static int origemPagina;     // a ficha da base veio da pagina do titulo
static struct { char tit[160]; int idx[XP_DOZE]; char ids[XP_DOZE][64]; int n; } resposta;
// Mix: os tres tipos do motor, um sorteio vivo por tipo.
static int mixTipo;
static SenseMixResultado mix[SENSE_MIX_N], mixAntes;
static unsigned mixSemente[SENSE_MIX_N], mixSementeAntes;
static char mixNovo[64], mixNovoAntes[64];
// Ilha: andamento, conclusao com Desfazer (10 s).
enum { U_NADA, U_MIX, U_FIXOU, U_TIROU, U_SALVO };
static struct { int tipo; Uint32 ate; int mix; char texto[64]; } feito;
static int sair, pediuRelogio, pediuSalvar, pediuSalvarIdx, pediuAbrir, pediuAbrirIdx, pediuAbrirT, pediuAbrirE;
static int salvoAntes;
#define XP_SALVOS_MAX 512
static char salvosIds[XP_SALVOS_MAX][24]; static int nSalvosIds;
// Movimento.
static double relAcc;
static Uint32 relMs(void) { return (Uint32)relAcc + 1000u; }
static Uint32 paginaT0;                         // troca de pagina
static float velY, velX, barLarg[XP_ABAS], barLargV[XP_ABAS], barRot[XP_ABAS], barRotV[XP_ABAS];
static float baseA = 1.0f, fichaA; static Uint32 fichaT0;   // pagina por baixo e dados da ficha
static struct { int vivo, abre; GfxRect de; float anel0, p, v; } voo;   // p: 0 na origem, 1 no destino
// O texto que muda com o foco: o que ja estava na tela sai antes de o novo entrar.
typedef struct { char k[64], kAntes[64]; int pos, antes; float de; Uint32 t0; unsigned q; } XpTroca;
static XpTroca motivoVivo, sobreVivo, colunaViva;
static AnimBorda bordaX, bordaY;                // a seta bateu na ponta: quem tem o foco cede e volta
static MovFoco acMov; static int acPag = -1;    // os botoes de acao da pagina atual
typedef struct { char url[NV_ARTE_URL_MAX], antes[NV_ARTE_URL_MAX]; float u, b; int so, soAntes; } XpArte;   // so: capa no lugar da cena
static XpArte arte;
static int veuDe, veuPara; static float veuK = 1.0f;

static void montar(void);
static void focar(void);

static int reduzido(void) { return ajustes_animacoes_reduzidas(); }

enum { PF_BARRA = 0, PF_ABA = 10, PF_TIPO = 20, PF_ACAO = 30, PF_CLIMA = 60, PF_CAPA = 100 };
static char pfDono;
static float pf(int item, int on) { return foco_vivo(&pfDono, item, on); }
// O item em foco responde inteiro (MOVIMENTO.md): cresce, afunda com o OK e cede na ponta.
// So transforma o desenho; o alvo do ponteiro fica no retangulo de repouso. Quem chama
// devolve a transformacao com gfx_transforma_por.
static GfxTransforma responde(GfxRect r, float s, int on) {
  GfxTransforma t = gfx_transforma_ler();
  float dx = on ? bordaX.x : 0.0f, dy = on ? bordaY.x : 0.0f;
  if (s != 1.0f || dx != 0.0f || dy != 0.0f) gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, dx, dy);
  return t;
}
static float pfForma(int item, int on) { return reduzido() ? 0.0f : foco_vivo_forma(&pfDono, item, on); }
// A capa em foco: 6 % maior e 4 px acima, pela mola do tamanho.
static GfxRect capaFoco(GfxRect r, float forma) {
  float s = (NV_FOCUS_SCALE - 1.0f) * forma;
  return (GfxRect){ r.x - r.w * s * 0.5f, r.y - r.h * s * 0.5f - 4.0f * forma, r.w * (1.0f + s), r.h * (1.0f + s) };
}
// Diz qual texto desenhar agora (o indice de antes, enquanto ele sai) e com que alfa e altura.
static int trocaPos(XpTroca *t, const char *k, int pos, float *a, float *dy) {
  int viva = t->q && anim_quadro_id - t->q <= 12u && (!paginaT0 || relMs() - paginaT0 > 300u);
  float sai = reduzido() ? 60.0f : NV_TEXTO_SAI_MS, ms;
  if (strcmp(t->k, k)) {
    ms = t->t0 ? (float)(relMs() - t->t0) : 1.0e6f;
    if (!viva) t->t0 = 0;
    else if (ms >= sai) {           // tecla presa: a saida que ja corre termina, e entra o de agora
      t->de = revela_texto_entra(ms); t->antes = t->pos;
      snprintf(t->kAntes, sizeof t->kAntes, "%s", t->k);
      t->t0 = relMs() - (t->k[0] ? 0u : (Uint32)sai);
    }
    snprintf(t->k, sizeof t->k, "%s", k);
  } else if (!viva) t->t0 = 0;
  t->pos = pos; t->q = anim_quadro_id;
  *a = 1.0f; *dy = 0.0f;
  if (!t->t0) return pos;
  ms = (float)(relMs() - t->t0);
  if (ms < sai) { *a = t->de * revela_texto_sai(ms); return t->antes; }
  *a = revela_texto_entra(ms); *dy = revela_texto_dy(*a);
  return pos;
}

// --- dados ------------------------------------------------------------------

static int confere(const CatItem *c, const MapaObra *o) {
  if (!c) return 0;
  if (o->imdb[0]) return idbase_mesmo(c->imdb, o->imdb);
  if (o->tmdb) return c->tmdb == o->tmdb && !strcmp(c->tipo, o->tipo);
  return o->catId[0] && idbase_mesmo(c->imdb, o->catId);
}
// O item do catalogo desta obra. A varredura so acontece quando o catalogo muda.
static const CatItem *catDe(MapaObra *o, unsigned *rev, int *idx) {
  unsigned r = cat_revisao();
  if (*rev != r + 1u) {
    if (!(o->catIndice >= 0 && o->catIndice < cat_n() && confere(cat_item(o->catIndice), o))) {
      o->catIndice = o->imdb[0] ? cat_indice_por_imdb(o->imdb) : -1;
      for (int i = 0; o->catIndice < 0 && !o->imdb[0] && i < cat_n(); i++) if (confere(cat_item(i), o)) o->catIndice = i;
    }
    *rev = r + 1u;
  }
  if (idx) *idx = o->catIndice;
  return o->catIndice >= 0 && o->catIndice < cat_n() ? cat_item(o->catIndice) : NULL;
}
static const CatItem *catItem(XpItem *it, int *idx) { return catDe(&it->o, &it->rev, idx); }

static int ehSerie(const char *tipo) { return !strcmp(tipo, "series") || !strcmp(tipo, "show"); }
static int ehFilme(const CatItem *c) { return c && (!strcmp(c->tipo, "movie") || !c->tipo[0]); }
static int minutosDe(const CatItem *c) { return c ? farolacha_minutos_meta(c->meta) : 0; }

// Primeiro genero de verdade em "Filme · Drama · Misterio" (sem o rotulo de tipo).
static void generoDe(const char *s, char *dst, size_t cap) {
  dst[0] = 0;
  while (s && *s) {
    const char *f = strstr(s, "\xc2\xb7");
    size_t n = f ? (size_t)(f - s) : strlen(s);
    char tok[64];
    while (n && (*s == ' ')) { s++; n--; }
    while (n && s[n - 1] == ' ') n--;
    if (n >= sizeof tok) n = sizeof tok - 1;
    memcpy(tok, s, n); tok[n] = 0;
    if (tok[0] && strcmp(tok, "Filme") && strcmp(tok, "Movie") && strcmp(tok, "S\xc3\xa9rie")
        && strcmp(tok, "Series") && strcmp(tok, "Programa de TV") && strcmp(tok, "TV Show")) {
      snprintf(dst, cap, "%s", tok); return;
    }
    if (!f) break;
    s = f + 2;
  }
}

static int itemDoCatalogo(XpItem *it, int idx) {
  const CatItem *c = idx >= 0 && idx < cat_n() ? cat_item(idx) : NULL;
  memset(it, 0, sizeof *it);
  if (!c || !c->titulo[0]) return 0;
  if (!mapa_obra_do_catalogo(idx, &it->o)) {
    snprintf(it->o.imdb, sizeof it->o.imdb, "%s", c->imdb);
    snprintf(it->o.catId, sizeof it->o.catId, "%s", c->imdb);
    snprintf(it->o.tipo, sizeof it->o.tipo, "%s", c->tipo);
    snprintf(it->o.titulo, sizeof it->o.titulo, "%s", c->titulo);
    snprintf(it->o.poster, sizeof it->o.poster, "%s", c->poster);
    it->o.tmdb = c->tmdb;
    it->o.ano = mapa_ano_meta(c->meta);
  }
  it->o.catIndice = idx;
  it->rev = cat_revisao() + 1u;
  it->min = minutosDe(c);
  return 1;
}
static void itemDaObra(XpItem *it, const MapaObra *o) {
  memset(it, 0, sizeof *it);
  it->o = *o;
  it->min = minutosDe(catItem(it, NULL));
}
static const char *chaveObra(const MapaObra *o) { return o->imdb[0] ? o->imdb : o->catId[0] ? o->catId : o->titulo; }
static int mesmaObra(const MapaObra *a, const MapaObra *b) {
  if (a->imdb[0] && b->imdb[0]) return !strcmp(a->imdb, b->imdb);
  if (a->tmdb && b->tmdb) return a->tmdb == b->tmdb && !strcmp(a->tipo, b->tipo);
  return !strcmp(a->titulo, b->titulo);
}
static const char *capaUrl(XpItem *it) {
  const CatItem *c = catItem(it, NULL);
  return posterprov_card(it->o.imdb, it->o.tmdb, it->o.tipo, c && c->poster[0] ? c->poster : it->o.poster);
}
static const char *cenaUrl(MapaObra *o, unsigned *rev) {
  const CatItem *c = catDe(o, rev, NULL);
  if (c && c->backdrop[0]) return c->backdrop;
  return o->fundo[0] ? o->fundo : NULL;
}

// O que esta salvo, pelo mesmo criterio do "+" do app (naLista com o bit do
// destino de Ajustes). Relido a cada 500 ms e logo depois de salvar.
static void salvosLer(void) {
  unsigned bit = 1u << ajustes_fonte_biblioteca();
  nSalvosIds = 0;
  for (int i = 0; i < cat_n() && nSalvosIds < XP_SALVOS_MAX; i++) {
    const CatItem *c = cat_item(i);
    if (!c || !c->naLista || !(c->listaFontes & bit) || !c->imdb[0]) continue;
    snprintf(salvosIds[nSalvosIds++], sizeof salvosIds[0], "%s", c->imdb);
  }
}
static int ehSalvo(const char *imdb) {
  for (int k = 0; imdb && imdb[0] && k < nSalvosIds; k++) if (salvos_mesmo_titulo(salvosIds[k], imdb)) return 1;
  return 0;
}

// Salvos: do mais recente ao mais antigo. Do Trakt ou da conta nao se sabe
// quando entrou: esses ficam depois.
typedef struct { SalvosEntrada e; long long q; int ordem; } XpSalvo;
static int salvoCmp(const void *a, const void *b) {
  const XpSalvo *x = a, *y = b;
  return x->q != y->q ? (y->q > x->q ? 1 : -1) : x->ordem - y->ordem;
}
static void montarSalvos(void) {
  static SalvosEntrada e[SALVOS_MAX]; static XpSalvo v[SALVOS_MAX];
  int n = salvos_uniao(e, SALVOS_MAX);
  for (int i = 0; i < n; i++) {
    const SalvoItem *s = e[i].local >= 0 ? salvos_item(e[i].local) : NULL;
    v[i] = (XpSalvo){ e[i], s ? s->quandoS : 0, i };
  }
  qsort(v, (size_t)n, sizeof *v, salvoCmp);
  for (int i = 0; i < n && nGrade < XP_MAX; i++) {
    const SalvoItem *s = v[i].e.local >= 0 ? salvos_item(v[i].e.local) : NULL;
    XpItem *it = &grade[nGrade];
    if (v[i].e.cat >= 0 && itemDoCatalogo(it, v[i].e.cat)) {
      char *p = strchr(it->o.imdb, ':');
      if (p && !strncmp(it->o.imdb, "tt", 2)) *p = 0;    // a copia de Continuar guarda o episodio
      nGrade++;
      continue;
    }
    if (!s || !s->titulo[0]) continue;
    memset(it, 0, sizeof *it);
    snprintf(it->o.imdb, sizeof it->o.imdb, "%s", s->id);
    snprintf(it->o.tipo, sizeof it->o.tipo, "%s", s->tipo);
    snprintf(it->o.titulo, sizeof it->o.titulo, "%s", s->titulo);
    snprintf(it->o.poster, sizeof it->o.poster, "%s", s->poster);
    it->o.catIndice = -1; it->o.ano = mapa_ano_meta(s->meta); it->min = farolacha_minutos_meta(s->meta);
    nGrade++;
  }
}

static unsigned diaSemente(void) { return (unsigned)(time(NULL) / 86400) + 1u; }

// Escolhas do Sense: ate 12 filmes nao vistos, com capa e arte, na ordem do dia.
static void montarAgora(void) {
  static FarolAchado a[64];
  unsigned rev = 0;
  int n = farolacha_listar_rev(FA_NAO_VI, 0, a, 64, diaSemente(), &rev);
  for (int passe = 0; passe < 2 && !nGrade; passe++) {     // sem perfil de vistos: o topo do catalogo
    int m = passe ? cat_n() : n;
    for (int i = 0; i < m && nGrade < XP_DOZE; i++) {
      int idx = passe ? i : a[i].indice;
      const CatItem *c = passe ? cat_item(i) : farolacha_item(&a[i], rev);
      if (!ehFilme(c) || !c->imdb[0] || !c->backdrop[0] || !c->poster[0]) continue;
      if (itemDoCatalogo(&grade[nGrade], idx)) nGrade++;
    }
  }
}
static void montarResultados(const XpEstado *s) {
  static const FarolAchaTipo T[XP_ABAS] = { FA_CURTO, FA_CURTO, FA_NAO_VI, FA_SURPRESA, FA_CURTO, FA_CURTO, FA_CURTO };
  static FarolAchado a[64];
  int n = farolacha_listar_rev(T[s->aba >= 0 ? s->aba : AB_CURTO], s->limite ? 30 : 0, a, 64, s->semente, NULL);
  for (int i = 0; i < n && nGrade < XP_DOZE; i++) {
    XpItem *it = &grade[nGrade];
    if (!itemDoCatalogo(it, a[i].indice)) continue;
    if (a[i].minutos > 0) it->min = a[i].minutos;
    if (s->limite && (it->min <= 0 || it->min > 30)) continue;
    nGrade++;
  }
}
static void mixSortear(void) {
  SensePoliticaSnap snap;
  memset(&snap, 0, sizeof snap);
  sensepolitica_atual(&snap);
  if (!mixSemente[mixTipo]) mixSemente[mixTipo] = diaSemente() * 977u + (unsigned)mixTipo * 40503u + 1u;
  SenseMixResultado *r = &mix[mixTipo];
  sensemix_sortear((SenseMixTipo)mixTipo, mixSemente[mixTipo], &snap.pol, r);
  // O motor nao repete ate esgotar: os que faltam para a dezena voltam do comeco.
  if (r->n < SENSE_MIX_MAX_ITENS && r->n < r->totalElegiveis) {
    static SenseMixResultado mais;
    sensemix_limpar_vistos(mixTipo);
    sensemix_sortear((SenseMixTipo)mixTipo, mixSemente[mixTipo] + 1u, &snap.pol, &mais);
    for (int i = 0; i < mais.n && r->n < SENSE_MIX_MAX_ITENS; i++) {
      int tem = 0;
      for (int k = 0; k < r->n; k++) tem |= !strcmp(r->itens[k].imdb, mais.itens[i].imdb);
      if (!tem) r->itens[r->n++] = mais.itens[i];
    }
  }
}
static void montarMix(void) {
  SenseMixResultado *r = &mix[mixTipo];
  SensePoliticaSnap snap;
  memset(&snap, 0, sizeof snap);
  sensepolitica_atual(&snap);
  if (!r->n) mixSortear();
  else if (r->revisao != cat_revisao()) sensemix_revalidar_resultado(r, &snap.pol);
  for (int i = 0; i < r->n && nGrade < XP_DOZE; i++) {
    XpItem *it = &grade[nGrade];
    const SenseMixItem *m = &r->itens[i];
    if (!itemDoCatalogo(it, m->catIdx)) continue;
    if (m->temEp) { it->episodio = 1; it->t = m->temporada; it->e = m->episodio; }
    it->novo = mixNovo[0] && !strcmp(mixNovo, chaveObra(&it->o));
    nGrade++;
  }
}
// A cena de cada clima: a primeira dele que outro cartao ainda nao usou.
static const char *climaArte(int c) {
  static int v[MAPA_CLIMA_N]; static unsigned rev;
  if (rev != climas.revisao + 1u) {
    rev = climas.revisao + 1u;
    for (int i = 0; i < climas.n; i++) {
      int reserva = -1; v[i] = -1;
      for (int k = 0; k < climas.c[i].n && v[i] < 0; k++) {
        const char *f = climas.c[i].itens[k].fundo; int rep = 0;
        if (!f[0]) continue;
        if (reserva < 0) reserva = k;
        for (int q = 0; q < i; q++) rep |= v[q] >= 0 && !strcmp(climas.c[q].itens[v[q]].fundo, f);
        if (!rep) v[i] = k;
      }
      if (v[i] < 0) v[i] = reserva;
    }
  }
  return c >= 0 && c < climas.n && v[c] >= 0 ? climas.c[c].itens[v[c]].fundo : "";
}
static int climaDe(int id) { for (int i = 0; i < climas.n; i++) if (climas.c[i].id == id) return i; return -1; }

static void secaoAbrir(const char *tit) {
  if (nSec >= (int)(sizeof sec / sizeof *sec)) return;
  snprintf(sec[nSec].tit, sizeof sec[0].tit, "%s", tit);
  sec[nSec].ini = nGrade; sec[nSec].n = 0; nSec++;
}
static void secaoFechar(void) {
  if (nSec && !(sec[nSec - 1].n = nGrade - sec[nSec - 1].ini)) nSec--;
}

static void grupoTitulo(const MapaVizGrupo *g, int remoto, char *dst, size_t n) {
  char gen[64];
  switch (g->tipo) {
    case MAPA_GR_PESSOA: snprintf(dst, n, i18n("Mais de %s"), g->sub); break;
    case MAPA_GR_EPOCA:  snprintf(dst, n, i18n("Da d\xc3\xa9\x63\x61\x64\x61 de %s"), g->sub); break;
    case MAPA_GR_TEMA:   snprintf(dst, n, i18n("Tamb\xc3\xa9m sobre %s"), i18n(g->sub)); break;
    case MAPA_GR_GENERO:
      snprintf(gen, sizeof gen, "%s", i18n(g->sub));
      if (ajustes_idioma() == IDIOMA_PT && gen[0] >= 'A' && gen[0] <= 'Z') gen[0] += 32;
      snprintf(dst, n, i18n("Mais %s"), gen); break;
    case MAPA_GR_REC:
      snprintf(dst, n, "%s", i18n(remoto ? "Quem viu este tamb\xc3\xa9m viu" : "Parecidos no seu cat\xc3\xa1logo")); break;
    default: snprintf(dst, n, "%s", i18n("Seus amigos gostaram")); break;
  }
}
// Trilha: a vizinhanca de mapa.c, sem as obras ja percorridas.
static int percorrida(const MapaObra *o) {
  for (int i = 0; i < nPil; i++) if (pil[i].pag == P_TRILHA && mesmaObra(&pil[i].obra, o)) return 1;
  return 0;
}
static void montarTrilha(void) {
  for (int g = 0; g < MAPA_VIZ_GRUPOS; g++) {
    char t[160];
    if (!viz.g[g].n) continue;
    grupoTitulo(&viz.g[g], viz.remoto, t, sizeof t);
    secaoAbrir(t);
    for (int i = 0; i < viz.g[g].n && nGrade < XP_MAX; i++) {
      const MapaObra *o = &viz.g[g].itens[i].obra;
      if (mesmaObra(o, &viz.foco) || percorrida(o)) continue;
      itemDaObra(&grade[nGrade++], o);
    }
    secaoFechar();
  }
}
static void vizPedir(XpEstado *s) {
  if (s->fio[0] || s->fioId > 0) mapa_vizinhos_pedir_genero(&s->obra, 0, s->fio, s->fioGenero, s->fioId);
  else mapa_vizinhos_pedir(&s->obra, 0, NULL, 0);
  mapa_vizinhos_copiar(&viz, &vizRev);
}
static void ligadas(void) {
  lig.n = lig.total = 0; lig.tit[0] = 0;
  if (!mesmaObra(&viz.foco, &est.obra)) return;
  for (int g = 0; g < MAPA_VIZ_GRUPOS && !lig.n; g++) {
    if (!viz.g[g].n) continue;
    grupoTitulo(&viz.g[g], viz.remoto, lig.tit, sizeof lig.tit);
    for (int i = 0; i < viz.g[g].n; i++) {
      if (mesmaObra(&viz.g[g].itens[i].obra, &est.obra)) continue;
      if (lig.n < 3) itemDaObra(&lig.it[lig.n++], &viz.g[g].itens[i].obra);
      lig.total++;
    }
  }
}

// A pagina que tem a grade: a atual, ou a de baixo quando a ficha esta aberta.
static XpEstado *base(void) { return est.pag == P_FICHA ? (nPil ? &pil[nPil - 1] : NULL) : &est; }

static void dispor(void) {
  float y = XP_TOPO; int k = 0;
  nLin = 0;
  if (nSec) y = 140.0f;
  for (int s = 0; s < (nSec ? nSec : 1); s++) {
    int fim = nSec ? sec[s].ini + sec[s].n : nGrade, i0 = nSec ? sec[s].ini : 0;
    if (nSec) y += 50.0f;
    for (k = i0; k < fim; k++) {
      itCol[k] = (k - i0) % 6; itLin[k] = nLin; itY[k] = y;
      if (itCol[k] == 5 || k == fim - 1) { nLin++; y += 352.0f + (nSec ? 26.0f : 40.0f); }
    }
  }
}
static void montar(void) {
  XpEstado *s = base();
  nGrade = nSec = 0;
  trilhaFalhou = trilhaBuscando = trilhaLocal = 0;
  gradeRev = cat_revisao();
  if (!s) return;
  if (s->pag == P_AGORA) montarAgora();
  else if (s->pag == P_SALVOS) montarSalvos();
  else if (s->pag == P_RESULTADOS) montarResultados(s);
  else if (s->pag == P_MIX) montarMix();
  else if (s->pag == P_RESPOSTA) {
    for (int i = 0; i < resposta.n; i++) {
      int ix = resposta.ids[i][0] ? cat_indice_por_imdb(resposta.ids[i]) : resposta.idx[i];
      if (itemDoCatalogo(&grade[nGrade], ix)) nGrade++;
    }
  } else if (s->pag == P_CLIMA) {
    int c = climaDe(s->clima);
    for (int v = 0; c >= 0 && v < 2; v++) {
      const MapaClima *m = &climas.c[c];
      char t[80]; int n = 0;
      for (int i = 0; i < m->n; i++) n += m->visto[i] == v;
      snprintf(t, sizeof t, "%s \xc2\xb7 %d", i18n(v ? "J\xc3\xa1 vistos" : "Para descobrir"), n);
      secaoAbrir(t);
      for (int i = 0; i < m->n && nGrade < XP_MAX; i++) if (m->visto[i] == v) itemDaObra(&grade[nGrade++], &m->itens[i]);
      secaoFechar();
    }
  } else if (s->pag == P_TRILHA) {
    vizPedir(s);
    if (mesmaObra(&viz.foco, &s->obra)) {
      montarTrilha();
      trilhaBuscando = viz.carregando;
      trilhaFalhou = !viz.carregando && viz.falhou;
      trilhaLocal = !viz.remoto && rede_saude_offline();
    } else trilhaBuscando = 1;
  }
  dispor();
  if (s->pag != P_CLIMAS) {         // a lista mudou: a mesma obra continua em foco
    for (int i = 0; s->id[0] && i < nGrade; i++) if (!strcmp(chaveObra(&grade[i].o), s->id)) {
      if (!(s->cur < nGrade && !strcmp(chaveObra(&grade[s->cur].o), s->id))) s->cur = i;
      break;
    }
    if (s->cur >= nGrade) s->cur = nGrade > 0 ? nGrade - 1 : 0;
    if (s->reg == R_GRADE) { s->pos = s->cur; if (!nGrade) s->reg = R_NADA; }
  }
}

// --- acoes e linhas do foco ----------------------------------------------------

typedef struct { int id; const char *icone, *rot; } XpAcao;
static int mixFixado(void) {
  static char ids[XP_DOZE][64];
  const SenseMixResultado *r = &mix[mixTipo];
  for (int i = 0; i < r->n && i < XP_DOZE; i++) snprintf(ids[i], sizeof ids[0], "%s", r->itens[i].imdb);
  return r->n > 0 && farol_fileira_usuario_tag_confere_imdb(sensemix_tag_fileira((SenseMixTipo)mixTipo), (const char (*)[64])ids, r->n);
}
static int acoesDe(XpEstado *s, XpAcao *v) {
  int n = 0;
#define AC(i, c, r) v[n++] = (XpAcao){ i, c, r }
  switch (s->pag) {
    case P_CLIMA: if (!nGrade) AC(AC_VOLTAR, NULL, i18n("Escolher outro clima")); break;
    case P_TRILHA:
      if (!nGrade && trilhaBuscando) break;
      if (!nGrade && trilhaFalhou) AC(AC_TENTAR, NULL, i18n("Tentar de novo"));
      AC(AC_FICHA, "aj_info", i18n("Ver ficha"));
      break;
    case P_RESULTADOS:
      if (s->limite) AC(AC_LIMPAR, NULL, i18n("Limpar limite"));
      else if (nGrade) AC(AC_LIMITE, NULL, i18n("At\xc3\xa9 30 min"));
      else AC(AC_AGORA, NULL, i18n("Ver Para agora"));
      break;
    case P_SALVOS: if (!nGrade) AC(AC_AGORA, NULL, i18n("Ver Para agora")); break;
    case P_MIX:
      if (!nGrade) break;
      AC(AC_SORTEAR, "aj_shuffle", i18n("Sortear de novo"));
      AC(AC_FIXAR, NULL, mixFixado() ? i18n("Tirar da Home") : i18n("Fixar na Home"));
      break;
    case P_AGORA: {
      const CatItem *c = nGrade ? catItem(&grade[s->pos < nGrade ? s->pos : 0], NULL) : NULL;
      if (!nGrade) break;
      AC(AC_FICHA, "aj_info", i18n("Ver ficha"));
      if (c) { int sv = ehSalvo(c->imdb); AC(AC_SALVAR, sv ? "aj_check" : "aj_bookmark", sv ? i18n("Salvo") : i18n("Salvar")); }
      break; }
    case P_FICHA: {
      static unsigned rev; static char de[64]; int idx;
      if (strcmp(de, chaveObra(&s->obra))) { rev = 0; snprintf(de, sizeof de, "%s", chaveObra(&s->obra)); }
      const CatItem *c = catDe(&s->obra, &rev, &idx);
      AC(AC_ASSISTIR, "aj_play", i18n("Assistir"));
      AC(AC_CONEXOES, "aj_link", i18n("Ver conex\xc3\xb5\x65s"));
      if (c && !s->obraEp) { int sv = ehSalvo(c->imdb); AC(AC_SALVAR, sv ? "aj_check" : "aj_bookmark", sv ? i18n("Salvo") : i18n("Salvar")); }
      break; }
    default: break;
  }
#undef AC
  return n;
}
typedef struct { int reg, ini, n; } XpLinha;
static int linhasDe(XpEstado *s, XpLinha *v, int max) {
  XpAcao a[4]; int n = 0, na = acoesDe(s, a);
  v[n++] = (XpLinha){ R_BARRA, 0, XP_ABAS };
  if (s->pag == P_CLIMAS) {
    for (int i = 0; climas.n && cat_n() && i < climas.n && n < max; i += 4) v[n++] = (XpLinha){ R_GRADE, i, climas.n - i < 4 ? climas.n - i : 4 };
    return n;
  }
  if (s->pag == P_MIX) v[n++] = (XpLinha){ R_TIPO, 0, SENSE_MIX_N };
  if (na) v[n++] = (XpLinha){ R_ACAO, 0, na };
  if (s->pag == P_FICHA) return n;
  if (s->pag == P_AGORA) { if (nGrade) v[n++] = (XpLinha){ R_GRADE, 0, nGrade }; return n; }
  for (int i = 0; i < nGrade && n < max; ) {
    int j = i; while (j < nGrade && itLin[j] == itLin[i]) j++;
    v[n++] = (XpLinha){ R_GRADE, i, j - i }; i = j;
  }
  return n;
}
static void focarEm(XpEstado *s, int reg, int pos) {
  s->reg = reg; s->pos = pos;
  if (reg == R_GRADE && s->pag == P_CLIMAS) climaFundo = pos;
  else if (reg == R_GRADE && pos < nGrade) { s->cur = pos; snprintf(s->id, sizeof s->id, "%s", chaveObra(&grade[pos].o)); }
}
// Foco valido: um item que sumiu passa a vez ao vizinho; pagina sem nada fica sem foco.
static void focar(void) {
  XpLinha l[64]; int n = linhasDe(&est, l, 64);
  for (int i = 0; i < n; i++) if (l[i].reg == est.reg && est.pos >= l[i].ini && est.pos < l[i].ini + l[i].n) return;
  if (est.reg == R_ACAO) for (int i = 0; i < n; i++) if (l[i].reg == R_ACAO) { focarEm(&est, R_ACAO, l[i].n - 1); return; }
  est.reg = R_NADA;
  // Chegada: a primeira capa; onde a acao vem antes, a acao.
  for (int r = 0; r < 2; r++)
    for (int i = 1; i < n; i++) {
      int acaoPrimeiro = est.pag == P_TRILHA || est.pag == P_MIX || est.pag == P_FICHA;
      if (l[i].reg == ((r ^ acaoPrimeiro) ? R_ACAO : R_GRADE)) { focarEm(&est, l[i].reg, l[i].ini); return; }
    }
}

// --- mudancas de lugar ----------------------------------------------------------

static GfxRect itemRect(int i) {
  const XpEstado *s = base();
  if (s && s->pag == P_AGORA) return (GfxRect){ XP_X + XP_PASSO * i + s->rolX, XP_AGORA_Y, XP_CW, XP_CH };
  return (GfxRect){ XP_GX + XP_PASSO * itCol[i], itY[i] - (s ? s->rolY : 0), XP_CW, XP_CH };
}
static float rolYAlvo(const XpEstado *s) {
  float topo, fim, y = s->rolY, chao = 1032.0f;
  if (s->reg != R_GRADE || s->pag == P_CLIMAS || s->pag == P_AGORA || s->pos >= nGrade) return s->reg == R_GRADE ? y : 0.0f;
  if (itLin[s->pos] < 2 && nLin <= 2) return 0.0f;
  topo = itY[s->pos] - (nSec ? 50.0f : 0.0f); fim = itY[s->pos] + 330.0f;
  if (fim - y > chao) y = fim - chao;
  if (topo - y < (nSec ? 140.0f : XP_TOPO)) y = topo - (nSec ? 140.0f : XP_TOPO);
  return y < 0 ? 0 : y;
}
static float rolXAlvo(const XpEstado *s) {
  int i = s->pag == P_AGORA ? s->cur - 6 : 0, mx = nGrade - 8;
  if (i > mx) i = mx;
  return i > 0 ? -XP_PASSO * (float)i : 0.0f;
}
static void rolarJa(void) {
  XpEstado *s = base();
  velX = velY = 0;
  if (s) { s->rolY = rolYAlvo(s); s->rolX = rolXAlvo(s); }
}
static int veuDaPagina(void) {      // qual escurecimento a pagina usa
  if (est.pag == P_FICHA) return 3;
  if (est.pag == P_CLIMAS) return 1;
  return nGrade && est.pag != P_AGORA ? 2 : (est.pag == P_TRILHA && trilhaBuscando) ? 2 : 0;
}
static void empilhar(void) {
  if (nPil == XP_PILHA) { memmove(&pil[1], &pil[2], sizeof *pil * (XP_PILHA - 2)); nPil--; }   // a base fica
  pil[nPil++] = est;
}
static void lugar(int pag, int aba) {
  memset(&est, 0, sizeof est);
  est.pag = pag; est.aba = aba; est.reg = R_NADA;
}
static void chegar(void) {          // a pagina nova entra: montar, focar, 300 ms
  montar(); focar(); rolarJa();
  baseA = 1.0f; fichaA = 0.0f; voo.vivo = 0;
  paginaT0 = relMs();
}
static void aoInicio(int aba) {
  nPil = 0; origemPagina = 0;
  lugar(P_CLIMAS, -1);
  if (aba >= 0) focarEm(&est, R_BARRA, aba);
}
static void abrirAba(int aba) {
  if (est.pag != P_CLIMAS) aoInicio(aba);
  else focarEm(&est, R_BARRA, aba);
  if (aba == AB_PERGUNTAS) {
    extern void app_abrir_sense(const char *frase, int iniciarOuvindo) __attribute__((weak));
    chegar();
    if (app_abrir_sense) app_abrir_sense("Me ajuda a escolher?", 0);
    return;
  }
  empilhar();
  lugar(aba == AB_MIX ? P_MIX : aba == AB_AGORA ? P_AGORA : aba == AB_SALVOS ? P_SALVOS : P_RESULTADOS, aba);
  est.semente = aba == AB_SURPRESA ? SDL_GetTicks() * 2654435761u + 7u : diaSemente();
  if (aba == AB_SALVOS) salvosLer();
  chegar();
}
static void entrarTrilha(const MapaObra *o) {
  MapaObra c = *o;
  empilhar();
  lugar(P_TRILHA, -1);
  est.obra = c;
  chegar();
}
// OK numa capa: a mesma capa cresce ate a ficha.
static void abrirFicha(const MapaObra *o, const XpItem *it, int comVoo) {
  MapaObra c = *o; int min = it ? it->min : 0, ep = it ? it->episodio : 0, t = it ? it->t : 0, e = it ? it->e : 0;
  GfxRect r = XP_FICHA; int k = -1;
  for (int i = 0; comVoo && i < nGrade && k < 0; i++) if (mesmaObra(&grade[i].o, o)) k = i;
  if (comVoo && est.reg == R_GRADE && est.pos < nGrade && mesmaObra(&grade[est.pos].o, o)) k = est.pos;
  if (k >= 0) { r = itemRect(k); if (est.reg == R_GRADE && est.pos == k) r = capaFoco(r, 1.0f); }
  int aba = est.aba;
  empilhar();
  lugar(P_FICHA, aba);
  est.obra = c; est.obraMin = min; est.obraEp = ep; est.obraT = t; est.obraE = e;
  focarEm(&est, R_ACAO, 0);
  voo.vivo = k >= 0 && r.x + r.w > 0 && r.x < 1920.0f; voo.abre = 1; voo.de = r; voo.anel0 = 1.0f; voo.p = voo.v = 0.0f;
  fichaA = 1.0f; fichaT0 = relMs(); paginaT0 = 0;
  vizPedir(&est); ligadas();
}
static GfxRect vooRect(float *anel, float *raio);
static void voltar(void);
static void fecharFicha(void) {
  GfxRect r = XP_FICHA; float anel = 0;
  if (voo.vivo) r = vooRect(&anel, NULL);
  est = pil[--nPil];
  montar(); focar();
  velX = velY = 0;
  int alvo = est.pag == P_AGORA ? est.cur : est.reg == R_GRADE && est.pag != P_CLIMAS ? est.pos : -1;
  voo.vivo = alvo >= 0 && alvo < nGrade; voo.abre = 0; voo.de = r; voo.anel0 = anel; voo.p = voo.v = 0.0f;
  paginaT0 = 0;
}
static void voltar(void) {
  if (est.pag == P_FICHA && nPil) { fecharFicha(); return; }
  if (nPil) {
    est = pil[--nPil];
    if (est.pag == P_FICHA) {
      montar(); vizPedir(&est); ligadas(); focar();
      fichaA = 1.0f; fichaT0 = relMs(); baseA = 0.0f; voo.vivo = 0; paginaT0 = 0;
    } else chegar();
    return;
  }
  if (origemPagina) {               // a pagina do titulo abriu isto: ela volta
    static unsigned rev; int idx = -1;
    rev = 0; catDe(&est.obra, &rev, &idx);
    origemPagina = 0;
    if (idx >= 0) { pediuAbrir = 1; pediuAbrirIdx = idx; pediuAbrirT = pediuAbrirE = 0; }
    aoInicio(-1); chegar();
    return;
  }
  if (est.pag != P_CLIMAS && est.pag != P_RESPOSTA) { aoInicio(est.aba); chegar(); return; }
  sair = 1;
}

// --- acoes ---------------------------------------------------------------------

static void feitoPor(int tipo, const char *texto) {
  feito.tipo = tipo; feito.ate = SDL_GetTicks() + XP_DESFAZER; feito.mix = mixTipo;
  snprintf(feito.texto, sizeof feito.texto, "%s", texto);
}
static int mixGravar(const SenseMixResultado *r) {
  FarolUsrItem it[FAROL_USR_FIL_ITENS]; char chave[64] = "";
  int n = sensemix_para_usr_itens(r, it, FAROL_USR_FIL_ITENS);
  return n <= 0 ? FAROL_USR_INVALIDO
       : farol_fileira_usuario_gravar_tag(i18n(sensemix_titulo_pt(r->tipo)), sensemix_tag_fileira(r->tipo), it, n, chave, sizeof chave);
}
static void falhou(const char *frase) { ilha_avisar("xp:falha", ILHA_ERRO, NULL, frase, 5000u, 0); }
static void mixFixar(void) {
  if (mixFixado()) {
    mixAntes = mix[mixTipo];
    if (farol_fileira_usuario_remover_tag(sensemix_tag_fileira((SenseMixTipo)mixTipo))) feitoPor(U_TIROU, i18n("Removido da Home"));
    else falhou(i18n(FT_SENSE_FALHA_GRAVAR));
    return;
  }
  int st = mixGravar(&mix[mixTipo]);
  if (st == FAROL_USR_OK) feitoPor(U_FIXOU, i18n("Fixado na Home"));
  else falhou(i18n(st == FAROL_USR_CHEIA ? FT_SENSE_MIX_HOME_CHEIA : st == FAROL_USR_FALHA_GRAVAR ? FT_SENSE_FALHA_GRAVAR : "N\xc3\xa3o foi poss\xc3\xadvel fixar."));
}
static void mixNovoSorteio(void) {
  mixAntes = mix[mixTipo]; mixSementeAntes = mixSemente[mixTipo];
  snprintf(mixNovoAntes, sizeof mixNovoAntes, "%s", mixNovo);
  mixSemente[mixTipo] = mixSemente[mixTipo] * 1664525u + 1013904223u;
  mixSortear();
  mixNovo[0] = 0;                   // o selo vai so na primeira entrada nova
  for (int i = 0; i < mix[mixTipo].n && !mixNovo[0]; i++) {
    int tinha = 0;
    for (int k = 0; k < mixAntes.n; k++) tinha |= !strcmp(mixAntes.itens[k].imdb, mix[mixTipo].itens[i].imdb);
    if (!tinha) snprintf(mixNovo, sizeof mixNovo, "%s", mix[mixTipo].itens[i].imdb);
  }
  montar(); focar(); paginaT0 = relMs();
  feitoPor(U_MIX, i18n("Mix sorteado"));
}
int paraagora_ilha_estado(char *txt, size_t tam) {
  if (!ativo) return 0;
  if (feito.tipo && (Sint32)(SDL_GetTicks() - feito.ate) >= 0) feito.tipo = U_NADA;
  if (feito.tipo) { if (txt) snprintf(txt, tam, "%s", feito.texto); return 5; }
  if (est.pag == P_TRILHA && trilhaBuscando) { if (txt) snprintf(txt, tam, "%s", i18n("Buscando conex\xc3\xb5\x65s")); return 1; }
  return 0;
}
int paraagora_ilha_desfazer(void) {
  int t = feito.tipo;
  if (!ativo || !t || !paraagora_ilha_estado(NULL, 0)) return 0;
  feito.tipo = U_NADA;
  if (t == U_SALVO) { ilhaacao_botao(1); salvosLer(); }
  else if (t == U_MIX) {
    mix[feito.mix] = mixAntes; mixSemente[feito.mix] = mixSementeAntes;
    snprintf(mixNovo, sizeof mixNovo, "%s", mixNovoAntes);
  } else if (t == U_FIXOU) farol_fileira_usuario_remover_tag(sensemix_tag_fileira((SenseMixTipo)feito.mix));
  else if (mixGravar(&mixAntes) != FAROL_USR_OK) { falhou(i18n(FT_SENSE_FALHA_GRAVAR)); return 1; }
  montar(); focar();
  if (t != U_SALVO) ilha_avisar("xp:desfeito", ILHA_INFO, "aj_undo-2", i18n("Desfeito"), 2500u, 0);
  return 1;
}
static void assistir(void) {
  static unsigned rev; int idx = -1;
  rev = 0;
  if (catDe(&est.obra, &rev, &idx)) {
    pediuAbrir = 1; pediuAbrirIdx = idx;
    pediuAbrirT = est.obraEp ? est.obraT : 0; pediuAbrirE = est.obraEp ? est.obraE : 0;
  } else if (!desc_titulo_buscando()) {     // fora do catalogo: a descoberta busca e o app abre
    if (est.obra.tmdb > 0) desc_pedir_titulo_tmdb(est.obra.tmdb, ehSerie(est.obra.tipo) ? "tv" : "movie");
    else if (est.obra.imdb[0]) desc_pedir_titulo(est.obra.imdb);
  }
}
static void pedirSalvar(void) {
  static unsigned rev; int idx = -1; const CatItem *c;
  rev = 0;
  if (est.pag == P_AGORA) c = est.cur < nGrade ? catItem(&grade[est.cur], &idx) : NULL;
  else c = catDe(&est.obra, &rev, &idx);
  if (!c) return;
  salvosLer(); salvoAntes = ehSalvo(c->imdb);
  pediuSalvar = 1; pediuSalvarIdx = idx;
}
static void acionar(void) {
  if (est.reg == R_BARRA) { abrirAba(est.pos); return; }
  if (est.reg == R_TIPO) {
    if (est.pos != mixTipo) { mixTipo = est.pos; mixNovo[0] = 0; est.cur = 0; montar(); paginaT0 = relMs(); }
    return;
  }
  if (est.reg == R_GRADE && est.pag == P_CLIMAS) {
    if (est.pos >= climas.n) return;
    int id = climas.c[est.pos].id;
    empilhar(); lugar(P_CLIMA, -1); est.clima = id;
    mapa_clima_abrir(id);
    chegar();
    return;
  }
  if (est.reg == R_GRADE) { if (est.pos < nGrade) abrirFicha(&grade[est.pos].o, &grade[est.pos], 1); return; }
  if (est.reg != R_ACAO) return;
  XpAcao a[4]; int n = acoesDe(&est, a);
  if (est.pos >= n) return;
  switch (a[est.pos].id) {
    case AC_VOLTAR: voltar(); break;
    case AC_TENTAR: mapa_vizinhos_repetir(); est.reg = R_NADA; montar(); focar(); paginaT0 = relMs(); break;
    case AC_FICHA:
      if (est.pag == P_AGORA) { if (est.cur < nGrade) abrirFicha(&grade[est.cur].o, &grade[est.cur], 1); }
      else if (nPil && pil[nPil - 1].pag == P_FICHA && mesmaObra(&pil[nPil - 1].obra, &est.obra)) voltar();
      else { XpItem it; itemDaObra(&it, &est.obra); abrirFicha(&est.obra, &it, 0); }
      break;
    case AC_LIMITE: case AC_LIMPAR: est.limite = a[est.pos].id == AC_LIMITE; montar(); focarEm(&est, R_ACAO, 0); est.cur = 0; rolarJa(); paginaT0 = relMs(); break;
    case AC_AGORA: abrirAba(AB_AGORA); break;
    case AC_SORTEAR: mixNovoSorteio(); break;
    case AC_FIXAR: mixFixar(); break;
    case AC_SALVAR: pedirSalvar(); break;
    case AC_ASSISTIR: assistir(); break;
    case AC_CONEXOES: entrarTrilha(&est.obra); break;
  }
}

static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || k == SDLK_SPACE; }

static void mover(int dx, int dy) {
  XpLinha l[64]; int n = linhasDe(&est, l, 64), r = -1, c;
  for (int i = 0; i < n; i++) if (l[i].reg == est.reg && est.pos >= l[i].ini && est.pos < l[i].ini + l[i].n) r = i;
  if (r < 0) {                      // carregando: nada em foco, Cima vai a barra
    if (dy < 0) focarEm(&est, R_BARRA, est.aba >= 0 ? est.aba : 0);
    else if (dx < 0) sair = 1;
    return;
  }
  c = est.pos - l[r].ini;
  if (dx) {
    if (dx > 0 && c < l[r].n - 1) focarEm(&est, l[r].reg, est.pos + 1);
    else if (dx > 0 && l[r].reg == R_ACAO && est.pag != P_FICHA && est.pag != P_AGORA && nGrade) focarEm(&est, R_GRADE, 0);
    else if (dx < 0 && c > 0) focarEm(&est, l[r].reg, est.pos - 1);
    else if (dx < 0) {
      if (l[r].reg == R_GRADE && est.pag != P_AGORA)
        for (int i = 1; i < n; i++) if (l[i].reg == R_ACAO) {
          XpAcao a[4]; int na = acoesDe(&est, a);
          focarEm(&est, R_ACAO, est.pag == P_TRILHA ? na - 1 : 0);
          return;
        }
      sair = 1;                     // borda: a barra lateral, como nas outras telas
    } else if (l[r].reg == R_ACAO) movfoco_borda(&acMov, 1);
    else anim_borda_bater(&bordaX, 1.0f);
    return;
  }
  if (dy < 0 && r == 0) { pediuRelogio = 1; return; }
  if (dy > 0 && r == n - 1) { anim_borda_bater(&bordaY, 1.0f); return; }
  r += dy;
  if (l[r].reg == R_GRADE && est.pag == P_AGORA) { focarEm(&est, R_GRADE, est.cur < nGrade ? est.cur : 0); return; }
  if (l[r].reg == R_ACAO && est.pag == P_AGORA && dy < 0) c = 0;
  if (l[r].reg == R_BARRA && est.aba >= 0) c = est.aba;
  if (c > l[r].n - 1) c = l[r].n - 1;
  focarEm(&est, l[r].reg, l[r].ini + c);
}

void paraagora_evento(const SDL_Event *e) {
  if (!ativo || !e || e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) voltar(); return; }
  if (ehOk(k)) { if (!e->key.repeat) acionar(); return; }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) mover(k == SDLK_RIGHT ? 1 : -1, 0);
  else if (k == SDLK_UP || k == SDLK_DOWN) mover(0, k == SDLK_DOWN ? 1 : -1);
}
// Ponteiro: o mesmo foco das setas; o clique segue o caminho do OK.
static void ponteiroFoco(int reg, int pos) { focarEm(&est, reg, pos); }
static void alvo(GfxRect r, int reg, int pos) { if (ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFoco, NULL, reg, pos); }

// --- ciclo ---------------------------------------------------------------------

void paraagora_iniciar(void) {
  ativo = 1;
  sair = pediuRelogio = pediuSalvar = pediuAbrir = 0;
  relAcc = 0; feito.tipo = U_NADA; voo.vivo = 0; mixNovo[0] = 0;
  memset(&arte, 0, sizeof arte); veuK = 1.0f; veuDe = veuPara = 1;
  memset(barLarg, 0, sizeof barLarg); memset(barRot, 0, sizeof barRot);
  memset(barLargV, 0, sizeof barLargV); memset(barRotV, 0, sizeof barRotV);
  motivoVivo.q = sobreVivo.q = colunaViva.q = 0;
  climasRev = 0; climas.n = 0; climaFundo = 0;
  mapa_climas_pedir();
  mapa_climas_copiar(&climas, &climasRev);
  salvosLer();
  aoInicio(-1); chegar();
}
void paraagora_encerrar(void) { ativo = 0; origemPagina = 0; feito.tipo = U_NADA; }
int paraagora_abrir_obra(const MapaObra *o, const char *fio, int fioGenero, long fioId) {
  MapaObra c;
  if (!o || !o->titulo[0]) return 0;
  c = *o;
  paraagora_iniciar();
  lugar(P_FICHA, -1);
  est.obra = c;
  { XpItem it; itemDaObra(&it, &c); est.obraMin = it.min; }
  focarEm(&est, R_ACAO, 1);              // veio por "Explorar": Ver conexoes em foco
  if ((fio && fio[0]) || fioId > 0) {    // selo do Farol: a trilha ja filtrada por ele
    lugar(P_TRILHA, -1);
    est.obra = c; est.fioGenero = fioGenero; est.fioId = fioId;
    snprintf(est.fio, sizeof est.fio, "%s", fio ? fio : "");
    chegar();
  } else {
    montar(); vizPedir(&est); ligadas();
    fichaA = 1.0f; baseA = 0.0f; fichaT0 = relMs(); paginaT0 = 0;
  }
  origemPagina = 1;
  return 1;
}
void paraagora_abrir_aba(int aba, int tipo) {
  if (!ativo) paraagora_iniciar();
  if (aba == AB_MIX && tipo >= 0 && tipo < SENSE_MIX_N) mixTipo = tipo;
  abrirAba(aba);
}
void paraagora_abrir_resposta(const char *titulo, const int *idx, int n) {
  paraagora_iniciar();
  resposta.n = 0;
  for (int i = 0; i < n && resposta.n < XP_DOZE; i++) {
    const CatItem *c = idx[i] >= 0 && idx[i] < cat_n() ? cat_item(idx[i]) : NULL;
    if (!c) continue;
    resposta.idx[resposta.n] = idx[i];
    snprintf(resposta.ids[resposta.n++], sizeof resposta.ids[0], "%s", c->imdb);
  }
  snprintf(resposta.tit, sizeof resposta.tit, "%s", titulo && titulo[0] ? titulo : i18n("Resposta do Sense"));
  lugar(P_RESPOSTA, -1);
  chegar();
}
int  paraagora_ativo(void) { return ativo; }
int  paraagora_quer_sair(void) { int v = sair; sair = 0; return v; }
int  paraagora_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int  paraagora_pediu_abrir(int *idx, int *t, int *e) {
  if (!pediuAbrir) return 0;
  pediuAbrir = 0;
  if (idx) *idx = pediuAbrirIdx;
  if (t) *t = pediuAbrirT;
  if (e) *e = pediuAbrirE;
  return 1;
}
int  paraagora_pediu_salvar(int *idx) {
  if (!pediuSalvar) return 0;
  pediuSalvar = 0;
  if (idx) *idx = pediuSalvarIdx;
  return 1;
}
// Depois de gravar: a ilha da tela diz o que mudou e guarda o Desfazer. A
// primeira vez o app pergunta onde salvar e nada mudou ainda: sem aviso.
void paraagora_salvo_mudou(void) {
  const CatItem *c = cat_item(pediuSalvarIdx);
  salvosLer();
  if (!c || ehSalvo(c->imdb) == salvoAntes || !ilhaacao_tem_desfazer()) return;
  ilha_retirar(ILHA_ACAO_CHAVE);
  feitoPor(U_SALVO, salvoAntes ? i18n("Removido dos salvos") : i18n("Salvo"));
}

static void rampa(float *v, float alvoV, float dt, float ms) { *v = fusao_rampa(*v, alvoV, dt, reduzido() ? 120.0f : ms); }

void paraagora_atualizar(float dt, Uint32 agora) {
  if (!ativo) return;
  relAcc += dt * 1000.0;
  if (voo.vivo) voo.p = mov_mola_assenta(&voo.v, voo.p, 1.0f, dt, MOV_VOO);
  anim_borda_passo(&bordaX, dt, reduzido()); anim_borda_passo(&bordaY, dt, reduzido());
  if (est.pag != acPag) { acMov.nasceu = 0; acPag = est.pag; }   // outra fileira: nada vem do lado
  movfoco_passo(&acMov, est.reg == R_ACAO ? est.pos : -1, 0, dt);
  if (mapa_climas_copiar(&climas, &climasRev)) {
    if (climaFundo >= climas.n) climaFundo = 0;
    if (base() && base()->pag == P_CLIMA) montar();
    focar();
  }
  // O catalogo se refez. As grades guardam a obra; so refaz a que estava vazia
  // ou a que depende do indice.
  if (cat_revisao() != gradeRev) {
    if (climas.n && !climas.c[0].n && cat_n()) mapa_climas_pedir();
    XpEstado *b = base();
    if (b && (!nGrade || b->pag == P_SALVOS || b->pag == P_MIX || b->pag == P_RESPOSTA)) { montar(); focar(); }
    gradeRev = cat_revisao();
  }
  { MapaVizinhos *v = &viz;
    if (mapa_vizinhos_copiar(v, &vizRev)) {
      if (est.pag == P_TRILHA) { montar(); focar(); }
      else if (est.pag == P_FICHA) ligadas();
    } }
  { static unsigned redeSeq;         // a rede voltou: completa a trilha sem mexer no foco
    if (rede_saude_seq() != redeSeq) {
      redeSeq = rede_saude_seq();
      if (est.pag == P_TRILHA && !rede_saude_offline() && (trilhaLocal || trilhaFalhou)) { mapa_vizinhos_repetir(); montar(); focar(); }
      else if (est.pag == P_TRILHA) trilhaLocal = !viz.remoto && rede_saude_offline();
    } }
  // Ficha curta (direcao, generos, duracao, sinopse) do que esta na tela, a cada 2 s.
  { static Uint32 ultimo;
    if (agora - ultimo > 2000u && nGrade > 0) {
      int idx[10], n = 0; XpEstado *b = base();
      ultimo = agora;
      for (int k = 0; b && k < nGrade && n < 10; k++) {
        int ci;
        if (catItem(&grade[(b->cur + k) % nGrade], &ci)) idx[n++] = ci;
      }
      if (n) desc_ficha_curta(idx, n);
    } }
  { static Uint32 contT; if (agora - contT > 500u) { contT = agora; salvosLer(); } }
  XpEstado *b = base();
  if (b) {
    float ay = rolYAlvo(b), ax = rolXAlvo(b);
    if (reduzido()) { b->rolY = ay; b->rolX = ax; velX = velY = 0; }
    else {
      b->rolY = anim_mola2(&velY, b->rolY, ay, dt, NV_MOLA2_SCROLL);
      b->rolX = anim_mola2(&velX, b->rolX, ax, dt, NV_MOLA2_SCROLL);
    }
  }
  rampa(&baseA, est.pag == P_FICHA ? 0.0f : 1.0f, dt, est.pag == P_FICHA ? 180.0f : 300.0f);
  rampa(&fichaA, est.pag == P_FICHA ? 1.0f : 0.0f, dt, 130.0f);
  if (veuDaPagina() != veuPara) { veuDe = veuK > 0.5f ? veuPara : veuDe; veuPara = veuDaPagina(); veuK = 0; }
  rampa(&veuK, 1.0f, dt, 300.0f);
  arte.u = fusao_rampa(arte.u, 1.0f, dt, reduzido() ? 120.0f : 300.0f);
  rampa(&arte.b, veuPara == 2 ? 1.0f : 0.0f, dt, 300.0f);
  for (int i = 0; i < XP_ABAS; i++) {   // a capsula cresce ate o nome (MOV_ROTULO); o nome entra com 45 % da largura e sai antes dela
    float a = est.reg == R_BARRA && est.pos == i ? 1.0f : 0.0f;
    if (reduzido()) barLarg[i] = barRot[i] = a;
    else {
      barLarg[i] = mov_mola_assenta(&barLargV[i], barLarg[i], a, dt, MOV_ROTULO);
      barRot[i] = a > 0.5f && barLarg[i] > 0.45f ? mov_mola_assenta(&barRotV[i], barRot[i], 1.0f, dt, MOV_TEXTO)
                                                 : mov_mola_assenta(&barRotV[i], barRot[i], 0.0f, dt, MOV_TEXTO_SAI);
    }
  }
}

// --- desenho: pecas ------------------------------------------------------------

static void corHex(unsigned c, float *r, float *g, float *b, float *a) {
  *r = ((c >> 24) & 255) / 255.0f; *g = ((c >> 16) & 255) / 255.0f;
  *b = ((c >> 8) & 255) / 255.0f;  *a = (c & 255) / 255.0f;
}
static void cor(GfxRect r, float raio, unsigned c, float a) {
  float cr, cg, cb, ca; corHex(c, &cr, &cg, &cb, &ca);
  gfx_cor(r, raio, cr, cg, cb, ca * a);
}
static unsigned corA(unsigned c, float a) { return (c & 0xFFFFFF00u) | (unsigned)((float)(c & 255u) * anim_clamp(a, 0, 1) + 0.5f); }
static unsigned corMix(unsigned a, unsigned b, float t) {
  unsigned r = 0;
  for (int i = 0; i < 32; i += 8)
    r |= (unsigned)(anim_mistura((float)((a >> i) & 255u), (float)((b >> i) & 255u), t) + 0.5f) << i;
  return r;
}
static float larg(TxtEstilo e, const char *s) { return (float)txt_largura(e, s); }
static float linhaCorta(TxtEstilo e, const char *s, float x, float cy, float maxW, unsigned c, float a) {
  float r, g, b, ca; corHex(c, &r, &g, &b, &ca);
  TxtLinha l = txt_linha_corta(e, s, 255, 255, 255, 255, maxW);
  txt_desenhar_tom(l, x, cy - l.h * 0.5f, r, g, b, a * ca);
  return (float)l.w;
}
static float linha(TxtEstilo e, const char *s, float x, float cy, unsigned c, float a) {
  float r, g, b, ca; corHex(c, &r, &g, &b, &ca);
  TxtLinha l = txt_linha(e, s, 255, 255, 255, 255);
  txt_desenhar_tom(l, x, cy - l.h * 0.5f, r, g, b, a * ca);
  return (float)l.w;
}
// Bloco com a caixa de linha do CSS: `y` e o topo da primeira linha, o glifo no meio dela.
static float bloco(TxtEstilo e, const char *s, unsigned c, float x, float y, float w, float lead, float a, int max) {
  TxtLinha l = txt_linha(e, "A", 255, 255, 255, 255);
  if (!s || !s[0]) return 0;
  return txt_bloco_corta_bruto(e, s, (int)(c >> 24), (int)((c >> 16) & 255u), (int)((c >> 8) & 255u), x,
                               y + (lead - l.h) * 0.5f, w, lead, a * (float)(c & 255u) / 255.0f, max);
}
static void icone(const char *ic, float x, float cy, float lado, unsigned c, float a) {
  float r, g, b, ca; corHex(c, &r, &g, &b, &ca);
  gfx_icone((GfxRect){ x, cy - lado * 0.5f, lado, lado }, ic, r, g, b, a * ca);
}

// Capa que faltava quando o lugar apareceu acende sobre o esqueleto (200 ms) em
// vez de estalar. Quem ja estava pronta entra inteira: nao ha registro dela.
static float faltaHa;   // segundos que a ultima arte pedida a chegada() esperou
static float chegada(const char *url, int pronta) {
  static struct { unsigned h, q; float u, ha; } falta[64];
  unsigned h = 2166136261u;
  int i, livre = 0;
  faltaHa = 0.0f;
  if (!url || !url[0]) return pronta ? 1.0f : 0.0f;
  for (const char *p = url; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  if (!h) h = 1;
  for (i = 0; i < 64 && falta[i].h != h; i++)
    if (falta[livre].h && (!falta[i].h || anim_quadro_id - falta[i].q > anim_quadro_id - falta[livre].q)) livre = i;
  if (!pronta) {
    if (i == 64) { i = livre; falta[i].h = h; falta[i].ha = 0.0f; falta[i].q = 0; }
    if (falta[i].q != anim_quadro_id) falta[i].ha += anim_dt_quadro;
    falta[i].u = 0.0f; falta[i].q = anim_quadro_id;
    faltaHa = falta[i].ha;
    return 0.0f;
  }
  if (i == 64) return 1.0f;
  if (anim_dt_quadro <= 0.0f || anim_quadro_id - falta[i].q > 12u) falta[i].u = 1.0f;
  else if (falta[i].q != anim_quadro_id) falta[i].u += anim_dt_quadro / (anim_politica_reduzida ? 0.12f : 0.2f);
  falta[i].q = anim_quadro_id;
  faltaHa = falta[i].ha;
  if (falta[i].u >= 1.0f) { falta[i].h = 0; return 1.0f; }
  return falta[i].u;
}
static void imagem(const char *url, GfxRect r, float raioPx, float a, float largTex) {
  GLuint t = url && url[0] ? tex_obter_larg(url, largTex) : 0;
  const char *u2 = url;
  if (!t && url && url[0] && largTex > 220.0f) t = tex_obter_larg(url, 220.0f);   // a da fileira, ate a grande chegar
  float u = chegada(u2, t != 0);
  if (u < 1.0f) cor(r, raioPx / r.w, NV_C_HOME21_C_202839FF, a);
  if (!t) return;
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, raioPx / r.w, 1, 1, 1, a * u);
  gfx_tex_aspect_atual = 0.0f;
}
// Logo em contain a esquerda; sem ele (ou se tardar 0,4 s), o nome por extenso.
// Devolve a altura ocupada: a do logo, ou a das linhas do nome.
static float assinatura(MapaObra *o, const CatItem *c, float x, float y, float w, float h, float wNome, float a, int linhas) {
  const char *url = c && c->logo[0] ? c->logo : "";
  GLuint t = url[0] ? tex_obter_logo_larg(url, w) : 0;
  if (!url[0]) return bloco(TXT_PA_TIT, o->titulo, NV_C_GLASS_FG, x, y, wNome, 69.12f, a, linhas);
  float u = chegada(url, t != 0), ha = anim_clamp((faltaHa - 0.4f) / 0.16f, 0, 1);
  if (t) {
    float asp = tex_aspecto(url), lw = w, lh = asp > 0 ? w / asp : h;
    if (lh > h) { lh = h; lw = h * asp; }
    gfx_tex_aspect_atual = asp;
    gfx_rect((GfxRect){ x, y + (h - lh) * 0.5f, lw, lh }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a * (ha > 0 ? anim_clamp(u * 2 - 1, 0, 1) : u));
    gfx_tex_aspect_atual = 0.0f;
  }
  float n = ha * (1.0f - anim_clamp(u * 2.0f, 0, 1));
  if (n > 0) linhaCorta(TXT_PA_TIT, o->titulo, x, y + h * 0.5f, wNome, NV_C_GLASS_FG, a * n);
  return h;
}
static void pontos(TxtEstilo e, char p[][64], int n, float x, float cy, unsigned c, float a) {
  for (int i = 0; i < n; i++) {
    if (i) { cor((GfxRect){ x + 25.5f, cy - 1.0f, 3.0f, 3.0f }, 0.5f, c, a); x += 54.0f; }
    x += linhaCorta(e, p[i], x, cy, 420.0f, c, a);
  }
}

// Botao em pilula de 58; `pad` 24 na coluna, 26 na ficha. Chips de tipo: 48.
static float botaoLarg(const char *ic, const char *rot, float f, float pad, TxtEstilo e0, TxtEstilo e1) {
  return pad * 2.0f + (ic ? 38.0f : 0.0f) + anim_mistura(larg(e0, rot), larg(e1, rot), f);
}
static GfxRect botaoRect(float x, float y, float h, const char *ic, const char *rot, float pad, float f) {
  return (GfxRect){ x, y, botaoLarg(ic, rot, f, pad, h < 50.0f ? TXT_PA_CONT : TXT_PA_BOT, h < 50.0f ? TXT_PA_RAZF : TXT_PA_BOTF), h };
}
static GfxRect botao(float x, float y, float h, const char *ic, const char *rot, float pad, float aceso, float f, float a) {
  TxtEstilo e0 = h < 50.0f ? TXT_PA_CONT : TXT_PA_BOT, e1 = h < 50.0f ? TXT_PA_RAZF : TXT_PA_BOTF;
  GfxRect r = botaoRect(x, y, h, ic, rot, pad, f);
  float cx = x + pad, cy = y + h * 0.5f;
  if (f < 0.995f) {
    cor(r, 0.5f, corMix(NV_C_HOME21_C_FFFFFF16, NV_C_EO_GLASS_STROKE, aceso), a * (1.0f - f));
    if (aceso > 0.01f) gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.22f * a * aceso * (1.0f - f));
  }
  if (f > 0.005f) {
    gfx_sombra_caixa(r, h * 0.5f, 0, 10.0f, 28.0f, corMix(0u, NV_C_HOME21_C_00000066, f * a));
    cor(r, 0.5f, NV_C_HOME21_C_F4F5F7FF, a * f);
  }
  if (ic) { icone(ic, cx, cy, 26.0f, corMix(NV_C_GLASS_FG, NV_C_HOME21_C_101828, f), a); cx += 38.0f; }
  if (f < 0.995f) linha(e0, rot, cx, cy, NV_C_GLASS_FG, a * (1.0f - f));
  if (f > 0.005f) linha(e1, rot, cx, cy, NV_C_HOME21_C_101828, a * f);
  return r;
}
static void acoesDesenhar(XpEstado *s, float x, float y, float pad, float a, int vivo) {
  XpAcao v[4]; int n = acoesDe(s, v), pi = PF_ACAO + (s->pag == P_FICHA ? 8 : 0);
  if (vivo) acMov.toqueEsc = est.reg == R_ACAO ? foco_vivo_toque(&pfDono, pi + est.pos, 1) : 1.0f;
  for (int i = 0; i < n; i++) {
    int on = s->reg == R_ACAO && s->pos == i;
    float f = vivo ? pf(pi + i, est.reg == R_ACAO && est.pos == i) : (float)on;
    MovPose p = vivo ? movfoco_pose(&acMov, i, MOVF_BOTAO)
                     : on && !reduzido() ? (MovPose){ MOVF_BOTAO, 0.0f, -MOVF_SOBE_PX } : (MovPose){ 1.0f, 0.0f, 0.0f };
    GfxTransforma tr = movfoco_ini(botaoRect(x, y, 58.0f, v[i].icone, v[i].rot, pad, f), p);
    GfxRect r = botao(x, y, 58.0f, v[i].icone, v[i].rot, pad, 0, f, a);
    movfoco_fim(tr);
    if (vivo) alvo(r, R_ACAO, i);
    x += r.w + 14.0f;
  }
}

static void legenda(XpItem *it, char *dst, size_t cap) {
  int serie = ehSerie(it->o.tipo);
  dst[0] = 0;
  if (serie && it->min > 0 && it->episodio) snprintf(dst, cap, "T%d E%d \xc2\xb7 %d min", it->t, it->e, it->min);
  else if (serie && it->episodio) snprintf(dst, cap, "T%d E%d", it->t, it->e);
  else if (serie && it->min > 0) snprintf(dst, cap, i18n("Epis\xc3\xb3\x64io \xc2\xb7 %d min"), it->min);
  else if (serie && it->o.ano) snprintf(dst, cap, "%s \xc2\xb7 %d", i18n("S\xc3\xa9rie"), it->o.ano);
  else if (serie) snprintf(dst, cap, "%s", i18n("S\xc3\xa9rie"));
  else if (it->min > 0) snprintf(dst, cap, i18n("%d min"), it->min);
  else if (it->o.ano) snprintf(dst, cap, "%d", it->o.ano);
}
static void anelCapa(GfxRect r, float raioPx, float f, float a) {
  if (f <= 0.005f) return;
  gfx_sombra_caixa(r, raioPx, 0, 10.0f, 36.0f, corMix(0u, NV_C_HOME21_C_00000077, f * a));
  if (!ajustes_vidro_contorno()) return;   // contorno so com o ajuste; sem ele o foco e tamanho e sombra
  GfxRect n = { r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f };
  cor(n, (raioPx + 4.0f) / n.w, NV_C_HOME21_C_FFFFFFFF, a * f);
}
// `item` < 0: a pagina esta parada por baixo da ficha, na pose de repouso.
static void capa(XpItem *it, GfxRect r, int item, int on, float a, int semImagem) {
  char leg[64];
  float y = r.y + r.h + 9.0f, f = item < 0 ? (float)on : pf(item, on), nome;
  GfxRect i = capaFoco(r, item >= 0 ? pfForma(item, on) : on && !reduzido() ? 1.0f : 0.0f);
  GfxTransforma tr = item < 0 ? gfx_transforma_ler() : responde(r, foco_vivo_toque(&pfDono, item, on), on);
  if (!semImagem) {
    anelCapa(i, 16.0f, f, a);
    imagem(capaUrl(it), i, 16.0f, a, 220.0f);
    if (it->novo) {
      const char *nv = i18n("Novo");
      GfxRect b = { i.x + 10.0f, i.y + 10.0f, 20.0f + larg(TXT_PA_NOVO, nv), 28.0f };
      cor(b, 0.5f, NV_C_HOME21_C_1C4433, a);
      linha(TXT_PA_NOVO, nv, b.x + 10.0f, b.y + 14.0f, NV_C_HOME21_C_8FEBC0, a);
    }
  }
  legenda(it, leg, sizeof leg);
  // Em foco o nome inteiro cabe em duas linhas; fora dele, uma. A segunda abre
  // junto com a legenda que desce, em vez de empurra-la num quadro so.
  if (f > 0.005f && larg(TXT_PA_PAR, it->o.titulo) > r.w) {
    GfxRecorteAnt ant = gfx_recorte_dentro(r.x - 4.0f, y - 4.0f, r.w + 8.0f, f > 0.995f ? 64.0f : 30.0f + 26.0f * f);
    nome = bloco(TXT_PA_PAR, it->o.titulo, NV_C_GLASS_FG, r.x, y, r.w, 26.0f, a, 2);
    gfx_recorte_voltar(ant);
    y += 26.0f + (nome - 26.0f) * f;
  } else { linhaCorta(TXT_PA_PAR, it->o.titulo, r.x, y + 13.0f, r.w, NV_C_GLASS_FG, a); y += 26.0f; }
  linhaCorta(TXT_PA_RUN, leg, r.x, y + 14.0f, r.w, NV_C_HOME21_C_CED4DE, a);
  gfx_transforma_por(tr);
}
static void vaga(GfxRect r, float raioPx, float a) {
  float u = reduzido() ? 1.0f : 0.75f + 0.25f * cosf((float)relMs() / 1600.0f * 3.14159265f);
  cor(r, raioPx / fminf(r.w, r.h), NV_C_GLASS_INFO, a * u);
  gfx_anel(r, raioPx / fminf(r.w, r.h), 1.0f, 1, 1, 1, 0.08f * a * u);
}

// --- desenho: fundo e cabecalho ------------------------------------------------------

static void arteCamada(const char *url, float al, float borr) {
  GLuint t = url[0] ? tex_obter_larg(url, 1920.0f) : 0, d;
  GfxRect r = { 0, 0, 1920.0f, 1080.0f };
  if (!t || al <= 0.002f) return;
  float asp = tex_aspecto(url);
  if (borr < 0.998f) gfx_arte_cover(r, t, asp, 0, 0, al * (1.0f - borr));
  if (borr > 0.002f && (d = gfx_desfocado_tela(t, url, 34.0f)) != 0)
    gfx_arte_cover((GfxRect){ -60.0f, -60.0f, 2040.0f, 1200.0f }, d, asp, 0, 0, al * 0.42f * borr);
}
static int semCena;      // so ha capa: ela serve de cenario, sempre desfocada
static const char *fundoAlvo(void) {
  XpEstado *s = &est;
  static XpItem da; const char *u;
  XpItem *it = NULL;
  semCena = 0;
  if (s->pag == P_FICHA || s->pag == P_TRILHA) {
    if (strcmp(chaveObra(&da.o), chaveObra(&s->obra))) itemDaObra(&da, &s->obra);
    it = &da;
  } else if (nGrade && s->pag != P_CLIMAS && s->pag != P_CLIMA) it = &grade[s->cur < nGrade ? s->cur : 0];
  if (it) {
    if ((u = cenaUrl(&it->o, &it->rev)) != NULL) return u;
    if ((u = capaUrl(it)) != NULL && u[0]) { semCena = 1; return u; }
  }
  int c = s->pag == P_CLIMA ? climaDe(s->clima) : climaFundo;
  static char ultimo[NV_ARTE_URL_MAX];
  if (climaArte(c)[0]) snprintf(ultimo, sizeof ultimo, "%s", climaArte(c));
  return ultimo;
}
static void fundo(void) {
  const char *url = fundoAlvo();
  GfxRect r = { 0, 0, 1920.0f, 1080.0f };
  if (url[0] && strcmp(url, arte.url) && arte.u >= 1.0f && tex_obter_larg(url, 1920.0f)) {
    snprintf(arte.antes, sizeof arte.antes, "%s", arte.url);
    snprintf(arte.url, sizeof arte.url, "%s", url);
    arte.soAntes = arte.so; arte.so = semCena;
    if (!arte.antes[0]) arte.b = veuPara == 2;
    arte.u = 0.0f;
  }
  cor(r, 0, NV_C_HOME21_C_080B12, 1.0f);
  if (arte.u < 1.0f && arte.antes[0]) arteCamada(arte.antes, 1.0f, arte.soAntes ? 1.0f : arte.b);
  arteCamada(arte.url, arte.u, arte.so ? 1.0f : arte.b);
  // Escurecimentos: 0 destaque, 1 climas, 2 com grade, 3 ficha. A passagem
  // mistura os valores em vez de empilhar tela sobre tela.
  static const float hp[4][4] = { { 0, .29f, .74f, 1 }, { 0, .37f, .78f, 1 }, { 0, .425f, .85f, 1 }, { 0, .225f, .45f, 1 } };
  static const unsigned hc[4][4] = { { NV_C_HOME21_C_080B12F7, NV_C_HOME21_C_080B12CB, NV_C_HOME21_C_080B1200, NV_C_HOME21_C_080B1200 }, { NV_C_HOME21_C_080B12F7, NV_C_HOME21_C_080B12A6, NV_C_HOME21_C_080B1200, NV_C_HOME21_C_080B1200 },
                                     { NV_C_HOME21_C_080B12A8, NV_C_HOME21_C_080B1274, NV_C_HOME21_C_080B1240, NV_C_HOME21_C_080B1240 }, { NV_C_HOME21_C_080B12F2, NV_C_HOME21_C_080B12E6, NV_C_HOME21_C_080B12D9, NV_C_HOME21_C_080B1240 } };
  static const float vp[4][4] = { { 0, .36f, .83f, 1 }, { 0, .23f, .57f, .91f }, { 0, .33f, .67f, 1 }, { 0, .4f, .7f, 1 } };
  static const unsigned vc[4][4] = { { NV_C_HOME21_C_080B1266, NV_C_HOME21_C_080B1200, NV_C_HOME21_C_080B12C9, NV_C_HOME21_C_080B12 },
                                     { NV_C_HOME21_C_080B1266, NV_C_HOME21_C_080B1200, NV_C_HOME21_C_080B12E6, NV_C_HOME21_C_080B12 },
                                     { NV_C_HOME21_C_070A1100, NV_C_HOME21_C_070A1155, NV_C_HOME21_C_070A11AA, NV_C_HOME21_C_070A11FF },
                                     { NV_C_HOME21_C_080B1266, NV_C_HOME21_C_080B1200, NV_C_HOME21_C_080B1280, NV_C_HOME21_C_080B12 } };
  float px[4], py[4]; unsigned cx[4], cy[4];
  for (int i = 0; i < 4; i++) {
    px[i] = anim_mistura(hp[veuDe][i], hp[veuPara][i], veuK); cx[i] = corMix(hc[veuDe][i], hc[veuPara][i], veuK);
    py[i] = anim_mistura(vp[veuDe][i], vp[veuPara][i], veuK); cy[i] = corMix(vc[veuDe][i], vc[veuPara][i], veuK);
  }
  gfx_degrade_par(r, 0, 4, px, cx, 4, py, cy);
}

static const char *abaRotulo(int i) {
  static const char *R[XP_ABAS] = { "3 perguntas", "Curto para hoje", "Ainda n\xc3\xa3o vi", "Me surpreenda", "Mix", "Para agora", "Salvos" };
  return i18n(R[i]);
}
static const char *abaFrase(int i) {
  static const char *F[XP_ABAS] = { "Responda e receba sugest\xc3\xb5\x65s", "At\xc3\xa9 100 minutos", "Novidades para descobrir", "Uma sele\xc3\xa7\xc3\xa3o do Sense",
                                    "Com\xc3\xa9\x64ia, anos 90 ou s\xc3\xa9ries", "Escolhas do Sense", "Para ver depois" };
  return i18n(F[i]);
}
static void cabecalho(void) {
  static const char *IC[XP_ABAS] = { "aj_sparkle", "aj_clock", "aj_loader", "aj_dice-3", "aj_shuffle", "aj_tv-minimal-play", "aj_bookmark" };
  GfxRect m = { 87.0f, 45.0f, 36.0f, 36.0f };
  if (!gfx_sense_marca((GfxRect){ m.x - 3.2f, m.y - 3.2f, 42.4f, 42.4f }, 0, 0, 1.0f, 1.0f)) gfx_sense_fluxo(m, 18.0f, 0.0f, 5, 1.0f);
  float x = 139.0f + linha(TXT_PA_MARCA, i18n("Explorar"), 139.0f, 63.0f, NV_C_GLASS_FG, 1.0f) + 34.0f, w[XP_ABAS], total = 12.0f + 4.0f * (XP_ABAS - 1);
  for (int i = 0; i < XP_ABAS; i++) {
    float cheio = 22.0f * 2 + 24.0f + 10.0f + larg(TXT_PA_RAZF, abaRotulo(i));
    w[i] = anim_mistura(56.0f, cheio, barLarg[i]);
    total += w[i];
  }
  GfxRect p = { x, 31.0f, total, 64.0f };
  gfx_sombra_caixa(p, 32.0f, 0, 8.0f, 28.0f, NV_C_HOME21_C_00000066);
  { float pos[3] = { 0.0f, 0.38f, 1.0f };
    unsigned c[3] = { NV_C_HOME21_C_1C2129FA, NV_C_HOME21_C_14171DFB, NV_C_HOME21_C_101217FC };
    gfx_degrade(p, 32.0f, 0, 3, pos, c); }
  gfx_anel(p, 0.5f, 1.0f, 1, 1, 1, 0.14f);
  x += 6.0f;
  for (int i = 0; i < XP_ABAS; i++) {
    GfxRect b = { x, 37.0f, w[i], 52.0f };
    float f = pf(PF_BARRA + i, est.reg == R_BARRA && est.pos == i), on = pf(PF_ABA + i, est.aba == i);
    GfxTransforma tr = responde(b, foco_vivo_toque(&pfDono, PF_BARRA + i, est.reg == R_BARRA && est.pos == i), est.reg == R_BARRA && est.pos == i);   // colada na barra: so afunda
    cor(b, 0.5f, NV_C_HOME21_C_FFFFFF21, on * (1.0f - f));
    cor(b, 0.5f, NV_C_HOME21_C_F4F5F7FF, f);
    float ix = b.x + anim_mistura(16.0f, 22.0f, (w[i] - 56.0f) / 60.0f > 1.0f ? 1.0f : (w[i] - 56.0f) / 60.0f);
    icone(IC[i], ix, 63.0f, 24.0f, corMix(corMix(NV_C_HOME21_C_D2D4DA, NV_C_HOME21_C_FFFFFFFF, on), NV_C_HOME21_C_101216, f), 1.0f);
    if (barRot[i] > 0.01f) {
      gfx_recorte(b.x, b.y, b.w - 6.0f, b.h);
      linha(TXT_PA_RAZF, abaRotulo(i), ix + 34.0f, 63.0f, corMix(NV_C_GLASS_FG, NV_C_HOME21_C_101216, f), barRot[i]);
      gfx_sem_recorte();
    }
    gfx_transforma_por(tr);
    alvo(b, R_BARRA, i);
    x += w[i] + 4.0f;
  }
}

// --- desenho: paginas -------------------------------------------------------------

// A pagina que chega: a coluna primeiro, os itens da grade em cascata atras dela.
// `pgSeg` = segundos desde a troca; a pagina inteira ja vem com o alfa e a altura do
// primeiro, e o item so desconta o que falta para ele.
#define XP_ENTRA_S 0.70f          // a mola de chegar (442 ms) mais oito passos de 34
static float pgSeg = 10.0f;
static float pgItem(int ordem, float *dy) {
  float e0, e;
  *dy = 0.0f;
  if (reduzido() || pgSeg >= XP_ENTRA_S) return 1.0f;
  e0 = anim_chegar(pgSeg); e = anim_chegar_item(pgSeg, ordem);
  *dy = (float)NV_MOTION_ENTER_DY * (e0 - e);
  return e / anim_mistura(0.1f, 1.0f, e0);
}
// Titulo e frase da coluna. Devolve onde a frase acaba.
static float coluna(const char *tit, const char *sub, float w, float dy, float a) {
  float y = XP_TOPO + dy;
  y += bloco(TXT_PA_TIT, tit, NV_C_GLASS_FG, XP_X, y, w, 69.12f, a, 3);
  if (sub && sub[0]) y += 16.0f + bloco(TXT_PA_SIN, sub, NV_C_HOME21_C_E1E5EF, XP_X, y + 16.0f, w, 35.0f, a, 3);
  return y;
}
static void climasDesenhar(float dy, float a, int vivo) {
  int aba = est.reg == R_BARRA && vivo ? est.pos : -1;
  if (!climas.n || !cat_n()) {
    coluna(aba >= 0 ? abaRotulo(aba) : i18n("Carregando cat\xc3\xa1logo\xe2\x80\xa6"), aba >= 0 ? abaFrase(aba) : NULL, 900.0f, dy, a);
    for (int i = 0; i < MAPA_CLIMA_N; i++)
      vaga((GfxRect){ XP_X + (XP_CLIMA_W + 22.0f) * (i % 4), 446.0f + (XP_CLIMA_H + 22.0f) * (i / 4) + dy, XP_CLIMA_W, XP_CLIMA_H }, 20.0f, a);
    return;
  }
  int c = climaFundo < climas.n ? climaFundo : 0;
  { char k[16]; float ta, tdy; int p;
    snprintf(k, sizeof k, "%d", aba >= 0 ? 100 + aba : c);
    p = trocaPos(&colunaViva, k, aba >= 0 ? 100 + aba : c, &ta, &tdy);
    if (p >= 100) coluna(abaRotulo(p - 100), abaFrase(p - 100), 900.0f, dy + tdy, a * ta);
    else if (p >= 0 && p < climas.n) coluna(i18n(mapa_clima_nome(climas.c[p].id)), i18n(mapa_clima_descricao(climas.c[p].id)), 900.0f, dy + tdy, a * ta); }
  const float aPag = a;
  for (int i = 0; i < climas.n; i++) {
    const MapaClima *m = &climas.c[i];
    GfxRect r = { XP_X + (XP_CLIMA_W + 22.0f) * (i % 4), 446.0f + (XP_CLIMA_H + 22.0f) * (i / 4) + dy, XP_CLIMA_W, XP_CLIMA_H };
    int on = vivo && est.reg == R_GRADE && est.pos == i;
    float f = vivo ? pf(PF_CLIMA + i, on) : 0, raio = 20.0f / r.h, ey;
    const char *url = climaArte(i); char leg[96];
    if (vivo) alvo(r, R_GRADE, i);
    a = aPag * pgItem(i % 4 + i / 4, &ey); r.y += ey;
    if (vivo) r.y -= 3.0f * pfForma(PF_CLIMA + i, on);
    // O cartao largo cresce so ate a metade do vao: os vizinhos nunca se tocam.
    GfxTransforma tr = responde(r, vivo ? foco_vivo_escala(&pfDono, PF_CLIMA + i, on, fminf(NV_FOCUS_SCALE, 1.0f + 22.0f / r.w)) : 1.0f, on);
    if (f > 0.005f) {
      GfxRect n = { r.x - 4, r.y - 4, r.w + 8, r.h + 8 };
      gfx_sombra_caixa(r, 20.0f, 0, 10.0f, 36.0f, corMix(0u, NV_C_HOME21_C_00000077, f * a));
      if (ajustes_vidro_contorno()) cor(n, 24.0f / n.h, NV_C_HOME21_C_FFFFFFFF, a * f);
    }
    cor(r, raio, NV_C_HOME21_C_080B12, a);
    { GLuint t = url[0] ? tex_obter_larg(url, 480.0f) : 0; float u = url[0] ? chegada(url, t != 0) : 0;
      if (t) gfx_arte_cover(r, t, tex_aspecto(url), 20.0f, 0, a * u);
      else cor(r, raio, NV_C_GLASS_CHIP, a); }
    { float pos[3] = { 0, 0.15f, 1 }; unsigned g[3] = { corA(NV_C_HOME21_C_070A1130, a), corA(NV_C_HOME21_C_070A1130, a), corA(NV_C_HOME21_C_070A11F2, a) };
      gfx_degrade(r, 20.0f, 0, 3, pos, g); }
    if (f > 0.005f) gfx_cor(r, raio, 1, 1, 1, 0.07f * f * a);   // sem o contorno, o cartao clareia (como em explorar.c)
    if (f < 0.995f) gfx_anel(r, raio, 1.0f, 1, 1, 1, 0.11f * a * (1.0f - f));
    linhaCorta(TXT_PA_GEN, i18n(mapa_clima_nome(m->id)), r.x + 23.0f, r.y + 101.0f, r.w - 46.0f, NV_C_HOME21_C_F8FAFF, a);
    if (!m->total) snprintf(leg, sizeof leg, "%s", i18n("Sem t\xc3\xadtulos no cat\xc3\xa1logo"));
    else { char t1[48], t2[48];
      snprintf(t1, sizeof t1, i18n(m->total == 1 ? "%d t\xc3\xadtulo" : "%d t\xc3\xadtulos"), m->total);
      snprintf(t2, sizeof t2, i18n("%d para descobrir"), m->total - m->vistos);
      snprintf(leg, sizeof leg, "%s \xc2\xb7 %s", t1, t2); }
    linhaCorta(TXT_PA_LIM, leg, r.x + 23.0f, r.y + 134.0f, r.w - 46.0f, NV_C_HOME21_C_E1E4ED, a);
    gfx_transforma_por(tr);
  }
}
static void gradeDesenhar(const XpEstado *s, float dy, float a, int vivo, int some) {
  float topo = nSec ? 140.0f : XP_TOPO;
  for (int k = 0; k < nSec; k++) {
    float y = itY[sec[k].ini] - 50.0f - s->rolY, v = anim_clamp((y - (topo - 60.0f)) / 50.0f, 0, 1);
    if (y < 1080.0f && v > 0) linhaCorta(TXT_PA_H2, sec[k].tit, XP_GX, y + 16.0f + dy, 1170.0f, NV_C_GLASS_FG, a * v);
  }
  for (int i = 0; i < nGrade; i++) {
    GfxRect r = itemRect(i); r.y += dy;
    // Quem sobe por baixo da barra some antes de chegar nela.
    float v = anim_clamp((r.y - dy - (topo - 180.0f)) / 160.0f, 0, 1);
    if (r.y > 1080.0f || v <= 0) continue;
    float ey, ea = pgItem(itCol[i] + (r.y - dy > topo ? (int)((r.y - dy - topo) / 352.0f) : 0), &ey);
    GfxRect c = r; c.y += ey;
    capa(&grade[i], c, vivo ? PF_CAPA + i : -1, vivo ? est.reg == R_GRADE && est.pos == i : s->reg == R_GRADE && s->pos == i && some != i, a * v * ea, some == i);
    if (vivo) alvo((GfxRect){ r.x, r.y, r.w, r.h + 60.0f }, R_GRADE, i);
  }
}
// O que liga as duas obras: direcao, genero, ano, decada; sem esses dados, o nome do grupo.
static void motivo(XpEstado *s, float y, float a) {
  static unsigned rev; static char de[64];
  int tem = s->reg == R_GRADE && s->pos < nGrade;
  float ta, tdy;
  int pos = trocaPos(&motivoVivo, tem ? chaveObra(&grade[s->pos].o) : "", tem ? s->pos : -1, &ta, &tdy);
  if (pos < 0 || pos >= nGrade || (pos != s->pos && strcmp(chaveObra(&grade[pos].o), motivoVivo.kAntes))) return;
  a *= ta; y += tdy;
  XpItem *it = &grade[pos];
  const char *rot = i18n("Em comum"); char val[160] = "", g1[64], g2[64], ano[16];
  if (strcmp(de, chaveObra(&s->obra))) { rev = 0; snprintf(de, sizeof de, "%s", chaveObra(&s->obra)); }
  const CatItem *x = catDe(&s->obra, &rev, NULL), *z = catItem(it, NULL);
  int a1 = s->obra.ano ? s->obra.ano : x ? mapa_ano_meta(x->meta) : 0, a2 = it->o.ano ? it->o.ano : z ? mapa_ano_meta(z->meta) : 0;
  generoDe(x ? x->genero : viz.generos, g1, sizeof g1); generoDe(z ? z->genero : "", g2, sizeof g2);
  for (int k = 0; k < nSec; k++) if (pos >= sec[k].ini && pos < sec[k].ini + sec[k].n) snprintf(val, sizeof val, "%s", sec[k].tit);
  if (x && z && x->direcao[0] && !strcmp(x->direcao, z->direcao)) { rot = i18n("Mesma dire\xc3\xa7\xc3\xa3o"); snprintf(val, sizeof val, "%s", x->direcao); }
  else if (g1[0] && !strcmp(g1, g2)) { rot = i18n("Mesmo g\xc3\xaanero"); snprintf(val, sizeof val, "%s", i18n(g1)); }
  else if (a1 && a1 == a2) { rot = i18n("Mesmo ano"); snprintf(val, sizeof val, "%d", a1); }
  else if (a1 && a1 / 10 == a2 / 10) { rot = i18n("Mesma d\xc3\xa9\x63\x61\x64\x61"); snprintf(val, sizeof val, i18n("Anos %d"), a1 / 10 * 10); }
  icone("aj_link", XP_X, y + 13.0f, 24.0f, NV_C_HOME21_C_BDD0FF, a);
  linhaCorta(TXT_PA_KICK, rot, XP_X + 36.0f, y + 13.0f, 464.0f, NV_C_HOME21_C_DCE4F6, a);
  linhaCorta(TXT_PA_FIO, val, XP_X, y + 55.0f, 500.0f, NV_C_GLASS_FG, a);
  y += 101.0f;
  float w1 = linhaCorta(TXT_PA_CAP, s->obra.titulo, XP_X, y + 14.0f, 205.0f, NV_C_GLASS_FG, a);
  TxtLinha l2 = txt_linha_corta(TXT_PA_CAP, it->o.titulo, 255, 255, 255, 255, 205.0f);
  float x2 = XP_X + 500.0f - (float)l2.w;
  linhaCorta(TXT_PA_CAP, it->o.titulo, x2, y + 14.0f, 205.0f, NV_C_GLASS_FG, a);
  if (a1) { snprintf(ano, sizeof ano, "%d", a1); linha(TXT_PA_DICA, ano, XP_X, y + 42.0f, NV_C_HOME21_C_CED4DE, a); }
  if (a2) { snprintf(ano, sizeof ano, "%d", a2); linha(TXT_PA_DICA, ano, x2, y + 42.0f, NV_C_HOME21_C_CED4DE, a); }
  { float pos[2] = { 0, 1 }; unsigned c[2] = { corA(NV_C_HOME21_C_BDD0FF33, a), corA(NV_C_HOME21_C_BDD0FFFF, a) };
    GfxRect f = { XP_X + w1 + 18.0f, y + 27.0f, x2 - 18.0f - (XP_X + w1 + 18.0f), 2.0f };
    if (f.w > 4.0f) gfx_degrade(f, 1.0f, 1, 2, pos, c); }
}
static int metaDe(const MapaObra *o, const CatItem *c, int min, int ep, int t, int e, char p[][64]) {
  int n = 0, serie = ehSerie(o->tipo), ano = o->ano ? o->ano : c ? mapa_ano_meta(c->meta) : 0;
  char g[64];
  generoDe(c ? c->genero : "", g, sizeof g);
  if (!g[0] && mesmaObra(&viz.foco, o)) generoDe(viz.generos, g, sizeof g);
  if (ep) snprintf(p[n++], 64, "T%d E%d", t, e);
  else if (serie && min > 0) snprintf(p[n++], 64, "%s", i18n("Epis\xc3\xb3\x64io"));
  else if (g[0]) snprintf(p[n++], 64, "%s", i18n(g));
  else if (serie) snprintf(p[n++], 64, "%s", i18n("S\xc3\xa9rie"));
  if (min > 0) snprintf(p[n++], 64, i18n("%d min"), min);
  if (ano) snprintf(p[n++], 64, "%d", ano);
  return n;
}
static void trilhaDesenhar(XpEstado *s, float dy, float a, int vivo, int some) {
  static unsigned rev; static char de[64];
  if (strcmp(de, chaveObra(&s->obra))) { rev = 0; snprintf(de, sizeof de, "%s", chaveObra(&s->obra)); }
  const CatItem *c = catDe(&s->obra, &rev, NULL);
  char p[4][64], cap[200] = ""; const char *ic = "aj_link";
  const MapaObra *ant = NULL;
  for (int i = 0, m = vivo ? nPil : nPil - 1; i < m; i++) if (pil[i].pag == P_TRILHA) ant = &pil[i].obra;
  if (trilhaLocal && nGrade) { ic = "aj_wifi-off"; snprintf(cap, sizeof cap, "%s", i18n("Sem internet \xc2\xb7 s\xc3\xb3 t\xc3\xadtulos desta TV")); }
  else if (ant) snprintf(cap, sizeof cap, i18n("A partir de %s"), ant->titulo);
  if (cap[0]) {
    icone(ic, XP_X, 164.0f + dy, 24.0f, NV_C_HOME21_C_BDD0FF, a);
    linhaCorta(TXT_PA_KICK, cap, XP_X + 36.0f, 164.0f + dy, 500.0f, NV_C_HOME21_C_DCE4F6, a);
  }
  float y = XP_TOPO + dy;
  y += assinatura(&s->obra, c, XP_X, y, 520.0f, 124.0f, 520.0f, a, 3) + 16.0f;
  int n = metaDe(&s->obra, c, c ? minutosDe(c) : 0, 0, 0, 0, p);
  if (n) { pontos(TXT_PA_SIN, p, n, XP_X, y + 17.5f, NV_C_HOME21_C_E1E5EF, a); y += 35.0f; }
  if (!nGrade && trilhaBuscando) {
    for (int i = 0; i < 6; i++) vaga((GfxRect){ XP_GX + XP_PASSO * i, XP_TOPO + dy, XP_CW, XP_CH }, 16.0f, a);
    return;
  }
  if (!nGrade) y += 16.0f + bloco(TXT_PA_SIN, trilhaFalhou ? i18n("As conex\xc3\xb5\x65s n\xc3\xa3o carregaram. Tente de novo em instantes.")
                                                        : i18n("N\xc3\xa3o h\xc3\xa1 outros t\xc3\xadtulos nesta trilha."),
                                  NV_C_HOME21_C_E1E5EF, XP_X, y + 16.0f, 520.0f, 35.0f, a, 3);
  acoesDesenhar(s, XP_X, y + 34.0f, 24.0f, a, vivo);
  if (vivo) motivo(s, y + 34.0f + 58.0f + 54.0f, a);
  gradeDesenhar(s, dy, a, vivo, some);
}
static void agoraDesenhar(XpEstado *s, float dy, float a, int vivo, int some) {
  if (!nGrade) { coluna(abaRotulo(AB_AGORA), cat_n() ? i18n("Nada novo no cat\xc3\xa1logo por enquanto.") : i18n("Carregando cat\xc3\xa1logo\xe2\x80\xa6"), 900.0f, dy, a); return; }
  int cur = s->cur < nGrade ? s->cur : 0, qual;
  float s1, sy;
  qual = trocaPos(&sobreVivo, chaveObra(&grade[cur].o), cur, &s1, &sy);
  if (qual < 0 || qual >= nGrade || (qual != cur && strcmp(chaveObra(&grade[qual].o), sobreVivo.kAntes))) { qual = cur; s1 = 0.0f; }
  XpItem *it = &grade[qual];
  const CatItem *c = catItem(it, NULL);
  char p[4][64]; float y = XP_TOPO + dy + sy;
  y += assinatura(&it->o, c, XP_X, y, 520.0f, 112.0f, 760.0f, a * s1, 1) + 16.0f;
  if (!(c && c->logo[0])) y = XP_TOPO + dy + sy + 85.0f;
  int n = metaDe(&it->o, c, it->min, 0, 0, 0, p);
  pontos(TXT_PA_SIN, p, n, XP_X, y + 17.5f, NV_C_HOME21_C_E1E5EF, a * s1);
  bloco(TXT_PA_SIN, c && c->sinopse[0] ? c->sinopse : it->o.sinopse, NV_C_HOME21_C_E1E5EF, XP_X, y + 51.0f, 760.0f, 35.0f, a * s1, 2);
  acoesDesenhar(s, XP_X, 469.0f + dy, 24.0f, a, vivo);
  linha(TXT_PA_H2, i18n("Escolhas do Sense"), XP_X, 602.0f + dy, NV_C_GLASS_FG, a);
  for (int i = 0; i < nGrade; i++) {
    GfxRect r = itemRect(i); r.y += dy;
    if (r.x > 1920.0f || r.x + r.w < 0) continue;
    float ey, ea = pgItem((int)(fmaxf(0.0f, r.x - XP_X) / XP_PASSO), &ey);
    GfxRect q = r; q.y += ey;
    capa(&grade[i], q, vivo ? PF_CAPA + i : -1, vivo ? est.reg == R_GRADE && est.pos == i : s->reg == R_GRADE && s->pos == i && some != i, a * ea, some == i);
    if (vivo) alvo((GfxRect){ r.x, r.y, r.w, r.h + 60.0f }, R_GRADE, i);
  }
}
static void paginaDesenhar(XpEstado *s, float dy, float a, int vivo, int some) {
  char t[200]; const char *tit, *sub; float y;
  if (a <= 0.004f) return;
  switch (s->pag) {
    case P_CLIMAS: climasDesenhar(dy, a, vivo); return;
    case P_TRILHA: trilhaDesenhar(s, dy, a, vivo, some); return;
    case P_AGORA:  agoraDesenhar(s, dy, a, vivo, some); return;
    case P_CLIMA:
      tit = i18n(mapa_clima_nome(s->clima));
      sub = nGrade ? i18n(mapa_clima_descricao(s->clima)) : i18n("Ainda n\xc3\xa3o h\xc3\xa1 t\xc3\xadtulos neste clima."); break;
    case P_SALVOS: tit = abaRotulo(AB_SALVOS); sub = nGrade ? abaFrase(AB_SALVOS) : i18n("Os t\xc3\xadtulos que voc\xc3\xaa salvar aparecem aqui."); break;
    case P_MIX: case P_RESPOSTA:
      tit = s->pag == P_RESPOSTA ? resposta.tit : i18n(mixTipo == SENSE_MIX_COMEDIA ? "Mix de com\xc3\xa9\x64ia" : mixTipo == SENSE_MIX_ANOS_90 ? "Mix anos 90" : "Mix de s\xc3\xa9ries");
      if (nGrade) snprintf(t, sizeof t, i18n(nGrade == 1 ? "%d t\xc3\xadtulo" : "%d t\xc3\xadtulos"), nGrade);
      else snprintf(t, sizeof t, "%s", i18n("Sem t\xc3\xadtulos no cat\xc3\xa1logo"));
      sub = t; break;
    default:
      tit = abaRotulo(s->aba >= 0 ? s->aba : AB_CURTO);
      sub = nGrade ? (s->limite ? i18n("At\xc3\xa9 30 min") : abaFrase(s->aba >= 0 ? s->aba : AB_CURTO))
                   : s->limite ? i18n("Nenhum t\xc3\xadtulo de at\xc3\xa9 30 minutos.") : i18n("Nada novo no cat\xc3\xa1logo por enquanto."); break;
  }
  y = coluna(tit, sub, 520.0f, dy, a);
  if (s->pag == P_MIX) {
    static const char *TP[SENSE_MIX_N] = { "Com\xc3\xa9\x64ia", "Anos 90", "S\xc3\xa9ries" };
    float x = XP_X;
    for (int i = 0; i < SENSE_MIX_N; i++) {
      float f = vivo ? pf(PF_TIPO + i, est.reg == R_TIPO && est.pos == i) : 0;
      GfxRect r = botao(x, y + 22.0f, 48.0f, NULL, i18n(TP[i]), 20.0f, pf(PF_TIPO + 4 + i, mixTipo == i), f, a);
      if (vivo) alvo(r, R_TIPO, i);
      x += r.w + 12.0f;
    }
    acoesDesenhar(s, XP_X, y + 92.0f, 24.0f, a, vivo);
  } else acoesDesenhar(s, XP_X, y + 34.0f, 24.0f, a, vivo);
  gradeDesenhar(s, dy, a, vivo, some);
}

// Os dados entram ao lado da capa, de cima para baixo, na cascata do app, a partir de 110 ms (a capa sai primeiro).
static float subir(int i, float *dy) {
  float t = (float)(relMs() - fichaT0);
  *dy = 0;
  if (est.pag != P_FICHA) return 1.0f;
  if (reduzido()) return 1.0f;
  t = anim_chegar_item((t - 110.0f) / 1000.0f, i);
  *dy = (float)NV_MOTION_ENTER_DY * (1.0f - t);
  return t;
}
static XpEstado fichaVista;         // a ficha que apaga enquanto a capa volta
static void fichaDesenhar(float a) {
  XpEstado *s = &fichaVista;
  static unsigned rev; static char de[64];
  if (strcmp(de, chaveObra(&s->obra))) { rev = 0; snprintf(de, sizeof de, "%s", chaveObra(&s->obra)); }
  const CatItem *c = catDe(&s->obra, &rev, NULL);
  const char *sin = c && c->sinopse[0] ? c->sinopse : s->obra.sinopse, *dir = c ? c->direcao : "";
  char p[5][64]; float x = 566.0f, y = 187.0f, dy, al, min = (float)(s->obraMin > 0 ? s->obraMin : c ? minutosDe(c) : 0);
  int vivo = est.pag == P_FICHA, n, i = 0;
  if (a <= 0.004f) return;
  al = subir(i++, &dy) * a;
  y += assinatura(&s->obra, c, x, y + dy, 620.0f, 136.0f, 900.0f, al, 2) + 22.0f;
  n = metaDe(&s->obra, c, (int)min, s->obraEp, s->obraT, s->obraE, p);
  if (min > 0) {
    char h[16]; hora_tela_t(h, sizeof h, time(NULL) + (time_t)min * 60);
    snprintf(p[n++], 64, i18n("Termina \xc3\xa0s %s"), h);
  }
  al = subir(i++, &dy) * a;
  if (n) { pontos(TXT_PA_TRILHA, p, n, x, y + 16.0f + dy, NV_C_HOME21_C_E1E5EF, al); y += 32.0f; }
  if (sin && sin[0]) { al = subir(i++, &dy) * a; y += 20.0f + bloco(TXT_PA_FSIN, sin, NV_C_GLASS_FG, x, y + 20.0f + dy, 860.0f, 40.0f, al, 3); }
  if (dir && dir[0]) {
    char f[200], *q; al = subir(i++, &dy) * a;
    snprintf(f, sizeof f, i18n("Dire\xc3\xa7\xc3\xa3o de %s"), "\x01"); q = strchr(f, 1);
    float dx = x, cy = y + 34.0f + dy;
    if (q) {                        // o espaco do fim nao tem tinta: mede-se com uma letra atras
      char m[208];
      snprintf(m, sizeof m, "%.*sx", (int)(q - f), f);
      *q = 0;
      if (f[0]) { linha(TXT_PA_TRILHA, f, dx, cy, NV_C_HOME21_C_CED4DE, al); dx += larg(TXT_PA_TRILHA, m) - larg(TXT_PA_TRILHA, "x"); }
      dx += linhaCorta(TXT_PA_ESC, dir, dx, cy, 620.0f, NV_C_HOME21_C_FFFFFFFF, al);
      if (q[1]) linha(TXT_PA_TRILHA, q + 1, dx, cy, NV_C_HOME21_C_CED4DE, al);
    }
    y += 50.0f;
  }
  al = subir(i++, &dy) * a;
  acoesDesenhar(s, x, y + 32.0f + dy, 26.0f, al, vivo);
  if (lig.n) {
    char t[320], n1[128], n2[128];
    al = subir(i++, &dy) * a;
    for (int k = 0; k < lig.n; k++) imagem(capaUrl(&lig.it[k]), (GfxRect){ x + 82.0f * k, 703.0f + dy, 72.0f, 108.0f }, 9.0f, al, 220.0f);
    float tx = x + 82.0f * lig.n + 16.0f;
    linhaCorta(TXT_PA_ESC, lig.tit, tx, 741.0f + dy, 700.0f, NV_C_HOME21_C_FFFFFFFF, al);
    snprintf(n1, sizeof n1, "%s", lig.it[0].o.titulo); snprintf(n2, sizeof n2, "%s", lig.n > 1 ? lig.it[1].o.titulo : "");
    if (lig.total > 2) snprintf(t, sizeof t, i18n("%s, %s e mais %d"), n1, n2, lig.total - 2);
    else snprintf(t, sizeof t, "%s%s%s", n1, n2[0] ? ", " : "", n2);
    linhaCorta(TXT_PA_KICK2, t, tx, 773.0f + dy, 760.0f, NV_C_HOME21_C_CED4DE, al);
  }
}
// A capa que viaja (MOV_VOO). Um comando novo parte de onde ela estiver.
static GfxRect vooRect(float *anel, float *raio) {
  GfxRect p = XP_FICHA; float e = voo.p;
  if (!voo.abre) { XpEstado *b = base(); int k = b && b->pag == P_AGORA ? b->cur : b ? b->pos : 0; if (k < nGrade) { p = itemRect(k); if (b->reg == R_GRADE) p = capaFoco(p, 1.0f); } }
  if (anel) *anel = voo.abre ? voo.anel0 * (1.0f - e) : anim_mistura(voo.anel0, base() && base()->reg == R_GRADE ? 1.0f : 0.0f, e);
  if (raio) *raio = voo.abre ? anim_mistura(16.0f, 22.0f, e) : anim_mistura(22.0f, 16.0f, e);
  return (GfxRect){ anim_mistura(voo.de.x, p.x, e), anim_mistura(voo.de.y, p.y, e), anim_mistura(voo.de.w, p.w, e), anim_mistura(voo.de.h, p.h, e) };
}

void paraagora_desenhar(Uint32 agora) {
  (void)agora;
  if (!ativo) return;
  if (voo.vivo && (reduzido() || (voo.p == 1.0f && voo.v == 0.0f))) voo.vivo = 0;
  if (est.pag == P_FICHA) fichaVista = est;
  fundo();
  float pg = 1.0f, dy = 0.0f;
  pgSeg = 10.0f;
  if (paginaT0) {                   // o conteudo sobe e dissolve; barra e ilha paradas
    float t = (float)(relMs() - paginaT0) / 1000.0f;
    float e = reduzido() ? anim_clamp(t / 0.12f, 0, 1) : anim_chegar(t);
    pg = anim_mistura(0.1f, 1.0f, e); dy = reduzido() ? 0 : (float)NV_MOTION_ENTER_DY * (1.0f - e);
    pgSeg = t;
    if (t >= (reduzido() ? 0.12f : XP_ENTRA_S)) paginaT0 = 0;
  }
  XpEstado *b = base();
  int some = voo.vivo && b ? (b->pag == P_AGORA ? b->cur : b->reg == R_GRADE ? b->pos : -1) : -1;
  if (b && baseA > 0) paginaDesenhar(b, dy, baseA * pg, est.pag != P_FICHA, some);
  cabecalho();
  if (fichaA > 0 && fichaVista.obra.titulo[0]) {
    XpItem it; memset(&it, 0, sizeof it);
    static unsigned rev; static char de[64];
    if (strcmp(de, chaveObra(&fichaVista.obra))) { rev = 0; snprintf(de, sizeof de, "%s", chaveObra(&fichaVista.obra)); }
    it.o = fichaVista.obra; it.rev = rev;
    fichaDesenhar(fichaA);
    if (est.pag == P_FICHA || voo.vivo) { capaUrl(&it); fichaVista.obra.catIndice = it.o.catIndice; rev = it.rev; }
    if (!voo.vivo) {
      GfxRect c = XP_FICHA;
      gfx_sombra_caixa(c, 22.0f, 0, 30.0f, 70.0f, corMix(0u, NV_C_HOME21_C_00000099, fichaA));
      imagem(capaUrl(&it), c, 22.0f, fichaA, 440.0f);
    }
  }
  if (voo.vivo) {
    float anel, raio; GfxRect r = vooRect(&anel, &raio);
    XpItem it; memset(&it, 0, sizeof it);
    it.o = fichaVista.obra;
    gfx_sombra_caixa(r, raio, 0, 30.0f, 70.0f, corMix(0u, NV_C_HOME21_C_00000099, anim_clamp((r.w - 175.0f) / 241.0f, 0, 1)));
    anelCapa(r, raio, anel, 1.0f);
    imagem(capaUrl(&it), r, raio, 1.0f, voo.abre ? 220.0f : 440.0f);
  }
}

#ifdef NV_SHOT_HOOKS
void paraagora_shot_onde(int *pag, int *reg, int *pos, int *n) { *pag = est.pag; *reg = est.reg; *pos = est.pos; *n = nGrade; }
// Estados da trilha que dependem da rede: 1 buscando, 2 nao carregou, 3 sem internet.
void paraagora_shot_trilha(int q) {
  trilhaBuscando = q == 1; trilhaFalhou = q == 2; trilhaLocal = q == 3;
  if (q == 3) { if (nSec > 1) { nSec = 1; nGrade = sec[0].ini + sec[0].n; } } else nGrade = nSec = 0;
  dispor(); est.reg = R_NADA; focar();
}
void paraagora_shot(int pag, int aba, const char *imdb, int reg, int pos) {
  int i = imdb ? cat_indice_por_imdb(imdb) : -1; MapaObra o;
  memset(&o, 0, sizeof o);
  if (i >= 0) mapa_obra_do_catalogo(i, &o);
  aoInicio(aba >= 0 ? aba : -1);
  if (pag == P_CLIMA) { empilhar(); lugar(pag, -1); est.clima = aba; }
  else if (pag != P_CLIMAS) { if (pag != P_FICHA && pag != P_TRILHA) empilhar(); lugar(pag, aba); est.obra = o; est.semente = 7; }
  montar(); focar();
  if (pag == P_FICHA) { vizPedir(&est); ligadas(); fichaA = 1; baseA = 0; fichaT0 = 0; } else { fichaA = 0; baseA = 1; }
  if (reg) focarEm(&est, reg, pos);
  rolarJa(); paginaT0 = 0; voo.vivo = 0;
}
#endif
