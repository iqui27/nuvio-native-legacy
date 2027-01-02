// Fluxo 07 · O PERFIL (pranchas n3uK4X, VzyO3, U4dzAH, ebn2H), SOBRE VOCE
// (qYeMp), MAPA (KPzGD) e AMIGOS (by8QN). Incluido por src/perfil.c, que cuida
// de carregar o mes, dos estados e dos pedidos ao roteador.
//
// Tudo o que a pessoa viu vira luz: o mes e a fita de cartazes, a jornada
// acende os filmes que ja tem e os cristais guardam o que foi ganho.
// O corpo desenha na camada de texto (Interface a 90%); o fundo e a cena nao.
#define NV_TXT_TELA
#include "escala.h"
#include "f07_fita.h"
#include "f07_jornada.h"
#include "notasfilmes.h"
#include "jornadatexto.h"

__attribute__((weak)) void conquistas_desenhar_cristal(float x, float y, float lado, int fam, int nivel, float a) {
  (void)x; (void)y; (void)lado; (void)fam; (void)nivel; (void)a;
}
__attribute__((weak)) int conquistas_cristais(int fam[3], int nivel[3]) { (void)fam; nivel[0] = nivel[1] = nivel[2] = 0; return 0; }
__attribute__((weak)) const NotaFicha *nota_filme_ficha(const char *imdb) { (void)imdb; return 0; }
__attribute__((weak)) const char *nota_decada(int ano) { (void)ano; return 0; }

#undef PF_PAGE_X
#define PF_PAGE_X    ANC(96.0f)
#define PF_TOPO      (ANC(56.0f) - 56.0f)     // o topo fica no mesmo pixel real
#define PM_TOPO_N     4
#define PM_CARTAO_Y 728.0f
#define PM_CARTAO_H 292.0f
#define PM_BTN_H     PN_ACAO_H
#define PM_TOPO_H    PN_FINO_H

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
  int jor, pes;                           // a jornada em andamento e a pessoa mais vista, -1 sem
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
  PM.jor = PM.pes = -1;
  for (int i = 0, melhor = 1 << 20; i < caca_n(); i++) {
    CacaInfo ci;
    int prox = 0, falta;
    if (!caca_info(i, &ci) || !ci.total || ci.vistos >= ci.total) continue;
    falta = f07_jor_falta(ci.vistos, ci.total, &prox) * 4 + (ci.vistos ? 0 : 1 << 16);   // a ja comecada vem sempre antes
    if (falta < melhor) { melhor = falta; PM.jor = i; }
  }
  // A pessoa com mais filmes vistos, fora a que ja esta no cartao da jornada.
  for (int i = 0, mais = -1; i < caca_n(); i++) {
    CacaInfo ci;
    if (i == PM.jor || !caca_info(i, &ci) || !ci.total || !caca_tipo_pessoa(ci.tipo) || ci.vistos <= mais) continue;
    mais = ci.vistos; PM.pes = i;
  }
}

// ------------------------------------------------------------------- controles
static void pmBotao(GfxRect r, const char *rot, const char *ico, const char *num, float f, float a) { pn_pilula(r, rot, ico, num, NV_C_GLASS_FG, 0, 0, f, a); }
static float pmBotaoW(const char *rot, const char *ico, const char *num) { return pn_pilula_w(rot, ico, num, 0); }
static float pmTopoBotaoW(const char *rot, const char *ico, const char *num) { return pn_pilula_w(rot, ico, num, 1); }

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
  else if (PM.pes >= 0) pedirJornada = PM.pes + 1;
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
  *dy = NV_MV_ENTRA_Y * (1 - u) + PF_TOPO;
  return u;
}

static void pmCabecalho(float a) {
  const ContaPerfil *cp = perfis_item_ativo();
  const char *nm = cp && cp->nome[0] ? cp->nome : dados.nome[0] ? dados.nome : i18n("Perfil");
  float x = PF_PAGE_X + 72.0f;
  char num[64];
  desenharAvatarDisco((GfxRect){ PF_PAGE_X, 52.0f + PF_TOPO, 56.0f, 56.0f }, perfis_ativo(), cp && cp->avatarUrl[0] ? cp->avatarUrl : dados.avatar, nm, 1, a);
  x += escreverTokBruta(papelTitle(), nm, NV_C_GLASS_FG, x, 64.0f + PF_TOPO, 420.0f, a) + 32.0f;
  int topo = focoZ1 == Z1_TOPO && hubComFoco() ? topoIdx : -1;
  for (int i = 0; i < PM_TOPO_N; i++) {
    const char *rot, *ico;
    pmTopoRotulo(i, &rot, &ico, num, sizeof num);
    GfxRect r = { x, 58.0f + PF_TOPO, pmTopoBotaoW(rot, ico, num), PM_TOPO_H };
    r.x += pn_lado(&topoIdx, 0, PM_TOPO_N, i, topo);
    pmBotao(r, rot, ico, num, pn_vivo(&topoIdx, i, topo == i), a);
    r.x = x;
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmTopo, i, 0);
    x += r.w + 10.0f;
  }
}

static void pmMes(Uint32 agora, float a) {
  char s[200], e[80];
  float dy, u = pmChega(0, &dy), f = pn_vivo(&mesSelMes, 0, focoZ1 == Z1_MES && hubComFoco());
  const char *mes = mesCapNome(mesSelMes);
  int carrega = loadingMenos200ms(agora) || skeletonAtivo(agora) || estado == PERFIL_ESTADO_CARREGANDO, ano = 0, m0 = 0;
  float x = PF_PAGE_X, w = (float)txt_largura_familia(papelMetric(), mes, txt_fonte_interface());
  tempoAtualYM(&ano, &m0);
  if (f > .005f) {
    // O mes em foco e um seletor: a placa abre em volta dele e as setas aparecem.
    GfxRect r = { x - 44.0f, 150.0f + dy, w + 178.0f, 112.0f };
    float t = GFX_TOK_R(pn_tinta_botao(NV_C_GLASS_FG, 1));
    pn_material(r, 1, 0, f, a);
    gfx_icone((GfxRect){ r.x + r.w - 118.0f, r.y + 38.0f, 36.0f, 36.0f }, "pl_chevron-left", t, t, t, a * f);
    gfx_icone((GfxRect){ r.x + r.w - 68.0f, r.y + 38.0f, 36.0f, 36.0f }, "pl_chevron-right", t, t, t, a * f * (mesNoLimite(mesSelAno, mesSelMes) ? .3f : 1));
  }
  escreverTokBruta(papelMetric(), mes, f > .5f ? pn_tinta_botao(NV_C_GLASS_FG, 1) : NV_C_GLASS_FG, x - 5.0f, 150.0f + dy, 0, a * u);
  alvoHub(x, 150.0f + PF_TOPO, w * .5f, 112.0f, NULL, ptrPmMes, -1, 0);
  alvoHub(x + w * .5f, 150.0f + PF_TOPO, w * .5f + 100.0f, 112.0f, NULL, ptrPmMes, 1, 0);
  if (mesSelAno != ano) {
    snprintf(s, sizeof s, "%d", mesSelAno);
    escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_66, x + w + 24.0f + 130.0f * f, 208.0f + dy, 0, a * u);
  }

  u = pmChega(1, &dy);
  int erroB = errosBloqueantesEstado(estado), velho = estado == PERFIL_ESTADO_STALE;
  if (erroB || velho) {
    if (velho) formatarTempoAtras(syncEpochAtivo, s, sizeof s);
    else snprintf(s, sizeof s, "%s", erro[0] ? i18n(erro) : i18n("Não foi possível carregar seu Perfil"));
    gfx_icone((GfxRect){ x, 266.0f + dy, 28.0f, 28.0f }, "aj_cloud-off", GFX_TOK_RGB(NV_C_PRESSURE_WARN), a * u);
    x += 44.0f + escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_88, x + 44.0f, 262.0f + dy, 1000.0f, a * u) + 24.0f;
    const char *rot = i18n("Tentar de novo");
    GfxRect r = { x, 252.0f + dy, pmBotaoW(rot, NULL, NULL), PM_BTN_H };
    pmBotao(r, rot, NULL, NULL, pn_vivo(&mesSelMes, 1, focoZ1 == Z1_TENTAR && hubComFoco()), a * u);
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
  escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_88, x, 262.0f + dy, 1400.0f, a * u);
}

static void pmFita(Uint32 agora, float a) {
  static FitaPos p[FITA_MAX];
  float riscos[31], dy, u = pmChega(2, &dy), pe, w, ultimo = -100;
  int nr, em = focoZ1 == Z1_FITA && hubComFoco();
  float f = pn_vivo(&PM.f, 0, em), x = PF_PAGE_X;
  a *= u;
  float tw = escreverTokBruta(papelDisplay(), i18n("Diário"), NV_C_GLASS_FG, x, 322.0f + dy, 0, a);
  if (PM.f.n) escreverTokBruta(papelBodyL(), i18n("OK anda pelo mês"), NV_C_GLASS_FG_88, x + tw + 22.0f, 336.0f + dy, 0, a * f);
  if (!PM.f.n) {
    // Sem nada ainda: o mes inteiro apagado, com hoje mais alto.
    int carrega = skeletonAtivo(agora), hoje = 0, ano, mes;
    float vao = 12.0f, pw = (FITA_W - vao * (float)(PM.f.dias - 1)) / (float)PM.f.dias, k = carrega ? t9AlfaEsq(agora) : 1;
    tempoAtualYM(&ano, &mes);
    if (ano == mesSelAno && mes == mesSelMes) hoje = fita_dia(atualEpoch());
    for (int d = 1; d <= PM.f.dias; d++, x += pw + vao) {
      int h = d == hoje && !carrega;
      GfxRect r = { x - (h ? 14 : 0), 420.0f - (h ? 26 : 0) + dy, pw + (h ? 28 : 0), 112.0f + (h ? 26 : 0) };
      corTok(r, 8.0f / r.h, h ? (ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON) : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * k);
      if (h) {
        const char *s = i18n("Hoje");
        escreverTokBruta(papelCap(), s, NV_C_GLASS_FG, r.x + (r.w - (float)txt_largura_familia(papelCap(), s, txt_fonte_interface())) * .5f, 544.0f + dy, 0, a);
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
    escreverTokBruta(papelBody(), s, NV_C_GLASS_FG_66, cx - tn * .5f, pe + 16.0f + dy, 0, a);
  }
  alvoHub(PF_PAGE_X, FITA_HUB_Y + PF_TOPO, FITA_W, FITA_HUB_PW * 1.5f, NULL, ptrPmFita, 0, 0);
}

// O cartaz de um filme da jornada, mesmo antes de o TMDB responder.
static const char *pmPoster(const CacaFilme *f, char *b, size_t tam) {
  if (f->poster[0]) return f->poster;
  b[0] = 0;
  if (!strncmp(f->imdb, "tt", 2)) snprintf(b, tam, "https://images.metahub.space/poster/medium/%s/img", f->imdb);
  return b;
}

static void pmPlaca(GfxRect r, float f, float a) {
  pn_placa(pn_maior(r, 5, 5, f), PN_CARTAO_R, 0, f, a);
}

static void pmFace(GfxRect r, const char *url, float a) {
  GLuint t = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  float k = url && url[0] ? arte_chega(url, t != 0, SDL_GetTicks()) : 0;
  corTok(r, pn_cartaz_raio(r.w) / r.h, NV_C_SOLID_INFO, a);
  if (!t) return;
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_VITRINE, 0, .3f, 0, pn_cartaz_raio(r.w) / r.h, 0, 0, 0, a * k);
  gfx_tex_aspect_atual = 0;
}

// ---- OS CARTOES (JuiBT, tela 1): cada um diz o que e, quanto ja foi e o que vem.
// Parado, so o nome e a conta. Em foco o texto sobe e abre lugar para a explicacao
// e a acao; a placa nao fica branca.
static unsigned pmCartaoCor(void) { return ajustes_vidro() ? NV_C_PANEL : NV_C_SOLID_INFO; }

static int pmArte(GfxRect r, float raio, const char *url, float a) {
  GLuint t = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  float k = url && url[0] ? arte_chega(url, t != 0, SDL_GetTicks()) : 0;
  if (!t) return 0;
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, raio / r.h, 1, 1, 1, a * k);
  gfx_tex_aspect_atual = 0;
  return 1;
}

static void pmVeu(GfxRect r, int horizontal, int n, const float *p, const float *alfa, float a) {
  unsigned c[4], base = pmCartaoCor() & ~255u;
  for (int i = 0; i < n && i < 4; i++) c[i] = base | (unsigned)(255 * alfa[i] * a + .5f);
  gfx_degrade(r, PN_CARTAO_R, horizontal, n, p, c);
}

static GfxRect pmCartaoFundo(GfxRect r, float f, float a) {
  float k = pn_luz(f);
  r = pn_maior(r, 5, 5, f);
  if (k > .004f && !gfx_efeitos_minimos()) gfx_sombra_caixa_sob(r, PN_CARTAO_R, 0, 16, 40, NV_C_PN_SOMBRA_LARGA, a * k);
  if (k > .004f) {
    GfxRect fio = pn_maior(r, 1.5f, 1.5f, 1);
    gfx_cor(fio, (PN_CARTAO_R + 1.5f) / fio.h, 1, 1, 1, a * .22f * k);
  }
  corTok(r, PN_CARTAO_R / r.h, pmCartaoCor(), a);
  gfx_rect(r, 0, GFX_BRILHO_TOPO, 0, 1, 0, PN_CARTAO_R / r.h, 1, 1, 1, a * (.035f + .035f * k));
  return r;
}

// A cor da cena, clareada: a linha de cima do cartao assina com ela.
static unsigned pmAssina(void) {
  float c[3];
  acento(&c[0], &c[1], &c[2]);
  for (int i = 0; i < 3; i++) c[i] += (1 - c[i]) * .42f;
  return pn_rgb(c, 255);
}

static void pmBloco(TxtEstilo e, const char *s, unsigned cor, float x, float y, float w, float linha, int n, float a) {
  txt_bloco_corta_bruto(e, s, GFX_TOK_BYTES(cor), x, y, w, linha, a * GFX_TOK_A(cor), n);
}

static void pmCartaoJornada(GfxRect r, const CacaInfo *ci, float f, float a) {
  static char cena[NV_ARTE_URL_MAX];
  static char cenaDe[16];
  static const float P[] = { 0, .48f, 1 }, V[] = { .95f, .76f, 0 }, PP[] = { .30f, 1 }, PV[] = { 0, .84f };
  char s[256];
  CacaFilme q;
  int prox = caca_proximo_filme(PM.jor, &q);
  float k = pn_luz(f), x = r.x + 30, pe = r.y + r.h - 24, sobe = anim_clamp(f, 0, 1);
  r = pmCartaoFundo(r, f, a);
  const char *por = NULL;
  if (prox >= 0) {
    if (strcmp(cenaDe, q.imdb)) { snprintf(cenaDe, sizeof cenaDe, "%s", q.imdb); f07_cena_achar(q.imdb, q.poster, cena, sizeof cena, NULL, 0); }
    if (pmArte(r, PN_CARTAO_R, cena, a * (.80f + .20f * k))) { pmVeu(r, 1, 3, P, V, a); pmVeu(r, 0, 2, PP, PV, a); }
    else {                               // sem cena (ou ainda sem rede): o cartaz do proximo segura o lado
      char mh[96];
      fita_cartaz((GfxRect){ r.x + r.w - 192, r.y + 26, 160, 240 }, pmPoster(&q, mh, sizeof mh), .8f + .2f * k, .5f, a);
    }
    por = jortxt_porque(ci->lista, q.imdb);
    if (!por) por = nota_filme(q.imdb, NOTA_ANTES);
  }
  if (!por) por = jortxt_jornada(ci->tipo, ci->alvo, ci->lista);
  float y = pe - 92 - 152 * sobe;
  snprintf(s, sizeof s, i18n("%d de %d vistos"), ci->vistos, ci->total);
  escreverTokBruta(pn_estilo(18, 600), s, pmAssina(), x, y, 480, a);
  escreverTokBruta(TXT_CB_28B, i18n(ci->nome), NV_C_GLASS_FG, x, y + 24, r.w - 72, a);
  if (prox >= 0) {
    snprintf(s, sizeof s, i18n("Próximo: %s"), q.titulo);
    const NotaFicha *c = nota_filme_ficha(q.imdb);
    if (c && c->minutos) { char d[32]; formatarDuracaoMeta(c->minutos, d, sizeof d); snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", d); }
    escreverTokBruta(pn_estilo(18, 600), s, NV_C_GLASS_FG, x, y + 64, 520, a);
  }
  if (k <= .004f) return;
  pmBloco(pn_estilo(18, 500), por, NV_C_GLASS_FG_88, x, y + 92, 490, 24, 3, a * k);
  const char *rot = i18n(ci->vistos ? "Continuar a jornada" : "Começar jornada");
  pn_botao((GfxRect){ x, pe - PN_FINO_H, pn_fino_w(rot, "aj_play"), PN_FINO_H }, rot, "aj_play", f, a * k);
}

static void pmCartaoTexto(GfxRect r, const char *conta, const char *nome, const char *frase, float f, float a) {
  float k = pn_luz(f), y = r.y + r.h - 58 - 64 * anim_clamp(f, 0, 1);
  if (conta) escreverTokBruta(pn_estilo(18, 600), conta, pmAssina(), r.x + 28, y - 24, r.w - 56, a);
  escreverTokBruta(PN_TXT(SECTION), nome, NV_C_GLASS_FG, r.x + 28, y, r.w - 56, a);
  if (k > .004f) pmBloco(pn_estilo(18, 500), frase, NV_C_GLASS_FG_88, r.x + 28, y + 34, r.w - 56, 23, 3, a * k);
}

static void pmCartaoCristais(GfxRect r, float f, float a) {
  char s[96];
  GfxRect g = pmCartaoFundo(r, f, a);
  if (PM.nivel[0]) gfx_luz_canto(g, PN_CARTAO_R, g.w * .5f, 76, 320, .96f, .73f, .24f, (.13f + .10f * pn_luz(f)) * a);
  // Cristais maiores para destaque; so os ganhos (sem nenhum, um apagado).
  for (int k = 0; k < 3 && (!k || PM.nivel[k]); k++)
    conquistas_desenhar_cristal(r.x + 22 + 130 * (float)k, r.y + 14, 124, PM.nivel[k] ? PM.fam[k] : CQ_FAM_TRILHA, PM.nivel[k], a);
  snprintf(s, sizeof s, i18n("%d de %d"), PM.nCristais, 18);
  pmCartaoTexto(r, s, i18n("Cristais"), i18n("Um para cada saga, diretor, década ou prêmio que você seguir. Nunca por horas vistas."), f, a);
}

static void pmRosto(GfxRect r, int cor, const char *url, const char *nome, float a);

static void pmCartaoPessoa(GfxRect r, float f, float a) {
  CacaInfo ci = {0};
  char s[160], foto[sizeof ci.foto + 4];
  GfxRect g = pmCartaoFundo(r, f, a);
  if (PM.pes >= 0 && caca_info(PM.pes, &ci)) {
    snprintf(foto, sizeof foto, "%s", ci.foto);
    char *w = strstr(foto, "/w185/");
    if (w) { char resto[sizeof foto]; snprintf(resto, sizeof resto, "%s", w + 6); snprintf(w, sizeof foto - (size_t)(w - foto), "/h632/%s", resto); }
    gfx_luz_canto(g, PN_CARTAO_R, g.w * .5f, 72, 280, .35f, .66f, .94f, (.10f + .08f * pn_luz(f)) * a);
    GfxRect av = { g.x + (g.w - 112.0f) * .5f, g.y + 18.0f, 112.0f, 112.0f };
    if (!gfx_efeitos_minimos()) gfx_sombra_caixa_sob(av, 56.0f, 0, 10, 24, NV_C_FLOW00_SHADOW, a * .65f);
    pmRosto(av, 1, foto, ci.nome, a * (.90f + .10f * pn_luz(f)));
    snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
    pmCartaoTexto(r, s, ci.nome, jortxt_jornada(ci.tipo, ci.alvo, ci.lista), f, a);
    return;
  }
  gfx_icone((GfxRect){ r.x + 30, r.y + 30, 48, 48 }, "aj_search", GFX_TOK_RGB(NV_C_GLASS_FG), a * (.55f + .35f * pn_luz(f)));
  pmCartaoTexto(r, NULL, i18n("Encontrar uma pessoa"), i18n("Siga quem dirige, atua, compõe ou fotografa e veja a obra em ordem."), f, a);
}

// O mes vazio: os mesmos tres, sem numero nenhum, dizendo para que servem.
static void pmCartaoVazio(GfxRect r, int i, float f, float a) {
  static const char *const NOME[] = { "Começar jornada", "Cristais", "Adicionar amigo" };
  static const char *const FRASE[] = {
    "Escolha uma e o Nuvio guarda a ordem, a conta e o próximo filme.",
    "Um para cada saga, diretor, década ou prêmio que você seguir. Nunca por horas vistas.",
    "Indicações aparecem aqui" };
  pmCartaoFundo(r, f, a);
  if (i < 2) conquistas_desenhar_cristal(r.x + 30, r.y + 32, 92, i ? CQ_FAM_PREMIO : CQ_FAM_TRILHA, 0, a);
  else gfx_icone((GfxRect){ r.x + 48, r.y + 52, 52, 52 }, "aj_users", GFX_TOK_RGB(NV_C_GLASS_FG), a);
  escreverTokBruta(TXT_CB_28B, i18n(NOME[i]), NV_C_GLASS_FG, r.x + 148, r.y + 36, r.w - 176, a);
  pmBloco(papelBodyL(), i18n(FRASE[i]), NV_C_GLASS_FG_88, r.x + 148, r.y + 84, r.w - 176, 30, 4, a);
}

static void pmCartoes(float a) {
  float x0 = PF_PAGE_X, e = ANC(1728.0f) - 1728.0f;   // sobra de largura a 90%
  const float X[3] = { x0, x0 + 860 + e, x0 + 1308 + e }, W[3] = { 832 + e, 420, 420 };
  int vazio = pmVazio(), cart = focoZ1 == Z1_CARTAO && hubComFoco() ? cartaoIdx : -1;
  for (int k = 0; k < 3; k++) {
    int i = cart < 0 ? k : k == 2 ? cart : k < cart ? k : k + 1;    // o cartao em foco cobre os vizinhos
    float dy, u = pmChega(3 + i, &dy), f = pn_vivo(&cartaoIdx, i, cart == i), ka = a * u;
    GfxRect r = { (vazio ? x0 + (586.0f + e / 3) * (float)i : X[i]) + pn_lado(&cartaoIdx, 0, 3, i, cart), (vazio ? 740.0f : PM_CARTAO_Y) + dy, vazio ? 556.0f + e / 3 : W[i], vazio ? 230.0f : PM_CARTAO_H };
    CacaInfo ci = {0};
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmCartao, i, 0);
    pn_pose(r, 0, f);
    if (vazio) pmCartaoVazio(r, i, f, ka);
    else if (i == 1) pmCartaoCristais(r, f, ka);
    else if (i == 2) pmCartaoPessoa(r, f, ka);
    else if (PM.jor >= 0 && caca_info(PM.jor, &ci)) pmCartaoJornada(r, &ci, f, ka);
    else {
      GfxRect g = pmCartaoFundo(r, f, ka);
      conquistas_desenhar_cristal(g.x + g.w - 252, g.y + 38, 212, CQ_FAM_TRILHA, 0, ka);
      float lk = pn_luz(f), pe = r.y + r.h - 24, y = pe - 64 - 134 * anim_clamp(f, 0, 1);
      escreverTokBruta(TXT_CB_28B, i18n("Começar jornada"), NV_C_GLASS_FG, r.x + 30, y, 480, ka);
      if (lk > .004f) {
        pmBloco(pn_estilo(18, 500), i18n("Uma jornada reúne filmes que valem ser vistos juntos."), NV_C_GLASS_FG_88, r.x + 30, y + 46, 440, 24, 2, ka * lk);
        const char *rot = i18n("Todas as jornadas");
        pn_botao((GfxRect){ r.x + 30, pe - PN_FINO_H, pn_fino_w(rot, "aj_play"), PN_FINO_H }, rot, "aj_play", f, ka * lk);
      }
    }
    gfx_sem_transformar();
  }
}

static void pmBotoesVazio(float a) {
  float x = PF_PAGE_X, dy, u = pmChega(3, &dy);
  for (int i = 0; i < pmVazios(); i++) {
    static const char *const ROT[] = { "Escolher algo para ver", "Trazer meu histórico do Trakt", "Importar do Letterboxd" };
    static const char *const ICO[] = { "aj_play", "aj_refresh-cw", "aj_smartphone" };
    const char *rot = i18n(ROT[pmVazioBotao(i)]), *ico = ICO[pmVazioBotao(i)];
    GfxRect r = { x, 614.0f + dy, pmBotaoW(rot, ico, NULL), PM_BTN_H };
    pmBotao(r, rot, ico, NULL, pn_vivo(&vazioIdx, i, focoZ1 == Z1_VAZIO && vazioIdx == i && hubComFoco()), a * u);
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmVazio, i, 0);
    x += r.w + 14.0f;
  }
}

static void pmHubCorpo(Uint32 agora, float a) {
  pmCabecalho(a);
  pmMes(agora, a);
  pmFita(agora, a);
  if (pmVazio()) pmBotoesVazio(a);
  if (!skeletonAtivo(agora)) pmCartoes(a);
}
static void pmHub(Uint32 agora, float a) {
  TXT_INI();
  pmHubCorpo(agora, a);
  TXT_FIM();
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
  float ar, ag, ab, f = pn_vivo(&segIdx, 4, focoZ2 == Z2_HORA && hubComFoco()), gx = r.x + 104.0f, gy = r.y + 26.0f, x = r.x;
  acento(&ar, &ag, &ab);
  corTok(r, PN_CARTAO_R / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1 - f));
  if (f > .005f) {
    corTok(r, PN_CARTAO_R / r.h, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * f);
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
    float on = foco_vivo(&horaModo, m, m == horaModo), fa = f * on;
    float w = pn_aba_w(s, NULL);
    x = k ? x - w - 8.0f : r.x + r.w - w;
    GfxRect c = { x, r.y - 14.0f - PN_FINO_H, w, PN_FINO_H };
    pn_aba(c, s, NULL, on, fa, a);   // e ela que anda com ← →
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

static void pmSobreCorpo(float a) {
  static const char *DIAS_N[7] = { "Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado" };
  static const char *DIAS_C[7] = { "domingo", "segunda", "terça", "quarta", "quinta", "sexta", "sábado" };
  char frase[160], apoio[200], s[200];
  int maxV = horaMaxV[horaModo], d = horaPicoDia[horaModo], h = horaPicoHora[horaModo], ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
  float dy, u, x = ANC(1824.0f) - 504.0f, y;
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
    float f = pn_vivo(&sonoIdx, i, focoZ2 == Z2_SONO && sonoIdx == i && hubComFoco());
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
    pmBotao(r, rot, "aj_compass", NULL, pn_vivo(&mapaDados, 0, focoZ2 == Z2_MAPA && hubComFoco()), a * u);
    alvoHub(r.x, r.y, r.w, r.h, NULL, clickMapaAbrir, 0, 0); }
}
static void pmSobre(float a) {
  TXT_INI();
  pmSobreCorpo(a);
  TXT_FIM();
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

static void pmMapaCorpo(float a) {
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
  float passo = 157.0f + (ANC(1728.0f) - 1728.0f) / 10;
  for (int passe = 0; passe < 2; passe++)
    for (int k = 0; k < CQD_DECADAS; k++) {
      if ((k == mapaDecIdx) != passe) continue;
      int n = mapaDados.decadaQtd[k], pilha = n > 0 ? (n >= 24 ? 5 : n >= 15 ? 4 : n >= 8 ? 3 : n >= 4 ? 2 : n >= 2 ? 1 : 0) : 0;
      float f = pn_vivo(mapaDados.decadaQtd, k, k == mapaDecIdx && hubComFoco()), w = 141.0f * (1 + .19f * f), pe = 692.0f;
      u = pmChega(k < 8 ? k / 2 : 4, &dy);
      GfxRect r = { PF_PAGE_X + passo * (float)k + (141.0f - w) * .5f, pe - w * 1.5f + dy, w, w * 1.5f };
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
      escreverTokBruta(papelTitle(), s, n || k == mapaDecIdx ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, PF_PAGE_X + passo * (float)k, 708.0f + dy, 0, a * u);
      if (!n) snprintf(s, sizeof s, "%s", i18n("Ainda não"));
      else if (n == 1) snprintf(s, sizeof s, "%s", i18n("1 título"));
      else snprintf(s, sizeof s, i18n("%d títulos"), n);
      escreverTokBruta(papelCap(), s, NV_C_GLASS_FG_66, PF_PAGE_X + passo * (float)k, 744.0f + dy, 145.0f, a * u);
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
static void pmMapa(float a) {
  TXT_INI();
  pmMapaCorpo(a);
  TXT_FIM();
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

static void pmAmigosCorpo(float a) {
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
    float f = pn_vivo(&pmAmigo, i, pmAmigoLinha == 0 && pmAmigo == i && hubComFoco()), d = 180.0f * (1 + (NV_MV_FOCO_ROSTO - 1) * f);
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
    if (p && p->agora) gfx_cor((GfxRect){ r.x + d * .80f, r.y + d * .80f, 26.0f, 26.0f }, .5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), a * u);
    float w = fminf((float)txt_largura_familia(papelTitle(), nome, txt_fonte_interface()), passo - 30.0f);
    GfxRect pl = { cx - w * .5f - 20.0f, 570.0f + dy, w + 40.0f, 44.0f };
    pn_material(pl, 1, 0, f, a * u);
    escreverTokBruta(papelTitle(), nome, f > .5f ? pn_tinta_botao(NV_C_GLASS_FG, 1) : NV_C_GLASS_FG, pl.x + 20.0f, pl.y + 6.0f, w + 4.0f, a * u);
    if (p && p->nTit > 0) snprintf(st, sizeof st, "%s", p->tit[0].titulo);
    w = fminf((float)txt_largura_familia(papelBody(), st, txt_fonte_interface()), passo - 24.0f);
    escreverTokBruta(papelBody(), st, NV_C_GLASS_FG_66, cx - w * .5f, 628.0f + dy, passo - 20.0f, a * u);
    alvoHub(r.x, r.y, d, d + 80.0f, NULL, ptrPmAmigo, i, 0);
  }
  static const char *const R[3] = { "Assistir juntos agora", "Pedidos", "Quem pode te encontrar" };
  static const char *const I[3] = { "aj_users", "aj_user-plus", "aj_eye" };
  float x = PF_PAGE_X;
  u = pmChega(4, &dy);
  int bot = pmAmigoLinha == 1 && hubComFoco() ? pmAmigoBtn : -1;
  for (int i = 0; i < 3; i++) {
    const char *rot = i18n(R[i]);
    GfxRect r = { x, 760.0f + dy, pmBotaoW(rot, I[i], NULL), PM_BTN_H };
    r.x += pn_lado(&pmAmigoBtn, 0, 3, i, bot);
    pmBotao(r, rot, I[i], NULL, foco_vivo(&pmAmigoBtn, i, bot == i), a * u);
    r.x = x;
    alvoHub(r.x, r.y, r.w, r.h, NULL, ptrPmAmigoBtn, i, 0);
    x += r.w + 14.0f;
  }
}
static void pmAmigosTela(float a) {
  TXT_INI();
  pmAmigosCorpo(a);
  TXT_FIM();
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
// Fundo de Perfil, Sobre voce, Mapa e Amigos: sempre cor com veu (OifaQ/c6GCX).
// Artes de filme entram apenas dentro da tela do proprio filme.
static const char *pmCenaUrl(void) {
  return "";
}

// So vale pular o fundo quando a arte cobre cada pixel com alfa efetivamente 1.
// 0.999999 e o primeiro degrau de float abaixo de 1 na entrada assentada: a
// parcela do fundo fica abaixo de 0,0001 nivel de 8 bits; menos que isso ja
// deixaria o social aparecer por tras dela.
static int pmCenaCobreTela(float a) {
  const F07Cena *c = &PM.cena;
  const char *url = pmCenaUrl();
  return url[0] && a >= 0.999999f && gfx_opacidade_grupo == 1.0f && gfx_desliza_atual == 0.0f &&
         c->k.x == 1.0f && c->k.v == 0.0f && !strcmp(url, c->url[c->vez]) && tex_obter_hero(url) != 0;
}

static void pmCena(float a) {
  f07_cena_desenhar(&PM.cena, pmCenaUrl(), 1.0f, PM.dt, a);
}
