// Ordered trails: versioned Wikidata CC0 catalog, actual watched history.
#include "trilhas.h"
#include "ajustes.h"
#include "artemetahub.h"
#include "botoes.h"
#include "catalogo.h"
#include "conquistasdados.h"
#include "corviva.h"
#include "idioma.h"
#include "ponteiro.h"
#include "tex_cache.h"
#include "text.h"
#include "visto.h"
#include "jornadatexto.h"
#include "padrao_nuvio.h"
// Testes que ligam so esta tela.
__attribute__((weak)) int diario_n_titulos(int perfil) { (void)perfil; return 0; }
__attribute__((weak)) int diario_titulo_i(int perfil, int i, DiarioTitulo *t) { (void)perfil; (void)i; (void)t; return 0; }
__attribute__((weak)) unsigned diario_geracao(int perfil) { (void)perfil; return 0; }
__attribute__((weak)) int diario_nome(const char *id, char *t, size_t tt, int *ano, char *p, size_t tp) { (void)id; (void)t; (void)tt; (void)ano; (void)p; (void)tp; return 0; }
__attribute__((weak)) const char *nota_filme(const char *imdb, int campo) { (void)imdb; (void)campo; return 0; }
__attribute__((weak)) const NotaFicha *nota_filme_ficha(const char *imdb) { (void)imdb; return 0; }
#define NV_ESCALA_TELA_ATIVA
#include "escala.h"
#include <stdio.h>
#include <string.h>

// Interface abaixo de 100%: a pagina inteira na tela virtual (1920 / fator), como em
// conquistas.c. O nome fica preso ao topo, os cartazes ao pe, e o filme entre os dois.
static float trFator(void) { float k = gfx_escala_txt(); return k < 1.0f ? k : 1.0f; }
#define TR_ANC(v) ((v) / trFator())             // fica no mesmo pixel real
#define Q_W TR_ANC(1920.0f)
#define Q_H TR_ANC(1080.0f)
#define MG TR_ANC(96.0f)
#define TOPO_DY (TR_ANC(52.0f) - 52.0f)
#define PE_DY (TR_ANC(960.0f) - 960.0f)
#define MEIO_DY ((TOPO_DY + PE_DY) * .5f)
#define FICHA_X (MG + 340.0f)
#define CARD_W 136.0f
#define PASSO_X ((Q_W - 2 * MG + 22) / VISIVEIS)   // 350 em 100%: cartaz e, ao lado, por que ele esta na lista
#define VISIVEIS 5

enum { B_VOLTAR = 1, B_RETOMAR, B_BADGE, B_VER, B_VISTO, P_PASSO0 = 100 };
static int aberto, foco, passo, primeiro, nvistos, pedidoTitulo, quer, sobreTitulo;
static const CqTrilha *tr;
static unsigned char visto[CQ_TRILHA_MAX];
static float ox, oy;

int trilhas_aberta(void) { return aberto; }
int trilhas_foco(void) { return foco; }
const char *trilhas_titulo(void) { return tr ? tr->nome : ""; }
int trilhas_passo(void) { return tr ? passo : -1; }
int trilhas_passos(void) { return tr ? tr->n : 0; }
int trilhas_total(void) { return trilhas_passos(); }
int trilhas_vistos(void) { return nvistos; }
int trilhas_primeiro_visivel(void) { return primeiro; }
void trilhas_teste_esquecer(void) {
  aberto = sobreTitulo = pedidoTitulo = quer = nvistos = primeiro = 0;
  foco = B_VOLTAR; passo = -1; tr = NULL;
}
static int reler(void) {
  int n = cqd_trilha_vistos(tr, visto, CQ_TRILHA_MAX);
  nvistos = 0;
  for (int i = 0; i < n; i++) nvistos += visto[i];
  return cqd_trilha_proximo(tr, visto, n);
}
static void enquadrar(void) {
  if (passo < primeiro) primeiro = passo;
  if (passo >= primeiro + VISIVEIS) primeiro = passo - VISIVEIS + 1;
}
int trilhas_abrir(const char *chave) {
  const CqTrilha *nova = cqd_trilha_buscar(chave);
  if (!nova || nova->n < 1 || nova->n > CQ_TRILHA_MAX) return 0;
  tr = nova;
  passo = reler();
  if (passo < 0) passo = tr->n - 1;
  aberto = 1; pedidoTitulo = quer = sobreTitulo = primeiro = 0;
  foco = P_PASSO0 + passo; enquadrar();
  return 1;
}
int trilhas_abrir_titulo(const char *imdb, const char *tipo) {
  const CqTrilha *ts[1];
  if (!cqd_trilhas_de(imdb, tipo, ts, 1) || !trilhas_abrir(ts[0]->id)) return 0;
  for (int i = 0; i < tr->n; i++) if (!strcmp(tr->p[i].imdb, imdb)) { passo = i; break; }
  foco = P_PASSO0 + passo; enquadrar();
  return 1;
}
int trilhas_pediu_titulo(CqPasso *dst) {
  if (!pedidoTitulo || !tr || !dst) return 0;
  *dst = tr->p[passo]; pedidoTitulo = 0; return 1;
}
void trilhas_voltar_do_titulo(void) {
  if (!sobreTitulo || !tr) return;
  sobreTitulo = 0; aberto = 1; reler(); enquadrar();
}
int trilhas_pediu_conquistas(char *chave, size_t tam) {
  if (!quer || !tr || !chave || !tam) return 0;
  snprintf(chave, tam, "trilha:%s", tr->id); quer = 0; return 1;
}
static void abrir_titulo(void) { pedidoTitulo = sobreTitulo = 1; aberto = 0; }
static void ok(void) {
  if (foco == B_VOLTAR) { aberto = 0; return; }
  if (foco == B_BADGE) { quer = 1; aberto = 0; return; }
  if (foco == B_RETOMAR) {
    int proximo = reler();
    if (proximo >= 0) passo = proximo;
    enquadrar(); abrir_titulo(); return;
  }
  if (foco == B_VISTO) {
    const char *id = tr->p[passo].imdb;
    int novo = !visto[passo];
    if (!visto_titulo(id, "movie", NULL, 0, novo, visto_destinos())) return;
    cat_historico_definir_id(id, "movie", novo);
    cqd_atualizar_local(); reler(); return;
  }
  if (foco == B_VER || foco >= P_PASSO0) abrir_titulo();
}
static void focar(int id, int b) {
  (void)b; foco = id;
  if (id >= P_PASSO0) { passo = id - P_PASSO0; enquadrar(); }
}
static void ativar(int id, int b) { focar(id, b); ok(); }
void trilhas_evento(const SDL_Event *e) {
  if (!aberto || !e || e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) { aberto = 0; return; }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat) { ok(); return; }
  if (foco >= P_PASSO0) {
    if (k == SDLK_LEFT && passo > 0) passo--;
    else if (k == SDLK_RIGHT && passo + 1 < tr->n) passo++;
    else if (k == SDLK_UP) { foco = B_VER; return; }
    foco = P_PASSO0 + passo; enquadrar(); return;
  }
  if (k == SDLK_DOWN) { foco = P_PASSO0 + passo; return; }
  static const int LINHA[] = {B_VER, B_VISTO, B_RETOMAR, B_BADGE};
  int i = 0;
  while (i < 3 && LINHA[i] != foco) i++;
  if (k == SDLK_LEFT && i > 0) foco = LINHA[i - 1];
  else if (k == SDLK_RIGHT && i < 3) foco = LINHA[i + 1];
}
static GfxRect em(float x, float y, float w, float h) { return (GfxRect){ox+x,oy+y,w,h}; }
static void texto(TxtEstilo est, const char *s, float x, float y, float w, unsigned tok) {
  TxtLinha l = txt_linha_corta_bruta(est, s, 255, 255, 255, 255, w);
  txt_desenhar_tom(l, ox+x, oy+y, GFX_TOK_RGB(tok), GFX_TOK_A(tok));
}
static void alvo(GfxRect r, int id) { ponteiro_alvo(r.x,r.y,r.w,r.h,focar,ativar,id,0); }
static float botao(float x, float y, const char *rotulo, const char *icone, int id) {
  float f = pn_vivo(&foco, id, foco == id);
  GfxRect r = em(x, y, id == B_VER ? pn_botao_w(rotulo, icone) : pn_abre_w(rotulo, icone, PN_ACAO_H, f), PN_ACAO_H);
  if (id == B_VER) pn_botao(r, rotulo, icone, f, 1); else pn_abre(r, rotulo, icone, f, 1);
  alvo(r, id);
  return x + r.w + 12;
}
static unsigned assina(void) {
  float c[3];
  ajustes_acento(&c[0], &c[1], &c[2]);
  for (int i = 0; i < 3; i++) c[i] += (1 - c[i]) * .42f;
  return pn_rgb(c, 255);
}
static void razao(const char *nome, const char *s, float y) {
  texto(PN_TXT(BODY_L_STRONG), nome, FICHA_X, y, 700, assina());
  txt_bloco_corta_bruto(PN_TXT(BODY_L), s, GFX_TOK_BYTES(NV_C_GLASS_FG), ox + FICHA_X, oy + y + 32, 660, 30, .88f, 3);
}
int trilhas_poster(const CqPasso *p, char *url, size_t tam) {
  CatItem ci={0};
  if (!p || !url || !tam) return 0;
  cat_copiar_por_id(p->imdb,"movie",&ci);
  snprintf(ci.imdb,sizeof ci.imdb,"%s",p->imdb);
  arte_metahub_preencher(&ci);
  snprintf(url,tam,"%s",ci.poster);
  return url[0]!=0;
}
static void arte(GfxRect r, const char *url, float a) {
  GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
  float raio = pn_cartaz_raio(r.w) / r.h;
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_INFO), 1);
  if (!t) { float l = r.w * .3f; gfx_icone((GfxRect){r.x + (r.w - l) * .5f, r.y + (r.h - l) * .5f, l, l}, "aj_clapperboard", .45f, .47f, .50f, 1); return; }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, raio, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0;
}
static void cartao(int i) {
  const CqPasso *p = &tr->p[i];
  float x = MG + (i - primeiro) * PASSO_X, f = pn_vivo(&passo, i, foco == P_PASSO0 + i);
  GfxRect r = em(x, 756 + PE_DY, CARD_W, CARD_W * 1.5f), g = pn_maior(r, 7, 10.5f, f);
  char url[NV_ARTE_URL_MAX], b[24];
  trilhas_poster(p, url, sizeof url);
  gfx_sombra_caixa_sob(g, pn_cartaz_raio(g.w), 0, 6 + 12 * f, 16 + 22 * f, NV_C_PN_SOMBRA_LARGA, .5f + .5f * pn_luz(f));
  if (f > .004f) { GfxRect fio = pn_maior(g, 2, 2, 1); gfx_cor(fio, (pn_cartaz_raio(g.w) + 2) / fio.h, 1, 1, 1, .85f * pn_luz(f)); }
  arte(g, url, visto[i] || i == passo ? 1 : .62f);
  float tx = x + CARD_W + 18, w = PASSO_X - CARD_W - 40;
  float y = 760 + PE_DY + txt_bloco_corta_bruto(PN_TXT(BODY_L_STRONG), p->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), ox + tx, oy + 760 + PE_DY, w, 27, .72f + .28f * pn_luz(f), 3);
  snprintf(b, sizeof b, "%d", p->ano);
  texto(PN_TXT(LABEL_S), b, tx, y + 4, w, NV_C_GLASS_FG_66);
  if (visto[i]) { unsigned c = assina(); gfx_icone(em(tx, y + 34, 20, 20), "aj_check", GFX_TOK_RGB(c), 1); }
  alvo(r, P_PASSO0 + i);
}
void trilhas_desenhar(Uint32 agora) {
  (void)agora;
  if (!aberto || !tr) return;
  const CqPasso *p = &tr->p[passo];
  char url[NV_ARTE_URL_MAX], b[320];
  int internacional = strcmp(tr->id, "oscar-melhor-filme") != 0;
  float ant = gfx_escala();
  gfx_escala_sair(trFator());
  ox=(NV_TELA_W-Q_W)*.5f; oy=(NV_TELA_H-Q_H)*.5f;
  gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,GFX_TOK_RGB(ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL),1);
  snprintf(b, sizeof b, "https://images.metahub.space/background/medium/%s/img", p->imdb);
  corviva_definir(b, CORVIVA_DETALHE);         // o botao em foco leva a cor da cena
  GLuint cena = tex_obter_hero(b);
  if (cena) {
    static const float LP[] = {0, .45f, 1}, PP[] = {0, .62f, 1};
    unsigned base = (ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL) & ~255u;
    const unsigned lado[3] = {base | 242, base | 200, base | 70}, pe[3] = {base | 110, base | 235, base | 255};
    GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
    gfx_tex_aspect_atual = tex_aspecto(b);
    gfx_rect(tela, cena, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, 1);
    gfx_tex_aspect_atual = 0;
    gfx_degrade(tela, 0, 1, 3, LP, lado);
    gfx_degrade(tela, 0, 0, 3, PP, pe);
  }
  const char *nome = internacional ? i18n("Oscar de Melhor Filme Internacional") : i18n("Os vencedores do Oscar de Melhor Filme");
  TxtEstilo hero = F00_TXT(DISPLAY);              // o nome grande e o do filme
  texto(hero, nome, MG, 52 + TOPO_DY, 1200, NV_C_GLASS_FG);
  snprintf(b, sizeof b, i18n("%d de %d vistos"), nvistos, tr->n);
  texto(PN_TXT(BODY_L), b, MG + fminf(1200, (float)txt_largura(hero, nome)) + 22, 68 + TOPO_DY, 360, NV_C_GLASS_FG_66);
  texto(PN_TXT(SECTION), jortxt_jornada(CACA_TRILHA, 0, tr->id), MG, 110 + TOPO_DY, 1400, NV_C_GLASS_FG_66);

  // O filme escolhido: o que e, por que esta aqui e o que ele tem com a pessoa.
  trilhas_poster(p, url, sizeof url);
  arte(em(MG, 196 + MEIO_DY, 300, 450), url, 1);
  texto(F00_TXT(HERO), p->titulo, FICHA_X, 190 + MEIO_DY, 1100, NV_C_GLASS_FG);
  const NotaFicha *c = nota_filme_ficha(p->imdb);
  snprintf(b, sizeof b, i18n("Filme %d de %d"), passo + 1, tr->n);
  snprintf(b + strlen(b), sizeof b - strlen(b), " · %d%s%s", p->ano, c && c->direcao[0] ? " · " : "", c ? c->direcao : "");
  if (c && c->minutos) snprintf(b + strlen(b), sizeof b - strlen(b), " · %d h %02d", c->minutos / 60, c->minutos % 60);
  texto(PN_TXT(SECTION), b, FICHA_X, 260 + MEIO_DY, 1100, NV_C_GLASS_FG_66);
  const char *por = jortxt_porque(tr->id, p->imdb), *voce = jortxt_para_voce(p->imdb);
  float y = 318 + MEIO_DY;
  if (por) { razao(i18n("Por que está aqui"), por, y); y += 140; }
  if (!voce && nota_filme(p->imdb, NOTA_ANTES)) razao(i18n("Bom saber"), nota_filme(p->imdb, NOTA_ANTES), y);
  else if (voce) razao(i18n("Para você"), voce, y);
  float x = botao(FICHA_X, 590 + MEIO_DY, i18n("Assistir"), "aj_play", B_VER);
  x = botao(x, 590 + MEIO_DY, i18n(visto[passo] ? "Desmarcar como assistido" : "Marcar como visto"), "aj_check", B_VISTO);
  x = botao(x, 590 + MEIO_DY, i18n("Próximo não visto"), "aj_arrow-right", B_RETOMAR);
  botao(x, 590 + MEIO_DY, i18n("Ver o cristal"), "aj_award", B_BADGE);

  for (int i=primeiro;i<tr->n && i<primeiro+VISIVEIS;i++) cartao(i);
  // Aquece os proximos cartazes depois dos visiveis.
  for (int i=primeiro+VISIVEIS;i<tr->n && i<primeiro+VISIVEIS+3;i++) {
    trilhas_poster(&tr->p[i],url,sizeof url);
    tex_obter_larg(url,CARD_W);
  }
  gfx_escala_sair(ant);
}
