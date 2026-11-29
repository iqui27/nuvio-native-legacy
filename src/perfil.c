// PERFIL 2.1: Visao geral (mes selecionavel, 4 metricas neutras, ritmo do
// mes, mais vistos/recentes, amigos) + Sobre voce (grade 2x2 GLES2) + folha
// Mais do perfil + Travas separadas em booleano proprio.
#include "menu.h"
#include "perfil.h"
#include "diarioperfil.h"
#include "catalogo.h"
#include "idioma.h"
#include "idiomacod.h"
#include "anim.h"
#include "gfx.h"
#include "layout.h"
#include "text.h"
#include "tex_cache.h"
#include "ajustes.h"
#include "ponteiro.h"
#include "socialvis.h"
#include "svdesenho.h"
#include "recomenda.h"
#include "trakt.h"
#include "simkl.h"
#include "sessao.h"
#include "plrui.h"
#include "tela21.h"
#include "caca.h"
#include "conquistas.h"
#include "conquistasdados.h"
#include "diario.h"
#include "perfis.h"
#include "pessoas.h"
#include "dormiu.h"
#include "horafmt.h"
#include "trava.h"
#include "travaui.h"
#include "companion.h"
#include "companionui.h"
#include "rolagemtoque.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

__attribute__((weak)) int pessoas_abrir(void) { return 0; }

#define PF_X             ajustes_conteudo_x()
#define PF_W            (NV_TELA_W - PF_X - NV_LEGACY_CONTENT_RIGHT)

static float pfDy(void);
#define PF_DY            pfDy()
#define PF_TOPO         (56.0f + PF_DY)
#define PF_AVATAR        84.0f
#define PF_ROW1_LIMITE   1060.0f
#define PF_ROW2_Y       (PF_TOPO + 102.0f)
#define PF_ROW2_H        52.0f

#define PF_NUM_Y        (234.0f + PF_DY + (pfRetrato() ? 90.0f : 0.0f))
#define PF_NUM_H         136.0f
#define PF_NUM_GAP        20.0f
#define PF_CARD_Y       (392.0f + PF_DY)
#define PF_CARD_MIN_H    324.0f
#define PF_CARD_GAP       24.0f
#define PF_CAL_W         400.0f
#define PF_PAD_X          24.0f
#define PF_PAD_Y          20.0f
#define PF_RAIO           20.0f

#define PF_S2_Y         (234.0f + PF_DY + (pfRetrato() ? 90.0f : 0.0f))
#define PF_S2_GAP         20.0f

#define PF_ROSTO          64.0f
#define PF_ROSTOS_MAX      4
#define PF_CONTEUDO_H   (NV_TELA_H - 24.0f)

// Duelo (variante A)
#define PF_DUELO_H       150.0f
#define PF_PW            150.0f
#define PF_PH            225.0f
#define PF_PGAP           20.0f
#define PF_QUEM           48.0f

#define PF_FORTE   244
#define PF_MEDIO   206
#define PF_FRACO   140
#define PF_APOIO   112

#define PF_ESC_NOME   (38.0f / NV_FT_TITULO2)
#define PF_ESC_BIG    (48.0f / NV_FT_TITULO3)
#define PF_ESC_CARD   (26.0f / NV_FT_ROW_TITULO)
#define PF_ESC_LIN    (22.0f / NV_FT_ROW_TITULO)
#define PF_ESC_APOIO  (17.5f / NV_FT_CAPTION2)
#define PF_ESC_AMIGO  (19.0f / NV_FT_CAPTION2)
#define PF_ESC_DUELO  (37.0f / NV_FT_TITULO3)
#define PF_ESC_COMUM  (29.0f / NV_FT_TITULO3)
#define PF_ESC_QUEM   (22.0f / NV_FT_ROW_TITULO)

enum { PF_RESUMO = 0, PF_DUELO = 1 };

enum {
  Z1_SEG = 0,
  Z1_MES,
  Z1_MAIS,
  Z1_RITMO,
  Z1_DEST,
  Z1_AMIGO,
  Z1_COMP
};

enum {
  Z2_SEG = 0,
  Z2_MAIS,
  Z2_HORA,
  Z2_CORES,
  Z2_PARC,
  Z2_SONO
};

static float pfDy(void) {
  float px, py, pw, ph;
  if (menu_pilula_rect(&px, &py, &pw, &ph) && py + ph + 20.0f > 56.0f) {
    return py + ph + 20.0f - 56.0f;
  }
  return 0.0f;
}

static int pfRetrato(void) {
#ifdef NV_TOUCH_UI
  return NV_TELA_H > NV_TELA_W;
#else
  return 0;
#endif
}

static PerfilDados dados, baseDados;
static PerfilSobre sobreDados;
static PerfilDiaAtivo diasFolha[32];
static int nDiasFolha;

static int aberto, sair, carregando, temDados, temBase, pediuRelogio;
static int pagAtual, emTravas, maisAberto, maisSel;
static int diasFolhaAberta, diasFolhaScroll, diasFolhaSel;
static int focoZ1, focoZ2, segIdx;
static int item, amigo, escolhido = -1;
static int horaModo, corIdx, sonoIdx;
static int mesSelAno, mesSelMes, baseAno, baseMes, maxAno, maxMes;
static int modo, dLinha, dCol, dTemPedido, pedirAmigo, pedirCaca, pedirDiario;
static int veioDoDuelo, pedirSono;
static PerfilSono sonoPedido;
static unsigned dRev;
static Uint32 dLido;
static char dId[96];
static SvPerfil dPerf;
static int dTem;
static PerfilDestaque dPedido;

static int overSobre, temSobre;
static unsigned sobreGen;

static PerfilEstado estado = PERFIL_ESTADO_PRONTO;
static char erro[160];
static int pedirAtualizar;
static int pedirConquistas;

static int conqCacheValido, conqCacheGanhos, conqCachePerfil, conqCacheConqAberto;
static unsigned conqCacheCacaRev, conqCacheDiarioGen, conqCacheDonoGen;

static float entrada, tCena;
static float segFocoMola, segSelMola, maisFocoMola, mesFocoMola, ritmoFocoMola;
static float compFocoMola;
static float cardFoco[PERFIL_MAX_DESTAQUES], amigoFoco[PF_ROSTOS_MAX];
static float s2Foco[4], sonoFoco[2], maisRowFoco[5], dFoco[SV_FILA_MAX];
static float pfScroll, pfMaxScroll;
#ifdef NV_TOUCH_UI
static ToqueRolagem pfToque;
#endif

static void pfToqueLimpar(void) {
  pfScroll = 0; pfMaxScroll = 0;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&pfToque);
#endif
}

static float pfDeslocamento(void) { return pfRetrato() ? pfScroll : 0.0f; }

static void acento(float *r, float *g, float *b) {
  ajustes_acento(r, g, b);
}

static void tempoAtualYM(int *ano, int *mes) {
  time_t ag = time(NULL);
  struct tm m;
  if (localtime_r(&ag, &m)) {
    *ano = m.tm_year + 1900;
    *mes = m.tm_mon + 1;
  } else {
    *ano = 2026;
    *mes = 1;
  }
}

static int mesNoLimite(int ano, int mes) {
  if (maxAno <= 0 || maxMes <= 0) tempoAtualYM(&maxAno, &maxMes);
  return ano > maxAno || (ano == maxAno && mes >= maxMes);
}

static int diasCalendarioMes(int ano, int mes, int *primSem) {
  static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  struct tm m;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  time_t t = mktime(&m);
  struct tm l;
  *primSem = localtime_r(&t, &l) ? l.tm_wday : 0;
  if (mes < 1 || mes > 12) return 30;
  int d = dm[mes - 1];
  if (mes == 2 && (ano % 4 == 0 && (ano % 100 != 0 || ano % 400 == 0))) d = 29;
  return d;
}

static void preencherPeriodoLocal(int ano, int mes, char *dst, size_t cap) {
  static const char *MESES[12] = {
    "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho",
    "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"
  };
  if (mes < 1 || mes > 12) mes = 1;
  idioma_mes_ano(ajustes_idioma(), i18n(MESES[mes - 1]), ano, dst, cap);
}

static void identidadePerfilFallback(PerfilDados *d) {
  const ContaPerfil *cp = perfis_item_ativo();
  if (!d) return;
  if (!d->nome[0] && cp && cp->nome[0]) snprintf(d->nome, sizeof d->nome, "%s", cp->nome);
  if (!d->avatar[0] && cp && cp->avatarUrl[0]) snprintf(d->avatar, sizeof d->avatar, "%s", cp->avatarUrl);
}

static void invalidarSobre(void) {
  overSobre = 0;
}

static void assegurarSobre(void) {
  unsigned g = diario_geracao(0) ^ (diario_dono_geracao() << 16);
  if (!overSobre || g != sobreGen) {
    temSobre = diario_perfil_sobre(0, &sobreDados, (long long)time(NULL));
    sobreGen = g;
    overSobre = 1;
    if (sobreDados.nCores <= 0) corIdx = 0;
    else if (corIdx >= sobreDados.nCores) corIdx = sobreDados.nCores - 1;
    {
      int ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
      if (sonoIdx >= ns) sonoIdx = ns > 0 ? ns - 1 : 0;
    }
  }
}

static void carregarMesSelecionado(int ano, int mes) {
  time_t ag = time(NULL);
  tempoAtualYM(&maxAno, &maxMes);
  if (ano > maxAno || (ano == maxAno && mes > maxMes)) {
    ano = maxAno;
    mes = maxMes;
  }
  if (ano < 1970) ano = 1970;
  if (mes < 1) { mes = 12; ano--; }
  if (mes > 12) { mes = 1; ano++; }

  mesSelAno = ano;
  mesSelMes = mes;
  item = 0;
  ponteiro_ocultar();

  if (temBase && ano == baseAno && mes == baseMes) {
    dados = baseDados;
    temDados = 1;
  } else {
    PerfilDados tmp;
    int ok = diario_perfil_dados_mes(0, ano, mes, &tmp, (long long)ag);
    if (ok) {
      if (!tmp.nome[0] && temBase && baseDados.nome[0]) snprintf(tmp.nome, sizeof tmp.nome, "%s", baseDados.nome);
      if (!tmp.usuario[0] && temBase && baseDados.usuario[0]) snprintf(tmp.usuario, sizeof tmp.usuario, "%s", baseDados.usuario);
      if (!tmp.avatar[0] && temBase && baseDados.avatar[0]) snprintf(tmp.avatar, sizeof tmp.avatar, "%s", baseDados.avatar);
      identidadePerfilFallback(&tmp);
      dados = tmp;
      temDados = 1;
    } else if (temBase) {
      int prim = 0, nd = diasCalendarioMes(ano, mes, &prim);
      memset(&tmp, 0, sizeof tmp);
      tmp.ano = ano;
      tmp.mes = mes;
      tmp.nDias = nd;
      tmp.primeiroDiaSemana = prim;
      preencherPeriodoLocal(ano, mes, tmp.periodo, sizeof tmp.periodo);
      snprintf(tmp.nome, sizeof tmp.nome, "%s", baseDados.nome);
      snprintf(tmp.usuario, sizeof tmp.usuario, "%s", baseDados.usuario);
      snprintf(tmp.avatar, sizeof tmp.avatar, "%s", baseDados.avatar);
      identidadePerfilFallback(&tmp);
      dados = tmp;
      temDados = 1;
    } else {
      memset(&dados, 0, sizeof dados);
      dados.ano = ano;
      dados.mes = mes;
      dados.nDias = diasCalendarioMes(ano, mes, &dados.primeiroDiaSemana);
      preencherPeriodoLocal(ano, mes, dados.periodo, sizeof dados.periodo);
      identidadePerfilFallback(&dados);
      temDados = 0;
    }
  }
  if (diasFolhaAberta) {
    nDiasFolha = diario_perfil_dias_ativos(0, mesSelAno, mesSelMes, diasFolha, 31);
    diasFolhaScroll = 0;
    diasFolhaSel = 0;
  }
}

static void mudarMes(int delta) {
  int a = mesSelAno > 0 ? mesSelAno : maxAno;
  int m = mesSelMes > 0 ? mesSelMes : maxMes;
  m += delta;
  while (m < 1) { m += 12; a--; }
  while (m > 12) { m -= 12; a++; }
  if (a > maxAno || (a == maxAno && m > maxMes)) return;
  if (a < 1970) return;
  carregarMesSelecionado(a, m);
}

static void abrirFolhaDiasAtivos(void) {
  nDiasFolha = diario_perfil_dias_ativos(0, mesSelAno, mesSelMes, diasFolha, 31);
  diasFolhaScroll = 0;
  diasFolhaSel = 0;
  diasFolhaAberta = 1;
  ponteiro_ocultar();
}

static void txtEsc(TxtLinha l, float x, float y, float esc, float a) {
  GfxRect r;
  if (!l.tex || a <= 0.001f) return;
  r.x = floorf(x + 0.5f); r.y = floorf(y + 0.5f);
  r.w = (float)l.w * esc; r.h = (float)l.h * esc;
  gfx_rect(r, l.tex, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}

static float escrever(TxtEstilo e, const char *s, int c, float x, float y,
                      float larg, float esc, float a) {
  TxtLinha l = txt_linha_corta(e, s ? s : "", c, c, c, 255, larg / esc);
  txtEsc(l, x, y, esc, a);
  return (float)l.w * esc;
}

static void escreverDir(TxtEstilo e, const char *s, int c, float xDir, float y,
                        float maxW, float esc, float a) {
  TxtLinha l = txt_linha_corta(e, s ? s : "", c, c, c, 255, maxW / esc);
  txtEsc(l, xDir - (float)l.w * esc, y, esc, a);
}

static void texto(TxtEstilo e, const char *s, int c, float x, float y, float a) {
  TxtLinha l = txt_linha(e, s ? s : "", c, c, c, 255);
  txt_desenhar_alpha(l, x, y, a);
}

static void brilhoFoco(GfxRect r, float f, float a) {
  float ar, ag, ab;
  GfxRect luz;
  if (f <= 0.01f) return;
  acento(&ar, &ag, &ab);
  luz.x = r.x - r.h * 0.9f; luz.y = r.y - r.h * 0.9f;
  luz.w = r.w + r.h * 1.8f; luz.h = r.h * 2.8f;
  gfx_rect(luz, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab, 0.35f * f * a);
}

static void cartao(GfxRect r, float a) {
  float raio = PF_RAIO / r.h;
  if (ajustes_vidro()) gfx_vidro_painel_sem_aro(r, raio, .80f, a);
  else gfx_cor(r, raio, .071f, .075f, .086f, a);
}

static void linhaFoco(GfxRect r, float raio, float f, float a) {
  if (f <= 0.01f) return;
  plrui_linha_foco(r, raio * r.h, f * a);
}

static float surge(int k) {
  float t;
  if (ajustes_animacoes_reduzidas()) return 1.0f;
  t = (tCena - (float)k * 0.03f) / 0.28f;
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

static void formatarDuracao(int minutos, char *dst, size_t tam) {
  if (minutos < 60) {
    snprintf(dst, tam, i18n("%d min"), minutos);
  } else {
    int h = minutos / 60, m = minutos % 60;
    if (m) snprintf(dst, tam, i18n("%d h %d min"), h, m);
    else snprintf(dst, tam, i18n("%d h"), h);
  }
}

static int nCards(void) {
  int n = dados.nDestaques;
  return n < PERFIL_MAX_DESTAQUES ? n : PERFIL_MAX_DESTAQUES;
}

static int rostosCabem(void) {
  int n = socialvis_n_amigos();
  return n < PF_ROSTOS_MAX ? n : PF_ROSTOS_MAX;
}

static float alturaCartoes(void) {
  float h = pfRetrato() ? 640.0f : (PF_CONTEUDO_H - PF_CARD_Y);
  return h > PF_CARD_MIN_H ? h : PF_CARD_MIN_H;
}

static GfxRect rNumero(int i) {
  int n = pfRetrato() ? 2 : 4;
  float w = (PF_W - PF_NUM_GAP * (float)(n - 1)) / (float)n;
  return (GfxRect){
    PF_X + (w + PF_NUM_GAP) * (float)(i % n),
    PF_NUM_Y + (PF_NUM_H + PF_NUM_GAP) * (float)(i / n) - pfDeslocamento(),
    w, PF_NUM_H
  };
}

static GfxRect rCartao(int i) {
  float w = (PF_W - PF_CAL_W - PF_CARD_GAP * 2.0f) * 0.5f;
  float h = alturaCartoes();
  if (pfRetrato()) {
    GfxRect ult = rNumero(3);
    return (GfxRect){
      PF_X, ult.y + ult.h + PF_CARD_GAP + (h + PF_CARD_GAP) * (float)i,
      PF_W, h
    };
  }
  if (i == 0) return (GfxRect){ PF_X, PF_CARD_Y, PF_CAL_W, h };
  return (GfxRect){
    PF_X + PF_CAL_W + PF_CARD_GAP + (w + PF_CARD_GAP) * (float)(i - 1),
    PF_CARD_Y, w, h
  };
}

static GfxRect rSobreCard(int i) {
  float w = pfRetrato() ? PF_W : (PF_W - PF_S2_GAP) * 0.5f;
  float h = pfRetrato() ? 360.0f : (PF_CONTEUDO_H - PF_S2_Y - PF_S2_GAP) * 0.5f;
  if (h < 300.0f) h = 300.0f;
  if (pfRetrato()) {
    return (GfxRect){ PF_X, PF_S2_Y + (h + PF_S2_GAP) * (float)i - pfDeslocamento(), w, h };
  }
  int col = i % 2, row = i / 2;
  return (GfxRect){
    PF_X + (w + PF_S2_GAP) * (float)col,
    PF_S2_Y + (h + PF_S2_GAP) * (float)row,
    w, h
  };
}

static GfxRect rLinhaDestaque(int i) {
  GfxRect r = rCartao(1);
  float top = r.y + PF_PAD_Y + 42.0f;
  float avail = r.h - PF_PAD_Y - 42.0f - PF_PAD_Y;
  float gap = 10.0f;
  float h = (avail - gap * 3.0f) / 4.0f;
  if (h > 112.0f) h = 112.0f;
  return (GfxRect){ r.x + PF_PAD_X - 8.0f, top + (float)i * (h + gap),
                    r.w - PF_PAD_X * 2.0f + 16.0f, h };
}

static GfxRect rBotaoMais(void) {
  const char *rot = i18n("Mais do perfil");
  float w = plrui_botao_largura(rot, "aj_layout-dashboard");
  return (GfxRect){ PF_X + PF_W - w, PF_ROW2_Y, w, T21_CTRL_H };
}

static GfxRect rSeletorMes(void) {
  float maxW = rBotaoMais().x - PF_X - 24.0f;
  float w = 316.0f;
  if (w > maxW) w = maxW;
  if (w < 210.0f) w = 210.0f;
  return (GfxRect){ PF_X, PF_ROW2_Y, w, T21_CTRL_H };
}

static GfxRect rLinhaAmigo(int i) {
  GfxRect r = rCartao(2);
  float top = r.y + PF_PAD_Y + 44.0f;
  float hFooter = T21_CTRL_H + 14.0f;
  float avail = r.h - (top - r.y) - PF_PAD_Y - hFooter;
  float gap = 8.0f;
  float h = (avail - gap * 3.0f) / 4.0f;
  if (h > 92.0f) h = 92.0f;
  return (GfxRect){ r.x + PF_PAD_X - 8.0f, top + (float)i * (h + gap),
                    r.w - PF_PAD_X * 2.0f + 16.0f, h };
}

static GfxRect rComparar(void) {
  GfxRect r = rCartao(2);
  return (GfxRect){ r.x + PF_PAD_X, r.y + r.h - PF_PAD_Y - T21_CTRL_H,
                    r.w - PF_PAD_X * 2.0f, T21_CTRL_H };
}

static const char *compararRotulo(void) {
  static char b[80];
  const SvAmigo *am = socialvis_amigo(amigo);
  if (rostosCabem() <= 0 || !am) {
    snprintf(b, sizeof b, "%s", i18n("+ Adicionar amigo"));
    return b;
  }
  snprintf(b, sizeof b, i18n("Comparar com %s"), am->nome);
  return b;
}

static int conquistasGanhosCount(void) {
  unsigned cacaRev = caca_revisao();
  unsigned diarioGen = diario_geracao(0);
  unsigned donoGen = diario_dono_geracao();
  int perfil = perfis_ativo();
  int conqAberto = conquistas_aberto();
  if (!conqCacheValido ||
      cacaRev != conqCacheCacaRev ||
      diarioGen != conqCacheDiarioGen ||
      donoGen != conqCacheDonoGen ||
      perfil != conqCachePerfil ||
      (conqCacheConqAberto && !conqAberto)) {
    CqEstado st;
    int ganhos = 0, i;
    cqd_atualizar_local();
    cqd_carregar(&st);
    for (i = 0; i < st.n; i++) if (st.e[i].nivel >= 1) ganhos++;
    for (i = 0; i < caca_n(); i++) {
      CacaInfo c;
      char ch[CQ_CHAVE_MAX + 1];
      const CqEntrada *eq;
      if (!caca_info(i, &c) || !c.ganhos) continue;
      caca_chave(c.tipo, c.alvo, c.lista, ch, sizeof ch);
      eq = cqregra_buscar(&st, ch);
      if (!eq || eq->nivel < 1) ganhos++;
    }
    conqCacheGanhos = ganhos;
    conqCacheCacaRev = cacaRev;
    conqCacheDiarioGen = diarioGen;
    conqCacheDonoGen = donoGen;
    conqCachePerfil = perfil;
    conqCacheValido = 1;
  }
  conqCacheConqAberto = conqAberto;
  return conqCacheGanhos;
}

static int travasPerfilCount(void) {
  int i, n = trava_n(), ativo = trava_perfil_ativo(), total = 0;
  for (i = 0; i < n; i++) {
    const Trava *tv = trava_i(i);
    int eu = tv ? trava_membro_do_perfil(tv, ativo) : -1;
    if (tv && eu >= 0 && tv->m[eu].estado == TRAVA_DENTRO) total++;
  }
  return total;
}

// --- Alvos de ponteiro ----------------------------------------------------

static void pfAlvoCorpo(float x, float y, float w, float h, PonteiroFn focar,
                         PonteiroFn ativar, int a, int b) {
#ifdef NV_TOUCH_UI
  if (pfRetrato()) {
    ponteiro_alvo_faixa(x, y, w, h, PF_NUM_Y - 16.0f, PF_CONTEUDO_H, focar, ativar, a, b);
    return;
  }
#endif
  ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}

#ifdef NV_TOUCH_UI
static int pfToqueRolar(const PonteiroRolagem *e) { return toquerol_evento(&pfToque, e); }
static void pfToquePreparar(void) {
  float topo = PF_NUM_Y - 16.0f, maximo = 0.0f;
  if (!pfRetrato()) { pfToqueLimpar(); return; }
  if (modo == PF_DUELO) {
    float fim = topo + PF_QUEM + 18.0f + 2.0f * PF_DUELO_H + PF_NUM_GAP + 400.0f;
    maximo = fim - PF_CONTEUDO_H;
  } else if (pagAtual == 0) {
    maximo = (rCartao(2).y + pfScroll + rCartao(2).h) - PF_CONTEUDO_H;
  } else {
    maximo = (rSobreCard(3).y + pfScroll + rSobreCard(3).h) - PF_CONTEUDO_H;
  }
  if (maximo < 0.0f) maximo = 0.0f;
  pfMaxScroll = maximo;
  toquerol_vincular(&pfToque, (GfxRect){ PF_X, topo, PF_W, PF_CONTEUDO_H - topo },
                    1.0f, 0.0f, maximo, 1, &pfScroll);
  if (!toquerol_livre(&pfToque)) pfScroll = toquerol_clamp(pfScroll, 0.0f, maximo);
  ponteiro_rolagem(pfToqueRolar);
}
#endif

static void focoDiasRow(int idx, int b) {
  (void)b;
  if (idx >= 0 && idx < nDiasFolha) diasFolhaSel = idx;
}

static int diasWheelFn(const PonteiroRolagem *e) {
  int maxVis = 6, maxSc = nDiasFolha > maxVis ? nDiasFolha - maxVis : 0;
  if (!e || !e->eixoY) return 0;
  if (e->fase != PONT_ROL_MOVER && e->fase != PONT_ROL_INERCIA) return 1;
  if (e->delta < -12.0f && diasFolhaScroll < maxSc) diasFolhaScroll++;
  else if (e->delta > 12.0f && diasFolhaScroll > 0) diasFolhaScroll--;
  return 1;
}

static void toqueSeg(int tab, int b) {
  (void)b;
  if (tab < 0 || tab > 1) return;
  segIdx = tab;
  if (pagAtual != tab) {
    pagAtual = tab;
    tCena = 0;
    ponteiro_ocultar();
  }
  focoZ1 = Z1_SEG;
  focoZ2 = Z2_SEG;
}

static void focoSeg(int tab, int b) {
  (void)b;
  if (tab < 0 || tab > 1) return;
  segIdx = tab;
  focoZ1 = Z1_SEG;
  focoZ2 = Z2_SEG;
}

static void focoMais(int a, int b) {
  (void)a; (void)b;
  focoZ1 = Z1_MAIS;
  focoZ2 = Z2_MAIS;
}

static void toqueMais(int a, int b) {
  (void)a; (void)b;
  focoZ1 = Z1_MAIS;
  focoZ2 = Z2_MAIS;
  maisAberto = 1;
  maisSel = 0;
  ponteiro_ocultar();
}

static void focoMes(int a, int b) {
  (void)a; (void)b;
  focoZ1 = Z1_MES;
}

static void toqueMesSeta(int delta, int b) {
  (void)b;
  focoZ1 = Z1_MES;
  mudarMes(delta);
}

static void focoRitmo(int a, int b) {
  (void)a; (void)b;
  focoZ1 = Z1_RITMO;
}

static void toqueRitmo(int a, int b) {
  (void)a; (void)b;
  focoZ1 = Z1_RITMO;
  abrirFolhaDiasAtivos();
}

static void focoDest(int i, int b) {
  (void)b;
  if (i >= 0 && i < nCards()) { focoZ1 = Z1_DEST; item = i; }
}

static void toqueDest(int i, int b) {
  (void)b;
  if (i >= 0 && i < nCards()) {
    focoZ1 = Z1_DEST;
    item = i;
    escolhido = i;
    ponteiro_ocultar();
  }
}

static void focoAmigoRow(int i, int b) {
  (void)b;
  if (i >= 0 && i < rostosCabem()) { focoZ1 = Z1_AMIGO; amigo = i; }
}

static void toqueAmigoRow(int i, int b) {
  const SvAmigo *am;
  (void)b;
  if (i < 0 || i >= rostosCabem()) return;
  focoZ1 = Z1_AMIGO;
  amigo = i;
  am = socialvis_amigo(i);
  if (am && am->id[0]) {
    snprintf(dId, sizeof dId, "%s", am->id);
    pedirAmigo = 1;
    veioDoDuelo = 0;
    ponteiro_ocultar();
  }
}

static void focoComparar(int a, int b) {
  (void)a; (void)b;
  focoZ1 = Z1_COMP;
}

static void duelo(int quem, int novo);

static void toqueComparar(int a, int b) {
  (void)a; (void)b;
  focoZ1 = Z1_COMP;
  if (rostosCabem() > 0) duelo(amigo, 1);
  else { pessoas_abrir(); ponteiro_ocultar(); }
}

static void toquePerfilRepetir(int a, int b) {
  (void)a; (void)b;
  if (!carregando) pedirAtualizar = 1;
}

static void toqueFecharFolha(int qual, int b) {
  (void)b;
  if (qual == 0) maisAberto = 0;
  else diasFolhaAberta = 0;
  ponteiro_ocultar();
}

static void focoMaisRow(int i, int b) {
  (void)b;
  if (i >= 0 && i < 5) maisSel = i;
}

static void executarMaisRow(int row) {
  maisAberto = 0;
  ponteiro_ocultar();
  if (row == 0) {
    pedirDiario = 1;
  } else if (row == 1) {
    pedirConquistas = 1;
  } else if (row == 2) {
    pedirCaca = 1;
  } else if (row == 3) {
    emTravas = 1;
    travaui_perfil_entrar();
  } else if (row == 4) {
    companionui_abrir_gerenciar();
  }
}

static void toqueMaisRow(int i, int b) {
  (void)b;
  if (i >= 0 && i < 5) executarMaisRow(i);
}

static void toqueHoraModo(int m, int b) {
  (void)b;
  focoZ2 = Z2_HORA;
  if (m >= 0 && m <= 2) horaModo = m;
}

static void focoCorStrip(int i, int b) {
  (void)b;
  if (i >= 0 && i < sobreDados.nCores) {
    focoZ2 = Z2_CORES;
    corIdx = i;
  }
}

static void toqueSonoRow(int i, int b) {
  int ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
  (void)b;
  if (i >= 0 && i < ns) {
    focoZ2 = Z2_SONO;
    sonoIdx = i;
    sonoPedido = sobreDados.sonos[i];
    pedirSono = 1;
    ponteiro_ocultar();
  }
}

// --- Duelo ----------------------------------------------------------------

static int cartazesCabem(void) {
  int n = dTem ? dPerf.nGostou : 0;
  if (n > SV_FILA_MAX) n = SV_FILA_MAX;
  int cabem = (int)((PF_W - PF_PAD_X * 2.0f + PF_PGAP) / (PF_PW + PF_PGAP));
  return n < cabem ? n : cabem;
}

static void recarregarDuelo(void) {
  const SvAmigo *am = socialvis_amigo(amigo);
  dTem = am ? socialvis_perfil(am->id, &dPerf) : 0;
  dRev = socialvis_revisao();
  if (dCol >= cartazesCabem()) dCol = cartazesCabem() ? cartazesCabem() - 1 : 0;
}

static void duelo(int quem, int novo) {
  const SvAmigo *am = socialvis_amigo(quem);
  if (!am) return;
  amigo = quem;
  snprintf(dId, sizeof dId, "%s", am->id);
  modo = PF_DUELO;
  veioDoDuelo = 1;
  dLinha = novo ? 0 : dLinha;
  dCol = 0;
  memset(dFoco, 0, sizeof dFoco);
  socialvis_abrir_perfil(dId);
  recarregarDuelo();
  dLido = SDL_GetTicks();
  if (novo) {
    ponteiro_ocultar();
    pfToqueLimpar();
    tCena = 0;
  }
}

static void sairDuelo(void) {
  int m = rostosCabem();
  modo = PF_RESUMO;
  focoZ1 = Z1_COMP;
  tCena = 0;
  ponteiro_ocultar();
  pfToqueLimpar();
  if (amigo >= m) amigo = m > 0 ? m - 1 : 0;
}

static void toqueDueloAmigo(int i, int b) {
  (void)b;
  if (i < 0 || i >= rostosCabem()) return;
  duelo(i, 0);
}

static void toqueDueloCartaz(int c, int b) {
  (void)b;
  if (c < 0 || c >= cartazesCabem()) return;
  dLinha = 1;
  dCol = c;
  if (dTem && c < dPerf.nGostou) {
    snprintf(dPedido.id, sizeof dPedido.id, "%s", dPerf.gostou[c].imdb);
    snprintf(dPedido.titulo, sizeof dPedido.titulo, "%s", dPerf.gostou[c].titulo);
    dTemPedido = 1;
  }
}

static void eventoDuelo(SDL_Keycode k, int ok) {
  int n = socialvis_n_amigos(), c = cartazesCabem();
  if (k == SDLK_UP) {
    if (dLinha == 1) { dLinha = 0; return; }
    if (ajustes_menu_topo()) sair = 1;
    else pediuRelogio = 1;
    return;
  }
  if (k == SDLK_DOWN) {
    if (dLinha == 0 && c > 0) dLinha = 1;
    return;
  }
  if (k == SDLK_LEFT) {
    if (dLinha == 0) {
      if (amigo > 0) duelo(amigo - 1, 0);
      else { sairDuelo(); sair = 1; }
    } else if (dCol > 0) dCol--;
    else sairDuelo();
    return;
  }
  if (k == SDLK_RIGHT) {
    if (dLinha == 0) { if (amigo + 1 < n) duelo(amigo + 1, 0); }
    else if (dCol + 1 < c) dCol++;
    return;
  }
  if (ok && dLinha == 1 && dTem && dCol < c) {
    snprintf(dPedido.id, sizeof dPedido.id, "%s", dPerf.gostou[dCol].imdb);
    snprintf(dPedido.titulo, sizeof dPedido.titulo, "%s", dPerf.gostou[dCol].titulo);
    dTemPedido = 1;
  }
}

// --- Ciclo de vida e roteador ---------------------------------------------

int perfil_iniciar(void) {
  aberto = sair = temDados = temBase = carregando = pediuRelogio = 0;
  pagAtual = emTravas = maisAberto = maisSel = 0;
  diasFolhaAberta = diasFolhaScroll = diasFolhaSel = nDiasFolha = 0;
  focoZ1 = Z1_MES;
  focoZ2 = Z2_HORA;
  segIdx = 0;
  item = amigo = 0;
  escolhido = -1;
  horaModo = corIdx = sonoIdx = 0;
  mesSelAno = mesSelMes = baseAno = baseMes = maxAno = maxMes = 0;
  modo = PF_RESUMO;
  dLinha = dCol = dTemPedido = pedirAmigo = pedirCaca = pedirDiario = 0;
  veioDoDuelo = pedirSono = 0;
  dId[0] = 0; dTem = 0;
  estado = PERFIL_ESTADO_PRONTO;
  erro[0] = 0;
  pedirAtualizar = pedirConquistas = 0;
  conqCacheValido = 0;
  overSobre = temSobre = 0;
  sobreGen = 0;
  pfToqueLimpar();
  tempoAtualYM(&maxAno, &maxMes);
  mesSelAno = maxAno;
  mesSelMes = maxMes;
  memset(&dados, 0, sizeof dados);
  memset(&baseDados, 0, sizeof baseDados);
  memset(&sobreDados, 0, sizeof sobreDados);
  return 1;
}

void perfil_encerrar(void) {
  aberto = 0;
}

void perfil_abrir(void) {
  aberto = 1;
  sair = 0;
  pediuRelogio = 0;
  escolhido = -1;
  item = 0;
  pagAtual = 0;
  emTravas = 0;
  maisAberto = 0;
  diasFolhaAberta = 0;
  segIdx = 0;
  focoZ1 = Z1_MES;
  focoZ2 = Z2_HORA;
  modo = PF_RESUMO;
  dLinha = dCol = dTemPedido = pedirAmigo = pedirCaca = pedirDiario = pedirSono = 0;
  veioDoDuelo = 0;
  dId[0] = 0;
  conqCacheValido = 0;
  overSobre = 0;
  pfToqueLimpar();
  tempoAtualYM(&maxAno, &maxMes);
  if (temBase && baseAno > 0 && baseMes > 0) {
    mesSelAno = baseAno;
    mesSelMes = baseMes;
    dados = baseDados;
    temDados = 1;
  } else {
    mesSelAno = maxAno;
    mesSelMes = maxMes;
  }
  entrada = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
  tCena = 0.0f;
  ponteiro_ocultar();
}

void perfil_fechar(void) {
  aberto = 0;
  sair = 1;
  pediuRelogio = 0;
  maisAberto = 0;
  diasFolhaAberta = 0;
  emTravas = 0;
  ponteiro_ocultar();
}

void perfil_suspender(void) {
  aberto = 0;
  sair = 0;
  pediuRelogio = 0;
}

void perfil_retomar(void) {
  aberto = 1;
  sair = 0;
  conqCacheValido = 0;
  overSobre = 0;
  ponteiro_ocultar();
}

int perfil_aberto(void) { return aberto; }
int perfil_quer_sair(void) { int q = sair; sair = 0; return q; }
int perfil_pediu_relogio(void) { int p = pediuRelogio; pediuRelogio = 0; return p; }

void perfil_abrir_aba(int aba) {
  int alvo = aba ? 1 : 0;
  pagAtual = alvo;
  segIdx = alvo;
  focoZ1 = Z1_MES;
  focoZ2 = Z2_HORA;
  tCena = 0;
  pfToqueLimpar();
}

void perfil_definir_carregando(int c) { carregando = c ? 1 : 0; }

void perfil_definir_dados(const PerfilDados *d) {
  carregando = 0;
  tempoAtualYM(&maxAno, &maxMes);
  if (!d) {
    memset(&dados, 0, sizeof dados);
    memset(&baseDados, 0, sizeof baseDados);
    temDados = 0;
    temBase = 0;
    baseAno = baseMes = 0;
    mesSelAno = maxAno;
    mesSelMes = maxMes;
    dados.ano = maxAno;
    dados.mes = maxMes;
    dados.nDias = diasCalendarioMes(maxAno, maxMes, &dados.primeiroDiaSemana);
    preencherPeriodoLocal(maxAno, maxMes, dados.periodo, sizeof dados.periodo);
    identidadePerfilFallback(&dados);
  } else {
    baseDados = *d;
    if (baseDados.ano <= 0 || baseDados.mes < 1 || baseDados.mes > 12) {
      baseDados.ano = maxAno;
      baseDados.mes = maxMes;
    }
    if (baseDados.nDias <= 0) {
      baseDados.nDias = diasCalendarioMes(baseDados.ano, baseDados.mes, &baseDados.primeiroDiaSemana);
    }
    if (!baseDados.periodo[0]) {
      preencherPeriodoLocal(baseDados.ano, baseDados.mes, baseDados.periodo, sizeof baseDados.periodo);
    }
    identidadePerfilFallback(&baseDados);
    temBase = 1;
    baseAno = baseDados.ano;
    baseMes = baseDados.mes;
    mesSelAno = baseAno;
    mesSelMes = baseMes;
    dados = baseDados;
    temDados = 1;
    erro[0] = 0;
    estado = PERFIL_ESTADO_PRONTO;
  }
  invalidarSobre();
  if (item >= nCards()) item = 0;
}

void perfil_definir_erro(const char *msg) {
  carregando = 0;
  estado = PERFIL_ESTADO_ERRO;
  snprintf(erro, sizeof erro, "%s", msg ? msg : "");
}

void perfil_definir_estado(PerfilEstado est, const char *msg) {
  carregando = 0;
  estado = est;
  snprintf(erro, sizeof erro, "%s", msg ? msg : "");
}

PerfilEstado perfil_estado(void) { return estado; }
int perfil_pediu_atualizar(void) { int p = pedirAtualizar; pedirAtualizar = 0; return p; }
int perfil_pediu_conquistas(void) { int p = pedirConquistas; pedirConquistas = 0; return p; }
int perfil_foco_conquistas(void) {
  return aberto && modo == PF_RESUMO && !emTravas && !diasFolhaAberta && maisAberto && maisSel == 1;
}

int perfil_item_selecionado(PerfilDestaque *saida) {
  if (dTemPedido) {
    dTemPedido = 0;
    if (saida) *saida = dPedido;
    return 1;
  }
  if (escolhido < 0 || escolhido >= nCards()) return 0;
  if (saida) *saida = dados.destaques[escolhido];
  escolhido = -1;
  return 1;
}

int perfil_pediu_amigo(char *id, size_t tam) {
  if (!pedirAmigo) return 0;
  pedirAmigo = 0;
  if (id && tam) snprintf(id, tam, "%s", dId);
  return dId[0] != 0;
}

int perfil_pediu_caca(void) { int v = pedirCaca; pedirCaca = 0; return v; }
int perfil_pediu_diario(void) { int v = pedirDiario; pedirDiario = 0; return v; }

int perfil_pediu_retomar_sono(char *id, size_t tam, int *t, int *e, int *seg, int *dur) {
  if (!pedirSono) return 0;
  pedirSono = 0;
  if (id && tam) snprintf(id, tam, "%s", sonoPedido.id);
  if (t) *t = sonoPedido.t;
  if (e) *e = sonoPedido.e;
  if (seg) *seg = sonoPedido.dormiuSeg;
  if (dur) *dur = sonoPedido.durSeg;
  return sonoPedido.id[0] != 0;
}

void perfil_voltar_ao_duelo(void) {
  int k;
  if (!veioDoDuelo) return;
  k = dId[0] ? socialvis_amigo_indice(dId) : -1;
  if (k >= 0 && temDados) duelo(k, 1);
}

// --- Navegacao por teclado / D-pad ----------------------------------------

static int erroBloqueiaCorpo(void) {
  return !temDados && (estado == PERFIL_ESTADO_ERRO ||
                       estado == PERFIL_ESTADO_INDISPONIVEL ||
                       estado == PERFIL_ESTADO_PRIVADO);
}

static int col1ParaDireita(void) {
  if (nCards() > 0 && !erroBloqueiaCorpo()) {
    focoZ1 = Z1_DEST;
    if (item >= nCards()) item = 0;
  } else if (rostosCabem() > 0) {
    focoZ1 = Z1_AMIGO;
    if (amigo >= rostosCabem()) amigo = 0;
  } else {
    focoZ1 = Z1_COMP;
  }
  return 1;
}

static int navegarPag1(SDL_Keycode k, int ok) {
  if (erroBloqueiaCorpo()) {
    if (focoZ1 == Z1_SEG) {
      if (k == SDLK_LEFT) {
        if (segIdx == 1) segIdx = 0;
        else sair = 1;
        return 1;
      }
      if (k == SDLK_RIGHT) {
        if (segIdx == 0) segIdx = 1;
        else focoZ1 = Z1_MAIS;
        return 1;
      }
      if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; return 1; }
      if (k == SDLK_DOWN) { focoZ1 = Z1_DEST; return 1; }
      if (ok && segIdx == 1) { pagAtual = 1; focoZ2 = Z2_SEG; ponteiro_ocultar(); return 1; }
      return 0;
    }
    if (focoZ1 == Z1_MAIS) {
      if (k == SDLK_LEFT) { focoZ1 = Z1_SEG; segIdx = 1; return 1; }
      if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; return 1; }
      if (k == SDLK_DOWN) { focoZ1 = Z1_DEST; return 1; }
      if (ok) { maisAberto = 1; maisSel = 0; ponteiro_ocultar(); return 1; }
      return 0;
    }
    if (k == SDLK_LEFT) { sair = 1; return 1; }
    if (k == SDLK_UP) { focoZ1 = Z1_SEG; segIdx = 0; return 1; }
    if (ok && !carregando) { pedirAtualizar = 1; return 1; }
    return 0;
  }

  switch (focoZ1) {
    case Z1_SEG:
      if (k == SDLK_LEFT) {
        if (segIdx == 1) segIdx = 0;
        else sair = 1;
        return 1;
      }
      if (k == SDLK_RIGHT) {
        if (segIdx == 0) segIdx = 1;
        else focoZ1 = Z1_MAIS;
        return 1;
      }
      if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; return 1; }
      if (k == SDLK_DOWN) { focoZ1 = Z1_MES; return 1; }
      if (ok) {
        if (segIdx == 1) { pagAtual = 1; focoZ2 = Z2_SEG; tCena = 0; ponteiro_ocultar(); }
        return 1;
      }
      break;

    case Z1_MES:
      if (k == SDLK_LEFT) { mudarMes(-1); return 1; }
      if (k == SDLK_RIGHT) {
        if (!mesNoLimite(mesSelAno, mesSelMes)) mudarMes(1);
        else focoZ1 = Z1_MAIS;
        return 1;
      }
      if (k == SDLK_UP) { focoZ1 = Z1_SEG; segIdx = 0; return 1; }
      if (k == SDLK_DOWN) { focoZ1 = Z1_RITMO; return 1; }
      if (ok) { mudarMes(-1); return 1; }
      break;

    case Z1_MAIS:
      if (k == SDLK_LEFT) { focoZ1 = Z1_MES; return 1; }
      if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; return 1; }
      if (k == SDLK_DOWN) {
        if (rostosCabem() > 0) { focoZ1 = Z1_AMIGO; amigo = 0; }
        else focoZ1 = Z1_COMP;
        return 1;
      }
      if (ok) { maisAberto = 1; maisSel = 0; ponteiro_ocultar(); return 1; }
      break;

    case Z1_RITMO:
      if (k == SDLK_LEFT) { sair = 1; return 1; }
      if (k == SDLK_RIGHT) return col1ParaDireita();
      if (k == SDLK_UP) { focoZ1 = Z1_MES; return 1; }
      if (ok) { abrirFolhaDiasAtivos(); return 1; }
      break;

    case Z1_DEST:
      if (k == SDLK_UP) {
        if (item > 0) item--;
        else focoZ1 = Z1_MES;
        return 1;
      }
      if (k == SDLK_DOWN) {
        if (item + 1 < nCards()) item++;
        return 1;
      }
      if (k == SDLK_LEFT) { focoZ1 = Z1_RITMO; return 1; }
      if (k == SDLK_RIGHT) {
        int m = rostosCabem();
        if (m > 0) {
          focoZ1 = Z1_AMIGO;
          amigo = item < m ? item : m - 1;
        } else {
          focoZ1 = Z1_COMP;
        }
        return 1;
      }
      if (ok && nCards() > 0) { escolhido = item; return 1; }
      break;

    case Z1_AMIGO: {
      int m = rostosCabem();
      if (k == SDLK_UP) {
        if (amigo > 0) amigo--;
        else focoZ1 = Z1_MAIS;
        return 1;
      }
      if (k == SDLK_DOWN) {
        if (amigo + 1 < m) amigo++;
        else focoZ1 = Z1_COMP;
        return 1;
      }
      if (k == SDLK_LEFT) {
        if (nCards() > 0) {
          focoZ1 = Z1_DEST;
          item = amigo < nCards() ? amigo : nCards() - 1;
        } else {
          focoZ1 = Z1_RITMO;
        }
        return 1;
      }
      if (ok && m > 0) {
        const SvAmigo *am = socialvis_amigo(amigo);
        if (am && am->id[0]) {
          snprintf(dId, sizeof dId, "%s", am->id);
          pedirAmigo = 1;
          veioDoDuelo = 0;
          ponteiro_ocultar();
        }
        return 1;
      }
      break;
    }

    case Z1_COMP:
      if (k == SDLK_UP) {
        int m = rostosCabem();
        if (m > 0) { focoZ1 = Z1_AMIGO; amigo = m - 1; }
        else focoZ1 = Z1_MAIS;
        return 1;
      }
      if (k == SDLK_LEFT) {
        if (nCards() > 0) {
          focoZ1 = Z1_DEST;
          item = nCards() - 1;
        } else {
          focoZ1 = Z1_RITMO;
        }
        return 1;
      }
      if (ok) {
        if (rostosCabem() > 0) duelo(amigo, 1);
        else { pessoas_abrir(); ponteiro_ocultar(); }
        return 1;
      }
      break;
  }
  return 0;
}

static int navegarPag2(SDL_Keycode k, int ok) {
  int ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
  switch (focoZ2) {
    case Z2_SEG:
      if (k == SDLK_LEFT) {
        if (segIdx == 1) segIdx = 0;
        else sair = 1;
        return 1;
      }
      if (k == SDLK_RIGHT) {
        if (segIdx == 0) segIdx = 1;
        else focoZ2 = Z2_MAIS;
        return 1;
      }
      if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; return 1; }
      if (k == SDLK_DOWN) { focoZ2 = Z2_HORA; return 1; }
      if (ok) {
        if (segIdx == 0) { pagAtual = 0; focoZ1 = Z1_MES; tCena = 0; ponteiro_ocultar(); }
        return 1;
      }
      break;

    case Z2_MAIS:
      if (k == SDLK_LEFT) { focoZ2 = Z2_SEG; segIdx = 1; return 1; }
      if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; return 1; }
      if (k == SDLK_DOWN) { focoZ2 = Z2_CORES; return 1; }
      if (ok) { maisAberto = 1; maisSel = 0; ponteiro_ocultar(); return 1; }
      break;

    case Z2_HORA:
      if (k == SDLK_LEFT) {
        if (horaModo > 0) horaModo--;
        else sair = 1;
        return 1;
      }
      if (k == SDLK_RIGHT) {
        if (horaModo < 2) horaModo++;
        else focoZ2 = Z2_CORES;
        return 1;
      }
      if (k == SDLK_UP) { focoZ2 = Z2_SEG; return 1; }
      if (k == SDLK_DOWN) { focoZ2 = Z2_PARC; return 1; }
      if (ok) { horaModo = (horaModo + 1) % 3; return 1; }
      break;

    case Z2_CORES:
      if (k == SDLK_LEFT) {
        if (sobreDados.nCores > 0 && corIdx > 0) corIdx--;
        else focoZ2 = Z2_HORA;
        return 1;
      }
      if (k == SDLK_RIGHT) {
        if (sobreDados.nCores > 0 && corIdx + 1 < sobreDados.nCores) corIdx++;
        return 1;
      }
      if (k == SDLK_UP) { focoZ2 = Z2_MAIS; return 1; }
      if (k == SDLK_DOWN) { focoZ2 = Z2_SONO; sonoIdx = 0; return 1; }
      break;

    case Z2_PARC:
      if (k == SDLK_LEFT) { sair = 1; return 1; }
      if (k == SDLK_RIGHT) { focoZ2 = Z2_SONO; sonoIdx = 0; return 1; }
      if (k == SDLK_UP) { focoZ2 = Z2_HORA; return 1; }
      break;

    case Z2_SONO:
      if (k == SDLK_UP) {
        if (sonoIdx > 0) sonoIdx--;
        else focoZ2 = Z2_CORES;
        return 1;
      }
      if (k == SDLK_DOWN) {
        if (sonoIdx + 1 < ns) sonoIdx++;
        return 1;
      }
      if (k == SDLK_LEFT) { focoZ2 = Z2_PARC; return 1; }
      if (ok && ns > 0 && sonoIdx >= 0 && sonoIdx < ns) {
        sonoPedido = sobreDados.sonos[sonoIdx];
        pedirSono = 1;
        ponteiro_ocultar();
        return 1;
      }
      break;
  }
  return 0;
}

void perfil_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  int voltar;
  pediuRelogio = 0;
  if (!aberto || !e || e->type != SDL_KEYDOWN) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toquerol_limpar(&pfToque);
#endif
  k = e->key.keysym.sym;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE);
  voltar = (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
            k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK);

  if (emTravas) {
    if (!travaui_perfil_evento(e)) {
      emTravas = 0;
      ponteiro_ocultar();
    }
    return;
  }

  if (maisAberto) {
    if (voltar || k == SDLK_LEFT) {
      maisAberto = 0;
      ponteiro_ocultar();
      return;
    }
    if (k == SDLK_UP) { maisSel = (maisSel + 4) % 5; return; }
    if (k == SDLK_DOWN) { maisSel = (maisSel + 1) % 5; return; }
    if (ok) { executarMaisRow(maisSel); return; }
    return;
  }

  if (diasFolhaAberta) {
    int maxVis = 6;
    if (voltar || k == SDLK_LEFT) {
      diasFolhaAberta = 0;
      ponteiro_ocultar();
      return;
    }
    if (k == SDLK_UP && diasFolhaSel > 0) {
      diasFolhaSel--;
      if (diasFolhaSel < diasFolhaScroll) diasFolhaScroll = diasFolhaSel;
      return;
    }
    if (k == SDLK_DOWN && diasFolhaSel + 1 < nDiasFolha) {
      diasFolhaSel++;
      if (diasFolhaSel >= diasFolhaScroll + maxVis) diasFolhaScroll = diasFolhaSel - maxVis + 1;
      return;
    }
    if (ok) {
      diasFolhaAberta = 0;
      ponteiro_ocultar();
      return;
    }
    return;
  }

  if (voltar) {
    if (modo == PF_DUELO) { sairDuelo(); return; }
    perfil_fechar();
    return;
  }

  if (modo == PF_DUELO) {
    eventoDuelo(k, ok);
    return;
  }

  if (k == SDLK_r) {
    if (!carregando) pedirAtualizar = 1;
    return;
  }

  if (pagAtual == 0) navegarPag1(k, ok);
  else navegarPag2(k, ok);
}

void perfil_atualizar(float dt, Uint32 agora) {
  int i, reduzida = ajustes_animacoes_reduzidas();
  float sp = NV_MOLA_FOCO;
  (void)agora;
  if (aberto) tCena += dt;
  entrada = anim_mola(entrada, aberto ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  if (!aberto && entrada < 0.002f) entrada = 0.0f;

  if (emTravas) {
    travaui_perfil_atualizar(dt);
    return;
  }

  {
    int emSeg = (pagAtual == 0 && focoZ1 == Z1_SEG) || (pagAtual == 1 && focoZ2 == Z2_SEG);
    int emMais = (pagAtual == 0 && focoZ1 == Z1_MAIS) || (pagAtual == 1 && focoZ2 == Z2_MAIS);
    float segAlvo = (float)segIdx;
    float ritmoAlvo = (pagAtual == 0 && focoZ1 == Z1_RITMO) ? 1.0f : 0.0f;
    float mesAlvo = (pagAtual == 0 && focoZ1 == Z1_MES) ? 1.0f : 0.0f;
    float compAlvo = (pagAtual == 0 && focoZ1 == Z1_COMP) ? 1.0f : 0.0f;

    if (reduzida) {
      segFocoMola = emSeg ? 1.0f : 0.0f;
      segSelMola = segAlvo;
      maisFocoMola = emMais ? 1.0f : 0.0f;
      mesFocoMola = mesAlvo;
      ritmoFocoMola = ritmoAlvo;
      compFocoMola = compAlvo;
    } else {
      segFocoMola = anim_mola(segFocoMola, emSeg ? 1.0f : 0.0f, dt, sp);
      segSelMola = anim_mola(segSelMola, segAlvo, dt, sp);
      maisFocoMola = anim_mola(maisFocoMola, emMais ? 1.0f : 0.0f, dt, sp);
      mesFocoMola = anim_mola(mesFocoMola, mesAlvo, dt, sp);
      ritmoFocoMola = anim_mola(ritmoFocoMola, ritmoAlvo, dt, sp);
      compFocoMola = anim_mola(compFocoMola, compAlvo, dt, sp);
    }

    for (i = 0; i < PERFIL_MAX_DESTAQUES; i++) {
      float alv = (pagAtual == 0 && focoZ1 == Z1_DEST && i == item) ? 1.0f : 0.0f;
      cardFoco[i] = reduzida ? alv : anim_mola(cardFoco[i], alv, dt, sp);
    }
    for (i = 0; i < PF_ROSTOS_MAX; i++) {
      float alv = (pagAtual == 0 && focoZ1 == Z1_AMIGO && i == amigo) ? 1.0f : 0.0f;
      amigoFoco[i] = reduzida ? alv : anim_mola(amigoFoco[i], alv, dt, sp);
    }
    for (i = 0; i < 4; i++) {
      int z = i == 0 ? Z2_HORA : i == 1 ? Z2_CORES : i == 2 ? Z2_PARC : Z2_SONO;
      float alv = (pagAtual == 1 && focoZ2 == z) ? 1.0f : 0.0f;
      s2Foco[i] = reduzida ? alv : anim_mola(s2Foco[i], alv, dt, sp);
    }
    for (i = 0; i < 2; i++) {
      float alv = (pagAtual == 1 && focoZ2 == Z2_SONO && sonoIdx == i) ? 1.0f : 0.0f;
      sonoFoco[i] = reduzida ? alv : anim_mola(sonoFoco[i], alv, dt, sp);
    }
    for (i = 0; i < 5; i++) {
      float alv = (maisAberto && maisSel == i) ? 1.0f : 0.0f;
      maisRowFoco[i] = reduzida ? alv : anim_mola(maisRowFoco[i], alv, dt, sp);
    }
    for (i = 0; i < SV_FILA_MAX; i++) {
      float alv = (modo == PF_DUELO && dLinha == 1 && i == dCol) ? 1.0f : 0.0f;
      dFoco[i] = reduzida ? alv : anim_mola(dFoco[i], alv, dt, sp);
    }
  }

  if (modo == PF_DUELO && socialvis_revisao() != dRev) recarregarDuelo();
}

// --- Desenho: Cabecalho ----------------------------------------------------

static void avatarEu(GfxRect av, int anel, float a) {
  float ar, ag, ab;
  GLuint tx = dados.avatar[0] ? tex_obter_larg(dados.avatar, av.w + 40.0f) : 0;
  const char *nm = dados.nome[0] ? dados.nome : dados.usuario;
  acento(&ar, &ag, &ab);
  if (anel) gfx_anel_fora(av, 0.5f, 4.0f, 3.0f, ar, ag, ab, a);
  if (tx) {
    gfx_rect(av, 0, GFX_DISCO, 0, 0, 0, 0, .09f, .09f, .10f, a);
    gfx_tex_aspect_atual = tex_aspecto(dados.avatar);
    gfx_rect(av, tx, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0;
    return;
  }
  gfx_rect(av, 0, GFX_DISCO, 0, 0, 0, 0, ar * .35f, ag * .35f, ab * .35f, a);
  if (nm && nm[0]) {
    char ini[8] = "";
    size_t k = 1;
    while (nm[k] && ((unsigned char)nm[k] & 0xc0u) == 0x80u && k < 4) k++;
    snprintf(ini, sizeof ini, "%.*s", (int)k, nm);
    TxtLinha l = txt_linha(TXT_ROW_TITULO, ini, 245, 245, 243, 255);
    float esc = (av.w * 0.42f) / (float)(l.h > 0 ? l.h : 28);
    txtEsc(l, av.x + (av.w - (float)l.w * esc) * 0.5f,
           av.y + (av.h - (float)l.h * esc) * 0.5f, esc, a);
  } else {
    float p = av.w * 0.25f;
    gfx_icone((GfxRect){av.x + p, av.y + p, av.w - 2 * p, av.h - 2 * p},
              "menu_profile", .92f, .92f, .95f, a);
  }
}

static void desenharCabecalho(float a) {
  const char *tabs[2] = { i18n("Visão geral"), i18n("Sobre você") };
  float avW = PF_AVATAR;
  GfxRect av = { PF_X, PF_TOPO, avW, avW };
  float tx = PF_X + avW + 20.0f;
  float cy = PF_TOPO + avW * 0.5f;
  float segW = plrui_seg_ex(tabs, NULL, 2, pagAtual, segSelMola, segFocoMola, -1, 0, 0, 1);
  float rightLim = pfRetrato() ? PF_X + PF_W : PF_ROW1_LIMITE;
  float segX = rightLim - segW;
  float wTxt = segX - tx - 20.0f;
  const ContaPerfil *cp = perfis_item_ativo();
  const char *nm = dados.nome[0] ? dados.nome : dados.usuario[0] ? dados.usuario
                  : (cp && cp->nome[0]) ? cp->nome : i18n("Perfil");
  char sub[180];

  if (wTxt < 140.0f) {
    wTxt = 140.0f;
    segX = tx + wTxt + 16.0f;
    if (segX + segW > PF_X + PF_W) segX = PF_X + PF_W - segW;
  }

  avatarEu(av, 1, a);

  if (modo == PF_DUELO) {
    const SvAmigo *am = socialvis_amigo(amigo);
    snprintf(sub, sizeof sub, i18n("Você e %s"), am ? am->nome : "");
  } else {
    const char *c1 = sessao_logada() ? i18n("Conta Nuvio") : i18n("Diário local");
    const char *c2 = trakt_ativo() ? i18n("Trakt") : "";
    const char *c3 = simkl_ativo() ? i18n("Simkl") : "";
    snprintf(sub, sizeof sub, "%s · %s · %s", c1, c2, c3);
    plrui_limpar_sep(sub);
  }

  {
    TxtLinha lNome = txt_linha_corta(TXT_TITULO2, nm, PF_FORTE, PF_FORTE, PF_FORTE, 255, wTxt / PF_ESC_NOME);
    float hN = (float)lNome.h * PF_ESC_NOME;
    TxtLinha lSub = txt_linha_corta(TXT_CAPTION2, sub, PF_FRACO, PF_FRACO, PF_FRACO, 255, wTxt / PF_ESC_APOIO);
    float hS = (float)lSub.h * PF_ESC_APOIO;
    float y = cy - (hN + hS + 4.0f) * 0.5f;
    txtEsc(lNome, tx, y, PF_ESC_NOME, a);
    txtEsc(lSub, tx, y + hN + 4.0f, PF_ESC_APOIO, a);
  }

  if (modo == PF_DUELO) return;

  {
    float segY = PF_TOPO + (avW - T21_CTRL_H) * 0.5f;
    if (pfRetrato()) {
      segX = PF_X;
      segY = PF_TOPO + avW + 14.0f;
    }
    plrui_seg_ex(tabs, NULL, 2, pagAtual, segSelMola, segFocoMola, segX, segY, a, 1);
    {
      float x0 = segX + 4.0f;
      int i;
      for (i = 0; i < 2; i++) {
        float cw = txt_largura(TXT_ILHA_SEG, tabs[i]) + 34.0f;
        ponteiro_alvo(x0, segY, cw, T21_CTRL_H, focoSeg, toqueSeg, i, 0);
        x0 += cw + 4.0f;
      }
    }
  }
}

static void desenharLinhaControles(float a) {
  GfxRect bm = rBotaoMais();
  int emMais = (pagAtual == 0 && focoZ1 == Z1_MAIS) || (pagAtual == 1 && focoZ2 == Z2_MAIS);

  if (pagAtual == 0) {
    GfxRect sm = rSeletorMes();
    int noLim = mesNoLimite(mesSelAno, mesSelMes);
    const char *per = dados.periodo[0] ? dados.periodo : "...";
    float rPx = sm.h * 0.5f;
    int ink = (focoZ1 == Z1_MES) ? ajustes_tinta_foco() : PF_FORTE;

    if (focoZ1 == Z1_MES) {
      brilhoFoco(sm, mesFocoMola, a);
      plrui_pilula_foco(sm, a);
    } else {
      plrui_material_plano(sm, rPx, a);
    }
    gfx_icone((GfxRect){ sm.x + 14.0f, sm.y + (sm.h - 20.0f) * 0.5f, 20.0f, 20.0f },
              "pl_chevron-left", ink / 255.0f, ink / 255.0f, ink / 255.0f, a * 0.90f);
    gfx_icone((GfxRect){ sm.x + sm.w - 34.0f, sm.y + (sm.h - 20.0f) * 0.5f, 20.0f, 20.0f },
              "pl_chevron-right", ink / 255.0f, ink / 255.0f, ink / 255.0f,
              a * (noLim ? 0.25f : 0.90f));
    {
      TxtLinha l = txt_linha_corta(TXT_ILHA_SEG, per, ink, ink, ink, 255, sm.w - 80.0f);
      txt_desenhar_alpha(l, sm.x + (sm.w - (float)l.w) * 0.5f,
                         sm.y + (sm.h - (float)l.h) * 0.5f, a);
    }
    ponteiro_alvo(sm.x, sm.y, sm.w * 0.5f, sm.h, focoMes, toqueMesSeta, -1, 0);
    if (!noLim) ponteiro_alvo(sm.x + sm.w * 0.5f, sm.y, sm.w * 0.5f, sm.h, focoMes, toqueMesSeta, 1, 0);
    else ponteiro_alvo(sm.x + sm.w * 0.5f, sm.y, sm.w * 0.5f, sm.h, focoMes, NULL, 0, 0);
  } else {
    char chip[96];
    int anoRef = sobreDados.ano > 0 ? sobreDados.ano : maxAno;
    snprintf(chip, sizeof chip, i18n("%d · sessões no Nuvio"), anoRef);
    TxtLinha l = txt_linha(TXT_ILHA_SEG, chip, PF_MEDIO, PF_MEDIO, PF_MEDIO, 255);
    float cw = (float)l.w + 36.0f;
    GfxRect cr = { PF_X, PF_ROW2_Y, cw, T21_CTRL_H };
    plrui_material_plano(cr, cr.h * 0.5f, a);
    txt_desenhar_alpha(l, cr.x + 18.0f, cr.y + (cr.h - (float)l.h) * 0.5f, a);
  }

  (void)emMais;
  plrui_botao(bm.x, bm.y, i18n("Mais do perfil"), "aj_layout-dashboard", maisFocoMola, a);
  ponteiro_alvo(bm.x, bm.y, bm.w, bm.h, focoMais, toqueMais, 0, 0);
}

// --- Desenho: Pagina 1 (Visao geral) --------------------------------------

static void desenharNumero(int idx, const char *valor, const char *rotulo, float a) {
  GfxRect r = rNumero(idx);
  TxtLinha v, l;
  float hv, hl, y0;
  cartao(r, a);
  if (carregando && !temDados) {
    gfx_cor((GfxRect){ r.x + 24.0f, r.y + 34.0f, r.w * 0.45f, 34.0f }, 0.35f, 1, 1, 1, 0.09f * a);
    gfx_cor((GfxRect){ r.x + 24.0f, r.y + 82.0f, r.w * 0.65f, 14.0f }, 0.35f, 1, 1, 1, 0.06f * a);
    return;
  }
  v = txt_linha_corta(TXT_TITULO3, valor, PF_FORTE, PF_FORTE, PF_FORTE, 255, (r.w - 40.0f) / PF_ESC_BIG);
  l = txt_linha_corta(TXT_CAPTION2, rotulo, PF_FRACO, PF_FRACO, PF_FRACO, 255, (r.w - 40.0f) / PF_ESC_APOIO);
  hv = (float)v.h * PF_ESC_BIG;
  hl = (float)l.h * PF_ESC_APOIO;
  y0 = r.y + (r.h - (hv + 8.0f + hl)) * 0.5f;
  txtEsc(v, r.x + 24.0f, y0, PF_ESC_BIG, a);
  txtEsc(l, r.x + 24.0f, y0 + hv + 8.0f, PF_ESC_APOIO, a);
}

static void desenharNumeros(float a) {
  char tempo[64], nF[32], nE[32], nD[32];
  formatarDuracao(dados.minutos, tempo, sizeof tempo);
  snprintf(nF, sizeof nF, "%d", dados.filmes);
  snprintf(nE, sizeof nE, "%d", dados.episodios);
  snprintf(nD, sizeof nD, "%d", dados.diasAtivosMes);

  desenharNumero(0, tempo, i18n("Tempo registrado"), a * surge(1));
  desenharNumero(1, nF,    i18n("Filmes"),           a * surge(2));
  desenharNumero(2, nE,    i18n("Episódios"),        a * surge(3));
  desenharNumero(3, nD,    i18n("Dias ativos"),      a * surge(4));
}

static void desenharRitmoMes(float a) {
  static const char *DIAS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
  GfxRect r = rCartao(0);
  float x = r.x + PF_PAD_X;
  float w = r.w - PF_PAD_X * 2.0f;
  float ar, ag, ab;
  float cellGap = 6.0f;
  float cw = (w - cellGap * 6.0f) / 7.0f;
  float ch = 36.0f;
  float topY, legY;
  int i, d0 = dados.primeiroDiaSemana, n = dados.nDias;
  GfxRect cta = { x, r.y + r.h - PF_PAD_Y - T21_CTRL_H, w, T21_CTRL_H };

  acento(&ar, &ag, &ab);
  cartao(r, a);
  if (ritmoFocoMola > 0.01f) {
    gfx_anel_fora(r, PF_RAIO / r.h, 0.0f, 2.5f, ar, ag, ab, 0.75f * ritmoFocoMola * a);
  }
  pfAlvoCorpo(r.x, r.y, r.w, r.h, focoRitmo, toqueRitmo, 0, 0);

  escrever(TXT_ROW_TITULO, i18n("Ritmo do mês"), PF_FORTE, x, r.y + PF_PAD_Y, w, PF_ESC_CARD, a);
  topY = r.y + PF_PAD_Y + 42.0f;

  for (i = 0; i < 7; i++) {
    const char *ds = i18n(DIAS[i]);
    TxtLinha tl = txt_linha_corta(TXT_CAPTION2, ds, PF_APOIO, PF_APOIO, PF_APOIO, 255, cw / PF_ESC_APOIO);
    float cx = x + (float)i * (cw + cellGap) + (cw - (float)tl.w * PF_ESC_APOIO) * 0.5f;
    txtEsc(tl, cx, topY, PF_ESC_APOIO, a);
  }
  topY += 26.0f;

  if (carregando && !temDados) {
    for (i = 0; i < 28; i++) {
      int col = i % 7, lin = i / 7;
      GfxRect c = { x + (float)col * (cw + cellGap), topY + (float)lin * (ch + cellGap), cw, ch };
      gfx_cor(c, 8.0f / ch, 1, 1, 1, 0.05f * a);
    }
    return;
  }

  for (i = 0; i < n && i < PERFIL_MAX_DIAS; i++) {
    int slot = d0 + i;
    int col = slot % 7, lin = slot / 7;
    GfxRect c = { x + (float)col * (cw + cellGap), topY + (float)lin * (ch + cellGap), cw, ch };
    unsigned v = dados.atividade[i];
    if (v == 0) {
      gfx_cor(c, 8.0f / ch, 1, 1, 1, 0.055f * a);
    } else {
      float op = v >= 3 ? 0.86f : v == 2 ? 0.56f : 0.34f;
      gfx_cor(c, 8.0f / ch, ar, ag, ab, op * a);
    }
    {
      char num[16];
      int ink = v > 0 ? PF_FORTE : PF_FRACO;
      TxtLinha nl;
      snprintf(num, sizeof num, "%d", i + 1);
      nl = txt_linha(TXT_CAPTION2, num, ink, ink, ink, 255);
      txtEsc(nl, c.x + (c.w - (float)nl.w * PF_ESC_APOIO) * 0.5f,
             c.y + (c.h - (float)nl.h * PF_ESC_APOIO) * 0.5f - 1.0f, PF_ESC_APOIO, a);
    }
    if (i + 1 == dados.diaHoje) {
      gfx_cor((GfxRect){ c.x + c.w * 0.5f - 3.0f, c.y + c.h - 6.0f, 6.0f, 3.0f },
              0.5f, 1, 1, 1, 0.90f * a);
    }
  }

  legY = cta.y - (dados.temDataAprox ? 56.0f : 32.0f);
  {
    float lx = x;
    lx += escrever(TXT_CAPTION2, i18n("Baixa"), PF_FRACO, lx, legY, 80.0f, PF_ESC_APOIO, a) + 10.0f;
    for (i = 0; i < 4; i++) {
      GfxRect sq = { lx + (float)i * 22.0f, legY + 2.0f, 16.0f, 16.0f };
      float op = i == 0 ? 0.06f : i == 1 ? 0.34f : i == 2 ? 0.56f : 0.86f;
      gfx_cor(sq, 0.25f, i ? ar : 1.0f, i ? ag : 1.0f, i ? ab : 1.0f, op * a);
    }
    lx += 4.0f * 22.0f + 8.0f;
    escrever(TXT_CAPTION2, i18n("Alta"), PF_FRACO, lx, legY, 80.0f, PF_ESC_APOIO, a);
  }
  if (dados.temDataAprox) {
    escrever(TXT_CAPTION2, i18n("Datas aproximadas ficam fora do ritmo"), PF_APOIO,
             x, legY + 24.0f, w, PF_ESC_APOIO, a);
  }

  plrui_botao(cta.x, cta.y, i18n("Ver dias ativos"), "aj_calendar", ritmoFocoMola, a);
}

static const char *mesLowerNome(int mes) {
  static const char *MESES_L[12] = {
    "janeiro", "fevereiro", "março", "abril", "maio", "junho",
    "julho", "agosto", "setembro", "outubro", "novembro", "dezembro"
  };
  if (mes < 1 || mes > 12) return "";
  return i18n(MESES_L[mes - 1]);
}

static void desenharDestaques(float a) {
  GfxRect r = rCartao(1);
  float x = r.x + PF_PAD_X;
  float w = r.w - PF_PAD_X * 2.0f;
  char tit[120];
  int i, n = nCards();

  if (!temDados && !carregando) {
    t21_estado(r, T21_EMPTY, "menu_profile",
               i18n("Seu Diário ainda está vazio"),
               i18n("Assista a um filme ou episódio e ele aparece aqui. Para trazer o histórico de antes, vincule o Trakt."),
               NULL, 0.0f, a);
    return;
  }

  cartao(r, a);
  if (carregando && !temDados) {
    escrever(TXT_ROW_TITULO, i18n("Mais vistos"), PF_FORTE, x, r.y + PF_PAD_Y, w, PF_ESC_CARD, a);
    for (i = 0; i < 3; i++) {
      GfxRect lr = rLinhaDestaque(i);
      gfx_cor((GfxRect){ lr.x + 8.0f, lr.y + 8.0f, 60.0f, 90.0f }, 8.0f / 90.0f, 1, 1, 1, 0.07f * a);
      gfx_cor((GfxRect){ lr.x + 84.0f, lr.y + 22.0f, lr.w * 0.55f, 18.0f }, 0.35f, 1, 1, 1, 0.07f * a);
      gfx_cor((GfxRect){ lr.x + 84.0f, lr.y + 52.0f, lr.w * 0.35f, 14.0f }, 0.35f, 1, 1, 1, 0.05f * a);
    }
    return;
  }

  if (dados.destaquesRecentes) {
    snprintf(tit, sizeof tit, i18n("Recentes antes de %s"), mesLowerNome(mesSelMes));
  } else {
    snprintf(tit, sizeof tit, "%s", i18n("Mais vistos"));
  }
  escrever(TXT_ROW_TITULO, tit, PF_FORTE, x, r.y + PF_PAD_Y, w, PF_ESC_CARD, a);

  if (n == 0) {
    escrever(TXT_ILHA_SUB, i18n("Nenhuma reprodução neste período"), PF_FRACO,
             x, r.y + PF_PAD_Y + 60.0f, w, 1.0f, a);
    return;
  }

  for (i = 0; i < n; i++) {
    GfxRect lr = rLinhaDestaque(i);
    float f = cardFoco[i];
    float mh = lr.h - 12.0f;
    float mw = floorf(mh * (2.0f / 3.0f) + 0.5f);
    GfxRect mini = { lr.x + 8.0f, lr.y + (lr.h - mh) * 0.5f, mw, mh };
    const PerfilDestaque *h = &dados.destaques[i];
    const char *art = h->poster[0] ? h->poster : h->backdrop;
    GLuint tex = art[0] ? tex_obter_larg(art, mini.w) : 0;
    float tx = mini.x + mini.w + 14.0f;
    float tw = lr.x + lr.w - tx - 10.0f;

    pfAlvoCorpo(lr.x, lr.y, lr.w, lr.h, focoDest, toqueDest, i, 0);
    linhaFoco(lr, 14.0f / lr.h, f, a);

    if (tex) {
      gfx_tex_aspect_atual = tex_aspecto(art);
      gfx_rect(mini, tex, GFX_CARD, 0, 0, 0, 8.0f / mini.h, 1, 1, 1, a);
      gfx_tex_aspect_atual = 0;
    } else {
      gfx_cor(mini, 8.0f / mini.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    }

    {
      char sub[180], minTxt[32], titBuf[160], postBuf[512];
      const char *titTxt = h->titulo;
      if ((!titTxt[0] || !strcmp(titTxt, h->id)) &&
          diario_nome(h->id, titBuf, sizeof titBuf, NULL, postBuf, sizeof postBuf) &&
          titBuf[0]) {
        titTxt = titBuf;
        if (!tex && !art[0] && postBuf[0]) {
          GLuint tex2 = tex_obter_larg(postBuf, mini.w);
          if (tex2) {
            gfx_tex_aspect_atual = tex_aspecto(postBuf);
            gfx_rect(mini, tex2, GFX_CARD, 0, 0, 0, 8.0f / mini.h, 1, 1, 1, a);
            gfx_tex_aspect_atual = 0;
          }
        }
      }
      formatarDuracao(h->minutos, minTxt, sizeof minTxt);
      if (dados.destaquesRecentes) {
        snprintf(sub, sizeof sub, "%s", h->detalhe);
      } else {
        snprintf(sub, sizeof sub, "%s · %s · %dx", h->detalhe,
                 h->minutos > 0 ? minTxt : "", h->plays);
        plrui_limpar_sep(sub);
      }
      escrever(TXT_ROW_TITULO, titTxt, PF_FORTE, tx, lr.y + lr.h * 0.24f, tw, PF_ESC_LIN, a);
      escrever(TXT_CAPTION2, sub, f > 0.5f ? PF_MEDIO : PF_FRACO, tx, lr.y + lr.h * 0.58f,
               tw, PF_ESC_APOIO, a);
    }
  }
}

static void desenharAmigos(Uint32 agora, float a) {
  GfxRect r = rCartao(2);
  float x = r.x + PF_PAD_X;
  float w = r.w - PF_PAD_X * 2.0f;
  int i, m = rostosCabem(), nInd = recomenda_n();
  GfxRect comp = rComparar();
  char ind[48];

  cartao(r, a);
  escrever(TXT_ROW_TITULO, i18n("Amigos"), PF_FORTE, x, r.y + PF_PAD_Y, w * 0.5f, PF_ESC_CARD, a);

  if (nInd == 1) snprintf(ind, sizeof ind, "%s", i18n("1 indicação"));
  else snprintf(ind, sizeof ind, i18n("%d indicações"), nInd);
  {
    TxtLinha pi = txt_linha(TXT_CAPTION2, ind, PF_MEDIO, PF_MEDIO, PF_MEDIO, 255);
    float pw = (float)pi.w * PF_ESC_APOIO + 22.0f;
    float ph = 28.0f;
    GfxRect pr = { r.x + r.w - PF_PAD_X - pw, r.y + PF_PAD_Y - 1.0f, pw, ph };
    plrui_material_plano(pr, ph * 0.5f, a);
    txtEsc(pi, pr.x + 11.0f, pr.y + (pr.h - (float)pi.h * PF_ESC_APOIO) * 0.5f, PF_ESC_APOIO, a);
  }

  if (carregando && !temDados) {
    for (i = 0; i < 3; i++) {
      GfxRect lr = rLinhaAmigo(i);
      gfx_cor((GfxRect){ lr.x + 8.0f, lr.y + 8.0f, PF_ROSTO, PF_ROSTO }, 0.5f, 1, 1, 1, 0.07f * a);
      gfx_cor((GfxRect){ lr.x + 84.0f, lr.y + 22.0f, lr.w * 0.5f, 16.0f }, 0.35f, 1, 1, 1, 0.07f * a);
    }
    return;
  }

  if (m == 0) {
    escrever(TXT_ILHA_SUB, i18n("Adicione amigos para comparar e trocar indicações."),
             PF_FRACO, x, r.y + PF_PAD_Y + 66.0f, w, 1.0f, a);
  } else {
    for (i = 0; i < m; i++) {
      const SvAmigo *am = socialvis_amigo(i);
      GfxRect lr = rLinhaAmigo(i);
      float f = amigoFoco[i];
      if (!am) continue;
      linhaFoco(lr, 16.0f / lr.h, f, a);
      svd_rosto((GfxRect){ lr.x + 8.0f, lr.y + (lr.h - PF_ROSTO) * 0.5f, PF_ROSTO, PF_ROSTO },
                am, f, a, agora);
      escrever(TXT_ROW_TITULO, am->nome, PF_FORTE, lr.x + 86.0f, lr.y + lr.h * 0.22f,
               lr.w - 98.0f, PF_ESC_LIN, a);
      escrever(TXT_CAPTION2, am->nTit ? am->tit[0].titulo : i18n("Ver perfil"),
               f > 0.5f ? PF_MEDIO : PF_FRACO, lr.x + 86.0f, lr.y + lr.h * 0.57f,
               lr.w - 98.0f, PF_ESC_APOIO, a);
      pfAlvoCorpo(lr.x, lr.y, lr.w, lr.h, focoAmigoRow, toqueAmigoRow, i, 0);
    }
  }

  plrui_botao(comp.x, comp.y, compararRotulo(), m > 0 ? "aj_users" : "aj_user-plus", compFocoMola, a);
  pfAlvoCorpo(comp.x, comp.y, comp.w, comp.h, focoComparar, toqueComparar, 0, 0);
}

// --- Desenho: Pagina 2 (Sobre voce, grade 2x2 GLES2) ----------------------

static void desenharCardHorarios(GfxRect r, float f, float a) {
  static const char *DIAS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
  static const char *DIAS_C[7] = {
    "domingo", "segunda", "terça", "quarta", "quinta", "sexta", "sábado"
  };
  const char *modos[3] = { i18n("Tudo"), i18n("Filmes"), i18n("Séries") };
  const int (*mat)[24] = horaModo == 1 ? sobreDados.relogioFilmes
                       : horaModo == 2 ? sobreDados.relogioSeries
                                       : sobreDados.relogio;
  float ar, ag, ab;
  float x = r.x + PF_PAD_X, w = r.w - PF_PAD_X * 2.0f;
  float gridX = x + 46.0f, gridW = w - 46.0f;
  float gridY = r.y + PF_PAD_Y + 52.0f;
  float gridH = r.h - PF_PAD_Y - 52.0f - 84.0f;
  float gapX = 3.0f, gapY = 3.0f;
  float cw = (gridW - gapX * 23.0f) / 24.0f;
  float ch = (gridH - gapY * 6.0f) / 7.0f;
  int d, h, maxV = 0, pDia = -1, pHora = -1;
  float sw;

  acento(&ar, &ag, &ab);
  cartao(r, a);
  if (f > 0.01f) gfx_anel_fora(r, PF_RAIO / r.h, 0.0f, 2.5f, ar, ag, ab, 0.70f * f * a);
  escrever(TXT_ROW_TITULO, i18n("Horários das sessões"), PF_FORTE, x, r.y + PF_PAD_Y, w * 0.52f, PF_ESC_CARD, a);

  sw = plrui_seg_ex(modos, NULL, 3, horaModo, (float)horaModo, f, -1, 0, 0, 1);
  {
    float sx = r.x + r.w - PF_PAD_X - sw;
    float sy = r.y + PF_PAD_Y - 6.0f;
    float cx = sx + 4.0f;
    plrui_seg_ex(modos, NULL, 3, horaModo, (float)horaModo, f, sx, sy, a, 1);
    for (d = 0; d < 3; d++) {
      float mw = txt_largura(TXT_ILHA_SEG, modos[d]) + 34.0f;
      pfAlvoCorpo(cx, sy, mw, T21_CTRL_H, NULL, toqueHoraModo, d, 0);
      cx += mw + 4.0f;
    }
  }

  for (d = 0; d < 7; d++) {
    for (h = 0; h < 24; h++) {
      int v = mat[d][h];
      if (v > maxV) { maxV = v; pDia = d; pHora = h; }
    }
  }

  for (d = 0; d < 7; d++) {
    float ry = gridY + (float)d * (ch + gapY);
    escrever(TXT_CAPTION2, i18n(DIAS[d]), PF_FRACO, x, ry + (ch - 14.0f) * 0.5f, 40.0f, PF_ESC_APOIO, a);
    for (h = 0; h < 24; h++) {
      GfxRect cell = { gridX + (float)h * (cw + gapX), ry, cw, ch };
      int v = mat[d][h];
      if (v <= 0 || maxV <= 0) {
        gfx_cor(cell, 0.20f, 1.0f, 1.0f, 1.0f, 0.055f * a);
      } else {
        float ratio = (float)v / (float)maxV;
        float op = 0.25f + 0.72f * ratio;
        gfx_cor(cell, 0.20f, ar, ag, ab, op * a);
      }
    }
  }

  {
    static const int TICKS[4] = { 0, 6, 12, 18 };
    int k;
    float ty = gridY + 7.0f * (ch + gapY) + 4.0f;
    for (k = 0; k < 4; k++) {
      char lbl[16];
      snprintf(lbl, sizeof lbl, "%dh", TICKS[k]);
      escrever(TXT_CAPTION2, lbl, PF_APOIO,
               gridX + (float)TICKS[k] * (cw + gapX), ty, 44.0f, PF_ESC_APOIO, a);
    }
  }

  {
    float fy = r.y + r.h - PF_PAD_Y - 18.0f;
    if (pDia >= 0 && pHora >= 0 && maxV > 0) {
      struct tm tmPico;
      char hStr[32], msg[160];
      memset(&tmPico, 0, sizeof tmPico);
      tmPico.tm_wday = pDia;
      tmPico.tm_hour = pHora;
      tmPico.tm_min = 0;
      hora_tela(hStr, sizeof hStr, &tmPico);
      snprintf(msg, sizeof msg, i18n("Seu pico é %s por volta de %s (%d sessões)"),
               i18n(DIAS_C[pDia]), hStr, maxV);
      escrever(TXT_CAPTION2, msg, PF_MEDIO, x, fy, w, PF_ESC_APOIO, a);
    } else {
      escrever(TXT_CAPTION2, i18n("Sem horários confirmados neste recorte ainda."),
               PF_FRACO, x, fy, w, PF_ESC_APOIO, a);
    }
  }
}

static void desenharCardCores(GfxRect r, float f, float a) {
  float ar, ag, ab;
  float x = r.x + PF_PAD_X, w = r.w - PF_PAD_X * 2.0f;
  float barY = r.y + PF_PAD_Y + 54.0f;
  float barH = r.h - PF_PAD_Y * 2.0f - 108.0f;
  int i, n = sobreDados.nCores;
  char badge[32];

  acento(&ar, &ag, &ab);
  cartao(r, a);
  if (f > 0.01f) gfx_anel_fora(r, PF_RAIO / r.h, 0.0f, 2.5f, ar, ag, ab, 0.70f * f * a);

  escrever(TXT_ROW_TITULO, i18n("Ano em cores"), PF_FORTE, x, r.y + PF_PAD_Y, w * 0.7f, PF_ESC_CARD, a);
  snprintf(badge, sizeof badge, "%d / %d", n, PERFIL_MAX_CORES);
  escreverDir(TXT_CAPTION2, badge, PF_FRACO, r.x + r.w - PF_PAD_X, r.y + PF_PAD_Y + 4.0f,
              120.0f, PF_ESC_APOIO, a);

  if (n <= 0) {
    gfx_cor((GfxRect){ x, barY + 24.0f, w, barH - 48.0f }, 12.0f / fmaxf(barH - 48.0f, 20.0f),
            1, 1, 1, 0.05f * a);
    escrever(TXT_ILHA_SUB, i18n("As paletas de cada obra que você vê aparecem aqui."),
             PF_FRACO, x, r.y + r.h - PF_PAD_Y - 26.0f, w, 1.0f, a);
    return;
  }

  {
    float gap = n > 24 ? 3.0f : 6.0f;
    float bw = (w - gap * (float)(n - 1)) / (float)n;
    if (bw > 48.0f) bw = 48.0f;
    for (i = 0; i < n; i++) {
      uint32_t c = sobreDados.cores[i].cor;
      float rr = (float)((c >> 16) & 0xFFu) / 255.0f;
      float gg = (float)((c >> 8) & 0xFFu) / 255.0f;
      float bb = (float)(c & 0xFFu) / 255.0f;
      int sel = (i == corIdx);
      float ext = sel ? 12.0f : 0.0f;
      GfxRect sb = { x + (float)i * (bw + gap), barY - ext * 0.5f, bw, barH + ext };
      gfx_cor(sb, 4.0f / sb.h, rr, gg, bb, a);
      if (sel) {
        gfx_anel_fora(sb, 4.0f / sb.h, 0.0f, 2.0f, 1.0f, 1.0f, 1.0f, (f > 0.2f ? 0.95f : 0.65f) * a);
      }
      pfAlvoCorpo(sb.x, barY - 8.0f, bw + gap, barH + 16.0f, focoCorStrip, focoCorStrip, i, 0);
    }
  }

  if (corIdx >= 0 && corIdx < n) {
    const PerfilCor *pc = &sobreDados.cores[corIdx];
    time_t tx = (time_t)pc->quando;
    struct tm tmC;
    char dStr[40] = "", linha[200];
    if (localtime_r(&tx, &tmC)) {
      idioma_data_curta(ajustes_idioma(), tmC.tm_mday,
                        idioma_mes_curto(ajustes_idioma(), tmC.tm_mon),
                        tmC.tm_year + 1900, dStr, sizeof dStr);
    }
    snprintf(linha, sizeof linha, "%s · %s", pc->titulo, dStr);
    plrui_limpar_sep(linha);
    escrever(TXT_ROW_TITULO, linha, PF_MEDIO, x, r.y + r.h - PF_PAD_Y - 26.0f,
             w, PF_ESC_LIN, a);
  }
}

static void desenharCardParceiros(GfxRect r, float f, float a) {
  float ar, ag, ab;
  float x = r.x + PF_PAD_X, w = r.w - PF_PAD_X * 2.0f;
  float y = r.y + PF_PAD_Y + 46.0f;
  int i, n = sobreDados.nParceiros;

  acento(&ar, &ag, &ab);
  cartao(r, a);
  if (f > 0.01f) gfx_anel_fora(r, PF_RAIO / r.h, 0.0f, 2.5f, ar, ag, ab, 0.70f * f * a);
  escrever(TXT_ROW_TITULO, i18n("Parceiros de sofá"), PF_FORTE, x, r.y + PF_PAD_Y, w, PF_ESC_CARD, a);

  if (n <= 0) {
    escrever(TXT_ILHA_SUB, i18n("Sessões confirmadas com outros perfis da casa aparecem aqui."),
             PF_FRACO, x, y + 16.0f, w, 1.0f, a);
    return;
  }

  {
    float rh = 52.0f, gap = 8.0f;
    for (i = 0; i < n && i < PERFIL_MAX_PARCEIROS; i++) {
      const PerfilParceiro *pp = &sobreDados.parceiros[i];
      GfxRect lr = { x, y + (float)i * (rh + gap), w, rh };
      char ini[8] = "P", ses[48];
      size_t k = 1;
      plrui_material_plano(lr, 14.0f, a);
      if (pp->nome[0]) {
        while (pp->nome[k] && ((unsigned char)pp->nome[k] & 0xc0u) == 0x80u && k < 4) k++;
        snprintf(ini, sizeof ini, "%.*s", (int)k, pp->nome);
      }
      gfx_rect((GfxRect){ lr.x + 10.0f, lr.y + 8.0f, 36.0f, 36.0f },
               0, GFX_DISCO, 0, 0, 0, 0, ar * 0.4f, ag * 0.4f, ab * 0.4f, a);
      {
        TxtLinha il = txt_linha(TXT_CAPTION2, ini, PF_FORTE, PF_FORTE, PF_FORTE, 255);
        txtEsc(il, lr.x + 10.0f + (36.0f - (float)il.w * PF_ESC_APOIO) * 0.5f,
               lr.y + 8.0f + (36.0f - (float)il.h * PF_ESC_APOIO) * 0.5f, PF_ESC_APOIO, a);
      }
      escrever(TXT_ROW_TITULO, pp->nome, PF_FORTE, lr.x + 58.0f, lr.y + 13.0f,
               lr.w - 200.0f, PF_ESC_LIN, a);
      if (pp->sessoes == 1) snprintf(ses, sizeof ses, "%s", i18n("1 sessão"));
      else snprintf(ses, sizeof ses, i18n("%d sessões"), pp->sessoes);
      escreverDir(TXT_CAPTION2, ses, PF_FRACO, lr.x + lr.w - 14.0f, lr.y + 16.0f,
                  140.0f, PF_ESC_APOIO, a);
    }
  }
}

static void desenharCardSono(GfxRect r, float f, float a) {
  float ar, ag, ab;
  float x = r.x + PF_PAD_X, w = r.w - PF_PAD_X * 2.0f;
  float y = r.y + PF_PAD_Y + 46.0f;
  int i, ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
  char mesCnt[48];

  acento(&ar, &ag, &ab);
  cartao(r, a);
  if (f > 0.01f) gfx_anel_fora(r, PF_RAIO / r.h, 0.0f, 2.5f, ar, ag, ab, 0.70f * f * a);
  escrever(TXT_ROW_TITULO, i18n("Pegou no sono"), PF_FORTE, x, r.y + PF_PAD_Y, w * 0.55f, PF_ESC_CARD, a);

  {
    const char *selo = i18n("Só neste perfil");
    TxtLinha sl = txt_linha(TXT_CAPTION2, selo, PF_MEDIO, PF_MEDIO, PF_MEDIO, 255);
    float pw = (float)sl.w * PF_ESC_APOIO + 22.0f;
    GfxRect pr = { r.x + r.w - PF_PAD_X - pw, r.y + PF_PAD_Y - 1.0f, pw, 28.0f };
    plrui_material_plano(pr, 14.0f, a);
    txtEsc(sl, pr.x + 11.0f, pr.y + (pr.h - (float)sl.h * PF_ESC_APOIO) * 0.5f, PF_ESC_APOIO, a);
  }

  if (sobreDados.sonosMes == 1) snprintf(mesCnt, sizeof mesCnt, "%s", i18n("1 neste mês"));
  else snprintf(mesCnt, sizeof mesCnt, i18n("%d neste mês"), sobreDados.sonosMes);
  escrever(TXT_CAPTION2, mesCnt, PF_FRACO, x, y - 4.0f, w, PF_ESC_APOIO, a);
  y += 26.0f;

  if (ns <= 0) {
    escrever(TXT_ILHA_SUB, i18n("Quando confirmar que dormiu, a retomada aparece aqui."),
             PF_FRACO, x, y + 12.0f, w, 1.0f, a);
    return;
  }

  {
    float rh = (r.y + r.h - PF_PAD_Y - y - 10.0f) * 0.5f;
    if (rh > 84.0f) rh = 84.0f;
    for (i = 0; i < ns; i++) {
      const PerfilSono *sn = &sobreDados.sonos[i];
      GfxRect lr = { x, y + (float)i * (rh + 10.0f), w, rh };
      float rf = sonoFoco[i];
      char rot[24] = "", det[160];
      linhaFoco(lr, 14.0f / lr.h, rf, a);
      if (rf <= 0.01f) plrui_material_plano(lr, 14.0f, a);
      gfx_icone((GfxRect){ lr.x + 14.0f, lr.y + (lr.h - 22.0f) * 0.5f, 22.0f, 22.0f },
                "aj_moon", ar, ag, ab, a * 0.90f);
      if (sn->dormiuSeg > 0) dormiu_rotulo(sn->dormiuSeg, rot, sizeof rot);
      if ((sn->t || sn->e) && rot[0]) {
        snprintf(det, sizeof det, "T%dE%d · ~%s", sn->t, sn->e, rot);
      } else if (sn->t || sn->e) {
        snprintf(det, sizeof det, "T%dE%d", sn->t, sn->e);
      } else if (rot[0]) {
        snprintf(det, sizeof det, "~%s", rot);
      } else {
        snprintf(det, sizeof det, "%s", i18n("Retomar"));
      }
      escrever(TXT_ROW_TITULO, sn->titulo, PF_FORTE, lr.x + 48.0f, lr.y + lr.h * 0.18f,
               lr.w - 170.0f, PF_ESC_LIN, a);
      escrever(TXT_CAPTION2, det, PF_FRACO, lr.x + 48.0f, lr.y + lr.h * 0.56f,
               lr.w - 170.0f, PF_ESC_APOIO, a);
      escreverDir(TXT_CAPTION2, i18n("Retomar"), rf > 0.5f ? PF_FORTE : PF_MEDIO,
                  lr.x + lr.w - 16.0f, lr.y + (lr.h - 18.0f) * 0.5f, 110.0f, PF_ESC_APOIO, a);
      pfAlvoCorpo(lr.x, lr.y, lr.w, lr.h, NULL, toqueSonoRow, i, 0);
    }
  }
}

static void desenharSobreVoce(float a) {
  int i;
  assegurarSobre();
  for (i = 0; i < 4; i++) {
    GfxRect r = rSobreCard(i);
    float f = s2Foco[i];
    if (i == 0) desenharCardHorarios(r, f, a * surge(1));
    else if (i == 1) desenharCardCores(r, f, a * surge(2));
    else if (i == 2) desenharCardParceiros(r, f, a * surge(3));
    else desenharCardSono(r, f, a * surge(4));
  }
}

// --- Desenho: Folhas (Mais do perfil & Dias ativos) ------------------------

static void desenharFolhaMais(float a) {
  float w = 620.0f, h = 552.0f;
  GfxRect sh = { (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
  const char *rot[5] = {
    i18n("Diário"), i18n("Conquistas"), i18n("Caça à filmografia"),
    i18n("Travas de série"), i18n("Celulares")
  };
  const char *ico[5] = { "aj_bookmark", "aj_star", "aj_crosshair", "aj_lock", "aj_smartphone" };
  char cnt[5][32];
  CompDispositivo disps[COMP_MAX_DISPOSITIVOS];
  int nPar = companion_dispositivos(disps, COMP_MAX_DISPOSITIVOS);
  int nOn = companion_conectado_n();
  float x = sh.x + T21_SHEET_PAD, cw = sh.w - 2.0f * T21_SHEET_PAD;
  float y = sh.y + T21_SHEET_PAD;
  int i;

  ponteiro_camada();
  gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, 0.03f, 0.035f, 0.045f, 0.72f * a);
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, toqueFecharFolha, 0, 0);

  t21_ilha_folha(sh, T21_R_MODAL, a);
  ponteiro_alvo(sh.x, sh.y, sh.w, sh.h, NULL, NULL, 0, 0);

  texto(TXT_TITULO3, i18n("Mais do perfil"), PF_FORTE, x, y, a);
  escreverDir(TXT_CAPTION2, i18n("Fechar"), PF_FRACO, sh.x + sh.w - T21_SHEET_PAD, y + 6.0f,
              120.0f, PF_ESC_APOIO, a);
  ponteiro_alvo(sh.x + sh.w - 130.0f, sh.y + 12.0f, 120.0f, 44.0f, NULL, toqueFecharFolha, 0, 0);

  snprintf(cnt[0], sizeof cnt[0], "%d", diario_n(0));
  snprintf(cnt[1], sizeof cnt[1], "%d", conquistasGanhosCount());
  snprintf(cnt[2], sizeof cnt[2], "%d", caca_n());
  snprintf(cnt[3], sizeof cnt[3], "%d", travasPerfilCount());
  snprintf(cnt[4], sizeof cnt[4], "%d", nOn > 0 ? nOn : nPar);

  y += 66.0f;
  for (i = 0; i < 5; i++) {
    GfxRect lr = { x, y + (float)i * 78.0f, cw, 66.0f };
    float rf = maisRowFoco[i];
    if (rf > 0.01f) linhaFoco(lr, 16.0f / lr.h, rf, a);
    else plrui_material_plano(lr, 16.0f, a);
    gfx_icone((GfxRect){ lr.x + 18.0f, lr.y + (lr.h - 24.0f) * 0.5f, 24.0f, 24.0f },
              ico[i], 0.95f, 0.95f, 0.94f, a * 0.88f);
    if (i == 4 && nOn > 0) {
      gfx_cor((GfxRect){ lr.x + 36.0f, lr.y + (lr.h - 24.0f) * 0.5f + 17.0f, 8.0f, 8.0f },
              0.5f, 0.24f, 0.80f, 0.45f, a);
    }
    escrever(TXT_ROW_TITULO, rot[i], PF_FORTE, lr.x + 56.0f, lr.y + (lr.h - 22.0f) * 0.5f,
             lr.w - 150.0f, PF_ESC_LIN, a);
    escreverDir(TXT_ROW_TITULO, cnt[i], rf > 0.5f ? PF_FORTE : PF_MEDIO,
                lr.x + lr.w - 20.0f, lr.y + (lr.h - 22.0f) * 0.5f, 80.0f, PF_ESC_LIN, a);
    ponteiro_alvo(lr.x, lr.y, lr.w, lr.h, focoMaisRow, toqueMaisRow, i, 0);
  }

  {
    const char *dT[2] = { "OK", "Voltar" };
    const char *dR[2] = { i18n("Abrir"), i18n("Fechar") };
    plrui_dicas(dT, dR, 2, sh.x + sh.w - T21_SHEET_PAD, sh.y + sh.h - 28.0f, 1, a);
  }
}

static void desenharFolhaDias(float a) {
  float w = 820.0f, h = 720.0f;
  GfxRect sh = { (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
  float x = sh.x + T21_SHEET_PAD, cw = sh.w - 2.0f * T21_SHEET_PAD;
  float y = sh.y + T21_SHEET_PAD;
  int idioma = ajustes_idioma();
  int i, maxVis = 6;
  float btnW = plrui_botao_largura(i18n("Fechar"), NULL);
  GfxRect fecharBtn = { sh.x + sh.w - T21_SHEET_PAD - btnW, y - 4.0f, btnW, T21_CTRL_H };

  ponteiro_camada();
  gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, 0.03f, 0.035f, 0.045f, 0.72f * a);
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, toqueFecharFolha, 1, 0);

  t21_ilha_folha(sh, T21_R_MODAL, a);
  ponteiro_alvo(sh.x, sh.y, sh.w, sh.h, NULL, NULL, 0, 0);

  texto(TXT_TITULO3, i18n("Dias ativos"), PF_FORTE, x, y, a);
  escrever(TXT_CAPTION2, dados.periodo, PF_FRACO, x, y + 52.0f, cw - btnW - 20.0f, PF_ESC_APOIO, a);
  plrui_botao(fecharBtn.x, fecharBtn.y, i18n("Fechar"), NULL, 1.0f, a);
  ponteiro_alvo(fecharBtn.x, fecharBtn.y, fecharBtn.w, fecharBtn.h, NULL, toqueFecharFolha, 1, 0);

  y += 94.0f;
  if (nDiasFolha <= 0) {
    escrever(TXT_ILHA_SUB, i18n("Nenhum dia confirmado neste mês."),
             PF_FRACO, x, y + 32.0f, cw, 1.0f, a);
    return;
  }

  for (i = 0; i < maxVis && (diasFolhaScroll + i) < nDiasFolha; i++) {
    int idx = diasFolhaScroll + i;
    const PerfilDiaAtivo *dv = &diasFolha[idx];
    GfxRect lr = { x, y + (float)i * 92.0f, cw, 80.0f };
    char dLbl[32], cntLbl[32];
    int sel = idx == diasFolhaSel;
    if (sel) linhaFoco(lr, 18.0f / lr.h, 1.0f, a);
    else plrui_material_plano(lr, 18.0f, a);

    idioma_data_curta(idioma, dv->dia, idioma_mes_curto(idioma, dv->mes - 1), 0, dLbl, sizeof dLbl);
    if (dv->nTitulos == 1) snprintf(cntLbl, sizeof cntLbl, "%s", i18n("1 obra"));
    else snprintf(cntLbl, sizeof cntLbl, i18n("%d obras"), dv->nTitulos);

    escrever(TXT_ROW_TITULO, dLbl, PF_FORTE, lr.x + 20.0f, lr.y + 16.0f, 140.0f, PF_ESC_LIN, a);
    escrever(TXT_CAPTION2, cntLbl, PF_FRACO, lr.x + 20.0f, lr.y + 48.0f, 140.0f, PF_ESC_APOIO, a);
    escrever(TXT_ROW_TITULO, dv->resumo, PF_MEDIO, lr.x + 170.0f, lr.y + 27.0f,
             lr.w - 190.0f, PF_ESC_LIN, a);
    ponteiro_alvo(lr.x, lr.y, lr.w, lr.h, focoDiasRow, NULL, idx, 0);
  }
  ponteiro_rolagem(diasWheelFn);
}

// --- Desenho: Duelo e Erro ------------------------------------------------

static void motivoDueloTexto(char *buf, size_t tam) {
  const SvAmigo *am = socialvis_amigo(amigo);
  buf[0] = 0;
  if (!am || dTem || SDL_GetTicks() - dLido >= 1200) {
    if (dTem && !dPerf.compartilha) {
      snprintf(buf, tam, i18n("%s não compartilha as estatísticas."), am ? am->nome : "");
    } else if (am && (!dTem || dPerf.estado != SV_PERFIL_OK)) {
      snprintf(buf, tam, "%s", i18n("Sem dados desse amigo ainda."));
    }
  }
}

static void desenharDuelo(Uint32 agora, float a) {
  const SvAmigo *am = socialvis_amigo(amigo);
  float y = PF_NUM_Y - pfDeslocamento(), cy = y + PF_QUEM * 0.5f;
  char mb[200];
  int i, n;
  (void)agora;
  if (!am) return;

  {
    TxtLinha voce = txt_linha(TXT_ROW_TITULO, i18n("Você"), 245, 245, 243, 255);
    TxtLinha ele = txt_linha_corta(TXT_ROW_TITULO, am->nome, 245, 245, 243, 255, (PF_W * 0.3f) / PF_ESC_QUEM);
    float we = (float)ele.w * PF_ESC_QUEM;
    avatarEu((GfxRect){ PF_X, y, PF_QUEM, PF_QUEM }, 0, a);
    txtEsc(voce, PF_X + PF_QUEM + 12.0f, cy - (float)voce.h * PF_ESC_QUEM * 0.5f, PF_ESC_QUEM, a);
    svd_avatar((GfxRect){ PF_X + PF_W - PF_QUEM, y, PF_QUEM, PF_QUEM }, am->avatar, am->nome, am->id, a);
    pfAlvoCorpo(PF_X + PF_W - PF_QUEM, y, PF_QUEM, PF_QUEM, NULL, toqueDueloAmigo, amigo, 0);
    txtEsc(ele, PF_X + PF_W - PF_QUEM - 12.0f - we, cy - (float)ele.h * PF_ESC_QUEM * 0.5f, PF_ESC_QUEM, a);
    motivoDueloTexto(mb, sizeof mb);
    if (mb[0]) {
      TxtLinha l = txt_linha_corta(TXT_CAPTION2, mb, PF_APOIO, PF_APOIO, PF_APOIO, 255, (PF_W * 0.4f) / PF_ESC_AMIGO);
      txtEsc(l, PF_X + (PF_W - (float)l.w * PF_ESC_AMIGO) * 0.5f,
             cy - (float)l.h * PF_ESC_AMIGO * 0.5f, PF_ESC_AMIGO, a);
    }
  }

  for (i = 0; i < 4; i++) {
    int col = pfRetrato() ? (i % 2) : i, row = pfRetrato() ? (i / 2) : 0;
    float w = (PF_W - PF_NUM_GAP * (float)((pfRetrato() ? 2 : 4) - 1)) / (float)(pfRetrato() ? 2 : 4);
    GfxRect cr = { PF_X + (w + PF_NUM_GAP) * (float)col,
                   y + PF_QUEM + 18.0f + (PF_DUELO_H + PF_NUM_GAP) * (float)row, w, PF_DUELO_H };
    cartao(cr, a);
    if (i == 0 || i == 1) {
      char meuV[48] = "\xe2\x80\x94", seuV[48] = "\xe2\x80\x94";
      const char *rot = i == 0 ? i18n("assistidas neste mês") : i18n("filmes vistos");
      if (i == 0) {
        if (dados.minutos > 0) formatarDuracao(dados.minutos, meuV, sizeof meuV);
        else if (dados.plays == 0) snprintf(meuV, sizeof meuV, i18n("%d min"), 0);
      } else {
        snprintf(meuV, sizeof meuV, "%d", dados.filmes);
      }
      if (dTem && dPerf.estado == SV_PERFIL_OK && dPerf.compartilha) {
        if (i == 0 && dPerf.minutosMes >= 0) formatarDuracao(dPerf.minutosMes, seuV, sizeof seuV);
        else if (i == 1 && dPerf.filmesMes >= 0) snprintf(seuV, sizeof seuV, "%d", dPerf.filmesMes);
      }
      escrever(TXT_CAPTION2, rot, PF_FRACO, cr.x + 22.0f, cr.y + 18.0f, cr.w - 44.0f, PF_ESC_APOIO, a);
      escrever(TXT_TITULO3, meuV, PF_FORTE, cr.x + 22.0f, cr.y + 52.0f, cr.w * 0.45f, PF_ESC_DUELO, a);
      escreverDir(TXT_TITULO3, seuV, PF_MEDIO, cr.x + cr.w - 22.0f, cr.y + 52.0f, cr.w * 0.45f, PF_ESC_DUELO, a);
    } else {
      int qual = i == 2 ? SV_CMP_COMUM : SV_CMP_MATCH;
      const SvCmp *cmp = &dPerf.cmp[qual];
      char val[96], sub[96];
      int ok = 0;
      escrever(TXT_CAPTION2, i18n(qual == SV_CMP_MATCH ? "Match" : "Vistos pelos dois"),
               PF_FRACO, cr.x + 22.0f, cr.y + 18.0f, cr.w - 44.0f, PF_ESC_APOIO, a);
      socialvis_cmp_texto(qual, cmp, val, sizeof val, &ok);
      if (!ok || !dTem) {
        escrever(TXT_TITULO3, "\xe2\x80\x94", PF_FRACO, cr.x + 22.0f, cr.y + 52.0f, cr.w - 44.0f, PF_ESC_DUELO, a);
        escrever(TXT_CAPTION2, dTem ? val : i18n("Perfil indisponível"), PF_APOIO,
                 cr.x + 22.0f, cr.y + 102.0f, cr.w - 44.0f, PF_ESC_APOIO, a);
      } else if (qual == SV_CMP_MATCH) {
        snprintf(sub, sizeof sub, i18n("%d de %d reações iguais"), cmp->iguais, cmp->total);
        snprintf(val, sizeof val, "%d%%", cmp->pct);
        escrever(TXT_TITULO3, val, PF_FORTE, cr.x + 22.0f, cr.y + 52.0f, cr.w - 44.0f, PF_ESC_DUELO, a);
        escrever(TXT_CAPTION2, sub, PF_APOIO, cr.x + 22.0f, cr.y + 102.0f, cr.w - 44.0f, PF_ESC_APOIO, a);
      } else {
        escrever(TXT_TITULO3, val, PF_FORTE, cr.x + 22.0f, cr.y + 56.0f, cr.w - 44.0f, PF_ESC_COMUM, a);
      }
    }
  }

  n = cartazesCabem();
  if (n > 0) {
    float cy0 = y + PF_QUEM + 18.0f + (pfRetrato() ? 2.0f * PF_DUELO_H + PF_NUM_GAP : PF_DUELO_H) + PF_CARD_GAP;
    GfxRect prBox = { PF_X, cy0, PF_W, PF_PAD_Y + 28.0f + 16.0f + PF_PH + 10.0f + 22.0f + PF_PAD_Y };
    cartao(prBox, a);
    escrever(TXT_ROW_TITULO, i18n("Em comum"), PF_FORTE, prBox.x + PF_PAD_X, prBox.y + PF_PAD_Y,
             prBox.w - PF_PAD_X * 2.0f, PF_ESC_CARD, a);
    for (i = 0; i < n; i++) {
      const SvEvento *e = &dPerf.gostou[i];
      GfxRect pr = { prBox.x + PF_PAD_X + (float)i * (PF_PW + PF_PGAP),
                     prBox.y + PF_PAD_Y + 42.0f, PF_PW, PF_PH };
      float f = dFoco[i], raio = 14.0f / PF_PH;
      pfAlvoCorpo(pr.x, pr.y, pr.w, pr.h, toqueDueloCartaz, NULL, i, 0);
      if (f > 0.01f) gfx_anel_fora(pr, raio, 0.0f, 3.0f, 1, 1, 1, 0.75f * f * a);
      svd_poster(pr, e->poster[0] ? e->poster : e->arte, raio, a);
      escrever(TXT_CAPTION2, e->titulo, f > 0.5f ? PF_MEDIO : PF_APOIO,
               pr.x, pr.y + PF_PH + 10.0f, PF_PW, PF_ESC_APOIO, a);
    }
  }
}

static void desenharEstadoErro(float a) {
  const char *titulo = i18n("Perfil indisponível");
  const char *corpo = erro[0] ? erro : i18n("Não foi possível confirmar este resumo agora.");
  GfxRect box = { PF_X, PF_NUM_Y, PF_W, 380.0f };
  GfxRect btn;
  if (estado == PERFIL_ESTADO_PRIVADO) {
    titulo = i18n("Perfil privado ou histórico não compartilhado");
    corpo = i18n("O Trakt não liberou um histórico público para esta conta.");
  }
  btn = t21_estado(box, T21_ERROR, "menu_profile", titulo, corpo, i18n("Tentar novamente"), 0.0f, a);
  if (btn.w > 0.0f) ponteiro_alvo(btn.x, btn.y, btn.w, btn.h, NULL, toquePerfilRepetir, 0, 0);
}

void perfil_desenhar(Uint32 agora) {
  float a = entrada;
  if (a <= 0.002f) return;

  gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
          NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, a);
  gfx_recorte(0, 0, NV_TELA_W, PF_CONTEUDO_H);

  if (emTravas) {
    travaui_perfil_desenhar(PF_X, PF_TOPO, PF_W, PF_CONTEUDO_H - PF_TOPO, a);
    gfx_sem_recorte();
    return;
  }

  desenharCabecalho(a);
  if (modo != PF_DUELO) desenharLinhaControles(a);
#ifdef NV_TOUCH_UI
  pfToquePreparar();
  if (pfRetrato()) gfx_recorte(PF_X, PF_NUM_Y - 16.0f, PF_W, PF_CONTEUDO_H - PF_NUM_Y + 16.0f);
#endif

  if (modo == PF_DUELO) {
    desenharDuelo(agora, a);
  } else if (erroBloqueiaCorpo()) {
    desenharEstadoErro(a);
  } else if (pagAtual == 0) {
    desenharNumeros(a);
    if (surge(5) > 0.002f) desenharRitmoMes(a * surge(5));
    if (surge(6) > 0.002f) desenharDestaques(a * surge(6));
    if (surge(7) > 0.002f) desenharAmigos(agora, a * surge(7));
  } else {
    desenharSobreVoce(a);
  }

  gfx_sem_recorte();

  if (maisAberto) desenharFolhaMais(a);
  else if (diasFolhaAberta) desenharFolhaDias(a);
}
