// Fluxo 07 · O PERFIL DA CRIANCA (prancha K7sZ3F). Incluido por src/perfil.c.
//
// Sem amigos, travas nem celulares: o mes em cartazes, o cristal que ela esta
// acendendo e tres botoes. Tudo sai do Diario deste perfil; o que nao se sabe
// nao aparece.
#include "f07_jornada.h"

// conquistas.c e conquista.c; os testes do Hub linkam sem eles.
__attribute__((weak)) void conquistas_desenhar_cristal(float x, float y, float lado, int fam, int nivel, float a) {
  (void)x; (void)y; (void)lado; (void)fam; (void)nivel; (void)a;
}

#define PK_BTN_N    3
#define PK_BTN_Y  792.0f
#define PK_BTN_H   60.0f
#define PK_CARTAZ_Y 410.0f
#define PK_CARTAZ_W 196.0f
#define PK_CARTAZ_H 294.0f
static const GfxRect pkCristal = { 1150.0f, 350.0f, 380.0f, 380.0f };
static int pkFoco;

static struct {
  unsigned gen;
  int perfil, falta, fam, nivel, valido;
} pk;

// O cristal da jornada mais perto de subir; sem jornada, o maior que ela ganhou.
static void pkAssegurarCristal(void) {
  unsigned gen = caca_revisao() ^ (diario_geracao(0) << 8) ^ (diario_dono_geracao() << 20);
  CqEstado st;
  if (pk.valido && pk.gen == gen && pk.perfil == perfis_ativo()) return;
  pk.gen = gen; pk.perfil = perfis_ativo(); pk.valido = 1;
  pk.falta = pk.fam = pk.nivel = 0;
  for (int i = 0; i < caca_n(); i++) {
    CacaInfo ci;
    int prox = 0, k;
    if (!caca_info(i, &ci)) continue;
    k = f07_jor_falta(ci.vistos, ci.total, &prox);
    if (!k || (pk.falta && k >= pk.falta)) continue;
    pk.falta = k;
    pk.nivel = f07_jor_nivel(ci.vistos, ci.total);
    pk.fam = ci.tipo == CACA_SAGA || ci.tipo == CACA_TRILHA || ci.tipo == CACA_LISTA_TRAKT || ci.tipo == CACA_TOP_TMDB
                 ? CQ_FAM_TRILHA : CQ_FAM_DIRETOR;
  }
  if (pk.falta) return;
  cqd_carregar(&st);
  for (int i = 0; i < st.n; i++)
    if (st.e[i].nivel > pk.nivel) { pk.nivel = st.e[i].nivel; pk.fam = st.e[i].familia; }
}

static void pkAtivar(int i) {
  ponteiro_ocultar();
  if (i == 0) perfil_fechar();             // de volta a Home, onde estao os filmes dela
  else if (i == 1) pedirConquistas = 1;
  else pedirDiario = 1;
}

static void pkClique(int i, int b) { (void)b; pkFoco = i; pkAtivar(i); }
static void pkFocar(int i, int b) { (void)b; pkFoco = i; }

static void pkEvento(SDL_Keycode k, int ok, int voltar) {
  if (voltar) perfil_fechar();
  else if (k == SDLK_LEFT) { if (pkFoco > 0) pkFoco--; else sair = 1; }
  else if (k == SDLK_RIGHT) { if (pkFoco + 1 < PK_BTN_N) pkFoco++; }
  else if (ok) pkAtivar(pkFoco);
}

static const char *pkChave(void) {
  static const char *const CHAVES[PK_BTN_N] = { "infantil:proximo", "infantil:cristais", "infantil:diario" };
  return CHAVES[pkFoco];
}

static void pkCartaz(GfxRect r, const char *url, float a) {
  GLuint t = tex_obter_larg(url, r.w);
  float k = arte_chega(url, t != 0, SDL_GetTicks());
  gfx_sombra_caixa_sob(r, 14.0f, 0, 14, 30, NV_C_FLOW00_SHADOW, a);
  if (k < 1.0f) corTok(r, 14.0f / r.h, NV_C_SOLID_INFO, a);
  if (!t) return;
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_VITRINE, 0, .5f, 0, 14.0f / r.h, 0, 0, 0, a * k);
  gfx_tex_aspect_atual = 0;
}

// Os dois veus da prancha: o lado do texto e o pe, na cor do fundo.
static void pkVeus(float a) {
  static const float LADO_P[] = { 0, .5f, 1 }, PE_P[] = { 0, .6f, 1 };
  static const float LADO_A[] = { 230, 140, 38 }, PE_A[] = { 0, 217, 255 };
  unsigned base = (ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL) & ~255u, lado[3], pe[3];
  for (int i = 0; i < 3; i++) {
    lado[i] = base | (unsigned)(LADO_A[i] * a + .5f);
    pe[i] = base | (unsigned)(PE_A[i] * a + .5f);
  }
  gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 1, 3, LADO_P, lado);
  gfx_degrade((GfxRect){ 0, 380.0f, NV_TELA_W, NV_TELA_H - 380.0f }, 0, 0, 3, PE_P, pe);
}

static void desenharPerfilKids(Uint32 agora, float a) {
  static const char *const ICONES[PK_BTN_N] = { "aj_play", "aj_star", "aj_book-open" };
  const ContaPerfil *cp = perfis_item_ativo();
  const char *nm = cp && cp->nome[0] ? cp->nome : i18n("Perfil");
  char s[160], apoio[200];
  float x = PF_PAGE_X;
  int tem = temDados && !semDadosEstado(estado), filmes = tem ? dados.filmes : 0, eps = tem ? dados.episodios : 0;
  assegurarPreviasDiary();
  pkAssegurarCristal();

  // A cena do que ela mais viu no mes; os veus seguram o texto. So
  // cena de verdade: um cartaz esticado na tela inteira nao serve.
  if (tem && dados.nDestaques > 0) {
    const PerfilDestaque *h = &dados.destaques[0];
    const DestCache *c = destResolver(0, h, (unsigned)(agora >> 8));
    char cartaz[NV_ARTE_URL_MAX] = "";
    diario_nome(h->id, NULL, 0, NULL, cartaz, sizeof cartaz);
    if (c->art[0] && strcmp(c->art, h->poster) && strcmp(c->art, cartaz)) {
      GLuint t = tex_obter_hero(c->art);
      float k = arte_chega(c->art, t != 0, SDL_GetTicks());
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(c->art);
        gfx_recorte(0, 0, NV_TELA_W, NV_TELA_H);   // a cena vai ate o pe, alem do corpo do Hub
        gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, t, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, a * k);
        gfx_tex_aspect_atual = 0;
        pkVeus(a * k);
        gfx_recorte(0, 0, NV_TELA_W, PF_LIM_Y);
      }
    }
  }

  desenharAvatarDisco((GfxRect){ PF_PAGE_X, 56.0f, 72.0f, 72.0f }, perfis_ativo(), cp ? cp->avatarUrl : "", nm, 1, a);
  escreverTokBruta(papelDisplay(), nm, NV_C_GLASS_FG, 190.0f, 66.0f, 900.0f, a);

  if (loadingMenos200ms(agora) || skeletonAtivo(agora)) snprintf(s, sizeof s, "%s", i18n("Carregando…"));
  else if (filmes == 1) snprintf(s, sizeof s, "%s", i18n("Você viu 1 filme"));
  else if (filmes > 1) snprintf(s, sizeof s, i18n("Você viu %d filmes"), filmes);
  else if (eps == 1) snprintf(s, sizeof s, "%s", i18n("Você viu 1 episódio"));
  else if (eps > 1) snprintf(s, sizeof s, i18n("Você viu %d episódios"), eps);
  else snprintf(s, sizeof s, "%s", i18n("Nada por aqui ainda"));
  escreverTokBruta(papelMetric(), s, NV_C_GLASS_FG, PF_PAGE_X, 186.0f, 1500.0f, a);

  if (!filmes && !eps) snprintf(apoio, sizeof apoio, "%s", i18n("Escolha um filme e ele aparece aqui."));
  else if (pk.falta == 1) snprintf(apoio, sizeof apoio, i18n("%s. Falta 1 filme para mais um cristal."), mesCapNome(mesSelMes));
  else if (pk.falta > 1) snprintf(apoio, sizeof apoio, i18n("%s. Faltam %d filmes para mais um cristal."), mesCapNome(mesSelMes), pk.falta);
  else snprintf(apoio, sizeof apoio, "%s", mesCapNome(mesSelMes));
  escreverTokBruta(papelTitle(), apoio, NV_C_GLASS_FG_88, PF_PAGE_X, 312.0f, 1300.0f, a);

  for (int i = 0; i < nPreviasPosters && i < 3; i++, x += PK_CARTAZ_W + 20.0f)
    pkCartaz((GfxRect){ x, PK_CARTAZ_Y, PK_CARTAZ_W, PK_CARTAZ_H }, previasPosters[i], a);
  { // O lugar do proximo: aceso junto com o botao que o preenche.
    GfxRect r = { x, PK_CARTAZ_Y, PK_CARTAZ_W, PK_CARTAZ_H };
    float f = foco_vivo("infantil:lugar", 0, pkFoco == 0 && hubComFoco()), cr, cg, cb, ca;
    corTok(r, 14.0f / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
    if (f > .01f) corTok(r, 14.0f / r.h, NV_C_GLASS_ROW_FOCUS, a * f);
    tokRgba(NV_C_GLASS_FG_88, &cr, &cg, &cb, &ca);
    gfx_icone((GfxRect){ r.x + 70.0f, r.y + 119.0f, 56.0f, 56.0f }, "aj_plus", cr, cg, cb, ca * a);
    ponteiro_alvo(r.x, r.y, r.w, r.h, pkFocar, pkClique, 0, 0);
  }
  conquistas_desenhar_cristal(pkCristal.x, pkCristal.y, pkCristal.w, pk.fam, pk.nivel, a);

  x = PF_PAGE_X;
  for (int i = 0; i < PK_BTN_N; i++) {
    const char *rot = i18n(i == 0 ? "Escolher o próximo" : i == 1 ? "Meus cristais" : "Diário");
    GfxRect r = { x, PK_BTN_Y, pillBotaoLargura(rot, ICONES[i]), PK_BTN_H };
    pillBotao(r, rot, ICONES[i], pkFoco == i, a);
    ponteiro_alvo(r.x, r.y, r.w, r.h, pkFocar, pkClique, i, 0);
    x += r.w + 14.0f;
  }
}
