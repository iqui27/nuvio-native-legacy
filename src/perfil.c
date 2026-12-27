// Fluxo 07 · Perfil (Lote 1: Hub do Perfil, Sobre você e Mapa de Descobertas)
#include "menu.h"
#include "ilha.h"
#include "perfil.h"
#include "diarioperfil.h"
#include "catalogo.h"
#include "idioma.h"
#include "idiomacod.h"
#include "anim.h"
#include "focovivo.h"
#include "f07_motion.h"
#include "f07_hubdiario.h"
#include "diarioui.h"
#include "gfx.h"
#include "layout.h"
#include "text.h"
#include "fluxo00_ui.h"
#include "tex_cache.h"
#include "padrao_nuvio.h"
#include "ajustes.h"
#include "ponteiro.h"
#include "socialvis.h"
#include "svdesenho.h"
#include "recomenda.h"
#include "trakt.h"
#include "simkl.h"
#include "simklauth.h"
#include "sessao.h"
#include "plrui.h"
#include "tela21.h"
#include "caca.h"
#include "conquistas.h"
#include "conquistasdados.h"
#include "diario.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "pessoas.h"
#include "dormiu.h"
#include "horafmt.h"
#include "trava.h"
#include "travaui.h"
#include "companion.h"
#include "companionui.h"

#include "artechega.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

__attribute__((weak)) int pessoas_abrir(void) { return 0; }
__attribute__((weak)) int pessoas_abrir_perfil(void) { return 0; }
#ifdef NV_PERFIL_TEST
// O teste isolado do Hub não vincula a Ilha.
__attribute__((weak)) int ilha_modal_visivel(void) { return 0; }
#endif

// --- Constantes de grade 1920x1080 (fluxo07.pen) -----------------------------
#define PF_PAGE_X         96.0f
#define PF_PAGE_R        (NV_TELA_W - 96.0f)
#define PF_LIM_Y        1032.0f

#define PF_AV_Y           60.0f

#define PF_T9_LIMIAR_MS  200u
#define PF_CACHE_SLOTS    12

typedef enum { Z1_FITA = 0, Z1_MES, Z1_TOPO, Z1_TENTAR, Z1_VAZIO, Z1_CARTAO } FocoZ1;
typedef enum { Z2_HORA = 0, Z2_SONO, Z2_MAPA } FocoZ2;

typedef struct {
  int valido;
  int perfil;
  int ano;
  int mes;
  unsigned authSig;
  PerfilDados dados;
  long long syncEpoch;
} MesCacheSlot;

// --- Estado do modulo ------------------------------------------------------
static int aberto, sair, pediuRelogio, emTravas, companionAberto;
static int pagAtual;    // 0 = o mes, 1 = Sobre voce, 2 = Mapa, 3 = Amigos
static int segIdx;      // dono do foco vivo da grade de horarios
static int topoIdx, cartaoIdx, vazioIdx;
static int pmAmigo, pmAmigoLinha, pmAmigoBtn;

static FocoZ1 focoZ1;
static FocoZ2 focoZ2;
static int horaModo;    // 0 = Tudo, 1 = Filmes, 2 = Series
static int sonoIdx;     // 0..1
static int mapaDecIdx;  // 0..10 (1920..2020)
static int mapaDecEscolhido;

static int mesSelAno, mesSelMes, maxAno, maxMes;
static int temDados;
static PerfilDados dados;
static PerfilEstado estado = PERFIL_ESTADO_PRONTO;
static int carregando;
static unsigned geracaoT9 = 1;
static Uint32 cargaInicioMs;
static int cargaTemInicio;
static long long syncEpochAtivo;
static char erro[160];

static MesCacheSlot mesCache[PF_CACHE_SLOTS];
static int mesCacheCursor;

static int temSobre, overSobre, sobrePerfil;
static unsigned sobreGen;
static PerfilSobre sobreDados;
static CqMapa mapaDados;
static int temMapa;
static char mapaPosters[CQD_DECADAS][2][NV_ARTE_URL_MAX];
static int mapaTot, mapaPicoK, mapaPicoQ;
static int horaMaxV[3], horaPicoDia[3], horaPicoHora[3];


// Previas Item 65 (porta:diario)
static char previasPosters[3][NV_ARTE_URL_MAX];
static int nPreviasPosters, previasTotalMes;
static int previasAno, previasMes, previasPerfil;
static unsigned previasGen;

// Pedidos ao roteador
static int escolhido;
static int dTemPedido;
static int pedirAmigo, pedirCaca, pedirDiario, pedirConquistas;
static int pedirAtualizar, pedirSono, pedirLogin;
static int pedirJornada;       // indice + 1 da jornada do cartao
static int pedirPessoa, pedirTrakt, pedirGrupo;
static int pedidoTocar;
static char pedidoTitulo[64];  // o classico que abre uma decada
static char dId[96];
static PerfilSono sonoPedido;

// Molas & animacoes
static float entrada;
static int pagVista;           // a pagina que ja fez a propria entrada
static float tCena;
static char chaveFocoBuf[96];

// Relogio deterministico para testes
#ifdef NV_PERFIL_TEST
static int testAgoraAtivo;
static Uint32 testAgoraMs;
static long long testEpochAgora;
#endif

// --- Helpers de token, cor e texto -----------------------------------------
static void tokRgba(uint32_t tok, float *r, float *g, float *b, float *a) {
  if (r) *r = (float)((tok >> 24) & 255u) / 255.0f;
  if (g) *g = (float)((tok >> 16) & 255u) / 255.0f;
  if (b) *b = (float)((tok >> 8) & 255u) / 255.0f;
  if (a) *a = (float)(tok & 255u) / 255.0f;
}

static void corTok(GfxRect rect, float raio, uint32_t tok, float alpha) {
  float r, g, b, ta;
  tokRgba(tok, &r, &g, &b, &ta);
  gfx_cor(rect, raio, r, g, b, ta * alpha);
}

static void tokRgbInt(uint32_t tok, int *r, int *g, int *b, int *a) {
  *r = (int)((tok >> 24) & 255u);
  *g = (int)((tok >> 16) & 255u);
  *b = (int)((tok >> 8) & 255u);
  *a = (int)(tok & 255u);
}

// As pranchas do Fluxo 07 usam a Inter de texto, como Comunidade, Trava e
// Assistir Juntos ja usam; a Display estreitava as frases e mudava as quebras.
static TxtEstilo papelHero(void)    { return F00_TXT(HERO); }
static TxtEstilo papelDisplay(void) { return F00_TXT(DISPLAY); }
static TxtEstilo papelTitle(void)   { return PN_TXT(TITLE); }
static TxtEstilo papelBodyL(void)   { return PN_TXT(BODY_L); }
static TxtEstilo papelRotulo(void)  { return PN_TXT(LABEL); }     // botao e cartao, sempre no mesmo peso
static TxtEstilo papelBody(void)    { return PN_TXT(BODY); }
static TxtEstilo papelCap(void)     { return PN_TXT(CAPTION); }
static TxtEstilo papelMetric(void)  { return F00_TXT(METRIC); }

static float escreverTokBruta(TxtEstilo e, const char *s, uint32_t tok,
                              float x, float y, float maxW, float alpha) {
  int r, g, b, ta;
  tokRgbInt(tok, &r, &g, &b, &ta);
  TxtLinha l = maxW > 0.0f ? txt_linha_corta_bruta(e, s ? s : "", r, g, b, 255, maxW)
                           : txt_linha_bruta(e, s ? s : "", r, g, b, 255);
  float aFinal = ((float)ta / 255.0f) * alpha;
  if (l.tex && aFinal > 0.002f) txt_desenhar_alpha(l, floorf(x + 0.5f), floorf(y + 0.5f), aFinal);
  return (float)l.w;
}

static void acento(float *r, float *g, float *b) { ajustes_acento(r, g, b); }

static Uint32 atualMs(Uint32 agoraHint) {
#ifdef NV_PERFIL_TEST
  if (testAgoraAtivo) return testAgoraMs;
#endif
  return agoraHint ? agoraHint : SDL_GetTicks();
}

static long long atualEpoch(void) {
#ifdef NV_PERFIL_TEST
  if (testAgoraAtivo && testEpochAgora > 0) return testEpochAgora;
#endif
  return (long long)time(NULL);
}

static void tempoAtualYM(int *ano, int *mes) {
  time_t ag = (time_t)atualEpoch();
  struct tm m;
  if (localtime_r(&ag, &m)) {
    *ano = m.tm_year + 1900;
    *mes = m.tm_mon + 1;
  } else {
    *ano = 2026;
    *mes = 11;
  }
}

static int mesNoLimite(int ano, int mes) {
  if (maxAno <= 0 || maxMes <= 0) tempoAtualYM(&maxAno, &maxMes);
  return ano > maxAno || (ano == maxAno && mes >= maxMes);
}

static int diasCalendarioMes(int ano, int mes, int *primSem) {
  static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  struct tm m;
  struct tm l;
  time_t t;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  t = mktime(&m);
  if (primSem) *primSem = localtime_r(&t, &l) ? l.tm_wday : 0;
  if (mes < 1 || mes > 12) return 30;
  return (mes == 2 && (ano % 4 == 0 && (ano % 100 != 0 || ano % 400 == 0))) ? 29 : dm[mes - 1];
}

static const char *mesCapNome(int mes) {
  static const char *MESES[12] = {
    "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho",
    "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"
  };
  if (mes < 1 || mes > 12) mes = 1;
  return i18n(MESES[mes - 1]);
}

static void preencherPeriodoLocal(int ano, int mes, char *dst, size_t cap) {
  idioma_mes_ano(ajustes_idioma(), mesCapNome(mes), ano, dst, cap);
}

static void identidadePerfilFallback(PerfilDados *d) {
  const ContaPerfil *cp = perfis_item_ativo();
  if (!d) return;
  if (!d->nome[0] && cp && cp->nome[0]) snprintf(d->nome, sizeof d->nome, "%s", cp->nome);
  if (!d->avatar[0] && cp && cp->avatarUrl[0]) snprintf(d->avatar, sizeof d->avatar, "%s", cp->avatarUrl);
}

static uint32_t corDoPerfil(int perfilIdx) {
  static const uint32_t CORES[6] = {
    NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
    NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
  };
  int k = (perfilIdx > 0 ? perfilIdx - 1 : 0) % 6;
  return CORES[k];
}

// --- Cache por mes e logica T9 ---------------------------------------------
static unsigned curAuthSig(int perfil) {
  unsigned long long tk = trakt_credencial_geracao();
  unsigned long long sk = simklauth_credencial_copiar(NULL, 0);
  unsigned s = (unsigned)(sessao_logada() ? 1u : 0u);
  s |= (unsigned)(trakt_ativo() ? 2u : 0u);
  s |= (unsigned)(simkl_ativo() ? 4u : 0u);
  s |= (unsigned)(perfil_infantil_ativo() ? 8u : 0u);
  s ^= (diario_dono_geracao() << 4);
  s ^= (diario_geracao(0) << 12);
  s ^= (diario_geracao(perfil) << 20);
  s ^= (unsigned)(tk ^ (tk >> 32)) * 2654435761u;
  s ^= (unsigned)(sk ^ (sk >> 32)) * 2246822519u;
  return s;
}

static MesCacheSlot *cacheBuscar(int perfil, int ano, int mes) {
  int i;
  unsigned sig = curAuthSig(perfil);
  for (i = 0; i < PF_CACHE_SLOTS; i++) {
    if (mesCache[i].valido && mesCache[i].perfil == perfil &&
        mesCache[i].ano == ano && mesCache[i].mes == mes &&
        mesCache[i].authSig == sig) {
      return &mesCache[i];
    }
  }
  return NULL;
}

static void cacheGuardar(int perfil, const PerfilDados *d, long long syncEpoch) {
  MesCacheSlot *slot;
  if (!d || d->ano <= 0 || d->mes < 1 || d->mes > 12) return;
  slot = cacheBuscar(perfil, d->ano, d->mes);
  if (!slot) {
    slot = &mesCache[mesCacheCursor % PF_CACHE_SLOTS];
    mesCacheCursor++;
  }
  slot->valido = 1;
  slot->perfil = perfil;
  slot->ano = d->ano;
  slot->mes = d->mes;
  slot->authSig = curAuthSig(perfil);
  slot->dados = *d;
  slot->syncEpoch = syncEpoch > 0 ? syncEpoch : (d->ultimaSync > 0 ? d->ultimaSync : atualEpoch());
  if (slot->dados.ultimaSync <= 0) slot->dados.ultimaSync = slot->syncEpoch;
}

static void cacheLimpar(void) {
  memset(mesCache, 0, sizeof mesCache);
  mesCacheCursor = 0;
}

static int temServicoRemoto(void) {
  return sessao_logada() || trakt_ativo() || simkl_ativo();
}

static int errosBloqueantesEstado(PerfilEstado e) {
  return e == PERFIL_ESTADO_ERRO || e == PERFIL_ESTADO_INDISPONIVEL ||
         e == PERFIL_ESTADO_PRIVADO;
}

static int semDadosEstado(PerfilEstado e) {
  return errosBloqueantesEstado(e) ||
         e == PERFIL_ESTADO_SEM_ATIVIDADE ||
         e == PERFIL_ESTADO_DESCONECTADO;
}

// T9. O estado do pedido é imediato. A apresentação conserva a origem até M.
// Só um esqueleto efetivamente exibido no quadro anterior precisa sair.
typedef enum { T9_REPOUSO, T9_CARGA, T9_DADOS, T9_ATUALIZOU, T9_STALE, T9_OFF, T9_FALHA } T9Cena;
static struct {
  T9Cena cena;
  F07Dip dip;
  float esqueleto, inicio;
  Uint32 inicioPulso;
  int numeros[4];
  SDL_Keycode tecla;
} t9;

static void t9Limpar(void) { memset(&t9, 0, sizeof t9); }

static int skeletonAtivo(Uint32 agora) {
  Uint32 dt;
  if (estado != PERFIL_ESTADO_CARREGANDO || temDados) return 0;
  if (!cargaTemInicio) return 0;
  dt = (Uint32)(agora - cargaInicioMs);
  return t9.esqueleto > 0.f || dt >= PF_T9_LIMIAR_MS;
}

static int loadingMenos200ms(Uint32 agora) {
  return estado == PERFIL_ESTADO_CARREGANDO && !temDados && !skeletonAtivo(agora);
}

static int t9Origem(T9Cena cena) {
  return t9.cena == cena && f07_dip_origem_ativa(&t9.dip);
}

static void t9Iniciar(T9Cena cena) {
  int red = ajustes_animacoes_reduzidas();
  float m = cena == T9_OFF || cena == T9_FALHA ? 120.0f : 80.0f;
  float fim = cena == T9_DADOS || cena == T9_OFF || cena == T9_FALHA ? 240.0f : 160.0f;
  if (t9Origem(T9_DADOS) && (cena == T9_OFF || cena == T9_FALHA)) {
    t9.cena = cena;  // retarget: continua a saída do esqueleto já visível
    t9.inicio = 0.f;
    return;
  }
  if (t9.dip.passou) t9.esqueleto = 0.f;
  t9.inicio = 1.0f;
  t9.cena = cena;
  t9.tecla = 0;
  f07_dip_iniciar(&t9.dip, m, fim, red);
  if (cena == T9_CARGA || cena == T9_STALE) {
    t9.dip.m = 0.0f;
    t9.dip.passou = 1;
  } else if (cena == T9_OFF && t9.inicio < 1.0f) {
    t9.dip.fim -= t9.dip.m * (1.0f - t9.inicio);
    t9.dip.m *= t9.inicio;
  }
}

static float t9AlfaEsq(Uint32 agora) {
  if (skeletonAtivo(agora)) {
    Uint32 ms = agora - t9.inicioPulso;
    return f07_t9_pulso((float)ms, ajustes_animacoes_reduzidas());
  }
  if (f07_dip_origem_ativa(&t9.dip)) return t9.esqueleto * f07_dip_alfa_sai(&t9.dip);
  return 0.0f;
}

static void carregarMesSelecionado(int ano, int mes, int pedirRemoto) {
  long long ag = atualEpoch();
  int p = perfis_ativo();
  MesCacheSlot *sl;
  tempoAtualYM(&maxAno, &maxMes);
  if (ano > maxAno || (ano == maxAno && mes > maxMes)) {
    ano = maxAno;
    mes = maxMes;
  }
  if (ano < 1970) ano = 1970;
  if (mes < 1) { mes = 12; ano--; }
  if (mes > 12) { mes = 1; ano++; }

  // R9.4/12. O mês novo ganha o próprio prazo de 200 ms. Quando o
  // esqueleto anterior já apareceu, só o pulso dele cruza a troca.
  float pulso = estado == PERFIL_ESTADO_CARREGANDO ? t9.esqueleto : 0.f;
  Uint32 inicioPulso = t9.inicioPulso;
  t9Limpar();
  mesSelAno = ano;
  mesSelMes = mes;
  geracaoT9++;
  cargaTemInicio = 0;
  cargaInicioMs = 0;
  carregando = 0;
  ponteiro_ocultar();

  sl = cacheBuscar(p, ano, mes);
  if (sl) {
    dados = sl->dados;
    syncEpochAtivo = sl->syncEpoch;
    temDados = 1;
    erro[0] = 0;
    estado = PERFIL_ESTADO_PRONTO;
  } else {
    PerfilDados tmp;
    memset(&tmp, 0, sizeof tmp);
    if (diario_perfil_dados_mes(p, ano, mes, &tmp, ag) && (tmp.plays > 0 || tmp.nDestaques > 0)) {
      identidadePerfilFallback(&tmp);
      if (!tmp.periodo[0]) preencherPeriodoLocal(ano, mes, tmp.periodo, sizeof tmp.periodo);
      if (tmp.ultimaSync <= 0) tmp.ultimaSync = ag;
      dados = tmp;
      syncEpochAtivo = tmp.ultimaSync;
      cacheGuardar(p, &dados, syncEpochAtivo);
      temDados = 1;
      erro[0] = 0;
      estado = PERFIL_ESTADO_PRONTO;
    } else {
      memset(&dados, 0, sizeof dados);
      temDados = 0;
      dados.ano = ano;
      dados.mes = mes;
      dados.nDias = diasCalendarioMes(ano, mes, &dados.primeiroDiaSemana);
      preencherPeriodoLocal(ano, mes, dados.periodo, sizeof dados.periodo);
      identidadePerfilFallback(&dados);
      if (!temServicoRemoto() && diario_n(0) <= 0) {
        estado = (ano == maxAno && mes == maxMes) ? PERFIL_ESTADO_DESCONECTADO : PERFIL_ESTADO_SEM_ATIVIDADE;
      } else if (diario_n(0) > 0) {
        estado = PERFIL_ESTADO_PRONTO; // H-02 / vazio mensal local
      } else {
        estado = PERFIL_ESTADO_SEM_ATIVIDADE;
      }
      if (pedirRemoto && temServicoRemoto()) {
        t9.esqueleto = pulso;
        t9.inicioPulso = inicioPulso;
        pedirAtualizar = 1;
      }
    }
  }
}

static void resolverMapaPosters(void) {
  int pf = perfis_ativo();
  int k, e;
  memset(mapaPosters, 0, sizeof mapaPosters);
  mapaTot = 0;
  mapaPicoK = 0;
  mapaPicoQ = -1;
  if (!mapaDados.ok) return;
  for (k = 0; k < CQD_DECADAS; k++) {
    int q = mapaDados.decadaQtd[k];
    mapaTot += q;
    if (q > mapaPicoQ) { mapaPicoQ = q; mapaPicoK = k; }
    for (e = 0; e < 2; e++) {
      const char *ex = mapaDados.decadaEx[k][e];
      char tb[160] = "", pb[NV_ARTE_URL_MAX] = "";
      if (!ex[0]) continue;
      if (diario_nome(ex, tb, sizeof tb, NULL, pb, sizeof pb) && pb[0]) {
        snprintf(mapaPosters[k][e], sizeof mapaPosters[k][e], "%s", pb);
        continue;
      }
      for (int pass = 0; pass < 2 && !mapaPosters[k][e][0]; pass++) {
        int curPf = pass == 0 ? pf : 0;
        if (pass == 1 && pf == 0) break;
        int nTit = diario_n_titulos(curPf);
        for (int ti = 0; ti < nTit; ti++) {
          DiarioTitulo dt;
          tb[0] = 0; pb[0] = 0;
          if (!diario_titulo_i(curPf, ti, &dt)) continue;
          if (diario_nome(dt.id, tb, sizeof tb, NULL, pb, sizeof pb) &&
              tb[0] && strcmp(tb, ex) == 0 && pb[0]) {
            snprintf(mapaPosters[k][e], sizeof mapaPosters[k][e], "%s", pb);
            break;
          }
        }
      }
    }
  }
}

static void calcularPicosHora(void) {
  for (int m = 0; m < 3; m++) {
    const int (*mat)[24] = m == 1 ? sobreDados.relogioFilmes
                         : m == 2 ? sobreDados.relogioSeries
                                  : sobreDados.relogio;
    int maxV = 0, pDia = -1, pHora = -1;
    for (int d = 0; d < 7; d++) {
      for (int h = 0; h < 24; h++) {
        if (mat[d][h] > maxV) { maxV = mat[d][h]; pDia = d; pHora = h; }
      }
    }
    horaMaxV[m] = maxV;
    horaPicoDia[m] = pDia;
    horaPicoHora[m] = pHora;
  }
}

static void assegurarSobre(void) {
  int p = perfis_ativo();
  unsigned g = diario_geracao(0) ^ (diario_dono_geracao() << 16) ^ ((unsigned)p << 24);
  if (!overSobre || g != sobreGen || p != sobrePerfil) {
    temSobre = diario_perfil_sobre(0, &sobreDados, atualEpoch());
    cqd_mapa(&mapaDados);
    temMapa = mapaDados.ok;
    sobreGen = g;
    sobrePerfil = p;
    overSobre = 1;
    resolverMapaPosters();
    calcularPicosHora();
    {
      int ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
      if (sonoIdx >= ns) sonoIdx = ns > 0 ? ns - 1 : 0;
    }
    if (mapaDados.ok && !mapaDecEscolhido) {
      int k, melhor = 9, melhorQ = -1;
      for (k = 0; k < CQD_DECADAS; k++) {
        if (mapaDados.decadaQtd[k] > melhorQ) {
          melhorQ = mapaDados.decadaQtd[k];
          melhor = k;
        }
      }
      mapaDecIdx = melhorQ > 0 ? melhor : 9;
    }
  }
}

static void assegurarPreviasDiary(void) {
  int p = perfis_ativo();
  unsigned dg = diario_geracao(0) ^ (diario_dono_geracao() << 16);
  if (previasAno == mesSelAno && previasMes == mesSelMes &&
      previasPerfil == p && previasGen == dg) {
    return;
  }
  nPreviasPosters = diario_perfil_previas_mes(0, mesSelAno, mesSelMes,
                                              previasPosters, 3, &previasTotalMes);
  previasAno = mesSelAno;
  previasMes = mesSelMes;
  previasPerfil = p;
  previasGen = dg;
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

static void formatarDuracaoMeta(int minutos, char *dst, size_t tam) {
  if (minutos < 60) {
    snprintf(dst, tam, i18n("%d min"), minutos);
  } else {
    int h = minutos / 60, m = minutos % 60;
    if (m) snprintf(dst, tam, i18n("%d h %d"), h, m);
    else snprintf(dst, tam, i18n("%d h"), h);
  }
}

// --- Superficie de vidro/solido compartilhada -------------------------------
// D-12 também pode nascer no Perfil. A seleção permanece por chave,
// mas a Ilha é dona do foco e dos cliques até o último quadro da saída.
static int hubComFoco(void) {
  return !pn_fora && !menu_aberto() && !ilha_modal_visivel();
}

static void alvoHub(float x, float y, float w, float h,
                    PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (!ilha_modal_visivel()) ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}

// A mesma linha nas duas tintas: a de repouso cede a do acento pela entrada do foco.
static void escreverFoco(TxtEstilo e, const char *s, uint32_t repouso, float f, float x, float y, float w, float a) {
  f = pn_luz(f);
  if (f < 0.995f) escreverTokBruta(e, s, repouso, x, y, w, a * (1.0f - f));
  if (f > 0.005f) escreverTokBruta(e, s, repouso == NV_C_GLASS_FG_66 ? pn_tinta2_foco() : pn_tinta_foco(), x, y, w, a * f);
}
static void pillBotao(GfxRect r, const char *rotulo, const char *icone,
                      int foco, float alpha) {
  float a = alpha, f = pn_vivo(rotulo, 0, foco && hubComFoco());
  f = pn_luz(f);
  if (f < 0.995f) {
    corTok(r, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1.0f - f));
    gfx_anel(r, .5f, 1.f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT), GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a * (1.0f - f));
  }
  pn_foco(r, r.h, a * f);
  float ink = anim_mistura(243.0f, (float)pn_tinta255(), f) / 255.0f;
  float texto = (float)txt_largura_familia(papelBodyL(), rotulo, txt_fonte_interface());
  float vaoIc = icone && icone[0] ? 34.0f : 0.0f;   // icone de 24 e o vao
  float cx = r.x + (r.w - texto - vaoIc) * .5f;
  if (vaoIc > 0.0f)
    gfx_icone((GfxRect){ cx, r.y + (r.h - 24.0f) * .5f, 24.0f, 24.0f }, icone, ink, ink, ink, a);
  escreverFoco(papelBodyL(), rotulo, NV_C_GLASS_FG, f > .5f, cx + vaoIc, r.y + (r.h - NV_R_PANEL) * .5f, r.w, a);
}

static float pillBotaoLargura(const char *rotulo, const char *icone) {
  float w = 2.0f * NV_R_PANEL + (float)txt_largura_familia(papelBodyL(), rotulo, txt_fonte_interface());
  if (icone && icone[0]) w += 34.0f;
  return w < 120.0f ? 120.0f : w;
}

// --- Desenho: Fundo e Cabecalho --------------------------------------------
static void desenharFundo(float a) {
  f07_social_fundo_hub(a);
}

static void desenharAvatarDisco(GfxRect av, int perfilIdx, const char *url,
                                const char *nome, int comGlow, float a) {
  GLuint tx = (url && url[0]) ? tex_obter_larg(url, av.w + 32.0f) : 0;
  uint32_t cProf = corDoPerfil(perfilIdx);
  float cr, cg, cb, ca;
  tokRgba(cProf, &cr, &cg, &cb, &ca);
  if (comGlow && !gfx_efeitos_minimos()) {
    static const float pos[] = { 0.f, 1.f };
    unsigned cor = cProf & ~255u;
    unsigned cores[] = { cor | (unsigned)(a * 64.f + .5f), cor };
    GfxRect halo = { av.x - NV_R_CARD, av.y - NV_R_CARD,
                     av.w + 2.f * NV_R_CARD, av.h + 2.f * NV_R_CARD };
    gfx_degrade_radial(halo, .5f, .5f, .5f, .5f, 2, pos, cores);
  }
  if (tx) {
    corTok(av, 0.5f, NV_C_SOLID_INFO, a);
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(av, tx, GFX_AVATAR, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, a);
    gfx_tex_aspect_atual = 0;
    return;
  }
  if (comGlow) {
    gfx_rect(av, 0, GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, .23f * a);
    gfx_rect(av, 0, GFX_BRILHO_TOPO, 0, 1.f, 0, .5f, cr, cg, cb, .31f * a);
    gfx_anel_fora(av, .5f, -1.f, 1.5f, GFX_TOK_RGB(NV_C_GLASS_FG), .20f * a);
  } else {
    gfx_rect(av, 0, GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, a);
    gfx_anel_fora(av, .5f, 0.f, 2.f, GFX_TOK_RGB(NV_C_BG), a);
  }
  if (nome && nome[0]) {
    char ini[8] = "";
    size_t k = 1;
    while (nome[k] && ((unsigned char)nome[k] & 0xC0u) == 0x80u && k < 4) k++;
    snprintf(ini, sizeof ini, "%.*s", (int)k, nome);
    TxtEstilo st = comGlow ? papelDisplay() : papelBodyL();
    int iw = txt_largura_familia(st, ini, txt_fonte_interface());
    escreverTokBruta(st, ini, NV_C_GLASS_FG,
                     av.x + (av.w - (float)iw) * 0.5f,
                     av.y + (av.h - (comGlow ? NV_TXT_DISPLAY_SIZE + 8.f : NV_TXT_BODY_L_SIZE + 4.f)) * 0.5f,
                     0.0f, a);
  }
}

static void formatarTempoAtras(long long syncEp, char *dst, size_t cap) {
  long long dif = atualEpoch() - syncEp;
  if (syncEp <= 0 || dif < 60) {
    snprintf(dst, cap, "%s", i18n("Atualizado agora · offline"));
  } else if (dif < 3600) {
    int m = (int)(dif / 60);
    snprintf(dst, cap, i18n("Atualizado há %d min · offline"), m);
  } else if (dif < 86400) {
    int h = (int)(dif / 3600);
    snprintf(dst, cap, i18n("Atualizado há %d h · offline"), h);
  } else {
    int d = (int)(dif / 86400);
    snprintf(dst, cap, i18n("Atualizado há %d d · offline"), d);
  }
}

// --- Visao geral: Metricas, Amigos, Destaques, Estados e 4 Portas -----------
static void clickTentar(int u, int b) {
  (void)u; (void)b;
  if (!carregando) pedirAtualizar = 1;
}

// Cache dos 4 destaques: a resolucao de arte/titulo (cat_copiar_por_id,
// diario_nome) e as legendas so refazem quando o titulo muda ou a cada ~256 ms.
typedef struct {
  int valido;
  unsigned tick;
  char id[64], titulo[128];
  char art[NV_ARTE_URL_MAX], tit[160], meta[128];
} DestCache;
static DestCache destC[4];
static CatItem destCatTmp;                   // rascunho estatico: 0 malloc, so ao refazer o cache

static const DestCache *destResolver(int i, const PerfilDestaque *h, unsigned tick) {
  DestCache *c = &destC[i < 0 ? 0 : i > 3 ? 3 : i];
  const char *art;
  CatItem *ci = &destCatTmp;
  if (c->valido && c->tick == tick && !strcmp(c->id, h->id) && !strcmp(c->titulo, h->titulo)) return c;
  char titBuf[160] = "", postBuf[NV_ARTE_URL_MAX];
  art = h->backdrop[0] ? h->backdrop : "";
  if (!art[0] && h->id[0] && cat_copiar_por_id(h->id, NULL, ci) && ci->backdrop[0]) art = ci->backdrop;
  if (!art[0]) art = h->poster;
  int semNome = h->id[0] && !diario_nome(h->id, titBuf, sizeof titBuf, NULL, postBuf, sizeof postBuf);
  if (!art[0]) art = postBuf;
  // F07-04: o Diario ainda nao guardou o nome. O catalogo sabe; o id cru nunca vai para a tela.
  if (semNome && cat_copiar_por_id(h->id, NULL, ci) && ci->titulo[0])
    snprintf(titBuf, sizeof titBuf, "%s", ci->titulo);
  snprintf(c->art, sizeof c->art, "%.*s", (int)sizeof c->art - 1, art);
  snprintf(c->tit, sizeof c->tit, "%s", semNome && titBuf[0] ? titBuf : h->titulo[0] ? h->titulo : titBuf);
  if (h->detalhe[0]) snprintf(c->meta, sizeof c->meta, "%s", h->detalhe);
  else if (h->plays > 1) snprintf(c->meta, sizeof c->meta, i18n("%d reproduções"), h->plays);
  else formatarDuracaoMeta(h->minutos, c->meta, sizeof c->meta);
  snprintf(c->id, sizeof c->id, "%s", h->id);
  snprintf(c->titulo, sizeof c->titulo, "%s", h->titulo);
  c->tick = tick;
  c->valido = 1;
  return c;
}

// --- Sobre voce (H-07) e Mapa de Descobertas (H-08) ------------------------
static void clickMapaAbrir(int a, int b) {
  (void)a; (void)b;
  pagAtual = 2;
  ponteiro_ocultar();
}

// --- Eventos e navegacao ----------------------------------------------------
#include "perfilmes.inc"
#include "perfilkids.inc"

// Corpo do Perfil, sem o fundo.
static void desenharHubCorpo(Uint32 ms, float a) {
  if (perfil_infantil_ativo()) desenharPerfilKids(ms, a);
  else if (pagAtual == 1) pmSobre(a);
  else if (pagAtual == 2) pmMapa(a);
  else if (pagAtual == 3) pmAmigosTela(a);
  else pmHub(ms, a);
}

static FocoZ1 focoInicial(void) { return errosBloqueantesEstado(estado) ? Z1_TENTAR : Z1_FITA; }

// --- Ciclo de vida e API publica --------------------------------------------
int perfil_iniciar(void) {
  aberto = sair = pediuRelogio = emTravas = companionAberto = 0;
  pagAtual = pagVista = segIdx = topoIdx = cartaoIdx = vazioIdx = 0;
  focoZ1 = Z1_FITA;
  focoZ2 = Z2_HORA;
  horaModo = sonoIdx = 0;
  mapaDecIdx = 9; // 2010
  mapaDecEscolhido = 0;
  temDados = carregando = cargaTemInicio = 0;
  cargaInicioMs = 0;
  geracaoT9 = 1;
  t9Limpar();
  syncEpochAtivo = 0;
  escolhido = -1;
  dTemPedido = pedirAmigo = pedirCaca = pedirDiario = pedirConquistas = 0;
  pedirAtualizar = pedirSono = pedirLogin = pedirJornada = pedirPessoa = pedirTrakt = pedirGrupo = pedidoTitulo[0] = 0;
  pedidoTocar = 0;
  dId[0] = erro[0] = 0;
  estado = PERFIL_ESTADO_PRONTO;
  overSobre = temSobre = temMapa = 0;
  sobreGen = previasGen = 0;
  cacheLimpar();
  tempoAtualYM(&maxAno, &maxMes);
  mesSelAno = maxAno;
  mesSelMes = maxMes;
  memset(&dados, 0, sizeof dados);
  memset(&sobreDados, 0, sizeof sobreDados);
  memset(&mapaDados, 0, sizeof mapaDados);
  return 1;
}

void perfil_encerrar(void) { aberto = 0; }

void perfil_abrir(void) {
  aberto = 1;
  pkFoco = 0;
  sair = pediuRelogio = emTravas = companionAberto = 0;
  pagAtual = 0;
  focoZ2 = Z2_HORA;
  escolhido = -1;
  dTemPedido = pedirAmigo = pedirCaca = pedirDiario = pedirConquistas = 0;
  pedirAtualizar = pedirSono = pedirLogin = 0;
  mapaDecEscolhido = 0;
  overSobre = 0;
  previasGen = 0;
  ponteiro_ocultar();
  tempoAtualYM(&maxAno, &maxMes);
  if (mesSelAno <= 0 || mesSelMes < 1) {
    mesSelAno = maxAno;
    mesSelMes = maxMes;
  }
  carregarMesSelecionado(mesSelAno, mesSelMes, 0);
  cqd_atualizar_local();
  PM.crValido = 0;
  PM.chega.w = 0;                 // a entrada em cascata comeca de novo
  pmDados();
  focoZ1 = errosBloqueantesEstado(estado) ? Z1_TENTAR : pmVazio() ? Z1_VAZIO : Z1_FITA;
  topoIdx = cartaoIdx = vazioIdx = 0;
}

void perfil_fechar(void) {
  aberto = 0;
  sair = 1;
  emTravas = companionAberto = 0;
  ponteiro_ocultar();
}

void perfil_suspender(void) { aberto = 0; sair = 0; pediuRelogio = 0; }
void perfil_retomar(void) { aberto = 1; sair = 0; overSobre = 0; previasGen = 0; cqd_atualizar_local(); PM.crValido = 0; ponteiro_ocultar(); }

int perfil_aberto(void) { return aberto; }
int perfil_quer_sair(void) { int q = sair; sair = 0; return q; }
int perfil_pediu_relogio(void) { int p = pediuRelogio; pediuRelogio = 0; return p; }

void perfil_abrir_aba(int aba) {
  pagAtual = aba ? 1 : 0;
  if (pagAtual == 0) focoZ1 = focoInicial();
  else { assegurarSobre(); focoZ2 = Z2_HORA; }
}

void perfil_definir_carregando(int c) {
  int p = perfis_ativo();
  carregando = c ? 1 : 0;
  if (carregando) {
    // H-11 perde a ação Tentar no quadro em que reaparecem as portas.
    if (focoZ1 == Z1_TENTAR) focoZ1 = Z1_FITA;
    MesCacheSlot *sl = cacheBuscar(p, mesSelAno, mesSelMes);
    if (sl || t9.cena != T9_REPOUSO) t9Limpar();
    if (sl) {
      dados = sl->dados;
      syncEpochAtivo = sl->syncEpoch;
      temDados = 1;
      estado = PERFIL_ESTADO_ATUALIZANDO; // H-15: nunca volta a esqueleto com cache
      cargaTemInicio = 0;
    } else {
      temDados = 0;
      estado = PERFIL_ESTADO_CARREGANDO;
      cargaInicioMs = atualMs(0);
      if (t9.esqueleto <= 0.f) t9.inicioPulso = cargaInicioMs + PF_T9_LIMIAR_MS;
      cargaTemInicio = 1;
    }
  } else {
    cargaTemInicio = 0;
  }
}

unsigned perfil_geracao_t9(void) { return geracaoT9; }

int perfil_servico_atual(void) {
  int bits = 0;
  if (sessao_logada()) bits |= 1;
  if (trakt_ativo())   bits |= 2;
  if (simkl_ativo())   bits |= 4;
  return bits;
}

static int pedidoConfere5Campos(int perfil, int servico, int ano, int mes, unsigned geracao) {
  if (geracao == 0u || geracao != geracaoT9) return 0;
  if (perfil != perfis_ativo()) return 0;
  if (servico != perfil_servico_atual()) return 0;
  if (mesSelAno > 0 && mesSelMes >= 1 && (ano != mesSelAno || mes != mesSelMes)) return 0;
  return 1;
}

void perfil_definir_dados_pedido(const PerfilDados *d, int perfil, int servico,
                                 int ano, int mes, unsigned geracao) {
  if (!pedidoConfere5Campos(perfil, servico, ano, mes, geracao)) return;
  perfil_definir_dados_geracao(d, geracao);
}

void perfil_definir_estado_pedido(PerfilEstado est, const char *mensagem,
                                  int perfil, int servico, int ano, int mes, unsigned geracao) {
  if (!pedidoConfere5Campos(perfil, servico, ano, mes, geracao)) return;
  perfil_definir_estado_geracao(est, mensagem, geracao);
}

void perfil_definir_dados_geracao(const PerfilDados *d, unsigned geracao) {
  int p = perfis_ativo();
  if (d && geracao != 0 && geracao != geracaoT9) return;
  if (d && geracao != 0 && mesSelAno > 0 && mesSelMes >= 1 &&
      d->ano > 0 && d->mes >= 1 && (d->ano != mesSelAno || d->mes != mesSelMes)) {
    return;
  }
  carregando = 0;
  cargaTemInicio = 0;
  tempoAtualYM(&maxAno, &maxMes);
  if (!d) {
    t9Limpar();
    memset(&dados, 0, sizeof dados);
    temDados = 0;
    cacheLimpar();
    dados.ano = maxAno;
    dados.mes = maxMes;
    mesSelAno = maxAno;
    mesSelMes = maxMes;
    dados.nDias = diasCalendarioMes(maxAno, maxMes, &dados.primeiroDiaSemana);
    preencherPeriodoLocal(maxAno, maxMes, dados.periodo, sizeof dados.periodo);
    identidadePerfilFallback(&dados);
    estado = temServicoRemoto() ? PERFIL_ESTADO_SEM_ATIVIDADE : PERFIL_ESTADO_DESCONECTADO;
    overSobre = 0;
    previasGen = 0;
    return;
  }
  if (estado == PERFIL_ESTADO_CARREGANDO) {
    t9Iniciar(t9.esqueleto > 0.0f ? T9_DADOS : T9_CARGA);
  } else if (estado == PERFIL_ESTADO_ATUALIZANDO) {
    t9.numeros[0] = dados.minutos;
    t9.numeros[1] = dados.filmes;
    t9.numeros[2] = dados.episodios;
    t9.numeros[3] = dados.diasAtivosMes;
    t9Iniciar(T9_ATUALIZOU);
  } else t9Limpar();
  dados = *d;
  if (dados.ano <= 0 || dados.mes < 1 || dados.mes > 12) {
    dados.ano = mesSelAno > 0 ? mesSelAno : maxAno;
    dados.mes = mesSelMes >= 1 ? mesSelMes : maxMes;
  }
  if (dados.nDias <= 0) {
    dados.nDias = diasCalendarioMes(dados.ano, dados.mes, &dados.primeiroDiaSemana);
  }
  if (!dados.periodo[0]) preencherPeriodoLocal(dados.ano, dados.mes, dados.periodo, sizeof dados.periodo);
  identidadePerfilFallback(&dados);
  if (dados.ultimaSync <= 0) dados.ultimaSync = atualEpoch();
  syncEpochAtivo = dados.ultimaSync;
  mesSelAno = dados.ano;
  mesSelMes = dados.mes;
  cacheGuardar(p, &dados, syncEpochAtivo);
  temDados = 1;
  erro[0] = 0;
  estado = PERFIL_ESTADO_PRONTO;
  overSobre = 0;
  previasGen = 0;
  if (focoZ1 == Z1_TENTAR) focoZ1 = Z1_FITA;
}

void perfil_definir_dados(const PerfilDados *d) {
  perfil_definir_dados_geracao(d, 0);
}

void perfil_definir_erro(const char *mensagem) {
  perfil_definir_estado(PERFIL_ESTADO_ERRO, mensagem);
}

void perfil_definir_estado_geracao(PerfilEstado est, const char *mensagem, unsigned geracao) {
  if (geracao != 0 && geracao != geracaoT9) return;
  int p = perfis_ativo();
  MesCacheSlot *sl = cacheBuscar(p, mesSelAno, mesSelMes);
  carregando = 0;
  cargaTemInicio = 0;
  if (mensagem) snprintf(erro, sizeof erro, "%s", mensagem);
  else erro[0] = 0;

  if (est == PERFIL_ESTADO_DESCONECTADO) {
    if (temDados || t9.esqueleto > 0.0f) t9Iniciar(T9_OFF);
    else t9Limpar();
    temDados = 0;
    estado = PERFIL_ESTADO_DESCONECTADO;
    focoZ1 = Z1_FITA;
    return;
  }
  if (est == PERFIL_ESTADO_PRIVADO || est == PERFIL_ESTADO_SEM_ATIVIDADE) {
    t9Limpar();
    estado = est;
    focoZ1 = errosBloqueantesEstado(est) ? Z1_TENTAR : Z1_FITA;
    return;
  }
  // T9: falha com cache do MESMO mes vira STALE; outro mes nunca preenche
  if ((est == PERFIL_ESTADO_INDISPONIVEL || est == PERFIL_ESTADO_ERRO) && sl) {
    dados = sl->dados;
    syncEpochAtivo = sl->syncEpoch;
    temDados = 1;
    t9Iniciar(T9_STALE);
    estado = PERFIL_ESTADO_STALE;
    if (focoZ1 == Z1_TENTAR) focoZ1 = Z1_FITA;
    return;
  }
  if (est == PERFIL_ESTADO_ATUALIZANDO && sl) {
    t9Limpar();
    dados = sl->dados;
    syncEpochAtivo = sl->syncEpoch;
    temDados = 1;
    estado = PERFIL_ESTADO_ATUALIZANDO;
    carregando = 1;
    return;
  }
  if (est == PERFIL_ESTADO_INDISPONIVEL && estado == PERFIL_ESTADO_CARREGANDO) {
    t9Iniciar(T9_FALHA);
    estado = est;
    return;
  }
  t9Limpar();
  estado = est;
  if (errosBloqueantesEstado(estado)) focoZ1 = Z1_TENTAR;
}

void perfil_definir_estado(PerfilEstado est, const char *mensagem) {
  perfil_definir_estado_geracao(est, mensagem, 0);
}

PerfilEstado perfil_estado(void) { return estado; }
int perfil_pediu_atualizar(void) { int p = pedirAtualizar; pedirAtualizar = 0; return p; }
int perfil_pediu_conquistas(void) { int p = pedirConquistas; pedirConquistas = 0; return p; }
int perfil_foco_conquistas(void) { return pagAtual == 0 && focoZ1 == Z1_CARTAO && cartaoIdx == 1; }

int perfil_item_selecionado(PerfilDestaque *saida) {
  if (escolhido < 0 || escolhido >= dados.nDestaques) return 0;
  if (saida) *saida = dados.destaques[escolhido];
  escolhido = -1;
  return 1;
}

int perfil_pediu_amigo(char *id, size_t tam) {
  if (!pedirAmigo) return 0;
  if (id && tam > 0) snprintf(id, tam, "%s", dId);
  pedirAmigo = 0;
  return 1;
}

int perfil_pediu_caca(void) { int v = pedirCaca; pedirCaca = 0; return v; }
int perfil_celulares_abertos(void) { return companionAberto; }
int perfil_travas_abertas(void) { return emTravas; }
int perfil_pediu_diario(void) { int v = pedirDiario; pedirDiario = 0; return v; }
int perfil_pediu_jornada(void) { int v = pedirJornada; pedirJornada = 0; return v - 1; }
int perfil_pediu_pessoa(void) { int v = pedirPessoa; pedirPessoa = 0; return v; }
int perfil_pediu_trakt(void) { int v = pedirTrakt; pedirTrakt = 0; return v; }
int perfil_pediu_grupo(void) { int v = pedirGrupo; pedirGrupo = 0; return v; }
int perfil_pediu_titulo(char *id, size_t tam, int *tocar) {
  if (!pedidoTitulo[0]) return 0;
  snprintf(id, tam, "%s", pedidoTitulo);
  if (tocar) *tocar = pedidoTocar;
  pedidoTocar = 0;
  pedidoTitulo[0] = 0;
  return 1;
}
int perfil_pediu_login(void) { int v = pedirLogin; pedirLogin = 0; return v; }
int perfil_pediu_retomar_sono(char *id, size_t tam, int *t, int *e, int *seg, int *dur) {
  if (!pedirSono) return 0;
  if (id && tam > 0) snprintf(id, tam, "%s", sonoPedido.id);
  if (t) *t = sonoPedido.t;
  if (e) *e = sonoPedido.e;
  if (seg) *seg = sonoPedido.dormiuSeg;
  if (dur) *dur = sonoPedido.durSeg;
  pedirSono = 0;
  return 1;
}

void perfil_focar_chave(const char *chave) {
  static const char *const TOPO[PM_TOPO_N] = { "perfil:sobre", "perfil:amigos", "porta:travas", "porta:celulares" };
  static const char *const CARTAO[3] = { "porta:jornadas", "perfil:cristais", "perfil:pessoa" };
  if (!chave || !chave[0]) return;
  if (!strncmp(chave, "amigo:", 6)) { pagAtual = 3; pmAmigoLinha = 0; pmAmigo = atoi(chave + 6); }
  else if (!strcmp(chave, "sobre:horarios")) { assegurarSobre(); pagAtual = 1; focoZ2 = Z2_HORA; }
  else if (!strcmp(chave, "sobre:mapa")) { assegurarSobre(); pagAtual = 1; focoZ2 = Z2_MAPA; }
  else if (!strncmp(chave, "decada:", 7)) { assegurarSobre(); pagAtual = 2; mapaDecIdx = (atoi(chave + 7) - CQD_DECADA_INI) / 10; if (mapaDecIdx < 0 || mapaDecIdx >= CQD_DECADAS) mapaDecIdx = 9; mapaDecEscolhido = 1; }
  else {
    pagAtual = 0;
    if (!strcmp(chave, "perfil:mes")) focoZ1 = Z1_MES;
    else if (!strcmp(chave, "perfil:tentar")) focoZ1 = Z1_TENTAR;
    else if (!strcmp(chave, "porta:diario")) focoZ1 = PM.f.n ? Z1_FITA : focoZ1;
    for (int i = 0; i < PM_TOPO_N; i++) if (!strcmp(chave, TOPO[i])) { focoZ1 = Z1_TOPO; topoIdx = i; }
    for (int i = 0; i < 3; i++) if (!strcmp(chave, CARTAO[i])) { focoZ1 = Z1_CARTAO; cartaoIdx = i; }
  }
}

const char *perfil_foco_chave(void) {
  static const char *const TOPO[PM_TOPO_N] = { "perfil:sobre", "perfil:amigos", "porta:travas", "porta:celulares" };
  static const char *const CARTAO[3] = { "porta:jornadas", "perfil:cristais", "perfil:pessoa" };
  if (perfil_infantil_ativo()) return pkChave();
  if (pagAtual == 3) snprintf(chaveFocoBuf, sizeof chaveFocoBuf, pmAmigoLinha ? "amigos:botao:%d" : "amigo:%d", pmAmigoLinha ? pmAmigoBtn : pmAmigo);
  else if (pagAtual == 2) snprintf(chaveFocoBuf, sizeof chaveFocoBuf, "decada:%d", CQD_DECADA_INI + mapaDecIdx * 10);
  else if (pagAtual == 1) {
    if (focoZ2 != Z2_SONO) return focoZ2 == Z2_HORA ? "sobre:horarios" : "sobre:mapa";
    snprintf(chaveFocoBuf, sizeof chaveFocoBuf, "sobre:sono:%d", sonoIdx);
  } else switch (focoZ1) {
    case Z1_MES: return "perfil:mes";
    case Z1_TENTAR: return "perfil:tentar";
    case Z1_TOPO: return TOPO[topoIdx];
    case Z1_CARTAO: return CARTAO[cartaoIdx];
    case Z1_VAZIO: return vazioIdx ? "perfil:trakt" : "perfil:escolher";
    case Z1_FITA: return "porta:diario";
  }
  return chaveFocoBuf;
}

void perfil_mes_selecionado(int *ano, int *mes) {
  if (ano) *ano = mesSelAno;
  if (mes) *mes = mesSelMes;
}

void perfil_definir_sync_epoch(long long epoch) {
  if (epoch > 0) {
    syncEpochAtivo = epoch;
    dados.ultimaSync = epoch;
  }
}

void perfil_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok, voltar;
  if (!aberto || !e || ilha_modal_visivel()) return;

  if (companionAberto) {
    // Enquanto a porta for dona do evento, a tecla nunca chega ao Hub,
    // mesmo se Celulares a ignorar ou se fechar no mesmo quadro.
    if (companionui_aberta()) companionui_evento(e);
    if (!companionui_aberta()) companionAberto = 0;
    return;
  }
  if (emTravas) {
    if (!travaui_perfil_evento(e)) emTravas = 0;
    return;
  }

  if (e->type == SDL_MOUSEMOTION || e->type == SDL_MOUSEBUTTONDOWN ||
      e->type == SDL_MOUSEBUTTONUP || e->type == SDL_MOUSEWHEEL) {
    ponteiro_evento(e, perfil_evento);
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  voltar = k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
           e->key.keysym.scancode == NV_SCANCODE_BACK;
  if (voltar && e->key.repeat) return;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat;

  if (t9Origem(T9_FALHA) && !voltar) {
    if (ok || k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT)
      t9.tecla = ok ? SDLK_RETURN : k;
    return;
  }
  if (perfil_infantil_ativo()) { pkEvento(k, ok, voltar); return; }
  // Seta que nao tinha para onde ir: a fileira cede e volta (o mes troca de valor, nao de lugar).
  int lado = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0, pag = pagAtual;
  char antes[96];
  snprintf(antes, sizeof antes, "%s", perfil_foco_chave());
  if (pagAtual == 0) eventoVisaoGeral(k, ok, voltar);
  else if (pagAtual == 1) eventoSobreVoce(k, ok, voltar);
  else if (pagAtual == 2) eventoMapaCheio(k, ok, voltar);
  else eventoAmigos(k, ok, voltar);
  if (lado && aberto && pag == pagAtual && (pag == 0 || pag == 3) && strcmp(antes, "perfil:mes") && !strcmp(antes, perfil_foco_chave())) pn_bater(lado, 0);
}

void perfil_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  dt = f07_dt(dt);                                   // clamp unico (main.c: 100 ms)

  if (aberto) {
    // Reduzido: fade linear de 120 ms (nunca spd=100); normal: mola do veu (k=9).
    entrada = red ? fminf(1.0f, entrada + dt / (NV_MOTION_FADE_REDUCED_MS / 1000.0f))
                  : anim_mola(entrada, 1.0f, dt, NV_MOTION_VEIL_K);
    tCena += dt;
    int coberto = ilha_modal_visivel();
    if (pagVista != pagAtual) { pagVista = pagAtual; PM.chega.w = 0; }   // cada pagina entra em cascata
    if (!perfil_infantil_ativo()) { pmDados(); pmPasso(dt, red); }
    // Os dados mudaram por baixo do foco: ele vai para o que existe.
    if (focoZ1 == Z1_FITA && !PM.f.n && estado != PERFIL_ESTADO_CARREGANDO) focoZ1 = pmVazio() ? Z1_VAZIO : Z1_CARTAO;
    else if (focoZ1 == Z1_VAZIO && PM.f.n) focoZ1 = Z1_FITA;
    else if (focoZ1 == Z1_VAZIO && pmSoNumeros()) focoZ1 = Z1_CARTAO;
    else if (focoZ1 == Z1_TENTAR && !errosBloqueantesEstado(estado) && estado != PERFIL_ESTADO_STALE) focoZ1 = PM.f.n ? Z1_FITA : Z1_MES;
    // O roteador processa a resposta antes deste timer. No empate nenhum
    // esqueleto entra, nem por um quadro. O alvo de Tentar nasce opaco em M.
    if (estado == PERFIL_ESTADO_CARREGANDO) t9.esqueleto = t9AlfaEsq(atualMs(agora));
    if (t9.tecla && t9.dip.passou && !coberto) {
      SDL_Keycode k = t9.tecla;
      t9.tecla = 0;
      eventoVisaoGeral(k, k == SDLK_RETURN, 0);
    }
    if (f07_dip_passo(&t9.dip, dt) && t9.cena == T9_FALHA) focoZ1 = Z1_TENTAR;
    if (t9.cena != T9_REPOUSO && !t9.dip.ativo) t9Limpar();
    if (emTravas) {
      travaui_perfil_atualizar(dt);
      if (travaui_pediu_serie(pedidoTitulo, sizeof pedidoTitulo)) pedidoTocar = 1;
    }
    if (companionAberto) {
      companionui_atualizar(dt, agora);
      if (!companionui_aberta()) companionAberto = 0;
    }
  } else {
    entrada = 0.0f;
  }
}

void perfil_desenhar(Uint32 agora) {
  float a = entrada > 0.0f ? entrada : 1.0f;
  Uint32 ms = atualMs(agora);

  if (emTravas) f07_social_fundo(a);
  else desenharFundo(a);
  if (!emTravas && !perfil_infantil_ativo()) pmCena(a);
  gfx_recorte(0.0f, 0.0f, NV_TELA_W, PF_LIM_Y);
  if (emTravas) travaui_perfil_desenhar(PF_PAGE_X, PF_AV_Y, PF_PAGE_R - PF_PAGE_X, PF_LIM_Y - PF_AV_Y, a);
  else if (!(companionAberto && companionui_aberta())) desenharHubCorpo(ms, a);
  gfx_sem_recorte();

  if (companionAberto && companionui_aberta()) {
    companionui_desenhar(ms);
  }
}

#ifdef NV_PERFIL_TEST

float perfil_teste_t9_esqueleto(void) { return t9AlfaEsq(atualMs(0)); }

void perfil_teste_definir_agora_ms(Uint32 agoraMs, long long epochAgora) {
  testAgoraAtivo = 1;
  testAgoraMs = agoraMs;
  testEpochAgora = epochAgora;
}

void perfil_teste_estado_t9(PerfilEstado est, const char *msg, int car, Uint32 inicioCargaMs) {
  t9Limpar();
  carregando = car ? 1 : 0;
  estado = est;
  if (msg) snprintf(erro, sizeof erro, "%s", msg);
  else erro[0] = 0;
  cargaInicioMs = inicioCargaMs;
  t9.inicioPulso = cargaInicioMs + PF_T9_LIMIAR_MS;
  cargaTemInicio = car ? 1 : 0;
  if (errosBloqueantesEstado(estado)) focoZ1 = Z1_TENTAR;
}

void perfil_teste_abrir_mapa(int abrir) {
  pagAtual = abrir ? 2 : 1;
  assegurarSobre();
  if (!abrir) focoZ2 = Z2_MAPA;
}

void perfil_teste_sobre_focar(int z, int idxS, int idxD) {
  pagAtual = 1;
  focoZ2 = (FocoZ2)z;
  sonoIdx = idxS;
  mapaDecIdx = idxD >= 0 && idxD < CQD_DECADAS ? idxD : 9;
  mapaDecEscolhido = 1;
}

void perfil_teste_definir_aba(int aba) {
  perfil_abrir_aba(aba);
}
#endif
