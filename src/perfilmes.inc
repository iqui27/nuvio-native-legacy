// Fluxo 07 · O PERFIL (pranchas n3uK4X, VzyO3, U4dzAH, ebn2H), SOBRE VOCE
// (qYeMp), MAPA (KPzGD) e AMIGOS (by8QN). Incluido por src/perfil.c, que cuida
// de carregar o mes, dos estados e dos pedidos ao roteador.
//
// Tudo o que a pessoa viu vira luz: o mes e a fita de cartazes, a jornada
// acende os filmes que ja tem e os cristais guardam o que foi ganho.
#include "f07_fita.h"
#include "f07_jornada.h"
#include "notasfilmes.h"

__attribute__((weak)) void conquistas_desenhar_cristal(float x, float y, float lado, int fam, int nivel, float a) {
  (void)x; (void)y; (void)lado; (void)fam; (void)nivel; (void)a;
}
__attribute__((weak)) int conquistas_cristais(int fam[3], int nivel[3]) { (void)fam; nivel[0] = nivel[1] = nivel[2] = 0; return 0; }
__attribute__((weak)) const NotaFicha *nota_filme_ficha(const char *imdb) { (void)imdb; return 0; }
__attribute__((weak)) const char *nota_decada(int ano) { (void)ano; return 0; }

#define PM_TOPO_N     4
#define PM_CARTAO_Y 734.0f
#define PM_CARTAO_H 235.0f
#define PM_BTN_H     64.0f

static struct {
  Fita f;
  unsigned ger;
  int perfil;
  NvMola ergue[FITA_MAX];                 // 0 na fita, 1 com a fita em foco
  NvMola chega;
  F07Cena cena;
  char cenaUrl[NV_ARTE_URL_MAX], cenaId[64];
  int fam[3], nivel[3], nCristais;
  unsigned crGen;
  int crValido;
  int jor;                                // a jornada em andamento, -1 sem
  float dt;
} PM;

// O Diario desta TV pode nao ter o mes e a conta ter: as estatisticas valem como mes cheio.
static int pmSoNumeros(void) {
  return !PM.f.n && temDados && dados.ano == mesSelAno && dados.mes == mesSelMes && (dados.filmes > 0 || dados.episodios > 0);
}
static int pmVazio(void) { return !PM.f.n && !pmSoNumeros() && estado != PERFIL_ESTADO_CARREGANDO && !errosBloqueantesEstado(estado); }

static void pmDados(void) {
  unsigned g = diario_geracao(0) ^ (diario_dono_geracao() << 16);
  if (PM.perfil != perfis_ativo() || PM.ger != g || PM.f.ano != mesSelAno || PM.f.mes != mesSelMes) {
    int era = PM.f.ano * 12 + PM.f.mes;
    PM.perfil = perfis_ativo(); PM.ger = g;
    fita_carregar(&PM.f, mesSelAno, mesSelMes);
    PM.cenaId[0] = PM.cenaUrl[0] = 0;
    if (era != mesSelAno * 12 + mesSelMes) { PM.chega = nv_mola(0, NV_MV_CHEGAR); nv_mola_vai(&PM.chega, 1, NV_MV_CHEGAR); }
  }
  // A cena do mes: o que a pessoa mais viu, ou o ultimo cartaz da fita.
  if (!PM.cenaId[0]) {
    const char *id = temDados && dados.nDestaques > 0 ? dados.destaques[0].id : PM.f.n ? PM.f.v[PM.f.n - 1].e.id : "";
    if (id[0]) {
      snprintf(PM.cenaId, sizeof PM.cenaId, "%s", id);
      f07_cena_achar(id, NULL, PM.cenaUrl, sizeof PM.cenaUrl, NULL, 0);
      if (temDados && dados.nDestaques > 0 && dados.destaques[0].backdrop[0] && strcmp(dados.destaques[0].backdrop, dados.destaques[0].poster))
        snprintf(PM.cenaUrl, sizeof PM.cenaUrl, "%s", dados.destaques[0].backdrop);
    }
  }
  g = caca_revisao() ^ (g << 7);
  if (PM.crValido && PM.crGen == g) return;
  PM.crGen = g; PM.crValido = 1;
  PM.nCristais = conquistas_cristais(PM.fam, PM.nivel);
  // A jornada que esta mais perto do proximo cristal.
  PM.jor = -1;
  for (int i = 0, melhor = 1 << 20; i < caca_n(); i++) {
    CacaInfo ci;
    int prox = 0, falta;
    if (!caca_info(i, &ci) || !ci.total || ci.vistos >= ci.total) continue;
    falta = f07_jor_falta(ci.vistos, ci.total, &prox) * 4 + (ci.vistos == 0);
    if (falta < melhor) { melhor = falta; PM.jor = i; }
  }
}

// ------------------------------------------------------------------- controles
static void pmBotao(GfxRect r, const char *rot, const char *ico, const char *num, float f, float a) {
  float x = r.x + 26.0f, t = anim_mistura(243.0f, (float)ajustes_tinta_foco(), f) / 255.0f;
  gfx_transformar(r.x + r.w * .5f, r.y + r.h * .5f, 1.0f + (NV_MV_FOCO_BOTAO - 1.0f) * f, 0, 0);
  if (f < .995f) corTok(r, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1 - f));
  if (f > .005f) plrui_pilula_foco(r, a * f);
  if (ico) { gfx_icone((GfxRect){ x, r.y + (r.h - 24.0f) * .5f, 24.0f, 24.0f }, ico, t, t, t, a); x += 36.0f; }
  escreverFoco(papelBodyL(), rot, NV_C_GLASS_FG, f, x, r.y + (r.h - 28.0f) * .5f, 0, a);
  if (num && num[0]) escreverFoco(papelCap(), num, NV_C_GLASS_FG_66, f, x + 12.0f + (float)txt_largura_familia(papelBodyL(), rot, txt_fonte_interface()), r.y + (r.h - 22.0f) * .5f, 0, a);
  gfx_sem_transformar();
}
static float pmBotaoW(const char *rot, const char *ico, const char *num) {
  return 52.0f + (ico ? 36.0f : 0) + (float)txt_largura_familia(papelBodyL(), rot, txt_fonte_interface()) +
         (num && num[0] ? 12.0f + (float)txt_largura_familia(papelCap(), num, txt_fonte_interface()) : 0);
}

static void pmTopoRotulo(int i, const char **rot, const char **ico, char *num, size_t tam) {
  static const char *const R[PM_TOPO_N] = { "Sobre você", "Amigos", "Travas", "Celulares" };
  static const char *const I[PM_TOPO_N] = { "aj_chart-column", "aj_users", "aj_lock", "aj_smartphone" };
  int n = 0;
  *rot = i18n(R[i]); *ico = I[i];
  num[0] = 0;
  if (i == 1) n = socialvis_n_amigos();
  else if (i == 2) n = travasPerfilCount();
  else if (i == 3) {
    static CompDispositivo v[COMP_MAX_DISPOSITIVOS];
    int m = sessao_logada() ? companion_dispositivos(v, COMP_MAX_DISPOSITIVOS) : 0;
    for (int k = 0; k < m; k++) n += v[k].online;
    if (n) { snprintf(num, tam, i18n("%d online agora"), n); return; }
  }
  if (n) snprintf(num, tam, "%d", n);
}

static void pmTopoAgir(int i) {
  ponteiro_ocultar();
  if (i == 0) { assegurarSobre(); pagAtual = 1; focoZ2 = Z2_HORA; }
  else if (i == 1) { pagAtual = 3; pmAmigo = 0; pmAmigoLinha = 0; }
  else if (i == 2) { emTravas = 1; travaui_perfil_entrar(); }
  else if (!sessao_logada()) pedirLogin = 1;
  else { companionAberto = 1; companionui_abrir_gerenciar(); }
}

static void pmCartaoAgir(int i) {
  ponteiro_ocultar();
  if (i == 0) { if (PM.jor >= 0) pedirJornada = PM.jor + 1; else pedirCaca = 1; }
  else if (i == 1) pedirConquistas = 1;
  else if (pmVazio()) { pagAtual = 3; pmAmigo = 0; pmAmigoLinha = 0; }
  else pedirPessoa = 1;
}

static int pmVazios(void) { return trakt_ativo() ? 2 : 3; }
static int pmVazioBotao(int i) { return i && trakt_ativo() ? 2 : i; }   // 0 filme, 1 Trakt, 2 Letterboxd
static void pmVazioAgir(int i) {
  ponteiro_ocultar();
  if (i == 0) perfil_fechar();                 // de volta a Home, onde estao os filmes
  else if (pmVazioBotao(i) == 1) pedirTrakt = 1;
  // Letterboxd: o arquivo sai do celular, entao o caminho e conectar um.
  else if (!sessao_logada()) pedirLogin = 1;
  else { companionAberto = 1; companionui_abrir_gerenciar(); }
}

static void ptrPmTopo(int i, int b) { (void)b; focoZ1 = Z1_TOPO; topoIdx = i; pmTopoAgir(i); }
static void ptrPmCartao(int i, int b) { (void)b; focoZ1 = Z1_CARTAO; cartaoIdx = i; pmCartaoAgir(i); }
static void ptrPmFita(int i, int b) { (void)i; (void)b; focoZ1 = Z1_FITA; pedirDiario = 1; ponteiro_ocultar(); }
static void ptrPmVazio(int i, int b) { (void)b; focoZ1 = Z1_VAZIO; vazioIdx = i; pmVazioAgir(i); }
static void ptrPmMes(int d, int b) {
  (void)b;
  focoZ1 = Z1_MES;
  if (d < 0 || !mesNoLimite(mesSelAno, mesSelMes)) carregarMesSelecionado(mesSelAno, mesSelMes + d, 1);
}

static void eventoVisaoGeral(SDL_Keycode k, int ok, int voltar) {
  int dx = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0, vazio = pmVazio();
  int temTentar = errosBloqueantesEstado(estado) || estado == PERFIL_ESTADO_STALE;
  FocoZ1 meio = vazio ? Z1_VAZIO : Z1_FITA;
  if (voltar) { perfil_fechar(); return; }
  switch (focoZ1) {
    case Z1_TOPO:
      if (dx) { if (topoIdx + dx < 0) sair = 1; else if (topoIdx + dx < PM_TOPO_N) topoIdx += dx; }
      else if (k == SDLK_DOWN) focoZ1 = Z1_MES;
      else if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; }
      else if (ok) pmTopoAgir(topoIdx);
      break;
    case Z1_MES:
      if (dx) { if (dx < 0 || !mesNoLimite(mesSelAno, mesSelMes)) { ptrPmMes(dx, 0); focoZ1 = Z1_MES; } }
      else if (k == SDLK_UP) focoZ1 = Z1_TOPO;
      else if (k == SDLK_DOWN || ok) focoZ1 = temTentar ? Z1_TENTAR : meio;
      break;
    case Z1_TENTAR:
      if (k == SDLK_LEFT) sair = 1;
      else if (k == SDLK_UP) focoZ1 = Z1_MES;
      else if (k == SDLK_DOWN) focoZ1 = PM.f.n ? Z1_FITA : Z1_CARTAO;
      else if (ok) clickTentar(0, 0);
      break;
    case Z1_FITA:
      if (k == SDLK_LEFT) sair = 1;
      else if (k == SDLK_UP) focoZ1 = temTentar ? Z1_TENTAR : Z1_MES;
      else if (k == SDLK_DOWN) focoZ1 = Z1_CARTAO;
      else if (ok) ptrPmFita(0, 0);
      break;
    case Z1_VAZIO:
      if (dx) { if (vazioIdx + dx < 0) sair = 1; else if (vazioIdx + dx < pmVazios()) vazioIdx += dx; }
      else if (k == SDLK_UP) focoZ1 = Z1_MES;
      else if (k == SDLK_DOWN) focoZ1 = Z1_CARTAO;
      else if (ok) pmVazioAgir(vazioIdx);
      break;
    case Z1_CARTAO:
      if (dx) { if (cartaoIdx + dx < 0) sair = 1; else if (cartaoIdx + dx < 3) cartaoIdx += dx; }
      else if (k == SDLK_UP) focoZ1 = PM.f.n ? Z1_FITA : temTentar ? Z1_TENTAR : vazio ? Z1_VAZIO : Z1_MES;
      else if (ok) pmCartaoAgir(cartaoIdx);
      break;
  }
}

// ------------------------------------------------------------------- movimento
static void pmPasso(float dt, int red) {
  int foco = pagAtual == 0 && focoZ1 == Z1_FITA && hubComFoco();
  PM.dt = dt;
  if (!PM.chega.w) { PM.chega = nv_mola(0, NV_MV_CHEGAR); nv_mola_vai(&PM.chega, 1, NV_MV_CHEGAR); }
  nv_mola_anda(&PM.chega, dt, red);
  // A fita sobe em onda, do lado de onde a pessoa costuma olhar: o mais novo.
  for (int i = PM.f.n - 1, k = 0; i >= 0; i--, k++) {
    NvMola *m = &PM.ergue[i];
    if (!m->w) *m = nv_mola(0, NV_MV_FOCO);
    float antes = k ? PM.ergue[i + 1].x : 1;
    int vai = foco && (!k || antes > .16f);
    nv_mola_vai(m, vai, vai ? NV_MV_FOCO : NV_MV_DESFOCO);
    nv_mola_anda(m, dt, red);
  }
}

// --------------------------------------------------------------------- desenho
static float pmChega(int ordem, float *dy) {
  float u = anim_clamp((PM.chega.x - .1f * (float)ordem) / (1 - .1f * (float)ordem), 0, 1);
  *dy = NV_MV_ENTRA_Y * (1 - u);
  return u;
}

static void pmCabecalho(float a) {
  const ContaPerfil *cp = perfis_item_ativo();
  const char *nm = cp && cp->nome[0] ? cp->nome : dados.nome[0] ? dados.nome : i18n("Perfil");
  float x = PF_PAGE_X + 96.0f;
  char num[64];
  desenharAvatarDisco((GfxRect){ PF_PAGE_X, 56.0f, 72.0f, 72.0f }, perfis_ativo(), cp && cp->avatarUrl[0] ? cp->avatarUrl : dados.avatar, nm, 1, a);
  x += escreverTokBruta(papelDisplay(), nm, NV_C_GLASS_FG, x, 69.0f, 420.0f, a) + 44.0f;
  for (int i = 0; i < PM_TOPO_N; i++) {
    const char *rot, *ico;
    pmTopoRotulo(i, &rot, &ico, num, sizeof num);
    GfxRect r = { x, 60.0f, pmBotaoW(rot, ico, num), PM_BTN_H };
    pmBotao(r, rot, ico, num, foco_vivo(&topoIdx, i, focoZ1 == Z1_TOPO && topoIdx == i && hubComFoco()), a);
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmTopo, i, 0);
    x += r.w + 12.0f;
  }
}

static void pmMes(Uint32 agora, float a) {
  char s[200], e[80];
  float dy, u = pmChega(0, &dy), f = foco_vivo(&mesSelMes, 0, focoZ1 == Z1_MES && hubComFoco());
  const char *mes = mesCapNome(mesSelMes);
  int carrega = loadingMenos200ms(agora) || skeletonAtivo(agora) || estado == PERFIL_ESTADO_CARREGANDO, ano = 0, m0 = 0;
  float x = PF_PAGE_X, w = (float)txt_largura_familia(papelMetric(), mes, txt_fonte_interface());
  tempoAtualYM(&ano, &m0);
  if (f > .005f) {
    // O mes em foco e um seletor: a placa abre em volta dele e as setas aparecem.
    GfxRect r = { x - 26.0f, 178.0f + dy, w + 148.0f, 112.0f };
    float ar, ag, ab, t = (float)ajustes_tinta_foco() / 255.0f;
    acento(&ar, &ag, &ab);
    gfx_cor(r, 34.0f / r.h, ar, ag, ab, a * f);
    gfx_icone((GfxRect){ r.x + r.w - 106.0f, r.y + 38.0f, 36.0f, 36.0f }, "pl_chevron-left", t, t, t, a * f);
    gfx_icone((GfxRect){ r.x + r.w - 56.0f, r.y + 38.0f, 36.0f, 36.0f }, "pl_chevron-right", t, t, t, a * f * (mesNoLimite(mesSelAno, mesSelMes) ? .3f : 1));
  }
  escreverFoco(papelMetric(), mes, NV_C_GLASS_FG, f, x - 5.0f, 178.0f + dy, 0, a * u);
  alvoHub(x, 178.0f, w * .5f, 112.0f, NULL, ptrPmMes, -1, 0);
  alvoHub(x + w * .5f, 178.0f, w * .5f + 100.0f, 112.0f, NULL, ptrPmMes, 1, 0);
  if (mesSelAno != ano) {
    snprintf(s, sizeof s, "%d", mesSelAno);
    escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_66, x + w + 24.0f + 130.0f * f, 236.0f + dy, 0, a * u);
  }

  u = pmChega(1, &dy);
  int erroB = errosBloqueantesEstado(estado), velho = estado == PERFIL_ESTADO_STALE;
  if (erroB || velho) {
    if (velho) formatarTempoAtras(syncEpochAtivo, s, sizeof s);
    else snprintf(s, sizeof s, "%s", erro[0] ? i18n(erro) : i18n("Não foi possível carregar seu Perfil"));
    gfx_icone((GfxRect){ x, 312.0f + dy, 28.0f, 28.0f }, "aj_cloud-off", GFX_TOK_RGB(NV_C_STATUS_YELLOW), a * u);
    x += 44.0f + escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_88, x + 44.0f, 308.0f + dy, 1000.0f, a * u) + 24.0f;
    const char *rot = i18n("Tentar de novo");
    GfxRect r = { x, 294.0f + dy, pmBotaoW(rot, NULL, NULL), PM_BTN_H };
    pmBotao(r, rot, NULL, NULL, foco_vivo(&mesSelMes, 1, focoZ1 == Z1_TENTAR && hubComFoco()), a * u);
    alvoHub(r.x, r.y, r.w, r.h, NULL, clickTentar, 0, 0);
    return;
  }
  if (carrega) snprintf(s, sizeof s, "%s", i18n("Carregando…"));
  else if (!PM.f.n && !pmSoNumeros()) snprintf(s, sizeof s, "%s", i18n("O primeiro filme acende o mês."));
  else {
    int filmes = PM.f.n ? PM.f.filmes : dados.filmes, eps = PM.f.n ? PM.f.episodios : dados.episodios;
    int dias = PM.f.n ? PM.f.diasAtivos : dados.diasAtivosMes;
    s[0] = 0;
    if (filmes == 1) snprintf(s, sizeof s, i18n("%d filme"), 1);
    else if (filmes) snprintf(s, sizeof s, i18n("%d filmes"), filmes);
    if (eps == 1) snprintf(e, sizeof e, i18n("%d episódio"), 1);
    else snprintf(e, sizeof e, i18n("%d episódios"), eps);
    if (eps) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", s[0] ? " · " : "", e);
    if (dias == 1) snprintf(e, sizeof e, "%s", i18n("1 dia"));
    else snprintf(e, sizeof e, i18n("%d dias"), dias);
    if (dias) snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", e);
  }
  escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_88, x, 308.0f + dy, 1400.0f, a * u);
}

static void pmFita(Uint32 agora, float a) {
  static FitaPos p[FITA_MAX];
  float riscos[31], dy, u = pmChega(2, &dy), pe, w, ultimo = -100;
  int nr, em = focoZ1 == Z1_FITA && hubComFoco();
  float f = foco_vivo(&PM.f, 0, em), x = PF_PAGE_X;
  a *= u;
  float tw = escreverTokBruta(papelDisplay(), i18n("Diário"), NV_C_GLASS_FG, x, 392.0f + dy, 0, a);
  if (PM.f.n) escreverTokBruta(papelBodyL(), i18n("OK anda pelo mês"), NV_C_GLASS_FG_88, x + tw + 22.0f, 406.0f + dy, 0, a * (.35f + .65f * f));
  if (!PM.f.n) {
    // Sem nada ainda: o mes inteiro apagado, com hoje mais alto.
    int carrega = skeletonAtivo(agora), hoje = 0, ano, mes;
    float vao = 12.0f, pw = (FITA_W - vao * (float)(PM.f.dias - 1)) / (float)PM.f.dias, k = carrega ? t9AlfaEsq(agora) : 1;
    tempoAtualYM(&ano, &mes);
    if (ano == mesSelAno && mes == mesSelMes) hoje = fita_dia(atualEpoch());
    for (int d = 1; d <= PM.f.dias; d++, x += pw + vao) {
      int h = d == hoje && !carrega;
      GfxRect r = { x - (h ? 14 : 0), 500.0f - (h ? 26 : 0) + dy, pw + (h ? 28 : 0), 112.0f + (h ? 26 : 0) };
      corTok(r, 8.0f / r.h, h ? (ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON) : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * k);
      if (h) {
        const char *s = i18n("Hoje");
        escreverTokBruta(papelCap(), s, NV_C_GLASS_FG, r.x + (r.w - (float)txt_largura_familia(papelCap(), s, txt_fonte_interface())) * .5f, 624.0f + dy, 0, a);
      }
    }
    return;
  }
  w = fita_hub(&PM.f, p, riscos, &nr);
  pe = FITA_HUB_Y + FITA_HUB_PW * 1.5f;
  if (hubComFoco() && f > .005f && !PM.cenaUrl[0]) {   // a luz atras da fita: ela inteira e um botao
    float ar, ag, ab;
    acento(&ar, &ag, &ab);
    gfx_luz_canto((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, NV_TELA_W * .5f, pe - 70.0f, 900.0f, ar, ag, ab, .16f * f * a);
  }
  for (int i = 0; i < nr; i++) fita_risco(riscos[i], pe + dy, a);
  for (int i = 0; i < PM.f.n; i++) {
    float e = PM.ergue[i].x, cw = w * (1 + .10f * e), h = cw * 1.5f;
    GfxRect r = { p[i].cx - cw * .5f, pe - h - 8.0f * e + dy, cw, h };
    fita_cartaz(r, PM.f.v[i].poster, .80f + .20f * anim_clamp(e, 0, 1), .5f * e, a);
    // Um numero por dia, e so quando cabe.
    if (i && PM.f.v[i - 1].dia == PM.f.v[i].dia) continue;
    int fim = i, aprox = fita_aprox(&PM.f.v[i]);
    char s[16];
    while (fim + 1 < PM.f.n && PM.f.v[fim + 1].dia == PM.f.v[i].dia) aprox &= fita_aprox(&PM.f.v[++fim]);
    snprintf(s, sizeof s, aprox ? "~%d" : "%d", PM.f.v[i].dia);
    float tn = (float)txt_largura_familia(papelBody(), s, txt_fonte_interface()), cx = (p[i].cx + p[fim].cx) * .5f;
    if (cx - tn * .5f < ultimo + 10.0f) continue;
    ultimo = cx + tn * .5f;
    escreverTokBruta(papelBody(), s, NV_C_GLASS_FG_66, cx - tn * .5f, pe + 26.0f + dy, 0, a);
  }
  alvoHub(PF_PAGE_X, FITA_HUB_Y, FITA_W, FITA_HUB_PW * 1.5f, NULL, ptrPmFita, 0, 0);
}

// O cartaz de um filme da jornada, mesmo antes de o TMDB responder.
static const char *pmPoster(const CacaFilme *f, char *b, size_t tam) {
  if (f->poster[0]) return f->poster;
  b[0] = 0;
  if (!strncmp(f->imdb, "tt", 2)) snprintf(b, tam, "https://images.metahub.space/poster/medium/%s/img", f->imdb);
  return b;
}

static void pmPlaca(GfxRect r, float f, float a) {
  corTok(r, 28.0f / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1 - f));
  if (f <= .005f) return;
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  gfx_sombra_caixa_sob(r, 28.0f, 0, 14, 34, NV_C_FLOW00_SHADOW, a * f);
  gfx_cor(r, 28.0f / r.h, ar, ag, ab, a * f);
}

static void pmFace(GfxRect r, const char *url, float a) {
  GLuint t = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  float k = url && url[0] ? arte_chega(url, t != 0, SDL_GetTicks()) : 0;
  corTok(r, 14.0f / r.h, NV_C_SOLID_INFO, a);
  if (!t) return;
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_VITRINE, 0, .3f, 0, 14.0f / r.h, 0, 0, 0, a * k);
  gfx_tex_aspect_atual = 0;
}

static void pmCartoes(float a) {
  static const float X[3] = { 96, 952, 1400 }, W[3] = { 832, 424, 424 };
  static const float XV[3] = { 96, 682, 1268 };
  int vazio = pmVazio();
  char s[256], tit[128];
  for (int i = 0; i < 3; i++) {
    float dy, u = pmChega(3 + i, &dy), f = foco_vivo(&cartaoIdx, i, focoZ1 == Z1_CARTAO && cartaoIdx == i && hubComFoco()), esc = 1 + .025f * f;
    GfxRect r = { vazio ? XV[i] : X[i], (vazio ? 850.0f : PM_CARTAO_Y) + dy, vazio ? 556.0f : W[i], vazio ? 150.0f : PM_CARTAO_H };
    float ka = a * u, bx = r.x + 32.0f, by = r.y + r.h - 90.0f;
    CacaInfo ci = {0};
    int tem = i == 0 && PM.jor >= 0 && caca_info(PM.jor, &ci);
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmCartao, i, 0);
    gfx_transformar(r.x + r.w * .5f, r.y + r.h * .5f, esc, 0, -NV_MV_FOCO_LIFT * f);
    pmPlaca(r, f, ka);
    s[0] = 0;
    if (i == 0) {
      snprintf(tit, sizeof tit, "%s", tem ? i18n(ci.nome) : i18n("Começar jornada"));
      if (tem) {
        CacaFilme q;
        int prox = caca_proximo_filme(PM.jor, &q), n = caca_n_filmes(PM.jor), ini = prox > 0 ? prox - 1 : 0;
        if (prox >= 0) {
          snprintf(s, sizeof s, i18n("Próximo: %s"), q.titulo);
          const NotaFicha *c = nota_filme_ficha(q.imdb);
          if (c && c->minutos) { char d[32]; formatarDuracaoMeta(c->minutos, d, sizeof d); snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", d); }
        } else snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
        if (ini > n - 3) ini = n - 3 > 0 ? n - 3 : 0;
        if (!vazio) for (int k = 0; k < 3 && ini + k < n; k++) {
          CacaFilme fl;
          char mh[96];
          int aberto_ = ini + k == prox;
          float pw = aberto_ ? 112.0f : 100.0f;
          if (!caca_filme(PM.jor, ini + k, &fl)) continue;
          GfxRect pr = { r.x + r.w - 372.0f + 116.0f * (float)k + (100.0f - pw) * .5f, r.y + (r.h - pw * 1.5f) * .5f, pw, pw * 1.5f };
          fita_cartaz(pr, pmPoster(&fl, mh, sizeof mh), fl.visto ? 1 : aberto_ ? .8f : .4f, .4f, ka);
        }
      } else snprintf(s, sizeof s, "%s", i18n("Coleções e sagas"));
    } else if (i == 1) {
      snprintf(tit, sizeof tit, "%s", i18n("Cristais"));
      snprintf(s, sizeof s, i18n("%d de %d"), PM.nCristais, 18);
      if (!vazio) {
        int q = PM.nivel[2] ? 3 : PM.nivel[1] ? 2 : 1;
        for (int k = 0; k < q; k++)
          conquistas_desenhar_cristal(r.x + r.w - 32.0f - 88.0f * (float)(q - k), r.y + 28.0f, 84.0f, PM.fam[q - 1 - k], PM.nivel[q - 1 - k], ka);
      }
    } else if (vazio) {
      snprintf(tit, sizeof tit, "%s", i18n("Adicionar amigo"));
      snprintf(s, sizeof s, "%s", i18n("Indicações aparecem aqui"));
    } else {
      int q = 0;
      float px = r.x + 32.0f;
      snprintf(tit, sizeof tit, "%s", i18n("Encontrar uma pessoa"));
      snprintf(s, sizeof s, "%s · %s", i18n("Diretor"), i18n("Música"));
      for (int k = 0; k < caca_n() && q < 4; k++) {
        CacaInfo c2;
        if (!caca_info(k, &c2) || !caca_tipo_pessoa(c2.tipo) || !c2.foto[0]) continue;
        pmFace((GfxRect){ px, r.y + 28.0f, 80.0f, 96.0f }, c2.foto, ka);
        px += 90.0f; q++;
      }
      if (!q) {
        float t = anim_mistura(243.0f, (float)ajustes_tinta_foco(), f) / 255.0f;
        gfx_icone((GfxRect){ px, r.y + 40.0f, 56.0f, 56.0f }, "aj_search", t, t, t, ka * .8f);
      }
    }
    float tw = r.w - 64.0f - (i == 0 && tem && !vazio ? 372.0f : 0);
    if (vazio) {                         // no vazio o cristal apagado mostra o que se ganha
      if (i < 2) conquistas_desenhar_cristal(r.x + 32.0f, r.y + 33.0f, 84.0f, i ? CQ_FAM_PREMIO : CQ_FAM_TRILHA, 0, ka);
      else { float t = anim_mistura(243.0f, (float)ajustes_tinta_foco(), f) / 255.0f; gfx_icone((GfxRect){ r.x + 50.0f, r.y + 51.0f, 48.0f, 48.0f }, "aj_users", t, t, t, ka); }
      bx = r.x + 144.0f; by = r.y + 42.0f; tw = r.w - 176.0f;
    }
    escreverFoco(papelTitle(), tit, NV_C_GLASS_FG, f, bx, by, tw, ka);
    escreverFoco(papelBodyL(), s, NV_C_GLASS_FG_66, f, bx, by + 40.0f, tw, ka);
    gfx_sem_transformar();
  }
}

static void pmBotoesVazio(float a) {
  float x = PF_PAGE_X, dy, u = pmChega(3, &dy);
  for (int i = 0; i < pmVazios(); i++) {
    static const char *const ROT[] = { "Escolher algo para ver", "Trazer meu histórico do Trakt", "Importar do Letterboxd" };
    static const char *const ICO[] = { "aj_play", "aj_refresh-cw", "aj_smartphone" };
    const char *rot = i18n(ROT[pmVazioBotao(i)]), *ico = ICO[pmVazioBotao(i)];
    GfxRect r = { x, 700.0f + dy, pmBotaoW(rot, ico, NULL), PM_BTN_H };
    pmBotao(r, rot, ico, NULL, foco_vivo(&vazioIdx, i, focoZ1 == Z1_VAZIO && vazioIdx == i && hubComFoco()), a * u);
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmVazio, i, 0);
    x += r.w + 14.0f;
  }
}

static void pmHub(Uint32 agora, float a) {
  pmCabecalho(a);
  pmMes(agora, a);
  pmFita(agora, a);
  if (pmVazio()) pmBotoesVazio(a);
  if (!skeletonAtivo(agora)) pmCartoes(a);
}

// ------------------------------------------------------------------ sobre voce
static void pmTitulo(const char *pagina, const char *frase, const char *apoio, float a) {
  float dy, u = pmChega(0, &dy);
  escreverTokBruta(papelDisplay(), pagina, NV_C_GLASS_FG_66, PF_PAGE_X, 62.0f + dy, 900.0f, a * u);
  u = pmChega(1, &dy);
  escreverTokBruta(papelHero(), frase, NV_C_GLASS_FG, PF_PAGE_X, 126.0f + dy, 1480.0f, a * u);
  escreverTokBruta(papelTitle(), apoio, NV_C_GLASS_FG_66, PF_PAGE_X, 196.0f + dy, 1480.0f, a * u);
}

// Rosto cheio: a foto, ou a cor da pessoa com a inicial.
static void pmRosto(GfxRect r, int cor, const char *url, const char *nome, float a) {
  GLuint t = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  uint32_t c = corDoPerfil(cor);
  gfx_rect(r, 0, GFX_DISCO, 0, 0, 0, 0, GFX_TOK_RGB(c), a);
  gfx_rect(r, 0, GFX_BRILHO_TOPO, 0, 1, 0, .5f, 1, 1, 1, .14f * a);
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0;
    return;
  }
  char ini[8] = "";
  size_t k = nome && nome[0] ? 1 : 0;
  while (k && k < 4 && ((unsigned char)nome[k] & 0xC0u) == 0x80u) k++;
  snprintf(ini, sizeof ini, "%.*s", (int)k, nome ? nome : "");
  int grande = r.w > 120;
  TxtLinha l = txt_linha_bruta(grande ? papelMetric() : papelTitle(), ini, 255, 255, 255, 255);
  if (l.tex) txt_desenhar_alpha(l, r.x + (r.w - (float)l.w) * .5f, r.y + (r.h - (float)l.h) * .5f, a);
}

static void ptrPmModo(int m, int b) { (void)b; focoZ2 = Z2_HORA; horaModo = m; }
static void ptrPmSono(int i, int b) { (void)b; sonoIdx = i; sonoPedido = sobreDados.sonos[i]; pedirSono = 1; ponteiro_ocultar(); }

static void pmHoras(GfxRect r, float a) {
  static const char *DIAS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
  static const char *MODOS[3] = { "Tudo", "Filmes", "Séries" };
  const int (*mat)[24] = horaModo == 1 ? sobreDados.relogioFilmes : horaModo == 2 ? sobreDados.relogioSeries : sobreDados.relogio;
  int maxV = horaMaxV[horaModo], pico = horaPicoDia[horaModo];
  float ar, ag, ab, f = foco_vivo(&segIdx, 4, focoZ2 == Z2_HORA && hubComFoco()), gx = r.x + 104.0f, gy = r.y + 26.0f, x = r.x;
  acento(&ar, &ag, &ab);
  corTok(r, 28.0f / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1 - f));
  if (f > .005f) {
    gfx_sombra_caixa_sob(r, 28.0f, 0, 14, 34, NV_C_FLOW00_SHADOW, a * f);
    corTok(r, 28.0f / r.h, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * f);
  }
  for (int d = 0; d < 7; d++) {
    escreverTokBruta(papelCap(), i18n(DIAS[d]), d == pico && maxV ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, r.x + 28.0f, gy + 5.0f + 42.0f * (float)d, 70.0f, a);
    for (int h = 0; h < 24; h++) {
      GfxRect c = { gx + 41.0f * (float)h, gy + 42.0f * (float)d, 34.0f, 34.0f };
      int v = maxV > 0 ? mat[d][h] : 0;
      // A grade acende da esquerda para a direita, como uma noite passando.
      float onda = anim_clamp(PM.chega.x * 2.2f - (float)h / 20.0f, 0, 1);
      if (v) gfx_cor(c, .22f, ar, ag, ab, (.26f + .74f * (float)v / (float)maxV) * a * onda);
      else corTok(c, .22f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_INFO, a * .7f);
    }
  }
  for (int h = 0; h < 24; h += 6) {
    struct tm t;
    char s[32];
    memset(&t, 0, sizeof t);
    t.tm_hour = h;
    hora_tela(s, sizeof s, &t);
    escreverTokBruta(papelCap(), s, NV_C_GLASS_FG_66, gx + 41.0f * (float)h, gy + 302.0f, 160.0f, a);
  }
  // Tudo, filmes ou series: ← → com a grade em foco.
  for (int m = 2, k = 0; m >= 0; m--, k++) {
    const char *s = i18n(MODOS[m]);
    float w = (float)txt_largura_familia(papelBody(), s, txt_fonte_interface()) + 36.0f;
    x = k ? x - w - 8.0f : r.x + r.w - w;
    GfxRect c = { x, r.y - 60.0f, w, 46.0f };
    if (m == horaModo) corTok(c, .5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
    escreverTokBruta(papelBody(), s, m == horaModo ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, x + 18.0f, c.y + 11.0f, 0, a);
    alvoHub(c.x, c.y, c.w, c.h, NULL, ptrPmModo, m, 0);
  }
}

static void pmCores(float y, float a) {
  int idi = ajustes_idioma(), hoje = 0, ano = 0;
  float x = PF_PAGE_X;
  tempoAtualYM(&ano, &hoje);
  escreverTokBruta(papelTitle(), i18n("Ano em cores"), NV_C_GLASS_FG, x, y, 900.0f, a);
  for (int m = 1; m <= 12; m++, x += 95.0f) {
    uint32_t c = 0;
    for (int i = 0; i < sobreDados.nCores; i++) {
      time_t q = (time_t)sobreDados.cores[i].quando;
      struct tm t;
      if (localtime_r(&q, &t) && t.tm_mon + 1 == m) c = sobreDados.cores[i].cor;
    }
    int agoraM = m == hoje;
    GfxRect r = { x, y + 52.0f - (agoraM ? 14 : 0), 84.0f, 118.0f + (agoraM ? 14 : 0) };
    if (c) {
      gfx_cor(r, 14.0f / r.h, (float)((c >> 16) & 255) / 255, (float)((c >> 8) & 255) / 255, (float)(c & 255) / 255, a);
      gfx_rect(r, 0, GFX_BRILHO_TOPO, 0, 1, 0, 14.0f / r.h, 1, 1, 1, .10f * a);
    } else corTok(r, 14.0f / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
    const char *s = idioma_mes_curto(idi, m - 1);
    escreverTokBruta(papelCap(), s, agoraM ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, x + (84.0f - (float)txt_largura_familia(papelCap(), s, txt_fonte_interface())) * .5f, y + 184.0f, 0, a);
  }
}

static void pmSobre(float a) {
  static const char *DIAS_N[7] = { "Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado" };
  static const char *DIAS_C[7] = { "domingo", "segunda", "terça", "quarta", "quinta", "sexta", "sábado" };
  char frase[160], apoio[200], s[200];
  int maxV = horaMaxV[horaModo], d = horaPicoDia[horaModo], h = horaPicoHora[horaModo], ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
  float dy, u, x = 1320.0f, y;
  assegurarSobre();
  if (maxV > 0 && d >= 0 && h >= 0) {
    struct tm t;
    char hs[32];
    memset(&t, 0, sizeof t);
    t.tm_wday = d; t.tm_hour = h;
    hora_tela(hs, sizeof hs, &t);
    snprintf(frase, sizeof frase, "%s, %s", i18n(DIAS_N[d]), hs);
    if (maxV == 1) snprintf(apoio, sizeof apoio, i18n("Seu pico é %s por volta de %s (1 sessão)"), i18n(DIAS_C[d]), hs);
    else snprintf(apoio, sizeof apoio, i18n("Seu pico é %s por volta de %s (%d sessões)"), i18n(DIAS_C[d]), hs, maxV);
  } else {
    snprintf(frase, sizeof frase, "%s", i18n("Horários das sessões"));
    snprintf(apoio, sizeof apoio, "%s", i18n("Sem horários confirmados neste recorte ainda."));
  }
  pmTitulo(i18n("Sobre você"), frase, apoio, a);
  u = pmChega(2, &dy);
  pmHoras((GfxRect){ PF_PAGE_X, 266.0f + dy, 1130.0f, 372.0f }, a * u);
  u = pmChega(3, &dy);
  pmCores(690.0f + dy, a * u);

  u = pmChega(3, &dy);
  escreverTokBruta(papelTitle(), i18n("Com quem você assiste"), NV_C_GLASS_FG, x, 266.0f + dy, 504.0f, a * u);
  y = 322.0f + dy;
  int np = sobreDados.nParceiros < 2 ? sobreDados.nParceiros : 2;
  if (!np) txt_bloco_corta_bruto(papelBody(), i18n("Sessões confirmadas com outros perfis da casa aparecem aqui."), GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, 504.0f, 28.0f, a * u * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  for (int i = 0; i < np; i++, y += 96.0f) {
    const PerfilParceiro *p = &sobreDados.parceiros[i];
    pmRosto((GfxRect){ x, y, 72.0f, 72.0f }, p->perfil + 1, "", p->nome, a * u);
    escreverTokBruta(papelTitle(), p->nome, NV_C_GLASS_FG, x + 92.0f, y + 6.0f, 400.0f, a * u);
    if (p->sessoes == 1) snprintf(s, sizeof s, "%s", i18n("1 sessão"));
    else snprintf(s, sizeof s, i18n("%d sessões"), p->sessoes);
    escreverTokBruta(papelBody(), s, NV_C_GLASS_FG_66, x + 92.0f, y + 40.0f, 400.0f, a * u);
  }

  u = pmChega(4, &dy);
  escreverTokBruta(papelTitle(), i18n("Onde você pegou no sono"), NV_C_GLASS_FG, x, 546.0f + dy, 504.0f, a * u);
  y = 602.0f + dy;
  if (!ns) txt_bloco_corta_bruto(papelBody(), i18n("Quando confirmar que dormiu, a retomada aparece aqui."), GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, 504.0f, 28.0f, a * u * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  for (int i = 0; i < ns; i++, y += 126.0f) {
    const PerfilSono *q = &sobreDados.sonos[i];
    static char url[2][NV_ARTE_URL_MAX], dono[2][64];
    char rot[24] = "", m[80];
    GfxRect r = { x - 16.0f, y - 10.0f, 536.0f, 124.0f };
    float f = foco_vivo(&sonoIdx, i, focoZ2 == Z2_SONO && sonoIdx == i && hubComFoco());
    if (strcmp(dono[i], q->id)) { snprintf(dono[i], sizeof dono[i], "%s", q->id); f07_cena_achar(q->id, NULL, url[i], sizeof url[i], NULL, 0); }
    if (f > .005f) pmPlaca(r, f, a * u * f);
    pmFace((GfxRect){ x, y, 184.0f, 104.0f }, url[i], a * u);
    escreverFoco(papelBodyL(), q->titulo, NV_C_GLASS_FG, f, x + 206.0f, y + 16.0f, 300.0f, a * u);
    if (q->dormiuSeg > 0) dormiu_rotulo(q->dormiuSeg, rot, sizeof rot);
    snprintf(m, sizeof m, i18n("dormiu em %s"), rot[0] ? rot : "?");
    if (q->e) snprintf(s, sizeof s, "S%d · E%d · %s", q->t, q->e, m); else snprintf(s, sizeof s, "%s", m);
    escreverFoco(papelCap(), s, NV_C_GLASS_FG_66, f, x + 206.0f, y + 52.0f, 300.0f, a * u);
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmSono, i, 0);
  }
  { const char *rot = i18n("Mapa de Descobertas");
    GfxRect r = { x, 884.0f + dy, pmBotaoW(rot, "aj_compass", NULL), PM_BTN_H };
    pmBotao(r, rot, "aj_compass", NULL, foco_vivo(&mapaDados, 0, focoZ2 == Z2_MAPA && hubComFoco()), a * u);
    alvoHub(r.x, r.y, r.w, r.h, NULL, clickMapaAbrir, 0, 0); }
}

static void eventoSobreVoce(SDL_Keycode k, int ok, int voltar) {
  int ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
  if (voltar) { pagAtual = 0; focoZ1 = Z1_TOPO; topoIdx = 0; return; }
  if (focoZ2 == Z2_HORA) {
    if (k == SDLK_LEFT) { if (horaModo > 0) horaModo--; else sair = 1; }
    else if (k == SDLK_RIGHT) { if (horaModo < 2) horaModo++; else { focoZ2 = ns ? Z2_SONO : Z2_MAPA; sonoIdx = 0; } }
    else if (k == SDLK_DOWN) { focoZ2 = ns ? Z2_SONO : Z2_MAPA; sonoIdx = 0; }
    else if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; }
  } else if (focoZ2 == Z2_SONO) {
    if (k == SDLK_UP) { if (sonoIdx > 0) sonoIdx--; else focoZ2 = Z2_HORA; }
    else if (k == SDLK_DOWN) { if (sonoIdx + 1 < ns) sonoIdx++; else focoZ2 = Z2_MAPA; }
    else if (k == SDLK_LEFT) focoZ2 = Z2_HORA;
    else if (ok && sonoIdx < ns) ptrPmSono(sonoIdx, 0);
  } else {
    if (k == SDLK_UP) { focoZ2 = ns ? Z2_SONO : Z2_HORA; sonoIdx = ns ? ns - 1 : 0; }
    else if (k == SDLK_LEFT) focoZ2 = Z2_HORA;
    else if (ok) clickMapaAbrir(0, 0);
  }
}

// ------------------------------------------------------------------------ mapa
// Um filme para abrir cada decada ainda apagada: classicos conhecidos, com o
// IMDb conferido na mesma tabela das Notas.
static const struct { const char *imdb, *titulo; int ano; } PM_PORTA[CQD_DECADAS] = {
  { "tt0018578", "Wings", 1927 }, { "tt0024216", "King Kong", 1933 }, { "tt0034583", "Casablanca", 1942 },
  { "tt0047396", "Rear Window", 1954 }, { "tt0062622", "2001: A Space Odyssey", 1968 }, { "tt0068646", "The Godfather", 1972 },
  { "tt0083658", "Blade Runner", 1982 }, { "tt0110912", "Pulp Fiction", 1994 }, { "tt0172495", "Gladiator", 2000 },
  { "tt0816692", "Interstellar", 2014 }, { "tt15398776", "Oppenheimer", 2023 }
};
static void ptrPmDecada(int k, int b) {
  (void)b;
  if (k == mapaDecIdx && !mapaDados.decadaQtd[k]) { snprintf(pedidoTitulo, sizeof pedidoTitulo, "%s", PM_PORTA[k].imdb); ponteiro_ocultar(); }
  mapaDecIdx = k; mapaDecEscolhido = 1;
}

static void pmMapa(float a) {
  char s[240], apoio[200], url[NV_ARTE_URL_MAX];
  float dy, u;
  int q = mapaDados.decadaQtd[mapaDecIdx], ano = CQD_DECADA_INI + mapaDecIdx * 10;
  assegurarSobre();
  if (mapaTot == 1) snprintf(s, sizeof s, "%s", i18n("1 título")); else snprintf(s, sizeof s, i18n("%d títulos"), mapaTot);
  { const int N[3] = { mapaDados.decadas, mapaDados.paises, mapaDados.idiomas };
    static const char *const ROT[3] = { "décadas", "países", "idiomas" };
    apoio[0] = 0;
    for (int i = 0; i < 3; i++)          // so o que a TV sabe contar
      if (N[i] > 1) snprintf(apoio + strlen(apoio), sizeof apoio - strlen(apoio), "%s%d %s", apoio[0] ? " · " : "", N[i], i18n(ROT[i])); }
  pmTitulo(i18n("Mapa de Descobertas"), s, apoio, a);
  for (int passe = 0; passe < 2; passe++)
    for (int k = 0; k < CQD_DECADAS; k++) {
      if ((k == mapaDecIdx) != passe) continue;
      int n = mapaDados.decadaQtd[k], pilha = n > 0 ? (n >= 24 ? 5 : n >= 15 ? 4 : n >= 8 ? 3 : n >= 4 ? 2 : n >= 2 ? 1 : 0) : 0;
      float f = foco_vivo(mapaDados.decadaQtd, k, k == mapaDecIdx && hubComFoco()), w = 141.0f * (1 + .19f * f), pe = 692.0f;
      u = pmChega(k < 8 ? k / 2 : 4, &dy);
      GfxRect r = { PF_PAGE_X + 157.0f * (float)k + (141.0f - w) * .5f, pe - w * 1.5f + dy, w, w * 1.5f };
      // A pilha cresce com o que a pessoa viu daquela decada.
      for (int i = pilha; i > 0; i--) {
        GfxRect c = { r.x, r.y - 30.0f * (float)i * anim_clamp(PM.chega.x * 1.6f - .1f * (float)i, 0, 1), r.w, 90.0f };
        gfx_sombra_caixa_sob(c, 12.0f, 0, -4, 12, NV_C_FLOW00_SHADOW, a * u * .6f);
        corTok(c, 12.0f / c.h, NV_C_SOLID_SEG_ON, a * u);
        gfx_rect(c, 0, GFX_BRILHO_TOPO, 0, 1, 0, 12.0f / c.h, 1, 1, 1, .14f * a * u);
      }
      if (n && mapaPosters[k][0][0]) snprintf(url, sizeof url, "%s", mapaPosters[k][0]);
      else snprintf(url, sizeof url, "https://images.metahub.space/poster/medium/%s/img", PM_PORTA[k].imdb);
      fita_cartaz(r, url, n ? 1 : .32f + .5f * f, f, a * u);
      snprintf(s, sizeof s, "%d", CQD_DECADA_INI + 10 * k);
      escreverTokBruta(papelTitle(), s, n || k == mapaDecIdx ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, PF_PAGE_X + 157.0f * (float)k, 708.0f + dy, 0, a * u);
      if (!n) snprintf(s, sizeof s, "%s", i18n("Ainda não"));
      else if (n == 1) snprintf(s, sizeof s, "%s", i18n("1 título"));
      else snprintf(s, sizeof s, i18n("%d títulos"), n);
      escreverTokBruta(papelCap(), s, NV_C_GLASS_FG_66, PF_PAGE_X + 157.0f * (float)k, 744.0f + dy, 145.0f, a * u);
      alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmDecada, k, 0);
    }
  u = pmChega(4, &dy);
  if (!q) snprintf(s, sizeof s, i18n("Comece por %s"), PM_PORTA[mapaDecIdx].titulo);
  else if (mapaDados.decadaEx[mapaDecIdx][1][0]) snprintf(s, sizeof s, "%s, %s", mapaDados.decadaEx[mapaDecIdx][0], mapaDados.decadaEx[mapaDecIdx][1]);
  else if (mapaDados.decadaEx[mapaDecIdx][0][0]) snprintf(s, sizeof s, "%s", mapaDados.decadaEx[mapaDecIdx][0]);
  else snprintf(s, sizeof s, i18n("Seus anos %d"), ano);
  escreverTokBruta(papelDisplay(), s, NV_C_GLASS_FG, PF_PAGE_X, 822.0f + dy, 1700.0f, a * u);
  const char *nd = nota_decada(ano);
  if (nd) txt_bloco_corta_bruto(papelTitle(), nd, GFX_TOK_BYTES(NV_C_GLASS_FG), PF_PAGE_X, 880.0f + dy, 1500.0f, 38.0f, a * u * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  else if (!q) { snprintf(s, sizeof s, "%d", PM_PORTA[mapaDecIdx].ano); escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_66, PF_PAGE_X, 880.0f + dy, 400.0f, a * u); }
}

static void eventoMapaCheio(SDL_Keycode k, int ok, int voltar) {
  if (voltar) { pagAtual = 1; focoZ2 = Z2_MAPA; return; }
  if (k == SDLK_LEFT) { if (mapaDecIdx > 0) { mapaDecIdx--; mapaDecEscolhido = 1; } else sair = 1; }
  else if (k == SDLK_RIGHT) { if (mapaDecIdx + 1 < CQD_DECADAS) { mapaDecIdx++; mapaDecEscolhido = 1; } }
  else if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; }
  else if (ok) ptrPmDecada(mapaDecIdx, 0);
}

// ---------------------------------------------------------------------- amigos
// Os rostos primeiro; o que a pessoa em foco esta vendo vira a tela.
#define PM_AMIGOS 6
static int pmAmigos(void) { int n = socialvis_n_amigos(); return n > PM_AMIGOS ? PM_AMIGOS : n; }
static void pmAmigoAgir(int i) {
  const SvAmigo *am = i < pmAmigos() ? socialvis_amigo(i) : NULL;
  ponteiro_ocultar();
  if (am && am->id[0]) { snprintf(dId, sizeof dId, "%s", am->id); pedirAmigo = 1; }
  else pessoas_abrir();
}
static void pmAmigoBotao(int i) { ponteiro_ocultar(); if (i == 0) pedirGrupo = 1; else if (i == 1) pessoas_abrir(); else pessoas_abrir_perfil(); }
static void ptrPmAmigo(int i, int b) { (void)b; pmAmigoLinha = 0; pmAmigo = i; pmAmigoAgir(i); }
static void ptrPmAmigoBtn(int i, int b) { (void)b; pmAmigoLinha = 1; pmAmigoBtn = i; pmAmigoBotao(i); }

static const char *pmAmigosCena(void) {
  const SvAmigo *am = pmAmigo < pmAmigos() ? socialvis_amigo(pmAmigo) : NULL;
  return am && am->nTit > 0 ? am->tit[0].arte : "";
}

static void pmAmigosTela(float a) {
  int n = pmAmigos();
  if (pmAmigo > n) pmAmigo = n;
  const SvAmigo *am = pmAmigo < n ? socialvis_amigo(pmAmigo) : NULL;
  char frase[260], apoio[200] = "";
  float dy, u, passo = n + 1 > 6 ? 250.0f : 290.0f;
  if (am && am->nTit > 0) {
    snprintf(frase, sizeof frase, "%s · %s", am->nome, am->tit[0].titulo);
    socialvis_status(&am->tit[0], apoio, sizeof apoio);
  } else if (am) { snprintf(frase, sizeof frase, "%s", am->nome); snprintf(apoio, sizeof apoio, "%s", i18n("Nada por aqui ainda")); }
  else if (n) { snprintf(frase, sizeof frase, "%s", i18n("Adicionar amigo")); snprintf(apoio, sizeof apoio, "%s", i18n("Indicações aparecem aqui")); }
  else { snprintf(frase, sizeof frase, "%s", i18n("Nenhum amigo ainda")); snprintf(apoio, sizeof apoio, "%s", i18n("Indicações aparecem aqui")); }
  pmTitulo(i18n("Amigos"), frase, apoio, a);
  for (int i = 0; i <= n; i++) {
    const SvAmigo *p = i < n ? socialvis_amigo(i) : NULL;
    float f = foco_vivo(&pmAmigo, i, pmAmigoLinha == 0 && pmAmigo == i && hubComFoco()), d = 180.0f * (1 + (NV_MV_FOCO_ROSTO - 1) * f);
    float cx = PF_PAGE_X + 105.0f + passo * (float)i, cy = 434.0f;
    const char *nome = p ? p->nome : i18n("Adicionar amigo");
    char st[120] = "";
    u = pmChega(2 + (i < 4 ? i : 4) / 2, &dy);
    GfxRect r = { cx - d * .5f, cy - d * .5f + dy, d, d };
    if (f > .01f) gfx_sombra_caixa_sob(r, d * .5f, 0, 18, 40, NV_C_FLOW00_SHADOW, a * u * f);
    if (p) pmRosto(r, i + 2, p->avatar, p->nome, a * u);
    else {
      corTok(r, .5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * u);
      gfx_icone((GfxRect){ cx - 26.0f, cy - 26.0f + dy, 52.0f, 52.0f }, "aj_plus", GFX_TOK_RGB(NV_C_GLASS_FG), a * u);
    }
    if (p && p->agora) gfx_cor((GfxRect){ r.x + d * .80f, r.y + d * .80f, 26.0f, 26.0f }, .5f, GFX_TOK_RGB(NV_C_STATUS_GREEN), a * u);
    float w = fminf((float)txt_largura_familia(papelTitle(), nome, txt_fonte_interface()), passo - 30.0f);
    GfxRect pl = { cx - w * .5f - 20.0f, 566.0f + dy, w + 40.0f, 50.0f };
    if (f > .005f) plrui_pilula_foco(pl, a * u * f);
    escreverFoco(papelTitle(), nome, NV_C_GLASS_FG, f, pl.x + 20.0f, pl.y + 8.0f, w + 4.0f, a * u);
    if (p && p->nTit > 0) snprintf(st, sizeof st, "%s", p->tit[0].titulo);
    w = fminf((float)txt_largura_familia(papelBody(), st, txt_fonte_interface()), passo - 24.0f);
    escreverTokBruta(papelBody(), st, NV_C_GLASS_FG_66, cx - w * .5f, 628.0f + dy, passo - 20.0f, a * u);
    alvoHub(r.x, r.y, d, d + 80.0f, NULL, ptrPmAmigo, i, 0);
  }
  static const char *const R[3] = { "Assistir juntos agora", "Pedidos", "Quem pode te encontrar" };
  static const char *const I[3] = { "aj_users", "aj_user-plus", "aj_eye" };
  float x = PF_PAGE_X;
  u = pmChega(4, &dy);
  for (int i = 0; i < 3; i++) {
    const char *rot = i18n(R[i]);
    GfxRect r = { x, 760.0f + dy, pmBotaoW(rot, I[i], NULL), PM_BTN_H };
    pmBotao(r, rot, I[i], NULL, foco_vivo(&pmAmigoBtn, i, pmAmigoLinha == 1 && pmAmigoBtn == i && hubComFoco()), a * u);
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmAmigoBtn, i, 0);
    x += r.w + 14.0f;
  }
}

static void eventoAmigos(SDL_Keycode k, int ok, int voltar) {
  int dx = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0, *i = pmAmigoLinha ? &pmAmigoBtn : &pmAmigo, n = pmAmigoLinha ? 3 : pmAmigos() + 1;
  if (voltar) { pagAtual = 0; focoZ1 = Z1_TOPO; topoIdx = 1; return; }
  if (dx) { if (*i + dx < 0) sair = 1; else if (*i + dx < n) *i += dx; }
  else if (k == SDLK_DOWN) pmAmigoLinha = 1;
  else if (k == SDLK_UP) { if (pmAmigoLinha) pmAmigoLinha = 0; else if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; }
  else if (ok) { if (pmAmigoLinha) pmAmigoBotao(pmAmigoBtn); else pmAmigoAgir(pmAmigo); }
}

// ------------------------------------------------------------------- o conjunto
static void pmCena(float a) {
  const char *url = PM.cenaUrl;
  if (pagAtual == 3) url = pmAmigosCena();
  else if (pagAtual || pmVazio() || estado == PERFIL_ESTADO_CARREGANDO) url = "";
  f07_cena_desenhar(&PM.cena, url, 1.0f, PM.dt, a);
}
