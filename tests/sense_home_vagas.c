// "Sua Home do seu jeito" e as vagas das fileiras do Sense: a proposta so mostra a fileira que
// cabe, e o aceite nunca tira uma fileira que a pessoa fixou. Inclui a pagina de verdade; o resto
// do app e o minimo que ela pergunta (o que so o desenho usa fica sem definicao, de proposito).
#include "../src/sensepag.c"
#include <assert.h>

float gfx_opacidade_grupo = 1, gfx_tex_aspect_atual, anim_dt_quadro;
static CatItem itens[14];
static CatFileira casa;
static int nHome = 1;
int perfis_ativo(void) { return 1; }
static int emSeguro;
int seguro_perfil_ativo(void) { return emSeguro; }
int cat_n(void) { return 14; }
const CatItem *cat_item(int i) { return i >= 0 && i < 14 ? &itens[i] : NULL; }
int cat_n_fileiras(void) { return nHome; }
const CatFileira *cat_fileira(int i) { return i == 0 ? &casa : NULL; }
int cat_visto(const CatItem *c) { (void)c; return 0; }
static ProgRegistro aberto;
int prog_ler(ProgRegistro *d, int n) { if (n < 1 || !aberto.durSeg) return 0; d[0] = aberto; return 1; }
int farol_fileira(const char *c) { (void)c; return 1; }
int cat_indice_por_imdb(const char *id) { for (int i = 0; i < 14; i++) if (!strcmp(itens[i].imdb, id)) return i; return -1; }
int faroldica_permitido(const char *i, const char *t) { (void)i; (void)t; return 1; }
int farolacha_minutos_meta(const char *m) { (void)m; return 90; }
int farolficha_ler_item(const CatItem *c, FarolFicha *f) { (void)c; memset(f, 0, sizeof *f); f->genero[0] = 18; f->nGenero = 1; return 1; }
const char *farol_genero_nome(long id) { (void)id; return "Drama"; }
const char *i18n(const char *s) { return s; }
void usofil_ler(UsoHome *u) { memset(u, 0, sizeof *u); u->noites = 1; }
int fil_n(void) { return 0; }
const char *fil_hero_fonte(void) { return ""; }
int fil_tipo(const char *c) { (void)c; return FIL_TIPO_AUTO; }
int homefil_indice(const char *c) { (void)c; return -1; }
int fil_tem_ordem(void) { return 0; }
int fil_copiar_chaves(char (*d)[FIL_CHAVE], int n) { (void)d; (void)n; return 0; }
static char registrada[FIL_CHAVE];
void fil_registrar(const char *a, const char *b, const char *c, const char *d, int n) { (void)b; (void)c; (void)d; (void)n; snprintf(registrada, sizeof registrada, "%s", a); }
// So se move o que a tabela ja conhece: registrar depois deixaria a fileira nova no fim da Home.
int fil_mover_apos(const char *a, const char *b) { assert(strncmp(a, "sense_usr_", 10) || !strcmp(a, registrada)); (void)b; return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *s) { (void)n; (void)s; return 1; }
// Seis noites curtas de semana, cada uma com um drama terminado.
int diario_por_periodo(int pf, long long de, long long ate, DiarioEntrada *e, int cap) {
  int k = 0; (void)pf; (void)de; (void)cap;
  for (int d = 1; d < 20 && k < 6; d++) {
    const time_t t = (time_t)(ate - d * 86400LL), v = t - 5 * 3600; struct tm tm; localtime_r(&v, &tm);
    if (tm.tm_wday < 1 || tm.tm_wday > 4) continue;
    memset(&e[k], 0, sizeof e[k]); snprintf(e[k].id, sizeof e[k].id, "%s", itens[k].imdb); e[k].quando = t; e[k].seg = 90 * 60; k++;
  }
  return k;
}
// As fileiras do Sense da pessoa: o teto e a troca da mais antiga, como em farol.c.
static char usr[FAROL_USR_FIL_MAX][32]; static int nUsr, seq;
static int guardar(char *ch, size_t cap) { snprintf(usr[nUsr], sizeof usr[0], "sense_usr_%d", seq++); snprintf(ch, cap, "%s", usr[nUsr++]); return 1; }
int farol_fileira_usuario_n(void) { return nUsr; }
int farol_fileira_usuario_criar(const char *t, const FarolUsrItem *it, int n, char *ch, size_t cap) { (void)t; (void)it; (void)n; if (nUsr == FAROL_USR_FIL_MAX) { memmove(usr, usr + 1, sizeof usr - sizeof usr[0]); nUsr--; } return guardar(ch, cap); }
int farol_fileira_usuario_criar_estrito(const char *t, const char *m, const FarolUsrItem *it, int n, char *ch, size_t cap, int *ja) { (void)t; (void)m; (void)it; (void)n; (void)ja; return nUsr == FAROL_USR_FIL_MAX ? FAROL_USR_CHEIA : guardar(ch, cap); }
static void daPessoa(int n) { nUsr = 0; for (int i = 0; i < n; i++) snprintf(usr[nUsr++], sizeof usr[0], "minha_%d", i); }
static int prometidas(void) { int n = 0; hoMotivos(1); for (int i = 0; i < Ho.nI; i++) n += Ho.i[i].novo; assert(n == (indiceMot(MO_GOSTO) >= 0) + (indiceMot(MO_TEMPO) >= 0)); return n; }
static int minhas(void) { int n = 0; for (int i = 0; i < nUsr; i++) n += !strncmp(usr[i], "minha_", 6); return n; }

int main(void) {
  for (int i = 0; i < 14; i++) { snprintf(itens[i].imdb, sizeof itens[i].imdb, "tt%07d", i + 1); snprintf(itens[i].tipo, sizeof itens[i].tipo, "movie"); snprintf(itens[i].titulo, sizeof itens[i].titulo, "Filme %d", i); snprintf(itens[i].poster, sizeof itens[i].poster, "http://x/%d.jpg", i); }
  snprintf(casa.chave, sizeof casa.chave, "continue_watching"); casa.n = 14;
  // Com lugar, as duas fileiras novas aparecem e o aceite cria as duas.
  daPessoa(0); assert(prometidas() == 2); hoAplicar(); assert(Des.nN == 2 && nUsr == 2);
  daPessoa(4); assert(prometidas() == 2); hoAplicar(); assert(Des.nN == 2 && minhas() == 4);
  // Uma vaga, uma promessa.
  daPessoa(5); assert(prometidas() == 1); hoAplicar(); assert(Des.nN == 1 && minhas() == 5);
  // Cheio: nada novo na pagina, nada da pessoa sai.
  daPessoa(6); assert(prometidas() == 0);
  // A Home no teto e a sessao segura tambem nao recebem fileira.
  daPessoa(0); nHome = CAT_FIL_MAX; assert(prometidas() == 0); nHome = CAT_FIL_MAX - 1; assert(prometidas() == 1); nHome = 1;
  emSeguro = 1; assert(prometidas() == 0); emSeguro = 0;
  // A vaga sumiu entre a pagina abrir e o aceite: a fileira nova cede, a da pessoa fica.
  daPessoa(4); assert(prometidas() == 2); daPessoa(6); hoAplicar(); assert(Des.nN == 0 && minhas() == 6 && !strcmp(usr[0], "minha_0"));
  // "Sua noite": o filme deixado pela metade não volta como filme inteiro.
  snprintf(aberto.contentId, sizeof aberto.contentId, "%s", itens[0].imdb); snprintf(aberto.tipo, sizeof aberto.tipo, "movie");
  aberto.durSeg = 9000; aberto.posSeg = 6600; aberto.lastWatchedMs = (long long)time(NULL) * 1000;
  assert(noMontarAte(1, 300) == 2 && !strcmp(Nt.b[0][0].t.imdb, itens[0].imdb) && Nt.nOp[1] == 3);
  for (int j = 0; j < Nt.nOp[1]; j++) assert(strcmp(Nt.b[1][j].t.imdb, itens[0].imdb));
  puts("sense_home_vagas: ok"); return 0;
}
