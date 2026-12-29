// Capturas da Dock contra as pranchas D1 a D8 do Fluxo 04 (22/12/2026).
//
//   $1 = pasta de saida, $2 = pasta com as artes (posters, heros e avatares das
//   pranchas), $3... = ids a capturar (nenhum = todos).
//
// O painel entra por inclusao para o cenario ser exato: os mesmos titulos,
// numeros e pessoas da prancha, em pt. As fontes de dado (catalogo, salvos,
// social, agenda, juntos, rede) sao trocadas por nome antes do include; os
// modulos de verdade continuam ligados para todo o resto. A IBM compila com os
// objetos do app menos salvospainel.o e avisos.o (ver fluxo04_dock_shot.sh).
#define cat_item d_cat_item
#define cat_n d_cat_n
#define cat_revisao d_cat_revisao
#define cat_revisao_itens d_cat_revisao_itens
#define cat_n_fileiras d_cat_n_fileiras
#define cat_fileira d_cat_fileira
#define cat_indice_por_imdb d_cat_indice_por_imdb
#define salvos_uniao d_salvos_uniao
#define salvos_n d_salvos_n
#define recomenda_item d_rec_item
#define recomenda_n d_rec_n
#define recomenda_n_novas d_rec_n_novas
#define recomenda_n_pedidos d_rec_n_pedidos
#define recomenda_pedido d_rec_pedido
#define recomenda_sugestao d_rec_sugestao
#define recomenda_contatos d_rec_contatos
#define recomenda_meu_nome d_rec_meu_nome
#define recomenda_meu_codigo d_rec_meu_codigo
#define recomenda_perfil d_rec_perfil
#define recomenda_ativo d_rec_ativo
#define recomenda_aparecer d_rec_aparecer
#define recomenda_alcance d_rec_alcance
#define recomenda_identidade_situacao d_id_sit
#define recomenda_identidade_op d_id_op
#define recomenda_identidade_estado d_id_est
#define recomenda_identidade_op_de d_id_op_de
#define recomenda_identidade_trakt d_id_trakt
#define rec_sugestao_origem d_rec_sug_origem
#define socialvis_evento d_sv_evento
#define socialvis_n_eventos d_sv_n_eventos
#define socialvis_n_amigos d_sv_n_amigos
#define socialvis_amigo d_sv_amigo
#define socialvis_amigo_indice d_sv_amigo_indice
#define socialvis_status d_sv_status
#define socialvis_quando d_sv_quando
#define socialvis_dia d_sv_dia
#define socialvis_n_ao_vivo d_sv_n_ao_vivo
#define socialvis_revisao d_sv_revisao
#define socialvis_verbo d_sv_verbo
#define agenda_montar d_ag_montar
#define agenda_n d_ag_n
#define agenda_lista d_ag_lista
#define agenda_atualizando d_ag_atualizando
#define agenda_versao d_ag_versao
#define agenda_registro d_ag_registro
#define agenda_lembrete d_ag_lembrete
#define farolacao_addon_isolados_n d_isolados
#define juntos_motor d_jt_motor
#define juntos_banner d_jt_banner
#define juntos_titulo d_jt_titulo
#define juntos_disponivel d_jt_disponivel
#define rede_saude_offline d_rede_offline
#define simklauth_token d_simkl_token
#define simkl_aviso_sem_vinculo d_simkl_aviso
#define simkl_biblioteca_carregando d_simkl_bib
#define simkl_plantowatch_pronto d_simkl_ptw
#define perfis_item_ativo d_perfil
#define teclado_modo_existe d_tec_modo
#define sensesaude_listar d_saude_listar
#define farolacao_rede_hdr_desligado_ativo d_hdr_desligado
#define farolconsent_estado d_consent_estado
#define farolconsent_llm_ativo d_llm_ativo
#define senseacao_escolha5_contagem d_escolha5
#define senseacao_janela_segundos d_janela
#define farolsinal_modelo d_modelo
#define farolsinal_recomendar d_recomendar
#define roteiro_perfil_frio d_frio
#include <time.h>
// 22:26 fixos: as horas da prancha (Fim as 22:50, isolado ate 21:34).
static time_t d_time(time_t *p);
#define time d_time
#include "../src/salvospainel.c"
#undef time
#include "fluxo00_shot_common.h"

void avisos_shot_semear(int cena);

static char ARTE[600];
static const char *saida;
static Fluxo00Shot Q;
static Uint32 REL = 10000;
static struct {
  int offline, recs, peds, sugs, ctts, evs, ag, agCarrega, banner, alc, apar, simkl, conts, avisos, saude, local, cal, jan, semId, svCarrega, agCena;
} C;

static time_t HORA;
static time_t d_time(time_t *p) { time_t t = HORA ? HORA : time(NULL); if (p) *p = t; return t; }

static const char *arte(const char *n) {
  static char b[24][700];
  static int k;
  k = (k + 1) % 24;
  snprintf(b[k], sizeof b[k], "%s/%s", ARTE, n);
  return b[k];
}

// --- catalogo ---
typedef struct { const char *id, *tit, *base, *tipo, *meta; int prog, t, e, rest, nota; } DTit;
static const DTit TIT[] = {
  { "tt2543164", "A Chegada",      "arrival",       "movie",  "2016", 62, 0, 0, 44, 79 },
  { "tt11280740", "Ruptura",       "severance",     "series", "2022", 38, 2, 4, 31, 87 },
  { "tt13238346", "Vidas Passadas", "past-lives",   "movie",  "2023", 0, 0, 0, 0, 78 },
  { "tt14452776", "O Urso",        "the-bear",      "series", "2022", 0, 0, 0, 0, 86 },
  { "tt15239678", "Duna: Parte 2", "dune-part-two", "movie",  "2024", 0, 0, 0, 0, 85 },
  { "tt10954984", "Não! Não Olhe!", "nope",         "movie",  "2022", 0, 0, 0, 0, 68 },
  { "tt9253284",  "Andor",         "andor",         "series", "2022", 0, 0, 0, 0, 86 },
  { "tt15398776", "Oppenheimer",   "oppenheimer",   "movie",  "2023 \xc2\xb7 180 min", 0, 0, 0, 0, 83 },
  { "tt15474916", "Sorria",        "smile",         "movie",  "2022", 0, 0, 0, 0, 65 },
};
#define N_TIT ((int)(sizeof TIT / sizeof *TIT))
#define N_CAT 20
static CatItem CAT[N_CAT];
static int nCat = N_TIT;
static unsigned REVCAT = 1;
static const char *posterDe(const char *base) { char a[80]; snprintf(a, sizeof a, "%s-poster.jpg", base); return arte(a); }
static const char *heroDe(const char *base) { char a[80]; snprintf(a, sizeof a, "%s-hero.jpg", base); return arte(a); }
static void semearCat(void) {
  for (int i = 0; i < N_TIT; i++) {
    CatItem *c = &CAT[i];
    memset(c, 0, sizeof *c);
    snprintf(c->imdb, sizeof c->imdb, "%s", TIT[i].id);
    snprintf(c->titulo, sizeof c->titulo, "%s", TIT[i].tit);
    snprintf(c->tipo, sizeof c->tipo, "%s", TIT[i].tipo);
    snprintf(c->meta, sizeof c->meta, "%s", TIT[i].meta);
    snprintf(c->poster, sizeof c->poster, "%s", posterDe(TIT[i].base));
    snprintf(c->backdrop, sizeof c->backdrop, "%s", heroDe(TIT[i].base));
    c->progresso = TIT[i].prog; c->temporada = TIT[i].t; c->episodio = TIT[i].e;
    c->restanteMin = TIT[i].rest; c->nota = TIT[i].nota;
  }
  for (int i = N_TIT; i < N_CAT; i++) {
    CAT[i] = CAT[2 + i % 4];
    snprintf(CAT[i].imdb, sizeof CAT[i].imdb, "tt99%05d", i);
  }
  REVCAT++;
}
const CatItem *cat_item(int i) { return i >= 0 && i < N_CAT ? &CAT[i] : NULL; }
// Os numeros de D1-01/01B diferem dos de D1-07/09: cada grupo tem os seus.
static void metaD1(void) {
  static const struct { int i, prog, rest; const char *meta; } M[5] = {
    { 0, 0, 0, "2016 \xc2\xb7 116 min" }, { 1, 21, 22, "" }, { 3, 0, 0, "3 temporadas" },
    { 4, 0, 0, "2024 \xc2\xb7 166 min" }, { 2, 0, 0, "2023 \xc2\xb7 106 min" } };
  for (int k = 0; k < 5; k++) {
    CatItem *c = &CAT[M[k].i];
    c->progresso = M[k].prog; c->restanteMin = M[k].rest;
    snprintf(c->meta, sizeof c->meta, "%s", M[k].meta);
  }
}
static int ORDEM[N_TIT];
int cat_n(void) { return N_CAT; }
unsigned cat_revisao(void) { return REVCAT; }
unsigned cat_revisao_itens(void) { return REVCAT; }
int cat_n_fileiras(void) { return 0; }
const CatFileira *cat_fileira(int r) { (void)r; return NULL; }
int cat_indice_por_imdb(const char *id) {
  for (int i = 0; i < N_CAT; i++) if (id && !strcmp(CAT[i].imdb, id)) return i;
  return -1;
}
int salvos_n(void) { return 0; }
int salvos_uniao(SalvosEntrada *o, int cap) {
  int i;
  for (i = 0; i < nCat && i < cap; i++) o[i] = (SalvosEntrada){ -1, i < N_TIT ? ORDEM[i] : i };
  return i;
}

// --- pessoas ---
static const char *PES[8] = { "Você", "Ana", "Bruno", "Carla", "Diego", "Elisa", "Fábio", "Gabi" };
// ids escolhidos para cair na cor de disco da prancha
static const char *corId(int p) {
  static char b[8][24];
  static const int alvo[8] = { 3, 0, 1, 2, 3, 1, 0, 2 };
  for (int k = 0; k < 400; k++) {
    unsigned c;
    snprintf(b[p], sizeof b[p], "nuvio:p%d-%d", p, k);
    c = dkCorPessoa(b[p]);
    if (c == (alvo[p] == 0 ? 0x985238FFu : alvo[p] == 1 ? 0x315F96FFu : alvo[p] == 2 ? 0x6B6B6EFFu : 0xAD5E34FFu)) break;
  }
  return b[p];
}
static const char *av(int p) { char a[24]; snprintf(a, sizeof a, "%d.png", p); return arte(a); }
int recomenda_ativo(void) { return 1; }
int recomenda_aparecer(void) { return C.apar; }
int recomenda_alcance(void) { return C.alc; }
const char *recomenda_meu_nome(void) { return "iquibr"; }
const char *recomenda_meu_codigo(void) { return "NUV-4821"; }
int recomenda_perfil(RecPerfil *p) { memset(p, 0, sizeof *p); snprintf(p->apelido, sizeof p->apelido, "iquibr"); return 1; }
const ContaPerfil *perfis_item_ativo(void) {
  static ContaPerfil p;
  snprintf(p.avatarUrl, sizeof p.avatarUrl, "%s", av(0));
  snprintf(p.nome, sizeof p.nome, "Mia");
  return &p;
}
int recomenda_n(void) { return C.recs; }
int recomenda_n_novas(void) { return 0; }
int recomenda_item(int i, RecItem *r) {
  static const struct { int p, t, dias; const char *frase; } R[6] = {
    { 1, 2, 2, "Assiste hoje à noite." }, { 2, 3, 5, "Sua vez!" }, { 3, 4, 8, "Confia em mim." },
    { 1, 1, 9, "" }, { 2, 0, 10, "" }, { 3, 5, 12, "" } };
  int t;
  if (i >= C.recs || i >= 6) return 0;
  memset(r, 0, sizeof *r);
  t = R[i].t;
  if (C.banner && i == 3) t = 0;
  r->id = 100 + i; r->criado = time(NULL) - 86400LL * R[i].dias - 60; r->modelo = -1; r->visto = 1;
  snprintf(r->de, sizeof r->de, "%s", corId(R[i].p));
  snprintf(r->deNome, sizeof r->deNome, "%s", PES[R[i].p]);
  snprintf(r->deAvatar, sizeof r->deAvatar, "%s", av(R[i].p));
  snprintf(r->imdb, sizeof r->imdb, "%s", TIT[t].id);
  snprintf(r->tipo, sizeof r->tipo, "%s", TIT[t].tipo);
  snprintf(r->titulo, sizeof r->titulo, "%s", TIT[t].tit);
  snprintf(r->poster, sizeof r->poster, "%s", posterDe(TIT[t].base));
  snprintf(r->texto, sizeof r->texto, "%s", R[i].frase);
  return 1;
}
int recomenda_n_pedidos(void) { return C.peds; }
int recomenda_pedido(int i, RecPessoa *p) {
  static const char *SUB[2] = { "Amigo da Ana", "Por código" };
  if (i >= C.peds) return 0;
  memset(p, 0, sizeof *p);
  snprintf(p->pub, sizeof p->pub, "h%d", i);
  snprintf(p->apelido, sizeof p->apelido, "%s", PES[4 + i]);
  snprintf(p->avatar, sizeof p->avatar, "%s", av(4 + i));
  snprintf(p->bio, sizeof p->bio, "%s", SUB[i & 1]);
  return 1;
}
int recomenda_sugestao(int i, RecSugestao *s) {
  if (i >= C.sugs) return 0;
  memset(s, 0, sizeof *s);
  snprintf(s->id, sizeof s->id, "%s", corId(6 + i));
  snprintf(s->nome, sizeof s->nome, "%s", PES[6 + i]);
  snprintf(s->avatar, sizeof s->avatar, "%s", av(6 + i));
  return 1;
}
void rec_sugestao_origem(char *d, size_t n, const RecSugestao *s) {
  snprintf(d, n, "%s", !strcmp(s->nome, "Gabi") ? "Amiga do Bruno" : "3 amigos em comum");
}
int recomenda_contatos(RecContato *c, int max) {
  int i;
  for (i = 0; i < C.ctts && i < max && i < 3; i++) {
    memset(&c[i], 0, sizeof c[i]);
    snprintf(c[i].id, sizeof c[i].id, "%s", corId(1 + i));
    snprintf(c[i].nome, sizeof c[i].nome, "%s", PES[1 + i]);
    snprintf(c[i].avatar, sizeof c[i].avatar, "%s", av(1 + i));
  }
  return i;
}
int recomenda_identidade_situacao(void) { return C.conts ? REC_IDENT_UNIDA : REC_IDENT_INDISPONIVEL; }
int recomenda_identidade_op(void) { return REC_IDENT_OP_NADA; }
int recomenda_identidade_estado(int p) { return C.conts && p == REC_IDENT_SIMKL ? REC_IDENT_E_PODE : REC_IDENT_E_INDISPONIVEL; }
int recomenda_identidade_op_de(int p) { (void)p; return REC_IDENT_OP_NADA; }
const char *recomenda_identidade_trakt(void) { return "henrique"; }

// --- atividade ---
static const struct { int p, t, acao; const char *dia, *hora, *verbo, *tit; int st, se; } EV[5] = {
  { 1, 1, SV_FIM, "Hoje", "21:04 \xc2\xb7 Avaliou com 5 estrelas", "terminou de assistir", "Ruptura", 2, 0 },
  { 2, 3, SV_INICIO, "Hoje", "19:30", "começou a assistir", "O Urso", 1, 1 },
  { 0, 0, SV_FIM, "Ontem", "22:10 \xc2\xb7 116 min", "assistiu", "A Chegada", 0, 0 },
  { 3, 2, SV_REACAO, "Ontem", "18:40", "curtiu", "Vidas Passadas", 0, 0 },
  { 1, 4, SV_FIM, "12 de dez.", "22:40 \xc2\xb7 166 min", "assistiu", "Duna: Parte 2", 0, 0 } };
const SvEvento *socialvis_evento(int i) {
  static SvEvento e[5];
  if (i < 0 || i >= C.evs || i >= 5) return NULL;
  memset(&e[i], 0, sizeof e[i]);
  if (!C.semId || EV[i].p) snprintf(e[i].pessoaId, sizeof e[i].pessoaId, "%s", corId(EV[i].p));
  snprintf(e[i].pessoaNome, sizeof e[i].pessoaNome, "%s", PES[EV[i].p]);
  snprintf(e[i].pessoaAvatar, sizeof e[i].pessoaAvatar, "%s", av(EV[i].p));
  snprintf(e[i].imdb, sizeof e[i].imdb, "%s", TIT[EV[i].t].id);
  snprintf(e[i].titulo, sizeof e[i].titulo, "%s", EV[i].tit);
  snprintf(e[i].poster, sizeof e[i].poster, "%s", posterDe(TIT[EV[i].t].base));
  e[i].acao = EV[i].acao; e[i].temporada = EV[i].st; e[i].episodio = EV[i].se;
  e[i].quando = 1000 - i; e[i].reacao = SV_REAC_NADA;
  return &e[i];
}
int socialvis_n_eventos(void) { return C.evs; }
int socialvis_n_amigos(void) { return 16; }
int socialvis_n_ao_vivo(void) { return 0; }
unsigned socialvis_revisao(void) { return 1; }
int socialvis_dia(const SvEvento *e, char *r, size_t n) {
  int i = 1000 - (int)e->quando;
  snprintf(r, n, "%s", EV[i].dia);
  return i < 2 ? 0 : i < 4 ? 1 : 4;
}
void socialvis_quando(long long q, char *d, size_t n) { snprintf(d, n, "%s", EV[1000 - (int)q].hora); }
const char *socialvis_verbo(const SvEvento *e) { return EV[1000 - (int)e->quando].verbo; }
const SvAmigo *socialvis_amigo(int i) {
  static SvAmigo a[3];
  static const char *T[3] = { "Assistindo a Ruptura agora", "Assistiu a O Urso ontem", "Salvou Vidas Passadas" };
  if (i < 0 || i > 2) return NULL;
  memset(&a[i], 0, sizeof a[i]);
  snprintf(a[i].avatar, sizeof a[i].avatar, "%s", av(1 + i));
  a[i].nTit = 1; a[i].agora = i == 0;
  snprintf(a[i].tit[0].titulo, sizeof a[i].tit[0].titulo, "%s", T[i]);
  return &a[i];
}
int socialvis_amigo_indice(const char *id) { for (int i = 0; i < 3; i++) if (!strcmp(id, corId(1 + i))) return i; return -1; }
void socialvis_status(const SvEvento *e, char *d, size_t n) { (void)e; d[0] = 0; (void)n; }

// --- agenda: D1-13 (hoje = 16/12), D7-01 e D7-02 (hoje = 4/12) ---
typedef struct { int t, s, e; const char *data, *rede; } DAg;
static const DAg AG[3][7] = {
  { { 1, 2, 5, "2026-12-18", "Apple TV+" }, { 3, 3, 2, "2026-12-20", "Disney+" }, { 6, 2, 4, "2026-12-22", "Disney+" },
    { 1, 2, 6, "2026-12-25", "Apple TV+" }, { 3, 3, 3, "2026-12-27", "Disney+" }, { 6, 2, 5, "2026-12-29", "Disney+" },
    { 1, 2, 7, "2027-01-01", "Apple TV+" } },
  { { 1, 2, 5, "2026-12-04", "Apple TV+" }, { 3, 3, 2, "2026-12-04", "Disney+" }, { 6, 2, 4, "2026-12-05", "Disney+" },
    { 4, 0, 0, "2026-12-06", "Max" } },
  { { 1, 2, 5, "2026-12-04", "Apple TV+" }, { 6, 2, 4, "2026-12-05", "Disney+" }, { 4, 0, 0, "2026-12-09", "Max" },
    { 3, 4, 1, "2027-01-07", "Disney+" } } };
// O modulo de verdade guarda o registro: e dele que sai o sino de cada linha.
static void agCena(int c) {
  C.agCena = c; C.ag = c ? 4 : 7;
  agenda_definir_hoje(c ? "2026-12-04" : "2026-12-16");
  for (int i = 0; i < C.ag; i++)
    if (AG[c][i].s) agenda_registrar(TIT[AG[c][i].t].id, TIT[AG[c][i].t].tit, "", "Returning Series", AG[c][i].s, AG[c][i].e, "", AG[c][i].data, "");
}
int agenda_montar(void) { return C.ag; }
int agenda_n(void) { return C.ag; }
int agenda_versao(void) { return 1; }
int agenda_atualizando(void) { return C.agCarrega; }
const AgItem *agenda_lista(int i) {
  static AgItem a[7];
  const DAg *g;
  if (i < 0 || i >= C.ag || i >= 7) return NULL;
  g = &AG[C.agCena][i];
  memset(&a[i], 0, sizeof a[i]);
  snprintf(a[i].imdb, sizeof a[i].imdb, "%s", TIT[g->t].id);
  snprintf(a[i].titulo, sizeof a[i].titulo, "%s", TIT[g->t].tit);
  snprintf(a[i].poster, sizeof a[i].poster, "%s", posterDe(TIT[g->t].base));
  snprintf(a[i].fundo, sizeof a[i].fundo, "%s", heroDe(TIT[g->t].base));
  snprintf(a[i].dataProx, sizeof a[i].dataProx, "%s", g->data);
  snprintf(a[i].rede, sizeof a[i].rede, "%s", g->rede);
  a[i].temporada = g->s; a[i].episodio = g->e;
  a[i].lembrete = C.agCena == 0 && i == 2;
  return &a[i];
}

const AgItem *agenda_registro(const char *imdb) {
  static AgItem r;
  int i = cat_indice_por_imdb(imdb);
  memset(&r, 0, sizeof r);
  if (i < 0) return NULL;
  snprintf(r.imdb, sizeof r.imdb, "%s", imdb);
  snprintf(r.titulo, sizeof r.titulo, "%s", CAT[i].titulo);
  return &r;
}
int agenda_lembrete(const char *imdb) { return imdb && imdb[0] ? 1 : 0; }

// --- juntos, rede, simkl ---
int juntos_disponivel(void) { return 0; }
int juntos_banner(void) { return C.banner; }
const char *juntos_titulo(void) { return "Ruptura"; }
const JsMotor *juntos_motor(void) {
  static JsMotor m;
  memset(&m, 0, sizeof m);
  if (!C.banner) return NULL;
  m.temSala = 1; m.sala.n = 1; m.sala.m[0].anf = 1;
  snprintf(m.sala.m[0].nome, sizeof m.sala.m[0].nome, "Ana");
  snprintf(m.sala.m[0].id, sizeof m.sala.m[0].id, "%s", corId(1));
  snprintf(m.sala.m[0].av, sizeof m.sala.m[0].av, "%s", av(1));
  snprintf(m.sala.ep, sizeof m.sala.ep, "tt11280740:2:4");
  snprintf(m.sala.poster, sizeof m.sala.poster, "%s", heroDe("severance"));
  m.sala.rel.estado = JSE_PAUSADO; m.sala.rel.pos0 = 31 * 60 + 12;
  return &m;
}
int rede_saude_offline(void) { return C.offline; }
const char *simklauth_token(void) { return C.simkl ? "" : "x"; }
const char *simkl_aviso_sem_vinculo(int q) { (void)q; return NULL; }
int simkl_biblioteca_carregando(void) { return C.svCarrega; }
int simkl_plantowatch_pronto(void) { return !C.svCarrega; }
int teclado_modo_existe(int m) { (void)m; return 1; }

// --- Sense ---
static const SenseSaudeLinha SAU[8] = {
  { SENSE_SAUDE_ADDON, 0, "torrentio", "Torrentio", SENSE_SAUDE_FORA, 0, 3, 0, 1, 1800 },
  { SENSE_SAUDE_ADDON, 0, "comet", "Comet", SENSE_SAUDE_LENTO, 840, 6, 6, 0, 0 },
  { SENSE_SAUDE_ADDON, 0, "mf", "MediaFusion", SENSE_SAUDE_OK, 210, 6, 6, 0, 0 },
  { SENSE_SAUDE_ADDON, 0, "orion", "Orion", SENSE_SAUDE_OK, 320, 6, 6, 0, 0 },
  { SENSE_SAUDE_ADDON, 0, "jack", "Jackettio", SENSE_SAUDE_OK, 260, 6, 6, 0, 0 },
  { SENSE_SAUDE_ADDON, 0, "torbox", "TorBox", SENSE_SAUDE_OK, 180, 6, 6, 0, 0 },
  { SENSE_SAUDE_ADDON, 0, "rd", "Real-Debrid", SENSE_SAUDE_OK, 240, 6, 6, 0, 0 },
  { SENSE_SAUDE_ADDON, 0, "tmdb", "TMDB", SENSE_SAUDE_OK, 400, 6, 6, 0, 0 } };
int sensesaude_listar(SenseSaudeLinha *o, int max, unsigned *rev) {
  int i, n = C.saude ? 8 : 0;
  if (rev) *rev = 1u + (unsigned)C.saude;
  for (i = 0; o && i < n && i < max; i++) o[i] = SAU[i];
  // O aviso (D1-07/D8-04) data o isolamento: isolado agora = 24 h pela frente.
  if (o && n && max > 0 && C.saude == 1) o[0].restamS = FAAD_ISOLA_S;
  return n;
}
int farolacao_rede_hdr_desligado_ativo(void) { return C.saude == 1; }
int farolacao_addon_isolados_n(void) { return C.saude ? 1 : 0; }
int farolconsent_estado(void) { return C.local ? FAROL_CONSENT_SO_TV : FAROL_CONSENT_NAO_PERGUNTADO; }
int farolconsent_llm_ativo(void) { return 0; }
int senseacao_escolha5_contagem(void) { return 2; }
int senseacao_janela_segundos(void) { return C.jan; }
int farolsinal_modelo(FarolGosto *m) { memset(m, 0, sizeof *m); return C.cal; }
int farolsinal_recomendar(void) { return C.cal; }
int roteiro_perfil_frio(void) { return C.cal; }
static SenseCarta carta(const char *tit, const char *meta, const char *sin, const char *hero, const char *post, const char *clima, int min, int serie, int prog) {
  SenseCarta c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt2543164"); snprintf(c.titulo, sizeof c.titulo, "%s", tit);
  snprintf(c.meta, sizeof c.meta, "%s", meta); snprintf(c.sinopse, sizeof c.sinopse, "%s", sin);
  if (hero) snprintf(c.arte, sizeof c.arte, "%s", arte(hero));
  if (post) snprintf(c.poster, sizeof c.poster, "%s", arte(post));
  snprintf(c.clima, sizeof c.clima, "%s", clima);
  c.min = min; c.serie = serie; c.prog = prog; c.motivo = FA_MOT_NAO_VI;
  return c;
}
static void genero(int k, const char *g) { snprintf(senseCartas[k].genero, sizeof senseCartas[k].genero, "%s", g); }

// --- quadro ---
static int VIDRO;
static void material(int vidro, int reduz) {
  char b[160];
  snprintf(b, sizeof b, "performanceAutoVersaoLocal 1\nidioma 0\nidiomaAutoLocal 0\nvidroLocal %d\nanimacoes %d\n", vidro ? 0 : 1, reduz);
  assert(dados_gravar("ajustes.txt", b));
  ajustes_dir(getenv("NUVIO_DADOS"));
  VIDRO = vidro;
}
static void fundo(void) {
  GLuint t = tex_obter(arte("fundo.jpg"));
  if (t) gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1);
  else gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.06f, 0.06f, 0.07f, 1);
}
static void fundoCtx(void *c) { (void)c; fundo(); }
static void umQuadro(void) {
  REL += 16;
  ctx_atualizar(0.016f, REL);
  spainel_atualizar(0.016f, REL);
  fluxo00_shot_quadro(Q, REL);
  spainel_fundo(1, 1, fundoCtx, NULL);
  fundo();
  spainel_desenhar(REL);
  ctx_desenhar(REL);
}
static void assentar(int n) {
  for (int i = 0; i < n; i++) {
    int pend = 0;
    umQuadro();
    SDL_Delay(2);
    tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
    if (pend && i == n - 1 && n < 400) n++;
  }
}
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  SDL_zero(e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; e.key.state = SDL_PRESSED;
  if (ctx_aberto()) ctx_evento(&e); else spainel_evento(&e);
  e.type = SDL_KEYUP; e.key.state = SDL_RELEASED;
  if (ctx_aberto()) ctx_evento(&e); else spainel_evento(&e);
  umQuadro();
}
static void teclas(SDL_Keycode k, int n) { while (n-- > 0) tecla(k); }
static void foto(const char *nome) {
  char p[900];
  assentar(70);
  snprintf(p, sizeof p, "%s/%s.png", saida, nome);
  fluxo00_shot_png(Q, p);
  printf("[shot] %s\n", nome);
}
static void cats3(int liga);
static void padrao(void) {
  memset(&C, 0, sizeof C);
  C.recs = 6; C.ctts = 3; C.evs = 5; C.ag = 7; C.alc = 2; C.apar = REC_APARECER_SIM;
  agCena(0);
  nCat = 7; semearCat();
  for (int i = 0; i < N_TIT; i++) ORDEM[i] = i;
  abasCarregar(); abasPadrao(); abaLiga[SP_ABA_SENSE] = 1;
  { static const int O[SP_ABA_N] = { SP_ABA_SENSE, SP_ABA_SALVOS, SP_ABA_ATIVIDADE, SP_ABA_SOCIAL, SP_ABA_AVISOS, SP_ABA_AGENDA };
    memcpy(abaOrdem, O, sizeof O); }
  avisos_shot_semear(1);
  shotSimples = -1; senseSimplesCache = -1;
  sorg_definir_grupo(SORG_GRUPO_NENHUM); sorg_definir_estilo(SORG_ESTILO_LISTA);
  if (sorg_n_categorias() > 0) cats3(0);
  shotAviso = -1; senseAvN = -1; senseFrase[0] = 0; senseFraseVoltou = 0; senseWhy = 0; HORA = 0;
}
// Abre a Dock ja assentada numa aba, com o foco no primeiro item.
static void abrir(int a, int f) {
  if (aberto) { spainel_fechar(); assentar(40); }
  marcaCatN = -1; gerCats = 0; catForm = 0; addAberto = 0; editando = 0; pop = POP_NADA;
  spainel_ir_aba(a);
  aba = a;
  if (a == SP_ABA_SOCIAL) reconstruirSocial();
  if (a == SP_ABA_ATIVIDADE) reconstruirAtividade();
  if (a == SP_ABA_AGENDA) reconstruirAgenda();
  foco = f; focoOrigem = 0; faixaExpandida = 0; editLapis = 0;
  assentar(50);
  foco = f;
}
// D1-07/09: 20 titulos, com Ruptura e Andor em andamento.
static void d9(void) {
  static const int O[N_TIT] = { 1, 6, 0, 3, 4, 2, 5, 7, 8 };
  metaD1();
  CAT[1].progresso = 71; CAT[1].restanteMin = 22;
  CAT[6].progresso = 42; CAT[6].temporada = 2; CAT[6].episodio = 3; CAT[6].restanteMin = 31;
  memcpy(ORDEM, O, sizeof O); nCat = 20; REVCAT++;
}
// D2: a lista que cada prancha mostra, com os metadados de D1.
static void ordem(int n, const int *o) { metaD1(); nCat = n; memcpy(ORDEM, o, sizeof(int) * (size_t)n); REVCAT++; }
static void d1(void) {
  static const int O[5] = { 0, 1, 3, 4, 2 };
  metaD1(); nCat = 5;
  memcpy(ORDEM, O, sizeof O); REVCAT++;
}
// As tres categorias das pranchas D2-04, D3-04 e D4 (0 = nenhuma criada).
static void cats3(int liga) {
  static const char *N[3] = { "Com a Ana", "Terror", "Infantil" };
  static const struct { int t, c; } M[5] = { { 0, 0 }, { 2, 0 }, { 3, 0 }, { 5, 1 }, { 8, 1 } };
  int id[3] = { 0, 0, 0 };
  while (sorg_n_categorias() > 0) sorg_excluir_categoria(sorg_categoria_id(0));
  if (!liga) return;
  for (int i = 0; i < 3; i++) id[i] = sorg_criar_categoria(N[i]);
  for (int i = 0; i < 5; i++) sorg_mover(TIT[M[i].t].id, id[M[i].c]);
}
static int querem(int argc, char **argv, const char *id) {
  if (argc < 4) return 1;
  for (int i = 3; i < argc; i++) if (!strncmp(argv[i], id, strlen(argv[i]))) return 1;
  return 0;
}
// Abre a aba Sense no modo simples (D1-02, D8-01) com os tres filmes da prancha.
static void simples3(int f) {
  spainel_shot_simples(1);
  abrir(SP_ABA_SENSE, 0);
  senseChip = SPSENSE_CH_AGORA; senseChipCol = 1;
  senseCartas[0] = carta("A Chegada", "", "", NULL, "arrival-poster.jpg", "", 116, 0, 0); genero(0, "Ficção científica");
  senseCartas[1] = carta("Vidas Passadas", "", "", NULL, "past-lives-poster.jpg", "", 106, 0, 0); genero(1, "Drama");
  senseCartas[2] = carta("Não! Não Olhe!", "", "", NULL, "nope-poster.jpg", "", 130, 0, 0); genero(2, "Terror");
  senseCartasN = 3; senseFmt = SFMT_NEUTRO; foco = f;
}
// Abre a aba Sense no palco (D8-11 a D8-16); a cena preenche as cartas.
static void palco(int fmt, int n) {
  spainel_shot_simples(0);
  abrir(SP_ABA_SENSE, 0);
  senseChip = SPSENSE_CH_AGORA; senseChipCol = 1;
  senseFmt = fmt; senseCartasN = n; senseContCol = 0; foco = 3;
}
static void saude(int hdr) { struct tm t = { .tm_year = 126, .tm_mon = 11, .tm_mday = 16, .tm_hour = 21, .tm_min = 4 }; C.saude = hdr; senseAvN = -1; HORA = mktime(&t); }
static void c11(void) { struct tm t = { .tm_year = 126, .tm_mon = 11, .tm_mday = 14, .tm_hour = 21, .tm_min = 4 }; HORA = mktime(&t); palco(SFMT_DESTAQUE, 1); senseCartas[0] = carta("A Chegada", "2016 \xc2\xb7 1 h 56 min \xc2\xb7 Ficção científica", "Uma linguista tenta decifrar um idioma alienígena.", "arrival-hero.jpg", NULL, "", 116, 0, 0); foco = 2; }
static void c12(void) { palco(SFMT_DUPLA, 2); senseCartas[0] = carta("Vidas Passadas", "1 h 46 min \xc2\xb7 Romance", "", NULL, "past-lives-poster.jpg", "Um reencontro", 106, 0, 0); senseCartas[1] = carta("Tudo em Todo o Lugar ao Mesmo Tempo", "2 h 19 min \xc2\xb7 Aventura", "", NULL, "tudo-poster.jpg", "Outra chance", 139, 0, 0); foco = 0; }
static void c13(void) { C.jan = 2100; palco(SFMT_RETOMAR, 2); senseCartas[0] = carta("Ruptura", "T2 E4   \xc2\xb7   22 min restantes", "", "severance-hero.jpg", NULL, "", 0, 1, 71); senseCartas[1] = carta("Andor", "T2 E3   \xc2\xb7   31 min restantes", "", "andor-hero.jpg", NULL, "", 0, 1, 42); foco = 0; }
static void c14(void) { palco(SFMT_CLIMAS, 3); senseCartas[0] = carta("Blade Runner 2049", "", "", NULL, "blade-poster.jpg", "Viajar", 0, 0, 0); senseCartas[1] = carta("Batman", "", "", NULL, "batman-poster.jpg", "Investigar", 0, 0, 0); senseCartas[2] = carta("Não! Não Olhe!", "", "", NULL, "nope-poster.jpg", "Se arrepiar", 0, 0, 0); foco = 0; }
static void c15(void) { struct tm t = { .tm_year = 126, .tm_mon = 11, .tm_mday = 14, .tm_hour = 22, .tm_min = 26 }; palco(SFMT_DESTAQUE, 1); HORA = mktime(&t); senseChip = SPSENSE_CH_CURTO; senseChipCol = 2; senseCartas[0] = carta("Avatar: A Lenda de Aang", "2005 \xc2\xb7 Série \xc2\xb7 24 min por episódio", "Aang precisa dominar os quatro elementos para restaurar o equilíbrio.", "avatar-hero.jpg", NULL, "", 24, 1, 0); senseContCol = 1; foco = 2; }
// O1-02 a O1-07: a resposta entra pelo motor (o mesmo caminho da TV) e a Dock
// decide o estado. A carta usa os dados da prancha.
extern void senseacao_shot_definir_estado(SenseEstado estado, const SenseResposta *resp);
static void c17(SenseEstado e, const SenseResposta *r) {
  c15(); senseContCol = 0; senseFrase[0] = 0;
  snprintf(senseCartas[0].arte, sizeof senseCartas[0].arte, "%s", arte("avatar-serie.jpg"));
  snprintf(respFrase, sizeof respFrase, "terror curto que ainda não vi");
  senseacao_shot_definir_estado(e, r);
  assert(senseRespLer());
  respCarta = senseCartas[0];
  snprintf(respCarta.sinopse, sizeof respCarta.sinopse, "Aang precisa dominar os quatro elementos para restaurar o equilíbrio entre as nações.");
  foco = 2;
}
static SenseResposta *respSint(const char *intencao, SenseBlocoTipo t, int n) {
  static SenseResposta r;
  memset(&r, 0, sizeof r);
  r.geracao = 41; r.nBlocos = 1;
  snprintf(r.intencao, sizeof r.intencao, "%s", intencao);
  r.blocos[0].tipo = t; r.blocos[0].nTitulos = n;
  for (int i = 0; i < n; i++) {
    snprintf(r.blocos[0].titulos[i].titulo, sizeof r.blocos[0].titulos[i].titulo, "Avatar: A Lenda de Aang");
    snprintf(r.blocos[0].titulos[i].tipo, sizeof r.blocos[0].titulos[i].tipo, "series");
    r.blocos[0].titulos[i].catIndice = -1;
  }
  return &r;
}
static SenseResposta *respLista(int desfeita) {
  SenseResposta *r = respSint("criar_lista", SENSE_B_ACAO, 1);
  r->blocos[0].acaoTipo = SENSE_AC_CRIAR_LISTA; r->blocos[0].acaoExecutada = 1; r->blocos[0].acaoDesfeita = desfeita;
  r->temUndo = 1; r->undoDisponivel = !desfeita;
  snprintf(r->blocos[0].acaoAlvo, sizeof r->blocos[0].acaoAlvo, "Para ver");
  return r;
}
// O8: cinco titulos gravados numa categoria nova.
static SenseResposta *respVarios(void) {
  static const int K[5] = { 0, 2, 4, 5, 3 };
  SenseResposta *r = respSint("criar_lista", SENSE_B_ACAO, 5);
  int id;
  r->blocos[0].acaoTipo = SENSE_AC_CRIAR_LISTA; r->blocos[0].acaoExecutada = 1;
  r->temUndo = r->undoDisponivel = 1;
  snprintf(r->blocos[0].acaoAlvo, sizeof r->blocos[0].acaoAlvo, "Ficção científica");
  id = sorg_criar_categoria("Ficção científica");
  for (int i = 0; i < 5; i++) {
    snprintf(r->blocos[0].titulos[i].imdb, sizeof r->blocos[0].titulos[i].imdb, "%s", TIT[K[i]].id);
    snprintf(r->blocos[0].titulos[i].titulo, sizeof r->blocos[0].titulos[i].titulo, "%s", TIT[K[i]].tit);
    snprintf(r->blocos[0].titulos[i].poster, sizeof r->blocos[0].titulos[i].poster, "%s", posterDe(TIT[K[i]].base));
    sorg_mover(TIT[K[i]].id, id);
  }
  return r;
}
static SenseResposta *respVazia(void) {
  static const char *const S[3] = { "Até 2 h", "Incluir já vistos", "Ver suspense" };
  SenseResposta *r = respSint("buscar", SENSE_B_TEXTO, 0);
  snprintf(r->blocos[0].cabecalho, sizeof r->blocos[0].cabecalho, "Nenhum título novo");
  snprintf(r->blocos[0].corpo, sizeof r->blocos[0].corpo, "Você já viu os 4 filmes de terror de até 90 minutos.");
  for (r->nSugestoes = 0; r->nSugestoes < 3; r->nSugestoes++) snprintf(r->sugestoes[r->nSugestoes], sizeof r->sugestoes[0], "%s", S[r->nSugestoes]);
  return r;
}
static SenseResposta *respVaziaTipo(int tipo) {
  SenseResposta *r = respVazia();
  r->vazio = tipo;
  return r;
}
// Quadros do meio de um movimento: `n` quadros de 16 ms depois da tecla.
static void fotoJa(const char *nome) { char p[900]; snprintf(p, sizeof p, "%s/%s.png", saida, nome); umQuadro(); fluxo00_shot_png(Q, p); printf("[shot] %s\n", nome); }
// Uma tira de quadros (1, 4, 8, 14 e 24) de `que`, com e sem movimento reduzido.
static void tira(const char *que) {
  static const int N[5] = { 1, 4, 8, 14, 24 };
  for (int q = 0, k = 0; k < 5; k++) {
    char nome[60];
    for (; q < N[k] - 1; q++) umQuadro();
    snprintf(nome, sizeof nome, "%s-%02d", que, N[k]);
    fotoJa(nome); q++;
  }
}
#define CENA(id) for (int _u = querem(argc, argv, id); _u; _u = 0)
static int naPilula(SDL_Keycode k) {
  SDL_Event e;
  SDL_zero(e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; e.key.state = SDL_PRESSED;
  return spainel_ilha_evento(&e);
}
static void pensar(void) { padrao(); c17(SENSE_EST_PENSANDO, NULL); assentar(60); pilRecolher(); }
static void cenas(int argc, char **argv) {
  // Pensando, a Dock vira a pilula do relogio (28/12): sem foto, so o contrato.
  CENA("pilula") {
    char txt[120];
    pensar();
    assert(!spainel_aberto() && spainel_visivel() && spainel_ilha_estado(txt, sizeof txt) == 1 && !strncmp(txt, "Terror", 6));
    spainel_ilha_passo(1); assert(!spainel_aberto());                 // ainda pensa
    assentar(60); assert(!spainel_visivel());
    assert(naPilula(SDLK_RETURN) && !pilSolta);                      // OK nao vaza para a tela
    senseacao_shot_definir_estado(SENSE_EST_PRONTO, respSint("buscar", SENSE_B_TITULOS, 2));
    assert(spainel_ilha_estado(NULL, 0) == 2);
    spainel_ilha_passo(0); assert(!spainel_aberto());                 // algo por cima: espera
    spainel_ilha_passo(1); assert(spainel_aberto() && respEst == RESP_PRONTO && !spainel_ilha_estado(NULL, 0));

    pensar(); assentar(4);                                            // Voltar no meio do recolher
    assert(naPilula(SDLK_ESCAPE) && spainel_aberto() && !respEst && senseFrase[0] && foco == 0);
    assentar(60); assert(entrada > .999f);

    pensar();                                                         // foi mexer na tela
    assert(!naPilula(SDLK_RIGHT) && pilSolta && !naPilula(SDLK_RETURN) && !naPilula(SDLK_ESCAPE));
    senseacao_shot_definir_estado(SENSE_EST_ERRO, respSint("prazo_servidor", SENSE_B_TEXTO, 0));
    spainel_ilha_passo(1); assert(!spainel_aberto() && spainel_ilha_estado(NULL, 0) == 3);
    assert(spainel_ilha_abrir() && spainel_aberto() && respEst == RESP_ERRO);

    pensar(); spainel_ilha_largar();
    assert(!respEst && !spainel_ilha_estado(NULL, 0) && !spainel_ilha_abrir());
    assentar(60);
    printf("[shot] pilula ok\n");
  }
  // ← e → na ponta da fileira passam de aba, em todas as abas (28/12).
  CENA("lados") {
    int seq[SP_ABA_N], n = 0;
    for (int i = 0; i < SP_ABA_N; i++) if (abaLigada(abaOrdem[i])) seq[n++] = abaOrdem[i];
    assert(n >= 4);
    for (int i = 0; i < n; i++) {
      padrao(); abrir(seq[i], 0); assentar(30);
      for (int k = 0; k < 40 && aba == seq[i]; k++) { assert(foco != SP_FOCO_ABAS); tecla(SDLK_RIGHT); }
      assert(aba == (i + 1 < n ? seq[i + 1] : seq[i]) && spainel_aberto());
      if (!i) continue;
      padrao(); abrir(seq[i], 0); assentar(30);
      tecla(SDLK_LEFT); if (aba != seq[i - 1]) fprintf(stderr, "[shot] ← da aba %d parou em %d, foco %d, aberto %d\n", seq[i], aba, foco, aberto);
      assert(aba == seq[i - 1] && spainel_aberto());
    }
    padrao(); c17(SENSE_EST_PRONTO, respSint("buscar", SENSE_B_TITULOS, 2)); assentar(30);   // da resposta, pelos botoes
    for (int k = 0; k < 8 && aba == SP_ABA_SENSE; k++) tecla(SDLK_RIGHT);
    assert(aba == seq[1]);
    padrao(); abrir(SP_ABA_SENSE, 0); foco = 0; tecla(SDLK_LEFT); assert(aba == SP_ABA_SENSE && spainel_aberto());   // 1a aba: para
    { SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RIGHT; e.key.repeat = 1;   // segurar nao troca
      padrao(); abrir(SP_ABA_SENSE, 0); foco = 0;
      for (int k = 0; k < 6; k++) spainel_evento(&e);
      assert(aba == SP_ABA_SENSE); }
    printf("[shot] lados ok\n");
  }
  CENA("vgCDw") { padrao(); d1(); sorg_definir_grupo(SORG_GRUPO_NENHUM); sorg_definir_estilo(SORG_ESTILO_LISTA); abrir(SP_ABA_SALVOS, 0); foto("vgCDw"); }
  CENA("tahzC") { padrao(); d9(); sorg_definir_grupo(SORG_GRUPO_PROGRESSO); abrir(SP_ABA_SALVOS, 0); teclas(SDLK_UP, 2); tecla(SDLK_RIGHT); tecla(SDLK_LEFT); foco = SP_FOCO_ABAS; focoTitulo = 0; faixaExpandida = 1; foto("Sf7XR"); material(1, 0); foto("tahzC"); material(0, 0); sorg_definir_grupo(SORG_GRUPO_NENHUM); }
  CENA("SacIK") { padrao(); d1(); material(1, 0); abrir(SP_ABA_SALVOS, 0); foto("SacIK"); material(0, 0); }
  // Editar abas
  CENA("x8Mpg") { padrao(); abaLiga[SP_ABA_ATIVIDADE] = 0; abrir(SP_ABA_SENSE, 0); abrirEditar(); teclas(SDLK_DOWN, 2); foto("x8Mpg"); material(1, 0); foto("YobgR"); material(0, 0); }
  CENA("G6BKUj") { padrao(); abaLiga[SP_ABA_ATIVIDADE] = 0; abrir(SP_ABA_SENSE, 0); abrirEditar(); teclas(SDLK_DOWN, 5); teclas(SDLK_RIGHT, 1); teclas(SDLK_RETURN, 3); foto("G6BKUj"); material(1, 0); foto("t5v58X"); material(0, 0); }
  CENA("p3qUQ5") { padrao(); abrir(SP_ABA_AGENDA, 0); for (int i = 0; i < SP_ABA_N; i++) abaLiga[i] = i == SP_ABA_AGENDA; abrirEditar(); teclas(SDLK_DOWN, 5); foto("p3qUQ5"); material(1, 0); foto("RtvJG"); material(0, 0); }
  // Sense simples: a faixa de abas fica recolhida nestas pranchas.
  CENA("GtJEn") { padrao(); abaLiga[SP_ABA_ATIVIDADE] = 0; simples3(0); foto("GtJEn"); material(1, 0); foto("q6zsJ8"); material(0, 0); }
  CENA("jec9I") { padrao(); simples3(0); editLapis = 1; foco = SP_FOCO_ABAS; foto("jec9I"); material(1, 0); foto("V4C90"); material(0, 0); }
  CENA("Dl7l4") { padrao(); saude(1); simples3(1); foto("Dl7l4"); material(1, 0); foto("wjsaU"); material(0, 0); }
  CENA("mmJ6O") { padrao(); saude(1); simples3(1); teclas(SDLK_UP, 2); foto("mmJ6O"); material(1, 0); foto("EPiPj"); material(0, 0); }
  CENA("spq0P") { padrao(); simples3(0); foto("spq0P"); }
  CENA("zVlMY") { padrao(); C.local = 1; simples3(0); foto("zVlMY"); }
  CENA("vzlyD") { padrao(); C.cal = 1; senseCalAdiadoPerfil = -1; simples3(1); foto("vzlyD"); senseCalAdiadoPerfil = perfis_ativo(); }
  CENA("d6AEN") { padrao(); saude(1); simples3(1); foto("d6AEN"); }
  CENA("G82tr") { padrao(); saude(2); simples3(0); senseSelecionarChip(SPSENSE_CH_SAUDE); foco = senseSaudeAcoesRow; senseSaudeCol = 0; foto("G82tr"); teclas(SDLK_DOWN, 4); foto("x9v8Q"); senseSelecionarChip(SPSENSE_CH_AGORA); }
  CENA("VkLgt") { padrao(); snprintf(senseFrase, sizeof senseFrase, "algo curto para hoje"); simples3(0); foto("VkLgt"); }
  CENA("G175v") { padrao(); snprintf(senseFrase, sizeof senseFrase, "algo curto para hoje"); simples3(0); senseFraseVoltou = 1; foto("G175v"); }
  CENA("MCmkG") { padrao(); c11(); foto("MCmkG"); material(1, 0); foto("tmgcn"); material(0, 0); tecla(SDLK_RIGHT); foto("Nfd8f"); }
  CENA("WS2py") { padrao(); c12(); foto("WS2py"); foco = 2; assentar(20); tecla(SDLK_RIGHT); assert(foco == 2 && senseContCol == 1); foto("cZr29"); }
  CENA("gMBJy") { padrao(); c13(); foto("gMBJy"); foco = 2; assentar(20); teclas(SDLK_DOWN, 1); foto("XHJpH"); }
  CENA("f7PxmB") { padrao(); c14(); foto("f7PxmB"); foco = 2; assentar(20); tecla(SDLK_RIGHT); assert(foco == 2 && senseContCol == 1); foto("yASlo"); }
  CENA("s2Onom") { padrao(); c15(); foto("s2Onom"); }
  CENA("HBHMU") { padrao(); c15(); senseWhy = 1; foto("HBHMU"); }
  // A resposta na Dock
  CENA("nX81D") { padrao(); c17(SENSE_EST_PENSANDO, NULL); foto("nX81D"); material(1, 0); foto("x-nX81D-vidro"); material(0, 0); tecla(SDLK_ESCAPE); assert(!respEst && senseFrase[0]); foto("x-nX81D-voltar"); }
  CENA("RTtYK") { padrao(); c17(SENSE_EST_PRONTO, respSint("buscar", SENSE_B_TITULOS, 2)); assert(respEst == RESP_PRONTO); foto("RTtYK"); teclas(SDLK_RIGHT, 2); foto("x-RTtYK-outra"); teclas(SDLK_LEFT, 1); tecla(SDLK_RETURN); foto("x-RTtYK-motivo"); tecla(SDLK_ESCAPE); assert(respEst && !respWhy); tecla(SDLK_UP); foto("x-RTtYK-filtro"); }
  CENA("b4bJ5z") { padrao(); c17(SENSE_EST_PRONTO, respLista(0)); assert(respEst == RESP_FEITO); foto("b4bJ5z"); material(1, 0); foto("x-b4bJ5z-vidro"); material(0, 0); }
  CENA("ZtwJg") { padrao(); c17(SENSE_EST_PRONTO, respLista(1)); assert(respEst == RESP_DESFEITO); foto("ZtwJg"); }
  CENA("PhI8l") { padrao(); c17(SENSE_EST_PRONTO, respVarios()); assert(respEst == RESP_LISTA); { int q = 0; assert(respListaCat(&q) > 0 && q == 5); } foto("PhI8l");
    respT = SDL_GetTicks(); tira("mov-lista");
    tecla(SDLK_RETURN); assert(aba == SP_ABA_SALVOS && listaNovaCat && sorg_grupo() == SORG_GRUPO_CATEGORIA && !strcmp(linhas[foco].id, TIT[0].id)); foto("DyGMm");
    trocarAba(SP_ABA_SENSE); assert(!listaNovaCat && sorg_grupo() == SORG_GRUPO_NENHUM); }
  CENA("D2wZd") { padrao(); c17(SENSE_EST_PRONTO, respVarios()); senseRespMudar(RESP_LISTA_FALHA); foto("D2wZd"); senseRespMudar(RESP_LISTA_DESFEITA); foto("x-lista-desfeita"); }
  CENA("xC9fh") { padrao(); nCat = 0; c17(SENSE_EST_ERRO, respSint("prazo_servidor", SENSE_B_TEXTO, 0)); assert(respEst == RESP_ERRO); foto("xC9fh"); }
  CENA("lSR68") { padrao(); c17(SENSE_EST_PRONTO, respVazia()); assert(respEst == RESP_VAZIO); foto("lSR68"); }
  CENA("x-vazio-sempar") { padrao(); c17(SENSE_EST_PRONTO, respVaziaTipo(SENSE_VAZIO_SEM_PAR)); assert(respEst == RESP_VAZIO); foto("x-vazio-sempar"); }
  CENA("x-vazio-naosei") { padrao(); c17(SENSE_EST_PRONTO, respVaziaTipo(SENSE_VAZIO_NAO_SEI)); assert(respEst == RESP_VAZIO); foto("x-vazio-naosei"); }
  CENA("x-vazio-carregando") { padrao(); c17(SENSE_EST_PRONTO, respVaziaTipo(SENSE_VAZIO_CARREGANDO)); assert(respEst == RESP_VAZIO); foto("x-vazio-carregando"); }
  CENA("x-vazio-perfil") { padrao(); c17(SENSE_EST_PRONTO, respVaziaTipo(SENSE_VAZIO_PERFIL)); assert(respEst == RESP_VAZIO); foto("x-vazio-perfil"); }
  CENA("ejLNw") { padrao(); c15(); senseFrase[0] = 0; snprintf(senseCartas[0].arte, sizeof senseCartas[0].arte, "%s", arte("avatar-serie.jpg")); snprintf(senseCartas[0].sinopse, sizeof senseCartas[0].sinopse, "Aang precisa dominar os quatro elementos para restaurar o equilíbrio entre as nações."); spainel_sense_voltou_perguntas(respSint("escolha_guiada", SENSE_B_TITULOS, 1)); assert(respEst == RESP_RETORNO); respCarta = senseCartas[0]; foto("ejLNw"); teclas(SDLK_DOWN, 2); foto("x-ejLNw-assistir"); }
  // Grade, paisagem, categorias
  CENA("FIqiM") { padrao(); d9(); sorg_definir_grupo(SORG_GRUPO_PROGRESSO); abrir(SP_ABA_SALVOS, 0); foto("FIqiM"); material(1, 0); foto("x-FIqiM-vidro"); material(0, 0); }
  CENA("i7Rsy2") { static CatFileira fl; padrao(); d9(); cat_definir_tudo(CAT, N_TIT, &fl, 1); sorg_definir_grupo(SORG_GRUPO_PROGRESSO); abrir(SP_ABA_SALVOS, 1); tecla(SDLK_MENU); foto("i7Rsy2"); material(1, 0); foto("gy00G"); material(0, 0); tecla(SDLK_ESCAPE); assentar(60); }
  CENA("XbMSu") { static const int O[4] = { 0, 1, 3, 4 }; padrao(); ordem(4, O); sorg_definir_estilo(SORG_ESTILO_GRADE); abrir(SP_ABA_SALVOS, 3); foto("XbMSu"); }
  CENA("E5vOSP") { static const int O[6] = { 0, 1, 3, 4, 2, 7 }; padrao(); ordem(6, O); sorg_definir_estilo(SORG_ESTILO_GRADE); abrir(SP_ABA_SALVOS, 1); foto("E5vOSP"); }
  CENA("A28yM4") { static const int O[6] = { 1, 0, 3, 4, 2, 7 }; padrao(); ordem(6, O); CAT[1].progresso = 71; sorg_definir_estilo(SORG_ESTILO_PAISAGEM); abrir(SP_ABA_SALVOS, 0); foto("A28yM4"); }
  CENA("gSbcZ") { padrao(); nCat = 0; abrir(SP_ABA_SALVOS, 0); foto("gSbcZ"); }
  CENA("Nnf4H") { padrao(); nCat = 0; C.simkl = 1; abrir(SP_ABA_SALVOS, 0); foto("Nnf4H"); }
  CENA("Bqjig") { static const int O[3] = { 0, 3, 5 }; padrao(); ordem(3, O); C.simkl = 1; abrir(SP_ABA_SALVOS, 0); foto("Bqjig"); }
  // Escolhas
  static const int D3[N_TIT] = { 1, 0, 3, 4, 2, 6, 5, 7, 8 };
  CENA("Nbd3m") { padrao(); ordem(9, D3); sorg_definir_ordem(SORG_ORDEM_RECENTES); abrir(SP_ABA_SALVOS, 0); foco = SP_FOCO_BARRA; barraFoco = 0; assentar(20); tecla(SDLK_RETURN); foto("Nbd3m"); }
  CENA("UUK5z") { padrao(); ordem(9, D3); sorg_definir_ordem(SORG_ORDEM_RECENTES); abrir(SP_ABA_SALVOS, 0); foco = SP_FOCO_BARRA; barraFoco = 1; assentar(20); tecla(SDLK_RETURN); tecla(SDLK_DOWN); foto("UUK5z"); }
  CENA("j0O1N") { padrao(); ordem(9, D3); sorg_definir_ordem(SORG_ORDEM_RECENTES); abrir(SP_ABA_SALVOS, 0); foco = SP_FOCO_BARRA; barraFoco = 2; assentar(20); tecla(SDLK_RETURN); tecla(SDLK_DOWN); foto("j0O1N"); sorg_definir_ordem(SORG_ORDEM_SALVOU); }
  CENA("CrY0H") { padrao(); ordem(9, D3); cats3(1); abrir(SP_ABA_SALVOS, 0); foco = SP_FOCO_BARRA; barraFoco = 3; assentar(20); tecla(SDLK_RETURN); foto("CrY0H"); }
  // Filtrar por uma categoria sem titulo: a barra fica e o OK na lista nao vai ao Explorar.
  CENA("x-filtro") { padrao(); ordem(9, D3); cats3(1); abrir(SP_ABA_SALVOS, 0); foco = SP_FOCO_BARRA; barraFoco = 3; assentar(20);
    tecla(SDLK_RETURN); teclas(SDLK_DOWN, 1); tecla(SDLK_RETURN); assert(nLinhas == 3 && contaNaCategoria(sorg_categoria_id(1)) == 2); foto("x-filtro-ana");
    tecla(SDLK_RETURN); teclas(SDLK_DOWN, 2); tecla(SDLK_RETURN); assert(filtroVazio() && foco == SP_FOCO_BARRA && temBarra()); foto("x-filtro-vazio");
    tecla(SDLK_DOWN); assert(foco == SP_FOCO_BARRA); tecla(SDLK_RETURN); teclas(SDLK_UP, 3); tecla(SDLK_RETURN); assert(nLinhas == 9 && !filtroVazio()); }
  CENA("SCbwb") { padrao(); abrir(SP_ABA_SALVOS, 0); catForm = TK_CRIAR; catFormFoco = CF_OK; snprintf(catFormTxt, sizeof catFormTxt, "Com a Ana"); foto("SCbwb"); catForm = 0; }
  CENA("L040BX") { static const int O[5] = { 0, 2, 3, 5, 8 }; padrao(); ordem(5, O); cats3(1); sorg_definir_estilo(SORG_ESTILO_GRADE); sorg_definir_grupo(SORG_GRUPO_CATEGORIA); abrir(SP_ABA_SALVOS, 0); foto("L040BX"); }
  CENA("v5bTVz") { padrao(); nCat = 9; cats3(1); abrir(SP_ABA_SALVOS, 0); gerCats = 1; gerLin = 0; gerCol = 0; foto("v5bTVz"); }
  CENA("afti3") { padrao(); nCat = 9; cats3(1); abrir(SP_ABA_SALVOS, 0); gerCats = 1; catForm = TK_RENOMEAR; catFormFoco = CF_OK; snprintf(catFormTxt, sizeof catFormTxt, "Sexta com a Ana"); foto("afti3"); catForm = 0; gerCats = 0; }
  CENA("L1NvZ") { padrao(); nCat = 9; cats3(1); abrir(SP_ABA_SALVOS, 0); gerCats = 1; gerLin = 1; gerCol = 1; assentar(20); popCat = sorg_categoria_id(1); popAbrir(POP_EXCLUIR); foto("L1NvZ"); pop = POP_NADA; gerCats = 0; }
  CENA("D5U0fw") { padrao(); d9(); cats3(1); abrir(SP_ABA_SALVOS, 0); snprintf(popItem, sizeof popItem, "%s", TIT[6].id); popAbrir(POP_MOVER); foto("D5U0fw"); pop = POP_NADA; }
  // Atividade
  CENA("phv02") { padrao(); abrir(SP_ABA_ATIVIDADE, 0); foto("phv02"); material(1, 0); foto("Ce1GE"); material(0, 0); }
  CENA("C8eIUP") { padrao(); abrir(SP_ABA_ATIVIDADE, 0); foto("C8eIUP"); material(1, 0); foto("x-C8eIUP-vidro"); material(0, 0); }
  CENA("U6UT0l") { padrao(); abrir(SP_ABA_ATIVIDADE, 0); tecla(SDLK_MENU); foto("U6UT0l"); tecla(SDLK_ESCAPE); assentar(60); }
  CENA("BWoEs") { padrao(); C.semId = 1; cat_historico_definir_id("tt2543164", "movie", 1); abrir(SP_ABA_ATIVIDADE, 2); tecla(SDLK_MENU); foto("BWoEs"); tecla(SDLK_ESCAPE); assentar(60); }
  CENA("p3TOd7") { padrao(); C.evs = 0; abrir(SP_ABA_ATIVIDADE, 0); foto("p3TOd7"); }
  CENA("AKh5z") { struct tm t = { .tm_year = 126, .tm_mon = 11, .tm_mday = 16, .tm_hour = 20, .tm_min = 10 }; padrao(); C.offline = 1; redeBoaEm = mktime(&t); abrir(SP_ABA_ATIVIDADE, 0); foto("AKh5z"); redeBoaEm = 0; foto("x-AKh5z-semhora"); }
  // Amigos
  CENA("OK9s4") { padrao(); abrir(SP_ABA_SOCIAL, 0); foto("OK9s4"); material(1, 0); foto("qNM0F"); material(0, 0); }
  CENA("dAyde") { padrao(); C.apar = REC_APARECER_NAO_PERGUNTADO; abrir(SP_ABA_SOCIAL, 0); foto("dAyde"); }
  CENA("lxM5C") { padrao(); C.alc = REC_ALCANCE_NAO_PERGUNTADO; abrir(SP_ABA_SOCIAL, 0); foto("lxM5C"); }
  CENA("bFgq2") { padrao(); C.peds = 2; C.recs = 4; abrir(SP_ABA_SOCIAL, 0); foto("bFgq2"); }
  CENA("xlbGl") { padrao(); C.recs = 0; C.sugs = 2; abrir(SP_ABA_SOCIAL, 3); foto("xlbGl"); }
  CENA("oGCY9") { padrao(); abrir(SP_ABA_SOCIAL, 2); tecla(SDLK_RETURN); foto("oGCY9"); addAberto = 0; }
  CENA("DLpQA") { padrao(); C.recs = 0; C.ctts = 0; C.conts = 1; C.alc = 1; abrir(SP_ABA_SOCIAL, 4); tecla(SDLK_RETURN); foto("DLpQA"); pop = POP_NADA; }
  CENA("E4GPI6") { padrao(); C.banner = 1; C.recs = 4; abrir(SP_ABA_SOCIAL, 0); foto("E4GPI6"); }
  // Avisos
  CENA("cfdZk") { padrao(); abrir(SP_ABA_AVISOS, 0); foto("cfdZk"); material(1, 0); foto("FKTTn"); material(0, 0); }
  CENA("PkOVv") { padrao(); avisos_shot_semear(2); abrir(SP_ABA_AVISOS, 0); foto("PkOVv"); }
  CENA("h0Mdxf") { padrao(); avisos_shot_semear(2); abrir(SP_ABA_AVISOS, 0); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_RIGHT); foto("h0Mdxf"); }
  CENA("iPrQm") { padrao(); avisos_shot_semear(2); abrir(SP_ABA_AVISOS, 4); tecla(SDLK_RETURN); foto("iPrQm"); material(1, 0); foto("x-iPrQm-vidro"); material(0, 0); tecla(SDLK_ESCAPE); }
  CENA("yesP5") { padrao(); avisos_shot_semear(3); abrir(SP_ABA_AVISOS, 0); tecla(SDLK_MENU); foto("yesP5"); tecla(SDLK_ESCAPE); assentar(60); }
  // Aba sem linha e sem barra: o foco nas abas nao tem para onde voltar, entao Voltar fecha a Dock.
  // Com avisos, o primeiro Voltar devolve o foco a lista e so o segundo fecha.
  CENA("voltar-abas") {
    padrao(); avisos_shot_semear(0); abrir(SP_ABA_AVISOS, 0); foco = SP_FOCO_ABAS; faixaExpandida = 1;
    assert(nVisiveis() == 0 && !temBarra()); tecla(SDLK_ESCAPE); assert(!spainel_aberto()); assentar(60);
    padrao(); avisos_shot_semear(2); abrir(SP_ABA_AVISOS, 0); foco = SP_FOCO_ABAS; faixaExpandida = 1;
    tecla(SDLK_ESCAPE); assert(spainel_aberto() && foco == 0); tecla(SDLK_ESCAPE); assert(!spainel_aberto()); assentar(60);
    puts("voltar-abas ok");
  }
  // Agenda
  CENA("YLor7") { padrao(); abrir(SP_ABA_AGENDA, 0); foto("YLor7"); material(1, 0); foto("rIQOP"); material(0, 0); }
  CENA("BVFzv") { padrao(); agCena(1); abrir(SP_ABA_AGENDA, 0); foto("BVFzv"); }
  CENA("F2Kkx") { padrao(); agCena(2); abrir(SP_ABA_AGENDA, 4); tecla(SDLK_RETURN); foto("F2Kkx"); material(1, 0); foto("x-F2Kkx-vidro"); material(0, 0); tecla(SDLK_UP); foto("x-F2Kkx-filtro"); tecla(SDLK_ESCAPE); }
  CENA("WTHCY") { padrao(); C.ag = 0; abrir(SP_ABA_AGENDA, 0); foto("WTHCY"); }
  CENA("pUOy5") { padrao(); C.ag = 0; C.agCarrega = 1; abrir(SP_ABA_AGENDA, SP_FOCO_ABAS); foto("x-pUOy5-agenda"); padrao(); nCat = 0; C.svCarrega = 1; abrir(SP_ABA_SALVOS, SP_FOCO_ABAS); focoTitulo = 0; faixaExpandida = 1; foto("pUOy5"); }
  CENA("VGgyD") { padrao(); C.ag = 0; C.offline = 1; abrir(SP_ABA_AGENDA, 0); foto("VGgyD"); }
  // Movimento Nuvio (26/12): as acoes na propria linha, o Desfazer e Achar em Salvos.
  CENA("tKqKh") { padrao(); d9(); abrir(SP_ABA_SALVOS, 0); teclas(SDLK_UP, 1); assert(foco == SP_FOCO_BARRA && barraFoco == SPB_ORDEM); tecla(SDLK_LEFT); assert(barraFoco == SPB_ACHAR); foto("x-lupa");
    tecla(SDLK_RETURN); assert(acharOn && tecladoPara == TK_ACHAR); foto("x-achar-teclado"); teclado_fechar_imediato(); tecladoPara = TK_NADA; acharFiltrar("a"); foco = SP_FOCO_BARRA; barraFoco = ACH_CAMPO;
    assert(nLinhas > 0 && nLinhas < nSalvosTodos); foto("tKqKh"); acharFiltrar("zzz"); assert(filtroVazio()); foto("x-achar-nada"); acharFiltrar("CHEGADA"); assert(nLinhas == 1);
    tecla(SDLK_DOWN); assert(foco == 0); tecla(SDLK_ESCAPE); assert(!acharOn && nLinhas == nSalvosTodos && spainel_aberto()); }
  CENA("Y8JRL") { padrao(); d9(); sorg_definir_grupo(SORG_GRUPO_PROGRESSO); abrir(SP_ABA_SALVOS, 0); okDesde = SDL_GetTicks() - 480; umQuadro(); fotoJa("Y8JRL"); okDesde = 0; }
  CENA("hIbWn") { padrao(); agCena(1); abrir(SP_ABA_AGENDA, 0); tecla(SDLK_RIGHT); assert(acaoCol == 1 && foco == 0); foto("hIbWn"); tecla(SDLK_LEFT); assert(!acaoCol && aba == SP_ABA_AGENDA); foto("x-hIbWn-linha"); }
  CENA("FxAWV") { padrao(); avisos_shot_semear(2); abrir(SP_ABA_AVISOS, 0); int n0 = avisos_lista_n(); foto("x-avisos-linha"); tecla(SDLK_RIGHT); foto("FxAWV"); tecla(SDLK_RETURN); assert(avisos_lista_n() == n0 && avisos_lista_pendente() == 0); foto("nJsAc");
    tecla(SDLK_RETURN); assert(avisos_lista_pendente() == -1 && avisos_lista_n() == n0); tecla(SDLK_RETURN); assert(avisos_lista_pendente() == 0);
    for (int q = 0; q < 400 && avisos_lista_n() == n0; q++) umQuadro(); assert(avisos_lista_n() == n0 - 1 && foco == 0); foto("x-avisos-saiu"); }
  CENA("t4jYi1") { padrao(); C.recs = 0; abrir(SP_ABA_SOCIAL, 0); for (int i = 0; i < nSocial; i++) if (social[i].tipo == SPS_AMIGO) { foco = i; break; } assentar(30); foto("x-amigo-linha"); tecla(SDLK_RIGHT); assert(acaoCol == 1); foto("t4jYi1");
    { char id[96]; tecla(SDLK_RETURN); assert(spainel_pediu_juntos(id, sizeof id) && id[0] && !spainel_aberto()); } }
  // Sense: pedidos recentes, a espera longa, a resposta com os Salvos e a recusa com volta.
  CENA("vsgEI") { padrao(); c11(); { long long t = (long long)HORA; sensememo_esquecer(); sensememo_pedido(perfis_ativo(), "O que a Ana quer ver", t - 13 * 86400); sensememo_pedido(perfis_ativo(), "Parecido com A Chegada", t - 5 * 86400); sensememo_pedido(perfis_ativo(), "Algo curto para hoje", t - 86400); }
    foco = 0; assentar(20); foto("x-recentes-campo"); tecla(SDLK_RIGHT); assert(senseCampoCol == 1); foto("x-recentes-botao"); tecla(SDLK_RETURN); assert(senseRecModo() && foco == 1); tecla(SDLK_DOWN); foto("vsgEI");
    tecla(SDLK_ESCAPE); assert(!senseRec && foco == 0 && spainel_aberto()); }
  CENA("H5xfhG") { padrao(); c17(SENSE_EST_PENSANDO, NULL); respT = SDL_GetTicks() - 3300; foto("H5xfhG"); }
  CENA("DcvpF") { padrao(); snprintf(CAT[0].meta, sizeof CAT[0].meta, "2016 \xc2\xb7 116 min"); snprintf(CAT[2].meta, sizeof CAT[2].meta, "2023 \xc2\xb7 106 min"); snprintf(CAT[5].meta, sizeof CAT[5].meta, "2022 \xc2\xb7 130 min"); for (int i = 0; i < N_TIT; i++) { CAT[i].naLista = i == 0 || i == 2 || i == 5; CAT[i].progresso = 0; }
    c17(SENSE_EST_ERRO, respSint("prazo_servidor", SENSE_B_TEXTO, 0)); assert(respEst == RESP_ERRO && respSalvosN == 3); foto("DcvpF"); tecla(SDLK_RIGHT); tecla(SDLK_DOWN); assert(respCol == 3); foto("x-DcvpF-tentar"); tecla(SDLK_UP); assert(respCol == 0 && foco == 2);
    tecla(SDLK_RETURN); { const char *q = spainel_pediu_abrir(); assert(q && q[0]); } }
  CENA("gyecf") { padrao(); c11(); snprintf(senseCartas[0].imdb, sizeof senseCartas[0].imdb, "tt10954984"); snprintf(senseCartas[0].titulo, sizeof senseCartas[0].titulo, "Não! Não Olhe!"); snprintf(senseCartas[0].genero, sizeof senseCartas[0].genero, "Terror"); foco = senseRowCont();
    teclas(SDLK_RIGHT, 3); assert(senseContCol == 3); foto("x-outra"); tecla(SDLK_RETURN); assert(senseRecusa && senseContCol == 1); foto("gyecf"); tecla(SDLK_ESCAPE); assert(!senseRecusa && senseContCol == 3 && spainel_aberto()); tecla(SDLK_RETURN);
    { SenseCarta era = senseCartas[0]; tecla(SDLK_RETURN); assert(sensememo_recusado(perfis_ativo(), era.imdb, "", (long long)HORA) && !senseRecusa); if (senseCartasN < 1) { senseNotaMs = 9000; senseFmt = SFMT_DESTAQUE; senseCartasN = 1; senseCartas[0] = carta("Vidas Passadas", "2023 \xc2\xb7 1 h 46 min \xc2\xb7 Romance", "Dois amigos de infância se reencontram.", "past-lives-hero.jpg", NULL, "", 106, 0, 0); foco = senseRowCont(); }
      assert(senseNotaVale()); foto("rAEyB"); tecla(SDLK_UP); assert(foco == senseRowNota()); foto("x-nota-foco"); tecla(SDLK_RETURN); assert(!senseNotaVale() && !strcmp(senseCartas[0].imdb, era.imdb) && !sensememo_recusado(perfis_ativo(), era.imdb, "Terror", (long long)HORA)); } }
  // O fio do "Por que este?": dois titulos vistos e quem liga; um so; e sem prova nenhuma.
  CENA("LiwgR") { padrao(); c11(); snprintf(senseCartas[0].poster, sizeof senseCartas[0].poster, "%s", arte("arrival-poster.jpg")); foco = senseRowCont(); senseContCol = 1; assentar(20);
    tecla(SDLK_RETURN); assert(senseWhy && !senseFioModo()); foto("x-porque-simples"); tecla(SDLK_ESCAPE); assert(!senseWhy && senseContCol == 1);
    memset(&senseFio, 0, sizeof senseFio); senseFio.nEv = 2; senseFio.liga = FFIO_PESSOA; snprintf(senseFio.quem, sizeof senseFio.quem, "Denis Villeneuve"); if (getenv("FOTO")) snprintf(senseFio.foto, sizeof senseFio.foto, "%s", getenv("FOTO"));
    snprintf(senseFio.ev[0].titulo, 160, "Duna: Parte 2"); snprintf(senseFio.ev[0].poster, 512, "%s", arte("dune-part-two-poster.jpg")); senseFio.ev[0].nota10 = 10;
    snprintf(senseFio.ev[1].titulo, 160, "Blade Runner 2049"); snprintf(senseFio.ev[1].poster, 512, "%s", arte("blade-poster.jpg")); senseFio.ev[1].nota10 = 9;
    senseWhy = 1; senseContCol = 0; senseWhyT = SDL_GetTicks(); assert(senseFioModo()); umQuadro(); while (SDL_GetTicks() - senseWhyT < 520) umQuadro(); fotoJa("x-fio-meio");
    while (SDL_GetTicks() - senseWhyT < 2300) umQuadro(); foto("LiwgR"); tecla(SDLK_DOWN); assert(foco == senseRowCont()); tecla(SDLK_RIGHT); assert(senseContCol == 1); foto("x-fio-voltar");
    senseFio.nEv = 1; senseFio.ev[0] = senseFio.ev[1]; senseFio.ev[0].nota10 = 0; senseFio.ev[0].terminou = 1; senseFio.liga = FFIO_GENERO; senseFio.foto[0] = 0; snprintf(senseFio.quem, sizeof senseFio.quem, "Ficção científica"); foto("x-fio-um");
    tecla(SDLK_RETURN); assert(!senseWhy && spainel_aberto() && foco == senseRowCont()); foto("x-fio-fechou"); }
  CENA("mov-foco") { padrao(); d9(); abrir(SP_ABA_SALVOS, 0); assentar(40); { SDL_Event e = { .type = SDL_KEYDOWN }; e.key.keysym.sym = SDLK_DOWN; spainel_evento(&e); } tira("mov-foco"); }
  // Movimento: troca de aba, agenda completa, entrada do painel e o reduzido.
  CENA("mov") {
    padrao(); d1(); abrir(SP_ABA_SALVOS, 0); assentar(60);
    trocarAba(SP_ABA_AGENDA); tira("mov-aba");
    assentar(40); foco = nAg; assentar(20); agMesAbrir(); tira("mov-agmes");
    agMesFechar(); spainel_fechar(); assentar(60); spainel_abrir(); tira("mov-entra");
    material(0, 1); assentar(20); trocarAba(SP_ABA_SALVOS); tira("mov-red"); material(0, 0);
  }
  // D8 [motion]: da sugestao a Saude pelo filtro, e o Voltar da busca com o pedido no campo.
  CENA("mov-d8") {
    padrao(); saude(2); simples3(0); assentar(60);
    senseSelecionarChip(SPSENSE_CH_SAUDE); tira("mov-saude");
    padrao(); c17(SENSE_EST_PENSANDO, NULL); assentar(60);
    tecla(SDLK_ESCAPE); tira("mov-retorno");
  }
}

int main(int argc, char **argv) {
  assert(argc >= 3 && getenv("NUVIO_DADOS"));
  saida = argv[1];
  snprintf(ARTE, sizeof ARTE, "%s", argv[2]);
  dados_iniciar("deploy/app/art");
  avatar_kit_dir("deploy/app/art");
  material(0, 0);
  Q = fluxo00_shot_iniciar("fluxo04 dock");
  gfx_icones_dir("deploy/app/art");
  sorg_carregar();
  padrao();
  cenas(argc, argv);
  spainel_fechar();
  assentar(40);
  fluxo00_shot_encerrar(Q);
  printf("[shot] fim\n");
  return 0;
}
