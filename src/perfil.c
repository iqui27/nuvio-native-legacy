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
#include "movimento.h"
#include "dockpapel.h"   // o papel branco do foco e a tinta que vira com ele

// perfil.c linka em testes sem conquistas.c: padrao fraco (a definicao forte de conquistas.c vence).
__attribute__((weak)) int conquistas_aberto(void) { return 0; }

__attribute__((weak)) int pessoas_abrir(void) { return 0; }
#ifdef NV_PERFIL_TEST
// O teste isolado do Hub não vincula a Ilha nem as páginas sociais.
__attribute__((weak)) int ilha_modal_visivel(void) { return 0; }
__attribute__((weak)) void companionui_abrir_gerenciar_p5(void) { companionui_abrir_gerenciar(); }
__attribute__((weak)) int companionui_lista_p5(void) { return 0; }
__attribute__((weak)) void companionui_desenhar_lista_p5(Uint32 agora, float alfa, int reduzido) {
  (void)agora; (void)alfa; (void)reduzido;
}
__attribute__((weak)) void travaui_perfil_desenhar_p5(float x, float y, float w, float h, float a,
                                                        int ativa, int titulo) {
  (void)titulo;
  if (ativa) travaui_perfil_desenhar(x, y, w, h, a);
}
#endif

// --- Constantes de grade 1920x1080 (fluxo07.pen) -----------------------------
#define PF_PAGE_X         96.0f
#define PF_PAGE_R        (NV_TELA_W - 96.0f)
#define PF_LIM_Y        1032.0f

#define PF_AV_X           96.0f
#define PF_AV_Y           60.0f
#define PF_AV_SZ          96.0f
#define PF_NAME_X        220.0f
#define PF_NAME_Y         66.0f
#define PF_ORIG_Y        120.0f

#define PF_CTRL_Y        196.0f
#define PF_MES_X          84.0f
#define PF_MES_BTN        56.0f
#define PF_SEG_X        1478.0f
#define PF_SEG_H          56.0f
#define PF_SEG_PAD         4.0f
#define PF_SEG_GERAL     148.0f
#define PF_SEG_SOBRE     156.0f
#define PF_NUM_FILMES_MIN 56.0f
#define PF_NUM_EP_MIN     70.0f

#define PF_NUM_X          96.0f
#define PF_NUM_Y         284.0f
#define PF_NUM_TEMPO_DY  (-10.0f)
#define PF_NUM_VALOR_DY    51.0f
#define PF_NUM_LEGENDA_DY  88.0f
#define PF_NUM_TEMPO_MIN  197.0f
// H-11 e H-14 são os destinos da troca T9 na área do mês.
#define PF_T9_ICONE_Y     300.f
#define PF_T9_TITULO_Y    355.f
#define PF_T9_CORPO_Y     407.f
#define PF_T9_TENTAR_Y    463.f
#define PF_T9_TENTAR_MIN  191.f
#define PF_AMIGOS_X     1335.0f
#define PF_AMIGOS_Y      335.0f
#define PF_AMIGO_DISCO    56.0f
#define PF_AMIGO_PASSO    42.0f
#define PF_AMIGO_NOME_DX  34.0f
#define PF_COMPARAR_MIN  152.0f
#define PF_COMPARAR_R     64.0f

#define PF_DEST_TIT_Y    452.0f
#define PF_DEST_Y        504.0f
#define PF_CARD_W        414.0f
#define PF_CARD_GAP       24.0f
#define PF_CARD_ART_H    186.0f

#define PF_DOOR_Y        800.0f
#define PF_DOOR_W        414.0f
#define PF_DOOR_H        216.0f
#define PF_DOOR_GAP       24.0f
#define PF_DOOR_R         NV_R_PANEL
#define PF_DOOR_ICO       NV_R_PANEL_LG
#define PF_DOOR_TRILHO   120.0f
#define PF_DOOR_SELO      36.0f
#define PF_DOOR_PAR       70.0f
#define PF_DOOR_TEL_W     NV_R_CONTAINER
#define PF_DOOR_TEL_H     40.0f
#define PF_DOOR_TIT_Y    131.0f
#define PF_DOOR_CAP_BASE  47.0f

// Sobre voce (H-07)
#define SB_HORA_X         96.0f
#define SB_HORA_Y        280.0f
#define SB_HORA_W       1064.0f
#define SB_HORA_H        430.0f
#define SB_DIR_X        1196.0f
#define SB_DIR_W         628.0f
#define SB_SONO_X         96.0f
#define SB_SONO_Y        752.0f
#define SB_SONO_W       1064.0f
#define SB_SONO_H        264.0f
#define SB_MAPA_X       1196.0f
#define SB_MAPA_Y        752.0f
#define SB_MAPA_W        628.0f
#define SB_MAPA_H        264.0f

// Mapa de Descobertas (H-08)
#define MP_TIT_Y          62.0f
#define MP_SEG_Y         108.0f
#define MP_DEC_Y         184.0f
#define MP_DEC_SZ        142.0f
#define MP_EX_Y          388.0f
#define MP_DIV1_X       1264.0f
#define MP_DIV1_Y        444.0f
#define MP_DIV1_H        244.0f
#define MP_CNT_X        1320.0f
#define MP_CNT_Y        442.0f
#define MP_DIV2_Y        760.0f
#define MP_RESUMO_Y      786.0f

#define PF_T9_LIMIAR_MS  200u
#define PF_CACHE_SLOTS    12

typedef enum {
  Z1_MES = 0,
  Z1_SEG,
  Z1_COMP,
  Z1_TENTAR,
  Z1_DEST,
  Z1_PORTA_DIARIO,
  Z1_PORTA_JORNADAS,
  Z1_PORTA_TRAVAS,
  Z1_PORTA_CELULARES
} FocoZ1;

typedef enum {
  Z2_MES = 0,
  Z2_SEG,
  Z2_HORA,
  Z2_CORES,
  Z2_PARCEIROS,
  Z2_SONO,
  Z2_MAPA
} FocoZ2;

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
static int pagAtual;    // 0 = Visao geral, 1 = Sobre voce
static int mapaAberto;  // 1 = Mapa de Descobertas tela inteira (H-08)
static int segIdx;      // 0..1 dentro de Z1_SEG/Z2_SEG/mapaSeg

static FocoZ1 focoZ1;
static FocoZ2 focoZ2;
static int item;        // 0..3 destaque selecionado
static int horaModo;    // 0 = Tudo, 1 = Filmes, 2 = Series
static int corIdx;      // 0..nCores-1
static int sonoIdx;     // 0..1
static int mapaDecIdx;  // 0..10 (1920..2020)
static int mapaDecEscolhido;
static int emMapaSeg;   // 1 = foco no segmentado dentro de H-08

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

static int jorValido, jorPerfil, jorCacaN;
static unsigned jorGen, jorCacaRev;
static int jorEmAnd, jorConc, jorTot, jorV0, jorT0, jorBadges;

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
static int pedirBloqueio;      // S-21: porta bloqueada (infantil) -> o roteador mostra o aviso
static int bloqIdx = -1;       // porta que treme (400 ms) ao tentar abrir bloqueada
static float bloqMs;
static char dId[96];
static PerfilSono sonoPedido;

// Molas & animacoes
static float entrada;
static F07Seg vistaT;          // T2: Visao geral / Sobre voce / Mapa
static int vistaDe, vistaPara;
static float doorFocoMola[4], doorFocoV[4];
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
  if (dkPapel > 0.5f) tok = (tok & 255u) >= 0xE0u ? dp_tinta(tok) : dp_fundo(tok);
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
static TxtEstilo papelTitle(void)   { return F00_TXT(TITLE); }
static TxtEstilo papelBodyL(void)   { return F00_TXT(BODY_L); }
static TxtEstilo papelBody(void)    { return F00_TXT(BODY); }
static TxtEstilo papelCap(void)     { return F00_TXT(CAPTION); }
static TxtEstilo papelMin(void)     { return F00_TXT(MIN); }
static TxtEstilo papelMetric(void)  { return F00_TXT(METRIC); }

static float escreverTok(TxtEstilo e, const char *s, uint32_t tok,
                         float x, float y, float maxW, float alpha) {
  int r, g, b, ta;
  if (dkPapel > 0.5f) tok = dp_tinta(tok);
  tokRgbInt(tok, &r, &g, &b, &ta);
  TxtLinha l = maxW > 0.0f ? txt_linha_corta_bruta(e, s ? s : "", r, g, b, 255, maxW)
                           : txt_linha_bruta(e, s ? s : "", r, g, b, 255);
  float aFinal = ((float)ta / 255.0f) * alpha;
  if (l.tex && aFinal > 0.002f) txt_desenhar_alpha(l, floorf(x + 0.5f), floorf(y + 0.5f), aFinal);
  return (float)l.w;
}

static float escreverTokBruta(TxtEstilo e, const char *s, uint32_t tok,
                              float x, float y, float maxW, float alpha) {
  int r, g, b, ta;
  if (dkPapel > 0.5f) tok = dp_tinta(tok);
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

static float t9AlfaDados(void) {
  if (!t9.dip.ativo || t9.cena == T9_ATUALIZOU || t9.cena == T9_STALE) return 1.0f;
  if (t9.dip.passou) return f07_dip_alfa_ent(&t9.dip);
  if (t9.cena == T9_OFF) return t9.inicio * f07_dip_alfa_sai(&t9.dip);
  return 0.0f;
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
  t9.inicio = t9AlfaDados();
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

static float t9Numero(int indice, int atual, int *valor) {
  *valor = atual;
  if (t9.cena != T9_ATUALIZOU || atual == t9.numeros[indice]) return 1.0f;
  if (t9.dip.passou) return f07_dip_alfa_ent(&t9.dip);
  *valor = t9.numeros[indice];
  return f07_dip_alfa_sai(&t9.dip);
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
  item = 0;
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
  if (item >= dados.nDestaques) item = 0;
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
    if (sobreDados.nCores <= 0) corIdx = 0;
    else if (corIdx >= sobreDados.nCores) corIdx = sobreDados.nCores - 1;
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

static int mesInfantilVazio(void) {
  if (!perfil_infantil_ativo()) return 0;
  return estado == PERFIL_ESTADO_SEM_ATIVIDADE || estado == PERFIL_ESTADO_DESCONECTADO ||
         (estado == PERFIL_ESTADO_PRONTO && (!temDados || (!dados.plays && !dados.nDestaques)));
}

static int nCards(void) {
  if (semDadosEstado(estado) || !temDados) return 0;
  int n = dados.nDestaques;
  return n < PERFIL_MAX_DESTAQUES ? n : PERFIL_MAX_DESTAQUES;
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

static void assegurarResumoJornadas(int atualizarLocal) {
  int p = perfis_ativo();
  unsigned dg = diario_geracao(0) ^ (diario_dono_geracao() << 16);
  int cN = caca_n();
  unsigned cRev = caca_revisao();
  if (!atualizarLocal && jorValido && jorPerfil == p && jorGen == dg &&
      jorCacaN == cN && jorCacaRev == cRev) {
    return;
  }
  CqEstado st;
  int i, act = 0, done = 0, v0 = 0, t0 = 0, g = 0;
  for (i = 0; i < cN; i++) {
    CacaInfo ci;
    if (!caca_info(i, &ci)) continue;
    act++;
    if (ci.total > 0 && ci.vistos >= ci.total) done++;
    else if (t0 == 0 && ci.total > 0) {
      v0 = ci.vistos;
      t0 = ci.total;
    }
  }
  if (atualizarLocal) cqd_atualizar_local();
  cqd_carregar(&st);
  for (i = 0; i < st.n; i++) {
    if (st.e[i].nivel >= 1) g++;
  }
  jorEmAnd = act - done > 0 ? act - done : (act > 0 ? act : 0);
  jorConc = done;
  jorTot = act;
  jorV0 = v0;
  jorT0 = t0;
  jorBadges = g;
  jorPerfil = p;
  jorGen = dg;
  jorCacaN = cN;
  jorCacaRev = cRev;
  jorValido = 1;
}

static void resumoJornadas(int *emAndamento, int *concluidas, int *totalAtivas,
                           int *vistosHero, int *totalHero, int *ganhosBadges) {
  assegurarResumoJornadas(0);
  if (emAndamento) *emAndamento = jorEmAnd;
  if (concluidas) *concluidas = jorConc;
  if (totalAtivas) *totalAtivas = jorTot;
  if (vistosHero) *vistosHero = jorV0;
  if (totalHero) *totalHero = jorT0;
  if (ganhosBadges) *ganhosBadges = jorBadges;
}

static void formatarMetricDuracao(int minutos, char *dst, size_t tam) {
  if (minutos < 60) {
    snprintf(dst, tam, i18n("%d min"), minutos);
  } else {
    int h = minutos / 60;
    snprintf(dst, tam, i18n("%d h"), h);
  }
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
static void painelSuperficie(GfxRect r, float raioPx, float alpha) {
  if (ajustes_vidro()) {
    plrui_material_plano(r, raioPx, alpha);
  } else {
    corTok(r, raioPx / (r.h > 1.0f ? r.h : 1.0f), NV_C_SOLID_INFO, alpha);
  }
}

// D-12 também pode nascer no Perfil. A seleção permanece por chave,
// mas a Ilha é dona do foco e dos cliques até o último quadro da saída.
static int hubComFoco(void) {
  return !menu_aberto() && !ilha_modal_visivel();
}

static void alvoHub(float x, float y, float w, float h,
                    PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (!ilha_modal_visivel()) ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}

// O FOCO DO PERFIL NA TV e o das outras telas (Movimento Nuvio): papel branco com a tinta
// escura, ou o vidro claro no estilo Discreto. No celular e no desktop fica como era.
static int pfBranco(void) { return layout_tv_ativo() && ajustes_foco_branco(); }
// `papel` 1: o que vier por cima ate pfSolta() escreve com a tinta escura.
static void doorSuperficieFoco(GfxRect r, float f, float alpha, int papel) {
  if (f <= 0.01f || !hubComFoco()) return;
  if (!layout_tv_ativo() || !papel) {
    plrui_linha_foco(r, PF_DOOR_R, f * alpha);
    if (ajustes_vidro()) gfx_anel(r, PF_DOOR_R / r.h, 1.0f, 1, 1, 1, 0.12f * f * alpha);
    return;
  }
  foco_papel(r, PF_DOOR_R, f * alpha);
  if (pfBranco()) dkPapel = f;
}
static void pfSolta(void) { dkPapel = 0.0f; }
static void pfPilula(GfxRect r, float a) {
  if (!layout_tv_ativo()) { plrui_pilula_foco(r, a); return; }
  if (pfBranco()) gfx_sombra_caixa(r, r.h * 0.5f, 0.0f, 6.0f, 18.0f, (unsigned)(56.0f * anim_clamp(a, 0, 1) + 0.5f));
  foco_papel(r, r.h * 0.5f, a);
}
// Imagem em foco: cresce 6 % com sombra neutra; as vizinhas do mesmo grupo levam um veu.
static GfxRect pfCresce(GfxRect r, float e) {
  if (ajustes_animacoes_reduzidas()) return r;
  e *= fminf(0.06f, 24.0f / fmaxf(r.w, r.h));
  return (GfxRect){ r.x - r.w * e * 0.5f, r.y - r.h * e * 0.5f, r.w * (1.0f + e), r.h * (1.0f + e) };
}

// A mesma linha nas duas tintas: a de repouso cede a do foco pela entrada dele.
static uint32_t tintaSobreFoco(void) {
  if (layout_tv_ativo()) return pfBranco() ? DP_TINTA(255) : NV_C_GLASS_FG;
  return ajustes_tinta_foco() < 128 ? NV_C_OSK_FOCUS_INK : NV_C_ACCENT_INK;
}
static void escreverFoco(TxtEstilo e, const char *s, uint32_t repouso, float f, float x, float y, float w, float a) {
  if (f < 0.995f) escreverTokBruta(e, s, repouso, x, y, w, a * (1.0f - f));
  if (f > 0.005f) escreverTokBruta(e, s, tintaSobreFoco(), x, y, w, a * f);
}
static void pillBotao(GfxRect r, const char *rotulo, const char *icone,
                      int foco, float alpha) {
  float a = alpha, f = foco_vivo(rotulo, 0, foco && hubComFoco());
  if (f < 0.995f) {
    corTok(r, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1.0f - f));
    gfx_anel(r, .5f, 1.f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT), GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a * (1.0f - f));
  }
  if (f > 0.005f) pfPilula(r, a * f);
  float ink = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), GFX_TOK_R(tintaSobreFoco()), f);
  float texto = (float)txt_largura_familia(papelBodyL(), rotulo, txt_fonte_interface());
  float vaoIc = icone && icone[0] ? 34.0f : 0.0f;   // icone de 24 e o vao
  float cx = r.x + (r.w - texto - vaoIc) * .5f;
  if (vaoIc > 0.0f)
    gfx_icone((GfxRect){ cx, r.y + (r.h - 24.0f) * .5f, 24.0f, 24.0f }, icone, ink, ink, ink, a);
  escreverFoco(papelBodyL(), rotulo, NV_C_GLASS_FG, f, cx + vaoIc, r.y + (r.h - NV_R_PANEL) * .5f, r.w, a);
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

static void desenharCabecalhoPerfil(Uint32 agora, float a) {
  const ContaPerfil *cp = perfis_item_ativo();
  const char *nm = dados.nome[0] ? dados.nome : dados.usuario[0] ? dados.usuario
                  : (cp && cp->nome[0]) ? cp->nome : i18n("Perfil");
  const char *avUrl = dados.avatar[0] ? dados.avatar
                     : (cp && cp->avatarUrl[0]) ? cp->avatarUrl : "";
  float avCX = PF_AV_X, avCY = PF_AV_Y;
  GfxRect av = { avCX, avCY, PF_AV_SZ, PF_AV_SZ };
  float ox = PF_NAME_X, oy = PF_ORIG_Y;
  float fr, fg, fb, fa;
  tokRgba(NV_C_GLASS_FG_66, &fr, &fg, &fb, &fa);

  desenharAvatarDisco(av, perfis_ativo(), avUrl, nm, 1, a);
  escreverTokBruta(papelDisplay(), nm, NV_C_GLASS_FG, PF_NAME_X, PF_NAME_Y, 1280.0f, a);

  if (perfil_infantil_ativo()) {
    gfx_icone((GfxRect){ ox, oy + 1.0f, 18.0f, 18.0f }, "aj_baby", fr, fg, fb, fa * a);
    ox += 24.0f;
    ox += escreverTok(papelCap(), i18n("Perfil infantil"), NV_C_GLASS_FG_66, ox, oy, 300.0f, a);
  } else if (sessao_logada()) {
    gfx_icone((GfxRect){ ox, oy + 1.0f, 18.0f, 18.0f }, "aj_cloud", fr, fg, fb, fa * a);
    ox += 24.0f;
    ox += escreverTok(papelCap(), i18n("Conta Nuvio"), NV_C_GLASS_FG_66, ox, oy, 300.0f, a);
    if (trakt_ativo() || simkl_ativo()) {
      ox += 8.0f;
      ox += escreverTokBruta(papelCap(), "·", NV_C_GLASS_FG_66, ox, oy, 40.0f, a) + 8.0f;
      gfx_icone((GfxRect){ ox, oy + 2.0f, 16.0f, 16.0f }, "aj_refresh-cw", fr, fg, fb, fa * a);
      ox += 22.0f;
      ox += escreverTokBruta(papelCap(), trakt_ativo() ? "Trakt" : "Simkl",
                             NV_C_GLASS_FG_66, ox, oy, 200.0f, a);
    }
  } else {
    gfx_icone((GfxRect){ ox, oy + 1.0f, 18.0f, 18.0f }, "aj_hard-drive", fr, fg, fb, fa * a);
    ox += 24.0f;
    ox += escreverTok(papelCap(), i18n("Diário local"), NV_C_GLASS_FG_66, ox, oy, 300.0f, a);
  }

  // Sufixo T9 na linha de origem (H-19, H-15, H-16): 1000 ms linear; parado em reduzido
  if (loadingMenos200ms(agora)) {
    int red = ajustes_animacoes_reduzidas();
    ox += 16.0f;
    if (!red) gfx_girar((float)(agora % 1000u) * 0.0062831853f, ox + 8.0f, oy + 10.0f);
    gfx_icone((GfxRect){ ox, oy + 2.0f, 16.0f, 16.0f }, "aj_loader-circle", fr, fg, fb, fa * a);
    if (!red) gfx_sem_girar();
    ox += 22.0f;
    escreverTok(papelCap(), i18n("Carregando…"), NV_C_GLASS_FG_66, ox, oy, 220.0f, a);
  } else if (estado == PERFIL_ESTADO_ATUALIZANDO || t9.cena == T9_ATUALIZOU) {
    if (t9.cena == T9_ATUALIZOU) {
      float u = t9.dip.ms / t9.dip.fim;
      a *= 1.0f - (t9.dip.red ? u : f07_curva_saida(u));
    }
    ox += 16.0f;
    gfx_icone((GfxRect){ ox, oy + 2.0f, 16.0f, 16.0f }, "aj_refresh-cw", fr, fg, fb, fa * a);
    ox += 22.0f;
    escreverTok(papelCap(), i18n("Atualizando…"), NV_C_GLASS_FG_66, ox, oy, 220.0f, a);
  } else if (estado == PERFIL_ESTADO_STALE) {
    float ar2, ag2, ab2, aa2;
    char sbuf[96];
    if (t9.cena == T9_STALE) a *= f07_dip_alfa_ent(&t9.dip);
    tokRgba(NV_C_AMBER, &ar2, &ag2, &ab2, &aa2);
    formatarTempoAtras(syncEpochAtivo, sbuf, sizeof sbuf);
    ox += 16.0f;
    gfx_icone((GfxRect){ ox, oy + 2.0f, 16.0f, 16.0f }, "aj_rotate-ccw-clock",
              ar2, ag2, ab2, aa2 * a);
    ox += 22.0f;
    escreverTokBruta(papelCap(), sbuf, NV_C_AMBER, ox, oy, 360.0f, a);
  }
}

static void focoSegClick(int idx, int b) {
  (void)b;
  if (idx == 0 || idx == 1) {
    pagAtual = idx;
    segIdx = idx;
    mapaAberto = 0;
    if (pagAtual == 0) {
      focoZ1 = errosBloqueantesEstado(estado) ? Z1_TENTAR : Z1_PORTA_DIARIO;
    } else {
      assegurarSobre();
      focoZ2 = Z2_HORA;
    }
    ponteiro_ocultar();
  }
}

static void cliqueMes(int dir, int b) {
  int na = mesSelAno, nm = mesSelMes + dir;
  (void)b;
  if (nm < 1) { nm = 12; na--; }
  if (nm > 12) { nm = 1; na++; }
  if (dir > 0 && mesNoLimite(mesSelAno, mesSelMes)) return;
  carregarMesSelecionado(na, nm, 1);
}

static void focoMesAlvo(int a, int b) {
  (void)a; (void)b;
  if (pagAtual == 0) focoZ1 = Z1_MES;
  else focoZ2 = Z2_MES;
}

static void desenharLinhaControles(float a, float segY) {
  const char *tabs[2] = { "Visão geral", "Sobre você" };
  int emSeg = (pagAtual == 0 && focoZ1 == Z1_SEG) ||
              (pagAtual == 1 && !mapaAberto && focoZ2 == Z2_SEG) ||
              (pagAtual == 1 && mapaAberto && emMapaSeg);

  if (!mapaAberto) {
    float fMes = foco_vivo(&segIdx, 2, hubComFoco() && ((pagAtual == 0 && focoZ1 == Z1_MES) || (pagAtual == 1 && focoZ2 == Z2_MES)));
    float seta = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_88), 1.0f, fMes);
    int noLim = mesNoLimite(mesSelAno, mesSelMes);
    const char *per = dados.periodo[0] ? dados.periodo : "...";
    float mx = PF_MES_X;
    float my = PF_CTRL_Y;
    int lw = txt_largura_familia(papelBodyL(), per, txt_fonte_interface());
    float totW = PF_MES_BTN + 8.0f + (float)lw + 8.0f + PF_MES_BTN;
    float hr, hg, hb, ha;
    tokRgba(NV_C_GLASS_FG, &hr, &hg, &hb, &ha);

    if (fMes > 0.005f) {
      GfxRect rm = { mx, my, totW, PF_MES_BTN };
      if (layout_tv_ativo()) { pfPilula(rm, a * fMes); if (pfBranco()) { dkPapel = fMes; if (fMes > 0.5f) tokRgba(DP_TINTA(255), &hr, &hg, &hb, &ha); } }
      else corTok(rm, 0.5f, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, a * fMes);
    }
    gfx_icone((GfxRect){ mx + 16.0f, my + 16.0f, 24.0f, 24.0f }, "pl_chevron-left",
              hr, hg, hb, seta * a);
    escreverTokBruta(papelBodyL(), per, NV_C_GLASS_FG,
                     mx + PF_MES_BTN + PF_SEG_PAD, my + 14.0f, 260.0f, a);
    gfx_icone((GfxRect){ mx + PF_MES_BTN + 16.0f + (float)lw + 16.0f, my + 16.0f, 24.0f, 24.0f },
              "pl_chevron-right", hr, hg, hb,
              (noLim ? GFX_TOK_A(NV_C_GLASS_FG_45) : seta) * a);
    pfSolta();

    alvoHub(mx, my, PF_MES_BTN, PF_MES_BTN, focoMesAlvo, cliqueMes, -1, 0);
    if (!noLim) alvoHub(mx + totW - PF_MES_BTN, my, PF_MES_BTN, PF_MES_BTN, focoMesAlvo, cliqueMes, 1, 0);
    else alvoHub(mx, my, totW, PF_MES_BTN, focoMesAlvo, NULL, 0, 0);
  }

  // As áreas do ponteiro e as duas placas seguem os mesmos rótulos.
  // O foco acende no lugar em cada aba; a seleção acompanha a troca de aba em T2.
  float pad = PF_SEG_PAD, h = PF_SEG_H - 2 * pad;
  float larg[2], cel[2] = { PF_SEG_GERAL, PF_SEG_SOBRE };
  for (int i = 0; i < 2; i++) {
    larg[i] = (float)txt_largura_familia(papelBodyL(), i18n(tabs[i]), txt_fonte_interface());
    cel[i] = fmaxf(cel[i], larg[i] + 2 * NV_R_TILE);
  }
  float sw = cel[0] + cel[1] + 3 * pad;
  float sx = fminf(PF_SEG_X, PF_PAGE_R - sw);
  GfxRect faixa = { sx, segY, sw, PF_SEG_H };
  int vidro = ajustes_vidro();
  corTok(faixa, .5f, vidro ? NV_C_GLASS_SEG : NV_C_SOLID_SEG, a);
  if (vidro) gfx_anel(faixa, .5f, 1.f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT), GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a);
  float ativo = f07_c01(vistaT.ativo && vistaDe < 2 && vistaPara < 2 ? vistaT.atual : (float)pagAtual);
  float fs[2], xs = sx + pad;
  for (int i = 0; i < 2; i++) fs[i] = foco_vivo(&segIdx, i, emSeg && hubComFoco() && segIdx == i);
  for (int i = 0; i < 2; i++) {
    GfxRect r = { xs, segY + pad, cel[i], h };
    corTok(r, .5f, vidro ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * (i ? ativo : 1.0f - ativo) * (1.0f - fs[i]));
    if (fs[i] > 0.005f) pfPilula(r, a * fs[i]);
    xs += cel[i] + pad;
  }
  float x = sx + pad;
  for (int i = 0; i < 2; i++) {
    float sel = i ? ativo : 1.0f - ativo;
    escreverFoco(papelBodyL(), i18n(tabs[i]), (NV_C_GLASS_FG & ~255u) | (unsigned)anim_mistura(NV_C_GLASS_FG_66 & 255u, NV_C_GLASS_FG & 255u, sel),
                 fs[i], x + (cel[i] - larg[i]) * .5f, segY + (PF_SEG_H - NV_R_PANEL) * .5f, cel[i], a);
    alvoHub(x, segY, cel[i], PF_SEG_H, NULL, focoSegClick, i, 0);
    x += cel[i] + pad;
  }
}

// --- Visao geral: Metricas, Amigos, Destaques, Estados e 4 Portas -----------
static void clickAmigoBotao(int addAmigo, int b) {
  (void)b;
  if (addAmigo) {
    pessoas_abrir();
  } else {
    const SvAmigo *am = socialvis_amigo(0);
    if (am && am->id[0]) {
      snprintf(dId, sizeof dId, "%s", am->id);
      pedirAmigo = 1;
    }
  }
  ponteiro_ocultar();
}

static void clickTentar(int u, int b) {
  (void)u; (void)b;
  if (!carregando) pedirAtualizar = 1;
}

static void clickDestaque(int idx, int b) {
  (void)b;
  if (idx >= 0 && idx < nCards()) {
    focoZ1 = Z1_DEST;
    item = idx;
    escolhido = idx;
    ponteiro_ocultar();
  }
}

// --- T-01 Porta -> Pagina (Fluxo 07) ---------------------------------------
// Estado do morph (f07_motion.h). Corre em perfil_atualizar MESMO com o hub
// fechado (a pagina destino ja esta na frente). Origem = retangulo da porta.
#define T01_PAG_X 48.0f
#define T01_PAG_Y 48.0f
#define T01_PAG_W 1824.0f
#define T01_PAG_H 984.0f
#define T01_TIT_Y 104.0f
#define T01_TIT_W 180.0f
static GfxMini t01Foto;
static GLuint t01Blur;
static int t01Capturado, t01Vidro, t01Idioma, t01Perfil;
#ifdef NV_PERFIL_TEST
static unsigned t01Capturas;
#endif
static unsigned t01Dono;
static float t01Cor[3];

static void t01LiberarFoto(void) {
  if (t01Foto.fbo) gfx_mini_liberar(&t01Foto);
  t01Blur = 0;
  t01Capturado = 0;
}
static F07Morph t01;
static int t01Porta = -1;      // 0 Diário, 1 Jornadas, 2 Travas, 3 Celulares
static int t01Pend;            // rota ainda por emitir (emite no marco M = 120 ms)
static int t01VoltaPend;       // app avisou: o proximo perfil_abrir e uma volta
static SDL_Event t01Fila;      // fila de 1: o D-pad dos primeiros 120 ms roda ao cruzar o marco
static F07Fila t01FilaCtl;     // validade da fila (f07_motion.h)

static void t01Reset(void) {
  if (t01Porta == 0) diarioui_t01_reter(0);
  t01LiberarFoto();
  memset(&t01, 0, sizeof t01);
  t01Porta = -1;
  t01Pend = t01VoltaPend = 0;
  t01FilaCtl.ok = 0;
}

// Um novo alvo interrompe a volta da porta anterior. Conservar o retrato
// nesse caso deixaria o foco real invisível e o próximo OK sem efeito.
static void t01ConferirVolta(void) {
  if (t01.dir >= 0 || t01Porta < 0) return;
  if (!pagAtual && !sair && focoZ1 == (FocoZ1)(Z1_PORTA_DIARIO + t01Porta)) return;
  doorFocoMola[t01Porta] = 0.f;
  t01Reset();
}

static void t01Emitir(void) {                  // marco M: foco e input passam ao alvo
  t01Pend = 0;
  if (t01Porta == 0) pedirDiario = 1;
  else if (t01Porta == 1) pedirCaca = 1;
  else if (t01Porta == 2) { emTravas = 1; travaui_perfil_entrar(); }
  else if (t01Porta == 3) { companionAberto = 1; companionui_abrir_gerenciar_p5(); }
}

static void t01Iniciar(int porta) {
  int red = ajustes_animacoes_reduzidas();
  t01ConferirVolta();
  if (t01.dir == 0 && t01.p <= 0.0f) memset(&t01, 0, sizeof t01);
  t01Porta = porta;
  t01Pend = 1;
  t01FilaCtl.ok = 0;
  f07_morph_abrir(&t01, red);                      // OK na volta inverte do p atual
  // Ao reabrir durante uma volta que ainda exibe a página, mantenha
  // o conteúdo também entre o OK e a próxima atualização.
  if (red || t01.s > 120.f) t01Emitir();
}

static void t01Fechar(void) {                      // Back / volta ao hub
  // A emissão e o consumo da rota podem ser separados por um evento.
  // Inclusive no reduzido, com p ainda em zero, Back cancela o pedido.
  pedirDiario = pedirCaca = 0;
  if (t01Porta == 2) emTravas = 0;
  if (t01Porta == 3 && companionAberto) {
    companionui_fechar();
    companionAberto = 0;
  }
  if (t01Porta < 0 || t01.p <= 0.0f) { t01Reset(); return; }
  if (t01.dir < 0) return;
  t01Pend = 0;
  t01FilaCtl.ok = 0;
  f07_morph_fechar(&t01, ajustes_animacoes_reduzidas());
}

// S-21: no perfil infantil Celulares abre a tela de bloqueio própria.
// Travas mantém o aviso na Ilha. A porta treme (T6) sem iniciar T-01.
static void bloquearPorta(int idx) {
  pedirBloqueio = idx + 1;
  bloqIdx = idx;
  bloqMs = 0.0f;
}

static void ativarPorta(int idx) {
  ponteiro_ocultar();
  if (idx == 0 || idx == 1) {
    t01Iniciar(idx);          // T-01: porta -> pagina, rota no marco M (120 ms)
  } else if (idx == 2) {
    if (perfil_infantil_ativo()) { bloquearPorta(idx); return; }
    t01Iniciar(2);
  } else if (idx == 3) {
    if (perfil_infantil_ativo()) { bloquearPorta(idx); return; }
    if (!sessao_logada()) {
      pedirLogin = 1;                 // sem login: Login direto, SEM morph
    } else {
      t01Iniciar(3);
    }
  }
}

static void clickPorta(int idx, int b) {
  (void)b;
  if (idx >= 0 && idx < 4) {
    focoZ1 = (FocoZ1)(Z1_PORTA_DIARIO + idx);
    ativarPorta(idx);
  }
}

static void desenharAmigos(float a) {
  int nAm = socialvis_n_amigos();
  int showAm = nAm < 3 ? nAm : 3;
  float x = PF_AMIGOS_X;
  float y = PF_AMIGOS_Y;

  if ((!t9Origem(T9_OFF) && semDadosEstado(estado)) || estado == PERFIL_ESTADO_CARREGANDO) return;
  a *= t9AlfaDados();
  if (a <= 0.002f) return;

  if (nAm <= 0) {
    const char *rot = i18n("Adicionar amigo");
    float bw = pillBotaoLargura(rot, "aj_user-plus");
    const char *t1 = i18n("Nenhum amigo ainda"), *t2 = i18n("Indicações aparecem aqui");
    float tw = fmaxf((float)txt_largura_familia(papelBodyL(), t1, txt_fonte_interface()),
                     (float)txt_largura_familia(papelCap(), t2, txt_fonte_interface()));
    // H-02: o bloco encosta na borda das abas, com o texto a 20 px da pilula.
    GfxRect br = { PF_PAGE_R - 32.0f - bw, y - 25.0f, bw, 56.0f };
    float tx = fmaxf(1000.0f, br.x - 20.0f - tw);
    escreverTokBruta(papelBodyL(), t1, NV_C_GLASS_FG, tx, br.y + 4.0f, br.x - 20.0f - tx, a);
    escreverTokBruta(papelCap(), t2, NV_C_GLASS_FG_66, tx, br.y + 34.0f, br.x - 20.0f - tx, a);
    pillBotao(br, rot, "aj_user-plus", focoZ1 == Z1_COMP, a);
    alvoHub(br.x, br.y, br.w, br.h, NULL, clickAmigoBotao, 1, 0);
    return;
  }

  {
    int i;
    float cx = x;
    char l1[48], l2[64];
    int nov = recomenda_n_novas();
    const char *rot = i18n("Comparar");
    float bw = fmaxf(PF_COMPARAR_MIN, (float)txt_largura_familia(papelBodyL(), rot, txt_fonte_interface()) + 2 * NV_R_PANEL);
    float bx = NV_TELA_W - PF_COMPARAR_R - bw;
    GfxRect br = { bx, y, bw, PF_AMIGO_DISCO };

    for (i = 0; i < showAm; i++) {
      const SvAmigo *am = socialvis_amigo(i);
      GfxRect dr = { cx, y, PF_AMIGO_DISCO, PF_AMIGO_DISCO };
      desenharAvatarDisco(dr, i + 2, am ? am->avatar : "", am ? am->nome : "?", 0, a);
      cx += PF_AMIGO_PASSO;
    }
    cx += PF_AMIGO_NOME_DX;
    if (nAm == 1) snprintf(l1, sizeof l1, "%s", i18n("1 amigo"));
    else snprintf(l1, sizeof l1, i18n("%d amigos"), nAm);
    escreverTokBruta(papelBodyL(), l1, NV_C_GLASS_FG, cx, y + 4.0f, bx - cx - 16.0f, a);

    if (nov > 0) {
      if (nov == 1) snprintf(l2, sizeof l2, "%s", i18n("1 indicação nova"));
      else snprintf(l2, sizeof l2, i18n("%d indicações novas"), nov);
    } else {
      snprintf(l2, sizeof l2, "%s", i18n("Atividade compartilhada"));
    }
    escreverTokBruta(papelCap(), l2, NV_C_GLASS_FG_66, cx, y + 34.0f, bx - cx - 16.0f, a);

    pillBotao(br, rot, NULL, focoZ1 == Z1_COMP, a);
    alvoHub(br.x, br.y, br.w, br.h, NULL, clickAmigoBotao, 0, 0);
  }
}

static void desenharMetricas(Uint32 agora, float a) {
  char tempoBuf[48], nf[16], ne[16], nd[16], nr[16], rotTempo[96];
  float x = PF_NUM_X, y = PF_NUM_Y;
  float ySmall = y + PF_NUM_VALOR_DY, yLbl = y + PF_NUM_LEGENDA_DY;
  int wM;

  float ae = t9AlfaEsq(agora);
  if (ae > 0.002f) {
    a *= ae;
    // H-09 usa oito blocos de métricas, além dos treze de Destaques.
    static const float coluna[] = {412.f, 531.f, 677.f};
    const GfxRect tempo = { x, y + NV_R_CARD, 260.f, 88.f };
    corTok(tempo, NV_R_CARD / tempo.h, NV_C_GLASS_INFO, a);
    corTok((GfxRect){ x, tempo.y + tempo.h + NV_R_COMPACT, 300.f, 18.f }, .5f, NV_C_GLASS_INFO, a);
    for (int k = 0; k < 3; k++) {
      float kx = coluna[k];
      corTok((GfxRect){ kx, y + PF_MES_BTN, 64.f, 34.f }, 10.f / 34.f, NV_C_GLASS_INFO, a);
      corTok((GfxRect){ kx, yLbl + 10.f, 90.f, 16.f }, .5f, NV_C_GLASS_INFO, a);
    }
    return;
  }

  if (loadingMenos200ms(agora) || (!t9Origem(T9_OFF) && (semDadosEstado(estado) ||
      (!sessao_logada() && !temDados)))) return;
  a *= t9AlfaDados();
  int minutos, filmes, episodios, dias;
  float at = a * t9Numero(0, dados.minutos, &minutos);
  float af = a * t9Numero(1, dados.filmes, &filmes);
  float ap = a * t9Numero(2, dados.episodios, &episodios);
  float ad = a * t9Numero(3, dados.diasAtivosMes, &dias);
  formatarMetricDuracao(minutos, tempoBuf, sizeof tempoBuf);
  snprintf(rotTempo, sizeof rotTempo, i18n("Tempo registrado em %s"), mesCapNome(mesSelMes));
  wM = (int)escreverTokBruta(papelMetric(), tempoBuf, NV_C_GLASS_FG, x, y + PF_NUM_TEMPO_DY, 360.0f, at);
  escreverTokBruta(papelCap(), rotTempo, NV_C_GLASS_FG_66, x, yLbl, 280.0f, a);

  {
    // Linha de numeros com gap de 72 px e teto rigido x <= 931 (folga limpa antes de Amigos em x=1335).
    int temRec = recomenda_ativo();
    int rn = temRec ? recomenda_n() : 0;
    const char *lblF = i18n("filmes");
    const char *lblE = i18n("episódios");
    const char *lblD = i18n("dias ativos");
    const char *lblR = i18n(rn == 1 ? "recomendação" : "recomendações");
    snprintf(nf, sizeof nf, "%d", filmes);
    snprintf(ne, sizeof ne, "%d", episodios);
    snprintf(nd, sizeof nd, "%d", dias);
    snprintf(nr, sizeof nr, "%d", rn);

    float w0 = fmaxf((float)wM, (float)txt_largura_familia(papelCap(), rotTempo, txt_fonte_interface()));
    w0 = fminf(240.f, fmaxf(PF_NUM_TEMPO_MIN, w0));
    w0 = fmaxf(w0, (float)wM);   // «43 min» passa de 240 px e nao pode encostar em filmes
    float w1 = fmaxf((float)txt_largura_familia(papelTitle(), nf, txt_fonte_interface()),
                     (float)txt_largura_familia(papelCap(), lblF, txt_fonte_interface()));
    float w2 = fmaxf((float)txt_largura_familia(papelTitle(), ne, txt_fonte_interface()),
                     (float)txt_largura_familia(papelCap(), lblE, txt_fonte_interface()));
    float w3 = fmaxf((float)txt_largura_familia(papelTitle(), nd, txt_fonte_interface()),
                     (float)txt_largura_familia(papelCap(), lblD, txt_fonte_interface()));
    float w4 = temRec ? fmaxf((float)txt_largura_familia(papelTitle(), nr, txt_fonte_interface()),
                              (float)txt_largura_familia(papelCap(), lblR, txt_fonte_interface())) : 0.0f;
    w1 = fmaxf(w1, PF_NUM_FILMES_MIN);
    w2 = fmaxf(w2, PF_NUM_EP_MIN);
    int nGaps = temRec ? 4 : 3;
    float somaW = w0 + w1 + w2 + w3 + w4;
    float maxLarg = 931.0f - x;
    float gap = 72.0f;
    if (somaW + gap * (float)nGaps > maxLarg) {
      gap = (maxLarg - somaW) / (float)nGaps;
      if (gap < 24.0f) gap = 24.0f;
    }

    float kx = x + w0 + gap;
    escreverTokBruta(papelTitle(), nf, NV_C_GLASS_FG, kx, ySmall, fmaxf(w1 + 4.0f, 40.0f), af);
    escreverTokBruta(papelCap(), lblF, NV_C_GLASS_FG_66, kx, yLbl, fmaxf(w1 + 4.0f, 40.0f), a);
    kx += w1 + gap;

    escreverTokBruta(papelTitle(), ne, NV_C_GLASS_FG, kx, ySmall, fmaxf(w2 + 4.0f, 40.0f), ap);
    escreverTokBruta(papelCap(), lblE, NV_C_GLASS_FG_66, kx, yLbl, fmaxf(w2 + 4.0f, 40.0f), a);
    kx += w2 + gap;

    escreverTokBruta(papelTitle(), nd, NV_C_GLASS_FG, kx, ySmall, fmaxf(w3 + 4.0f, 40.0f), ad);
    escreverTokBruta(papelCap(), lblD, NV_C_GLASS_FG_66, kx, yLbl, fmaxf(w3 + 4.0f, 40.0f), a);
    kx += w3 + gap;

    // Item 61: 4o Title "recomendações" só quando recomenda_ativo() e verdadeiro
    if (temRec) {
      float limR = 931.0f - kx;
      if (limR > 24.0f) {
        escreverTokBruta(papelTitle(), nr, NV_C_GLASS_FG, kx, ySmall, limR, a);
        escreverTokBruta(papelCap(), lblR, NV_C_GLASS_FG_66, kx, yLbl, limR, a);
      }
    }
  }
}

// H-11. A ação aparece inteira em M, independente do alfa da mensagem.
static void desenharTentarT9(const char *rotulo, float a) {
  float f = foco_vivo(&segIdx, 3, focoZ1 == Z1_TENTAR && hubComFoco());
  float icone = NV_R_CONTAINER, vao = NV_SP_BUTTONS, pad = NV_R_PANEL;
  unsigned foco = tintaSobreFoco();
  float tr = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), GFX_TOK_R(foco), f), tg = anim_mistura(GFX_TOK_G(NV_C_GLASS_FG), GFX_TOK_G(foco), f),
        tb = anim_mistura(GFX_TOK_B(NV_C_GLASS_FG), GFX_TOK_B(foco), f);
  TxtLinha l = txt_linha_corta_bruta(TXT_VOD_22B, rotulo, 255, 255, 255, 255,
                                     PF_PAGE_R - PF_PAGE_X - 2 * pad - icone - vao);
  float largura = fmaxf(PF_T9_TENTAR_MIN, 2 * pad + icone + vao + l.w);
  GfxRect r = { PF_PAGE_X, PF_T9_TENTAR_Y, largura, PF_MES_BTN };
  float cr, cg, cb;
  acento(&cr, &cg, &cb);
  corTok(r, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1.0f - f));
  if (layout_tv_ativo()) pfPilula(r, a * f);
  else gfx_cor(r, .5f, cr, cg, cb, a * f);
  float x = r.x + (largura - icone - vao - l.w) * .5f;
  gfx_icone((GfxRect){ x, r.y + (r.h - icone) * .5f, icone, icone },
            "aj_rotate-cw", tr, tg, tb, a);
  txt_desenhar_tom(l, x + icone + vao, r.y + (r.h - l.h) * .5f, tr, tg, tb, a);
  alvoHub(r.x, r.y, r.w, r.h, NULL, clickTentar, 0, 0);
}

static void desenharEstadoCentro(float a) {
  float botaoA = a;
  a *= t9AlfaDados();
  float x = PF_PAGE_X;
  const char *ico = "aj_circle-alert";
  const char *tit = "";
  const char *sub = "";
  const char *btn = NULL;
  uint32_t corIco = NV_C_GLASS_FG_88;
  char titBuf[128];

  // H-02 e o mes vazio do perfil infantil: titulo e duas linhas, sem icone.
  if (mesInfantilVazio() || (!semDadosEstado(estado) && !sessao_logada() && !temDados)) {
    snprintf(titBuf, sizeof titBuf, i18n("Nada visto em %s"), mesCapNome(mesSelMes));
    escreverTokBruta(papelHero(), titBuf, NV_C_GLASS_FG, x, 410.0f, 1500.0f, a);
    txt_bloco_corta(papelBody(),
                    "Filmes e episódios que você assistir no Nuvio entram aqui sozinhos, com tempo, dias e destaques do mês.",
                    GFX_TOK_BYTES(NV_C_GLASS_FG), x, 488.0f, 800.0f, 29.0f,
                    a * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
    return;
  }
  if (estado == PERFIL_ESTADO_ERRO) {
    ico = "aj_circle-alert";
    corIco = NV_C_STATUS_RED;
    tit = i18n("Não foi possível carregar seu Perfil");
    sub = erro[0] ? i18n(erro) : i18n("Sem conexão com o servidor. Seus números voltam quando a rede responder.");
    btn = i18n("Tentar novamente");
  } else if (estado == PERFIL_ESTADO_INDISPONIVEL) {
    ico = "aj_cloud-off";
    tit = i18n("Perfil indisponível");
    sub = erro[0] ? i18n(erro) : i18n("Não foi possível confirmar este resumo agora.");
    btn = i18n("Tentar novamente");
  } else if (estado == PERFIL_ESTADO_PRIVADO) {
    ico = "aj_eye-off";
    tit = i18n("Perfil privado ou histórico não compartilhado");
    sub = i18n("O Trakt não liberou um histórico público para esta conta.");
    btn = i18n("Tentar novamente");
  } else if (estado == PERFIL_ESTADO_SEM_ATIVIDADE) {
    ico = "aj_calendar-x";
    snprintf(titBuf, sizeof titBuf, i18n("Sem atividade em %s"), mesCapNome(mesSelMes));
    tit = titBuf;
    sub = i18n("Nenhum filme ou episódio registrado neste mês.");
  } else if (estado == PERFIL_ESTADO_DESCONECTADO) {
    ico = "aj_link-2-off";
    tit = i18n("Seu Diário ainda está vazio");
    sub = i18n("Filmes e episódios que você assiste no Nuvio aparecem aqui.");
  } else {
    return;
  }

  // H-10 a H-13: a mesma coluna do H-11, com o icone de cada estado.
  GfxRect marca = { x, PF_T9_ICONE_Y, NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_SIZE };
  gfx_icone(marca, ico, GFX_TOK_RGB(corIco), GFX_TOK_A(corIco) * a);
  escreverTokBruta(papelTitle(), tit, NV_C_GLASS_FG, x, PF_T9_TITULO_Y, PF_PAGE_R - x, a);
  escreverTokBruta(papelBody(), sub, NV_C_GLASS_FG_66, x, PF_T9_CORPO_Y, PF_PAGE_R - x, a);
  if (btn) desenharTentarT9(btn, botaoA);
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

static void desenharDestaques(Uint32 agora, float a) {
  int i, n = nCards();
  float hr, hg, hb, ha;
  tokRgba(NV_C_GLASS_HIGHLIGHT, &hr, &hg, &hb, &ha);

  float ae = t9AlfaEsq(agora);
  if (ae > 0.002f) {
    a *= ae;
    corTok((GfxRect){ PF_PAGE_X, PF_DEST_TIT_Y, 220.0f, 30.0f }, 10.0f / 30.0f, NV_C_GLASS_INFO, a);
    for (i = 0; i < 4; i++) {
      float cx = PF_PAGE_X + (float)i * (PF_CARD_W + PF_CARD_GAP);
      corTok((GfxRect){ cx, PF_DEST_Y, PF_CARD_W, PF_CARD_ART_H }, 20.0f / PF_CARD_ART_H, NV_C_GLASS_INFO, a);
      corTok((GfxRect){ cx + 4.f, PF_DEST_Y + PF_CARD_ART_H + NV_R_TILE, 220.f, 22.f }, .5f, NV_C_GLASS_INFO, a);
      corTok((GfxRect){ cx + 4.f, PF_DEST_Y + PF_CARD_ART_H + 52.f, 160.f, 16.f }, .5f, NV_C_GLASS_INFO, a);
    }
    return;
  }

  if (loadingMenos200ms(agora) || t9Origem(T9_FALHA)) return;
  if (t9Origem(T9_OFF)) n = dados.nDestaques < PERFIL_MAX_DESTAQUES ? dados.nDestaques : PERFIL_MAX_DESTAQUES;
  else if (semDadosEstado(estado) || (!sessao_logada() && !temDados)) {
    desenharEstadoCentro(a);
    return;
  }
  if (n <= 0) return;
  a *= t9AlfaDados();

  if (dados.destaquesRecentes) {
    char tit[96], sub[96];
    float tw;
    snprintf(tit, sizeof tit, i18n("Recentes antes de %s"), mesCapNome(mesSelMes));
    snprintf(sub, sizeof sub, i18n("Nada tocado em %s"), mesCapNome(mesSelMes));
    tw = escreverTokBruta(papelTitle(), tit, NV_C_GLASS_FG, PF_PAGE_X, PF_DEST_TIT_Y, 640.0f, a);
    escreverTokBruta(papelCap(), sub, NV_C_GLASS_FG_66, PF_PAGE_X + tw + 18.0f, PF_DEST_TIT_Y + 10.0f, 480.0f, a);
  } else {
    char sub[64];
    float tw;
    tw = escreverTok(papelTitle(), i18n("Mais vistos"), NV_C_GLASS_FG, PF_PAGE_X, PF_DEST_TIT_Y, 440.0f, a);
    snprintf(sub, sizeof sub, i18n("em %s"), mesCapNome(mesSelMes));
    escreverTokBruta(papelCap(), sub, NV_C_GLASS_FG_66, PF_PAGE_X + tw + 16.0f, PF_DEST_TIT_Y + 10.0f, 300.0f, a);
  }

  static float destSoma, destSomaQ;
  destSoma = destSomaQ; destSomaQ = 0.0f;
  for (i = 0; i < n; i++) {
    const PerfilDestaque *h = &dados.destaques[i];
    float cx = PF_PAGE_X + (float)i * (PF_CARD_W + PF_CARD_GAP);
    GfxRect ar = { cx, PF_DEST_Y, PF_CARD_W, PF_CARD_ART_H };
    int em = hubComFoco() && focoZ1 == Z1_DEST && item == i;
    const DestCache *dc = destResolver(i, h, (unsigned)(agora >> 8));
    const char *art = dc->art;
    float destDy = 0.0f, destVeu = 0.0f;
    {
      // Foco (regra unica): superficie mais clara + sombra por tras do cartao
      // inteiro; sem contorno nem accent-glow.
      float fd = foco_vivo(dados.destaques, i, em);
      // Na TV quem cresce e a propria imagem, sem moldura atras, e o nome desce com ela.
      if (layout_tv_ativo()) {
        ar = pfCresce(ar, fd);
        if (fd > 0.01f) gfx_sombra_caixa(ar, NV_R_TILE, 0.0f, 18.0f, 40.0f, (unsigned)(118.0f * fd * a + 0.5f));
        destSomaQ = fmaxf(destSomaQ, fd);
        destDy = (ar.h - PF_CARD_ART_H) * 0.5f; destVeu = (1.0f - fd) * destSoma;
      } else if (fd > 0.0f) doorSuperficieFoco((GfxRect){ cx - 12.0f, PF_DEST_Y - 12.0f, PF_CARD_W + 24.0f,
                                            PF_CARD_ART_H + 74.0f + 24.0f }, fd, a, 0);
      GLuint tex = art[0] ? tex_obter_larg(art, PF_CARD_W) : 0;
      float k = arte_chega(art, tex != 0, agora);
      if (k < 1.0f) painelSuperficie(ar, 20.0f, a);
      if (tex) {
        gfx_tex_aspect_atual = tex_aspecto(art);
        gfx_rect(ar, tex, GFX_VITRINE, 0, .5f, 0, NV_R_TILE / ar.h, 0, 0, 0, a * k);
        gfx_tex_aspect_atual = 0;
        // A vinheta começa na metade inferior e não escurece a lateral.
        GfxRect base = { ar.x, ar.y + ar.h * .5f, ar.w, ar.h * .5f };
        gfx_rect(base, 0, GFX_BRILHO_TOPO, 0, 1.f, .01f, NV_R_TILE / base.h,
                 GFX_TOK_RGB(NV_C_BG), a * k * .45f);
        if (ajustes_vidro()) gfx_anel(ar, NV_R_TILE / ar.h, 1.f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT),
                                     GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a * k);
      }
      if (destVeu > 0.004f) gfx_cor(ar, NV_R_TILE / ar.h, 0x08 / 255.0f, 0x0B / 255.0f, 0x14 / 255.0f, 0.40f * destVeu * a);
    }
    escreverTokBruta(papelBodyL(), dc->tit, NV_C_GLASS_FG,
                     cx + 4.f, PF_DEST_Y + PF_CARD_ART_H + NV_R_COMPACT + destDy, PF_CARD_W - 8.f, a);
    escreverTokBruta(papelCap(), dc->meta, NV_C_GLASS_FG_66,
                     cx + 4.f, PF_DEST_Y + PF_CARD_ART_H + 40.f + destDy, PF_CARD_W - 8.f, a);

    alvoHub(cx, PF_DEST_Y, PF_CARD_W, PF_CARD_ART_H + 74.0f, NULL, clickDestaque, i, 0);
  }
}

static void iniciaisTrava(const Trava *tv, char *a0, char *a1) {
  int i, k = 0;
  *a0 = (char)65; *a1 = (char)66;
  for (i = 0; i < tv->n && k < 2; i++) {
    if (tv->m[i].estado == TRAVA_SAIU) continue;
    const char *nm = tv->m[i].nome;
    if (!nm[0] && tv->m[i].perfil > 0) {
      const TravaPerfil *tp = trava_perfil_indice(tv->m[i].perfil);
      if (tp && tp->nome[0]) nm = tp->nome;
    }
    char ch = (nm[0] >= 97 && nm[0] <= 122)
              ? (char)(nm[0] - 32)
              : (nm[0] ? nm[0] : (char)(65 + k));
    if (k == 0) *a0 = ch;
    else *a1 = ch;
    k++;
  }
}

// Cache das 4 portas (T9/perf): os textos de estado e os contadores vindos de
// outros modulos (jornadas, travas, celulares) so mudam quando o estado muda ou
// a cada ~256 ms; o desenho por quadro so le este cache (0 snprintf/i18n/laco).
typedef struct {
  int valido;
  unsigned sig, tick;
  char sub[4][256];
  int vh, th, nt, nPar, nOn;
} PortaCache;
static PortaCache portaC;

static unsigned portaAssinatura(int semDadosMsg, int bloq, int semLogin, int infantil) {
  unsigned h = 2166136261u;
  unsigned v[10] = { (unsigned)estado, (unsigned)semDadosMsg, (unsigned)bloq, (unsigned)semLogin,
                     (unsigned)infantil, (unsigned)previasTotalMes, (unsigned)mesSelMes,
                     (unsigned)mesSelAno, (unsigned)perfis_ativo(), (unsigned)nPreviasPosters };
  for (int i = 0; i < 10; i++) { h ^= v[i]; h *= 16777619u; }
  return h;
}

static void portaRecalcular(int semDadosMsg, int bloq, int semLogin, int infantil) {
  int emAnd = 0, conc = 0, tot = 0, gBd = 0;
  CompDispositivo disps[COMP_MAX_DISPOSITIVOS];
  char *s;

  resumoJornadas(&emAnd, &conc, &tot, &portaC.vh, &portaC.th, &gBd);
  portaC.nt = travasPerfilCount();
  portaC.nPar = companion_dispositivos(disps, COMP_MAX_DISPOSITIVOS);
  portaC.nOn = companion_conectado_n();

  s = portaC.sub[0];
  if (semDadosMsg) snprintf(s, 256, "·  ·  ·");
  else if (previasTotalMes > 0) {
    if (previasTotalMes == 1) snprintf(s, 256, i18n("1 registro em %s"), mesCapNome(mesSelMes));
    else snprintf(s, 256, i18n("%d registros em %s"), previasTotalMes, mesCapNome(mesSelMes));
  } else if (estado == PERFIL_ESTADO_SEM_ATIVIDADE) {
    snprintf(s, 256, i18n("Vazio em %s"), mesCapNome(mesSelMes));
  } else {
    snprintf(s, 256, "%s", i18n("Vazio por enquanto"));
  }

  s = portaC.sub[1];
  if (semDadosMsg) {
    snprintf(s, 256, "·  ·  ·");
  } else if (tot > 0 || gBd > 0) {
    int jAt = emAnd > 0 ? emAnd : tot;
    char jPart[64], bPart[64];
    if (jAt == 1) snprintf(jPart, sizeof jPart, "%s", i18n("1 jornada em andamento"));
    else snprintf(jPart, sizeof jPart, i18n("%d jornadas em andamento"), jAt);
    if (gBd == 1) snprintf(bPart, sizeof bPart, "%s", i18n("1 emblema"));
    else snprintf(bPart, sizeof bPart, i18n("%d emblemas"), gBd);
    snprintf(s, 256, "%s · %s", jPart, bPart);
  } else {
    snprintf(s, 256, "%s", i18n("6 famílias para começar"));
  }

  s = portaC.sub[2];
  if (infantil) snprintf(s, 256, "%s", i18n("Só em perfis adultos"));
  else if (semDadosMsg) snprintf(s, 256, "·  ·  ·");
  else if (portaC.nt > 0) {
    if (portaC.nt == 1) snprintf(s, 256, "%s", i18n("1 trava de série"));
    else snprintf(s, 256, i18n("%d travas de série"), portaC.nt);
  } else {
    snprintf(s, 256, "%s", i18n("Precisa de amigo ou outro perfil"));
  }

  s = portaC.sub[3];
  if (infantil) {
    snprintf(s, 256, "%s", i18n("Disponível apenas em perfis adultos"));
  } else if (semDadosMsg) {
    snprintf(s, 256, "·  ·  ·");
  } else if (semLogin) {
    snprintf(s, 256, "%s", i18n("Entre no Nuvio para parear"));
  } else if (bloq) {
    snprintf(s, 256, "%s", i18n("Indisponível agora"));
  } else if (portaC.nOn > 0 || portaC.nPar > 0) {
    char onPart[48], parPart[48];
    snprintf(onPart, sizeof onPart, i18n("%d online agora"), portaC.nOn);
    if (portaC.nPar == 1) snprintf(parPart, sizeof parPart, "%s", i18n("1 pareado"));
    else snprintf(parPart, sizeof parPart, i18n("%d pareados"), portaC.nPar);
    snprintf(s, 256, "%s · %s", onPart, parPart);
  } else {
    snprintf(s, 256, "%s", i18n("Nenhum pareado"));
  }
}

static void portasAtualizarCache(Uint32 agora, int semDadosMsg, int bloq, int semLogin, int infantil) {
  unsigned sig = portaAssinatura(semDadosMsg, bloq, semLogin, infantil);
  unsigned tick = (unsigned)(agora >> 8);
  if (portaC.valido && portaC.sig == sig && portaC.tick == tick) return;
  portaRecalcular(semDadosMsg, bloq, semLogin, infantil);
  portaC.valido = 1;
  portaC.sig = sig;
  portaC.tick = tick;
}

static void desenharCartazesDiario(GfxRect dr, int semDadosMsg, float a) {
  // Top-right: ate 3 mini cartazes (Item 65)
  if (!semDadosMsg && nPreviasPosters > 0) {
    int np = nPreviasPosters < 3 ? nPreviasPosters : 3;
    float pw = 44.f, ph = 64.f, pgap = NV_R_BADGE;
    float sx = dr.x + dr.w - 28.0f - ((float)np * pw + (float)(np - 1) * pgap);
    float sy = dr.y + PF_DOOR_R;
    for (int k = 0; k < np; k++) {
      GfxRect pr = { sx + (float)k * (pw + pgap), sy, pw, ph };
      GLuint tex = tex_obter_larg(previasPosters[k], pw);
      float aArte = arte_chega(previasPosters[k], tex != 0, SDL_GetTicks());
      if (aArte < 1.0f) corTok(pr, 8.0f / ph, NV_C_GLASS_INFO, a);
      if (tex) {
        gfx_tex_aspect_atual = tex_aspecto(previasPosters[k]);
        gfx_rect(pr, tex, GFX_VITRINE, 0.0f, 0.5f, 0.0f, 8.0f / ph, 0.0f, 0.0f, 0.0f, a * aArte);
        gfx_tex_aspect_atual = 0;
      }
    }
  }
}

// O símbolo de Jornadas no Hub é a montanha, traçada no quadro de 32 px.
static void desenharMontanha(GfxRect icone, float a) {
  static const float vertices[][2] = {{ 3, 28 }, { 11, 4 }, { 16, 15 }, { 22, 8 }, { 29, 28 }, { 3, 28 }};
  const float margem = 2.f;
  for (int i = 1; i < 6; i++) {
    const float *de = vertices[i - 1], *para = vertices[i];
    GfxRect r = { icone.x + fminf(de[0], para[0]) - margem,
                  icone.y + fminf(de[1], para[1]) - margem,
                  fabsf(de[0] - para[0]) + 2 * margem, fabsf(de[1] - para[1]) + 2 * margem };
    gfx_rect(r, 0, GFX_LINHA, 1.25f / r.h, de[1] > para[1], 0, margem / r.h,
             GFX_TOK_RGB(dkPapel > 0.5f ? DP_TINTA(255) : NV_C_GLASS_FG_88), a);
  }
}

static const char *tituloPorta(int idx) {
  if (idx == 0) return i18n("Diário");
  if (idx == 1) return i18n("Jornadas & Conquistas");
  if (idx == 2) return i18n("Travas");
  return i18n("Celulares");
}

// A legenda do Diário e os cabeçalhos sociais abrem espaço para
// o conteúdo até o início da janela de entrada da página.
// A curva parte depressa: medido por `p`, na volta o conteudo da pagina sumia num
// quadro e o hub so comecava abaixo de p = 0,6 — a cena ficava vazia no meio. O
// conteudo apaga em 110 ms de relogio e o hub ja aparece por tras do cartao.
static float t01ConteudoA(void) {
  // Reduzido: as duas paginas ocupam o mesmo lugar, entao uma sai e a outra entra.
  if (t01.red) return f07_c01((t01.p - 0.35f) / 0.65f);
  if (t01.dir >= 0) return f07_morph_conteudo(&t01);
  F07Morph antes = t01;
  antes.p = t01.p0;
  return f07_morph_conteudo(&antes) * (1.0f - f07_c01(t01.s / 110.0f));
}
static float t01HubA(void) {
  return 1.0f - (t01.red ? f07_c01(t01.p / 0.65f) : f07_c01((t01.p - 0.25f) / 0.65f));
}
static float t01ProgressoPorta(void) {
  float t = f07_c01(t01.p / .75f);
  return t * t * (3.f - 2.f * t);
}

// Com retângulo, pinta apenas a porta em trânsito. Sem ele, essa porta
// fica fora do retrato congelado para o seu conteúdo nunca sair em dobro.
static void portaFoco(GfxRect r, float f, float a) {
  float v = anim_clamp(f, 0, 1);
  if (!layout_tv_ativo()) { f07_hd_foco(r, PF_DOOR_R, a * f); return; }
  if (v <= 0.004f) return;
  gfx_sombra_caixa(r, PF_DOOR_R, 0.0f, 14.0f, 30.0f, (unsigned)(90.0f * v * a + 0.5f));
  foco_papel(r, PF_DOOR_R, v * a);
  if (pfBranco()) dkPapel = v;
}
static void desenharPortas(Uint32 agora, float pai, const GfxRect *viajando) {
  int falha = t9Origem(T9_FALHA);
  // Celulares nao depende do resumo do mes: fica mesmo com o Perfil indisponivel.
  int soCelulares = estado == PERFIL_ESTADO_INDISPONIVEL;
  int semDadosMsg = loadingMenos200ms(agora) || skeletonAtivo(agora) || t9Origem(T9_DADOS) || falha;
  float detalhe = t9Origem(T9_DADOS) ? f07_dip_alfa_sai(&t9.dip) : (semDadosMsg ? 1.f : t9AlfaDados());
  int bloq = errosBloqueantesEstado(estado);
  int semLogin = !sessao_logada();
  int infantil = perfil_infantil_ativo();
  int emMorph = t01Porta >= 0;
  float fgR, fgG, fgB, fgA;
  tokRgba(NV_C_GLASS_FG_88, &fgR, &fgG, &fgB, &fgA);

  assegurarPreviasDiary();
  portasAtualizarCache(agora, semDadosMsg, bloq, semLogin, infantil);

  for (int idx = 0; idx < 4; idx++) {
    if (soCelulares && !falha && idx != 3) continue;
    float x = PF_PAGE_X + (float)idx * (PF_DOOR_W + PF_DOOR_GAP);
    GfxRect dr = { x, PF_DOOR_Y, PF_DOOR_W, PF_DOOR_H };
    int em = hubComFoco() && focoZ1 == (FocoZ1)(Z1_PORTA_DIARIO + idx);
    float fm = doorFocoMola[idx];
    if (viajando) {
      if (idx != t01Porta) continue;
      dr = *viajando;
    } else if (idx == t01Porta && !t01.red) continue;
    float base = falha && !em && !(soCelulares && idx == 3) ? pai * f07_dip_alfa_sai(&t9.dip) : pai;
    float detalheA = base * detalhe;
    const char *ico = "aj_book-open";
    const char *sub = portaC.sub[idx];

    // S-21: porta bloqueada treme 400 ms (sin(50 t) * 12 * (1 - t/0,4)); gfx_transformar nao aninha.
    int treme = idx == bloqIdx && !gfx_transformado();
    if (treme) gfx_transformar(0.0f, 0.0f, 1.0f, f07_shake_x(bloqMs / 1000.0f) * (NV_MOTION_SHAKE_PX / 18.0f), 0.0f);

    // T-01: a porta de origem e substituida pela superficie que cresce.
    GfxTransforma trP = gfx_transforma_ler();
    if (layout_tv_ativo() && hubComFoco() && !emMorph && !viajando && !treme && !ajustes_animacoes_reduzidas() && fm > 0.001f)
      gfx_transformar_sobre(dr.x + dr.w * 0.5f, dr.y + dr.h * 0.5f, 1.0f + 0.03f * fm, 0.0f, -3.0f * fm);
    if (hubComFoco() && !(emMorph && idx == t01Porta))
      portaFoco(dr, fm, base);
    float a = detalheA;

    if (idx == 0) {
      ico = "aj_book-open";
      desenharCartazesDiario(dr, semDadosMsg, a);
    } else if (idx == 1) {
      ico = NULL;
      // Top-right: trilho 1/3 quando ha jornada ativa (Item 65)
      if (!semDadosMsg && portaC.th > 0) {
        char fracTxt[24];
        float fw = PF_DOOR_TRILHO, rx = dr.x + dr.w - fw - 57.f, ry = dr.y + PF_DOOR_ICO;
        float fr = (float)portaC.vh / (float)portaC.th;
        if (fr > 1.0f) fr = 1.0f;
        corTok((GfxRect){ rx, ry, fw, NV_R_BADGE }, 0.5f, NV_C_GLASS_SEG, a);
        corTok((GfxRect){ rx, ry, fw * fr, NV_R_BADGE }, 0.5f, NV_C_GLASS_FG, a);
        snprintf(fracTxt, sizeof fracTxt, "%d/%d", portaC.vh, portaC.th);
        escreverTokBruta(papelMin(), fracTxt, NV_C_GLASS_FG_66, rx + fw + NV_R_BADGE, ry - 4.f, 48.f, a);
      }
    } else if (idx == 2) {
      ico = "aj_lock";
      // Top-right: ate 2 pares de selos sobrepostos (Item 65)
      if (!infantil && !semDadosMsg && portaC.nt > 0) {
        int i, desenhados = 0, nTr = trava_n(), ativo = trava_perfil_ativo();
        for (i = 0; i < nTr && desenhados < 2; i++) {
          const Trava *tv = trava_i(i);
          int eu = tv ? trava_membro_do_perfil(tv, ativo) : -1;
          if (!tv || eu < 0 || tv->m[eu].estado != TRAVA_DENTRO) continue;
          char c0, c1;
          char s0[2], s1[2];
          iniciaisTrava(tv, &c0, &c1);
          s0[0] = c0; s0[1] = 0; s1[0] = c1; s1[1] = 0;
          float px = dr.x + dr.w - NV_R_TILE - ((portaC.nt > 1 ? 2 : 1) - desenhados) * PF_DOOR_PAR;
          float py = dr.y + PF_DOOR_R;
          uint32_t colA = corDoPerfil(1), colB = corDoPerfil(desenhados + 2);
          float r0, g0, b0, a0, r1, g1, b1, a1;
          tokRgba(colA, &r0, &g0, &b0, &a0);
          tokRgba(colB, &r1, &g1, &b1, &a1);
          gfx_rect((GfxRect){ px, py, PF_DOOR_SELO, PF_DOOR_SELO }, 0, GFX_DISCO, 0, 0, 0, 0, r0, g0, b0, a);
          gfx_rect((GfxRect){ px + 26.f, py, PF_DOOR_SELO, PF_DOOR_SELO }, 0, GFX_DISCO, 0, 0, 0, 0, r1, g1, b1, a);
          float papel = dkPapel; dkPapel = 0.0f;   // sobre o disco colorido a letra segue clara
          escreverTokBruta(papelMin(), s0, NV_C_GLASS_FG, px + 13.f, py + 9.f, 20.0f, a);
          escreverTokBruta(papelMin(), s1, NV_C_GLASS_FG, px + 39.f, py + 9.f, 20.0f, a);
          dkPapel = papel;
          desenhados++;
        }
      }
    } else {
      ico = "aj_smartphone";
      // Top-right: badge "Entrar" bloqueado (H-02) ou mini celulares (Item 65)
      if (!infantil && !semDadosMsg && semLogin && estado != PERFIL_ESTADO_DESCONECTADO) {
        const char *bRot = i18n("Entrar");
        float bw = pillBotaoLargura(bRot, NULL);
        GfxRect br = { dr.x + dr.w - PF_DOOR_R - bw, dr.y + PF_DOOR_R, bw, PF_MES_BTN };
        pillBotao(br, bRot, NULL, 0, a);
      } else if (!infantil && !semDadosMsg && !bloq && !semLogin && portaC.nPar > 0) {
        float passo = PF_DOOR_TEL_W + 6.f;
        int n = portaC.nPar > 1 ? 2 : 1;
        float px = dr.x + dr.w - PF_DOOR_R - PF_DOOR_TEL_W - (n - 1) * passo;
        for (int i = 0; i < n; i++) {
          int ligado = i < portaC.nOn;
          GfxRect telefone = { px + i * passo, dr.y + PF_DOOR_R, PF_DOOR_TEL_W, PF_DOOR_TEL_H };
          gfx_anel(telefone, .25f, 2.f, GFX_TOK_RGB(dkPapel > 0.5f ? DP_TINTA(255) : NV_C_GLASS_FG), (ligado ? .88f : .45f) * a);
          if (ligado) corTok((GfxRect){ telefone.x + 8.f, telefone.y + PF_DOOR_ICO, 8.f, 4.f },
                             .5f, NV_C_GREEN, a);
        }
      }
    }

    a = base;
    GfxRect simbolo = { dr.x + PF_DOOR_R, dr.y + PF_DOOR_R, PF_DOOR_ICO, PF_DOOR_ICO };
    if (viajando && idx >= 2) simbolo.x -= (PF_DOOR_R - NV_R_COMPACT) * t01ProgressoPorta();
    // H-02: sem conta nao ha o que parear; o celular fica apagado.
    if (ico && dkPapel > 0.5f) gfx_icone(simbolo, ico, GFX_TOK_RGB(DP_TINTA(255)), (idx == 3 && semLogin && !infantil ? 0.45f : 1.0f) * a);
    else if (ico) gfx_icone(simbolo, ico, fgR, fgG, fgB,
                       (idx == 3 && semLogin && !infantil ? GFX_TOK_A(NV_C_GLASS_FG_45) : fgA) * a);
    else desenharMontanha(simbolo, fgA * a);
    if (!viajando)
      escreverTokBruta(papelTitle(), tituloPorta(idx), NV_C_GLASS_FG,
                       dr.x + PF_DOOR_R, dr.y + PF_DOOR_TIT_Y, dr.w - 2 * PF_DOOR_R, a);
    a = detalheA;
    {
      float sx = dr.x + PF_DOOR_R;
      float sy = dr.y + dr.h - PF_DOOR_CAP_BASE;
      if (viajando && idx == 0) {
        // A pose B reservou o canto inferior esquerdo para Nota. Antes
        // de u > 0 (p ≈ .75), a legenda alcança o rodapé do mural.
        // O mesmo percurso contínuo vale na volta e nas reversões.
        sx += (F07_HD_MURAL_X - T01_PAG_X - PF_DOOR_R) * t01ProgressoPorta();
      }
      if (idx == 3 && !infantil && !semDadosMsg && !semLogin && !bloq && portaC.nOn > 0) {
        corTok((GfxRect){ sx, sy + 5.0f, 8.0f, 8.0f }, 0.5f, NV_C_GREEN, a);
        sx += 16.0f;
      } else if (idx == 3 && !infantil && semDadosMsg) {
        corTok((GfxRect){ sx, sy + 5.0f, 8.0f, 8.0f }, 0.5f, NV_C_GREEN, a * 0.8f);
        sx += 16.0f;
      }
      escreverTokBruta(papelCap(), sub, NV_C_GLASS_FG_66, sx, sy, dr.x + dr.w - PF_DOOR_R - sx, a);
    }
    pfSolta();
    gfx_transforma_por(trP);
    if (treme) gfx_sem_transformar();
    if (!emMorph && !falha) alvoHub(dr.x, dr.y, dr.w, dr.h, NULL, clickPorta, idx, 0);
  }
}

// --- Sobre voce (H-07) e Mapa de Descobertas (H-08) ------------------------
static void clickMapaAbrir(int a, int b) {
  (void)a; (void)b;
  mapaAberto = 1;
  emMapaSeg = 0;
  ponteiro_ocultar();
}

static void clickDecada(int k, int b) {
  (void)b;
  if (k >= 0 && k < CQD_DECADAS) { mapaDecIdx = k; mapaDecEscolhido = 1; }
}

static void desenharSobreHorarios(float a) {
  static const char *DIAS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
  static const char *DIAS_C[7] = {
    "domingo", "segunda", "terça", "quarta", "quinta", "sexta", "sábado"
  };
  const char *modos[3] = { "Tudo", "Filmes", "Séries" };
  const int (*mat)[24] = horaModo == 1 ? sobreDados.relogioFilmes
                       : horaModo == 2 ? sobreDados.relogioSeries
                                       : sobreDados.relogio;
  GfxRect r = { SB_HORA_X, SB_HORA_Y, SB_HORA_W, SB_HORA_H };
  float x = r.x + 28.0f, w = r.w - 56.0f;
  float gridX = x + 46.0f, gridW = w - 46.0f;
  float gridY = r.y + 84.0f, gridH = r.h - 144.0f;
  float gapX = 4.0f, gapY = 4.0f;
  float cw = (gridW - gapX * 23.0f) / 24.0f;
  float ch = (gridH - gapY * 6.0f) / 7.0f;
  int mIdx = (horaModo >= 0 && horaModo < 3) ? horaModo : 0;
  int maxV = horaMaxV[mIdx], pDia = horaPicoDia[mIdx], pHora = horaPicoHora[mIdx];
  int d, h;
  float ar, ag, ab;
  acento(&ar, &ag, &ab);

  painelSuperficie(r, 28.0f, a);
  float fHora = foco_vivo(&segIdx, 4, focoZ2 == Z2_HORA && hubComFoco());
  if (fHora > 0.005f) {
    plrui_linha_foco(r, 28.0f, a * fHora);
    if (ajustes_vidro()) gfx_anel(r, 28.0f / r.h, 1.0f, 1, 1, 1, 0.12f * a * fHora);
  }
  escreverTok(papelTitle(), i18n("Horários das sessões"), NV_C_GLASS_FG, x, r.y + 24.0f, w * 0.55f, a);

  {
    float padX = 16.0f, gapF = 6.0f, fh = 38.0f, fy = r.y + 20.0f;
    float ws[3], totalW = 0.0f;
    for (int m = 0; m < 3; m++) {
      const char *rot = i18n(modos[m]);
      ws[m] = (float)txt_largura_familia(papelCap(), rot, txt_fonte_interface()) + padX * 2.0f;
      totalW += ws[m] + (m > 0 ? gapF : 0.0f);
    }
    float fx = r.x + r.w - 28.0f - totalW;
    for (int m = 0; m < 3; m++) {
      const char *rot = i18n(modos[m]);
      GfxRect fr = { fx, fy, ws[m], fh };
      int ativo = (m == horaModo);
      if (ativo) {
        corTok(fr, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
      }
      escreverTokBruta(papelCap(), rot, ativo ? NV_C_GLASS_FG : NV_C_GLASS_FG_66,
                       fr.x + padX, fr.y + 9.0f, fr.w - padX, a);
      fx += ws[m] + gapF;
    }
  }

  for (d = 0; d < 7; d++) {
    float ry = gridY + (float)d * (ch + gapY);
    escreverTok(papelCap(), i18n(DIAS[d]), NV_C_GLASS_FG_45, x, ry + (ch - 18.0f) * 0.5f, 40.0f, a);
    for (h = 0; h < 24; h++) {
      GfxRect cell = { gridX + (float)h * (cw + gapX), ry, cw, ch };
      int v = maxV > 0 ? mat[d][h] : 0;
      if (v > 0) {
        gfx_cor(cell, 0.22f, ar, ag, ab, (0.28f + 0.70f * ((float)v / (float)maxV)) * a);
      } else {
        corTok(cell, 0.22f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * 0.65f);
      }
    }
  }

  if (pDia >= 0 && pHora >= 0 && maxV > 0) {
    struct tm tmPico;
    char hStr[32], msg[160];
    memset(&tmPico, 0, sizeof tmPico);
    tmPico.tm_wday = pDia;
    tmPico.tm_hour = pHora;
    hora_tela(hStr, sizeof hStr, &tmPico);
    if (maxV == 1) snprintf(msg, sizeof msg, i18n("Seu pico é %s por volta de %s (1 sessão)"),
                            i18n(DIAS_C[pDia]), hStr);
    else snprintf(msg, sizeof msg, i18n("Seu pico é %s por volta de %s (%d sessões)"),
                  i18n(DIAS_C[pDia]), hStr, maxV);
    escreverTokBruta(papelCap(), msg, NV_C_GLASS_FG_66, x, r.y + r.h - 38.0f, w, a);
  } else {
    escreverTok(papelCap(), i18n("Sem horários confirmados neste recorte ainda."),
                NV_C_GLASS_FG_45, x, r.y + r.h - 38.0f, w, a);
  }
}

static void inicialMesIdioma(int m0, char *dst, size_t cap) {
  int idi = ajustes_idioma();
  const char *mc = idioma_mes_curto(idi, m0);
  if (!mc || !mc[0]) { snprintf(dst, cap, "?"); return; }
  if (idi == IDIOMA_JA || idi == IDIOMA_ZHCN || idi == IDIOMA_ZHTW || idi == IDIOMA_VI) {
    snprintf(dst, cap, "%d", m0 + 1);
    return;
  }
  char um[8] = "";
  size_t nB = 1;
  while (mc[nB] && ((unsigned char)mc[nB] & 0xC0u) == 0x80u && nB < 4) nB++;
  snprintf(um, sizeof um, "%.*s", (int)nB, mc);
  idioma_maiusc_em(idi, dst, cap, um);
}

static void desenharSobreDireita(float a) {
  float x = SB_DIR_X, w = SB_DIR_W;
  int i, n = sobreDados.nCores;
  float ar, ag, ab;
  acento(&ar, &ag, &ab);

  // Ano em cores (H-07 topo-direita)
  escreverTok(papelTitle(), i18n("Ano em cores"), NV_C_GLASS_FG, x, SB_HORA_Y, w, a);
  {
    float sw = 44.0f, sh = 54.0f, gap = 8.0f;
    float sy = SB_HORA_Y + 48.0f;
    for (i = 0; i < 12; i++) {
      GfxRect sq = { x + (float)i * (sw + gap), sy, sw, sh };
      if (i < n) {
        uint32_t c = sobreDados.cores[i].cor;
        float rr = (float)((c >> 16) & 255u) / 255.0f;
        float gg = (float)((c >> 8) & 255u) / 255.0f;
        float bb = (float)(c & 255u) / 255.0f;
        gfx_cor(sq, 8.0f / sh, rr, gg, bb, a);
      } else {
        corTok(sq, 8.0f / sh, NV_C_GLASS_CHIP, a);
      }
      char iniM[16];
      inicialMesIdioma(i, iniM, sizeof iniM);
      int iwM = txt_largura_familia(papelMin(), iniM, txt_fonte_interface());
      escreverTokBruta(papelMin(), iniM, NV_C_GLASS_FG_45,
                       sq.x + (sw - (float)iwM) * 0.5f, sy + sh + 8.0f, sw, a);
    }
  }

  // Parceiros de sofa
  {
    float py = SB_HORA_Y + 188.0f;
    int np = sobreDados.nParceiros < 3 ? sobreDados.nParceiros : 3;
    escreverTok(papelTitle(), i18n("Parceiros de sofá"), NV_C_GLASS_FG, x, py, w, a);
    if (np <= 0) {
      escreverTok(papelCap(), i18n("Sessões confirmadas com outros perfis da casa aparecem aqui."),
                  NV_C_GLASS_FG_45, x, py + 48.0f, w, a);
    } else {
      float cx = x;
      for (i = 0; i < np; i++) {
        const PerfilParceiro *pp = &sobreDados.parceiros[i];
        GfxRect av = { cx, py + 48.0f, 52.0f, 52.0f };
        char ses[48];
        desenharAvatarDisco(av, pp->perfil + 1, "", pp->nome, 0, a);
        escreverTokBruta(papelBodyL(), pp->nome, NV_C_GLASS_FG, cx + 64.0f, py + 48.0f, 130.0f, a);
        if (pp->sessoes == 1) snprintf(ses, sizeof ses, "%s", i18n("1 sessão"));
        else snprintf(ses, sizeof ses, i18n("%d sessões"), pp->sessoes);
        escreverTokBruta(papelCap(), ses, NV_C_GLASS_FG_45, cx + 64.0f, py + 76.0f, 130.0f, a);
        cx += 210.0f;
      }
    }
  }

  // Pegou no sono (bottom-left)
  {
    GfxRect sr = { SB_SONO_X, SB_SONO_Y, SB_SONO_W, SB_SONO_H };
    int ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
    char mesCnt[48];
    escreverTok(papelTitle(), i18n("Pegou no sono"), NV_C_GLASS_FG, sr.x, sr.y, 440.0f, a);
    if (sobreDados.sonosMes == 1) snprintf(mesCnt, sizeof mesCnt, "%s", i18n("1 neste mês"));
    else snprintf(mesCnt, sizeof mesCnt, i18n("%d neste mês"), sobreDados.sonosMes);
    escreverTokBruta(papelCap(), mesCnt, NV_C_GLASS_FG_45, sr.x + sr.w - 130.0f, sr.y + 8.0f, 130.0f, a);
    if (ns <= 0) {
      escreverTok(papelCap(), i18n("Quando confirmar que dormiu, a retomada aparece aqui."),
                  NV_C_GLASS_FG_45, sr.x, sr.y + 56.0f, sr.w, a);
    } else {
      for (i = 0; i < ns; i++) {
        const PerfilSono *sn = &sobreDados.sonos[i];
        float ry = sr.y + 52.0f + (float)i * 94.0f;
        GfxRect lr = { sr.x, ry, sr.w, 82.0f };
        int em = (focoZ2 == Z2_SONO && sonoIdx == i);
        char titEp[192], sub[160], rot[24] = "", dat[40] = "";
        time_t tx = (time_t)sn->quando;
        struct tm tmS;
        float fs = foco_vivo(&sonoIdx, i, em);
        if (fs > 0.0f) doorSuperficieFoco((GfxRect){ lr.x - 10.0f, lr.y, lr.w + 20.0f, lr.h }, fs, a, 1);
        {
          CatItem ci;
          const char *art = "";
          char tb[128], pb[512] = "";
          if (cat_copiar_por_id(sn->id, NULL, &ci) && ci.backdrop[0]) art = ci.backdrop;
          else if (diario_nome(sn->id, tb, sizeof tb, NULL, pb, sizeof pb)) art = pb;
          GfxRect th = { lr.x, lr.y + 7.0f, 120.0f, 68.0f };
          GLuint tex = art[0] ? tex_obter_larg(art, 120.0f) : 0;
          float k = arte_chega(art, tex != 0, SDL_GetTicks());
          if (k < 1.0f) painelSuperficie(th, 10.0f, a);
          if (tex) {
            gfx_tex_aspect_atual = tex_aspecto(art);
            gfx_rect(th, tex, GFX_VITRINE, 0.0f, 0.5f, 0.0f, 10.0f / th.h, 0.0f, 0.0f, 0.0f, a * k);
            gfx_tex_aspect_atual = 0;
          }
        }
        if (sn->t || sn->e) snprintf(titEp, sizeof titEp, "%s · S%d · E%d", sn->titulo, sn->t, sn->e);
        else snprintf(titEp, sizeof titEp, "%s", sn->titulo);
        if (sn->dormiuSeg > 0) dormiu_rotulo(sn->dormiuSeg, rot, sizeof rot);
        if (sn->quando > 0 && localtime_r(&tx, &tmS)) {
          idioma_data_curta(ajustes_idioma(), tmS.tm_mday,
                            idioma_mes_curto(ajustes_idioma(), tmS.tm_mon), 0, dat, sizeof dat);
        }
        snprintf(sub, sizeof sub, i18n("dormiu em %s · %s"), rot[0] ? rot : "?", dat);
        plrui_limpar_sep(sub);
        escreverTokBruta(papelBodyL(), titEp, NV_C_GLASS_FG, lr.x + 140.0f, lr.y + 12.0f, 620.0f, a);
        escreverTokBruta(papelCap(), sub, NV_C_GLASS_FG_45, lr.x + 140.0f, lr.y + 44.0f, 620.0f, a);
        escreverTok(papelCap(), i18n("Retomar"), NV_C_GLASS_FG, lr.x + lr.w - 90.0f, lr.y + 28.0f, 90.0f,
                    a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), 1.0f, fs));
        pfSolta();
      }
    }
  }

  // Mapa de Descobertas (miniatura bottom-right, H-07)
  {
    GfxRect mr = { SB_MAPA_X, SB_MAPA_Y, SB_MAPA_W, SB_MAPA_H };
    int k, maxQ = 1;
    char leg[128];
    float fm = foco_vivo(&mapaDados, 0, focoZ2 == Z2_MAPA);
    if (fm > 0.0f) doorSuperficieFoco((GfxRect){ mr.x - 16.0f, mr.y - 12.0f, mr.w + 32.0f, mr.h + 24.0f }, fm, a, 0);
    escreverTok(papelTitle(), i18n("Mapa de Descobertas"), NV_C_GLASS_FG, mr.x, mr.y, mr.w, a);
    for (k = 0; k < CQD_DECADAS; k++) if (mapaDados.decadaQtd[k] > maxQ) maxQ = mapaDados.decadaQtd[k];
    for (k = 0; k < CQD_DECADAS; k++) {
      float bw = 42.0f, gap = 12.0f;
      float bx = mr.x + (float)k * (bw + gap);
      float maxH = 124.0f;
      float bh = mapaDados.decadaQtd[k] > 0
                 ? (8.0f + maxH * ((float)mapaDados.decadaQtd[k] / (float)maxQ))
                 : 6.0f;
      GfxRect bar = { bx, mr.y + 186.0f - bh, bw, bh };
      char dlbl[8];
      corTok(bar, 6.0f / bh, (mapaDados.decadaQtd[k] == maxQ && maxQ > 1)
                              ? NV_C_GLASS_FG : NV_C_GLASS_FG_38, a);
      snprintf(dlbl, sizeof dlbl, "%02d", (CQD_DECADA_INI + k * 10) % 100);
      escreverTokBruta(papelMin(), dlbl, NV_C_GLASS_FG_45, bx + 11.0f, mr.y + 196.0f, 36.0f, a);
    }
    snprintf(leg, sizeof leg, i18n("%d décadas · %d países · %d idiomas"),
             mapaDados.decadas, mapaDados.paises, mapaDados.idiomas);
    escreverTokBruta(papelCap(), leg, NV_C_GLASS_FG_45, mr.x, mr.y + 236.0f, mr.w, a);
    alvoHub(mr.x, mr.y, mr.w, mr.h, NULL, clickMapaAbrir, 0, 0);
  }
}

static void desenharMapaTelaCheia(float a) {
  int k;
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  assegurarSobre();

  escreverTok(papelDisplay(), i18n("Mapa de Descobertas"), NV_C_GLASS_FG, PF_PAGE_X, MP_TIT_Y, 900.0f, a);
  desenharLinhaControles(a, MP_SEG_Y);

  int tot = mapaTot, picoK = mapaPicoK, picoQ = mapaPicoQ;
  int maxQ = picoQ > 0 ? picoQ : 1;

  // 11 cards de decada (xy=96,184, wh=142x142, r=20)
  for (k = 0; k < CQD_DECADAS; k++) {
    float cx = PF_PAGE_X + (float)k * (MP_DEC_SZ + 16.6f);
    GfxRect cr = { cx, MP_DEC_Y, MP_DEC_SZ, MP_DEC_SZ };
    int em = !emMapaSeg && mapaDecIdx == k && !ilha_modal_visivel();
    char anoS[16], qtdS[32];
    int q = mapaDados.decadaQtd[k];
    float f = foco_vivo(mapaDados.decadaQtd, k, em);
    if (q > 0) corTok(cr, 20.0f / cr.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_INFO, a * 0.45f * (1.0f - f));
    if (f > 0.0f) doorSuperficieFoco(cr, f, a, 1);

    snprintf(anoS, sizeof anoS, "%d", CQD_DECADA_INI + k * 10);
    if (q == 1) snprintf(qtdS, sizeof qtdS, "%s", i18n("1 título"));
    else snprintf(qtdS, sizeof qtdS, i18n("%d títulos"), q);
    escreverTokBruta(papelBodyL(), anoS, NV_C_GLASS_FG, cr.x + 18.0f, cr.y + 20.0f, 100.0f,
                     a * (q > 0 ? 1.0f : anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_45), 1.0f, f)));
    escreverTokBruta(papelCap(), qtdS, NV_C_GLASS_FG_66, cr.x + 18.0f, cr.y + 68.0f, 110.0f, a);

    // Barra na base do card
    corTok((GfxRect){ cr.x + 18.0f, cr.y + 114.0f, cr.w - 36.0f, 4.0f }, 0.5f, NV_C_GLASS_SEG_ON, a);
    if (q > 0) {
      float fw = (cr.w - 36.0f) * ((float)q / (float)maxQ);
      if (fw < 8.0f) fw = 8.0f;
      corTok((GfxRect){ cr.x + 18.0f, cr.y + 114.0f, fw, 4.0f }, 0.5f, NV_C_GLASS_FG, a);
    }
    pfSolta();
    alvoHub(cr.x, cr.y, cr.w, cr.h, NULL, clickDecada, k, 0);
  }

  // Exemplos da decada em foco
  {
    char exTit[64];
    int dec = CQD_DECADA_INI + mapaDecIdx * 10;
    snprintf(exTit, sizeof exTit, i18n("Seus anos %d"), dec);
    escreverTokBruta(papelTitle(), exTit, NV_C_GLASS_FG, PF_PAGE_X, MP_EX_Y, 600.0f, a);

    for (int e = 0; e < 6; e++) {
      GfxRect pr = { PF_PAGE_X + (float)e * (168.0f + 18.0f), MP_EX_Y + 54.0f, 168.0f, 252.0f };
      if (e < 2 && mapaDados.decadaEx[mapaDecIdx][e][0]) {
        const char *pb = mapaPosters[mapaDecIdx][e];
        GLuint tex = pb[0] ? tex_obter_larg(pb, pr.w) : 0;
        float k = arte_chega(pb, tex != 0, SDL_GetTicks());
        if (tex) {
          gfx_tex_aspect_atual = tex_aspecto(pb);
          gfx_rect(pr, tex, GFX_VITRINE, 0.0f, 0.5f, 0.0f, 14.0f / pr.h, 0.0f, 0.0f, 0.0f, a * k);
          gfx_tex_aspect_atual = 0;
        } else {
          corTok(pr, 14.0f / pr.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_INFO, a);
          escreverTokBruta(papelCap(), mapaDados.decadaEx[mapaDecIdx][e], NV_C_GLASS_FG_66,
                           pr.x + 12.0f, pr.y + 108.0f, pr.w - 24.0f, a);
        }
      } else {
        corTok(pr, 14.0f / pr.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_INFO, a * 0.45f);
      }
    }
  }

  // Divisor vertical + Contadores
  corTok((GfxRect){ MP_DIV1_X, MP_DIV1_Y, 1.0f, MP_DIV1_H }, 0.0f, NV_C_GLASS_DIVIDER, a);
  {
    const int vals[3] = { mapaDados.decadas, mapaDados.paises, mapaDados.idiomas };
    const char *lbls[3] = { i18n("décadas"), i18n("países"), i18n("idiomas") };
    for (int c = 0; c < 3; c++) {
      char numS[16];
      float cy = MP_CNT_Y + (float)c * 72.0f;
      snprintf(numS, sizeof numS, "%d", vals[c]);
      escreverTokBruta(papelTitle(), numS, NV_C_GLASS_FG, MP_CNT_X, cy, 80.0f, a);
      escreverTokBruta(papelBodyL(), lbls[c], NV_C_GLASS_FG_66, MP_CNT_X + 64.0f, cy + 5.0f, 300.0f, a);
    }
  }

  // Divisor rodape + resumo de pico
  corTok((GfxRect){ PF_PAGE_X, MP_DIV2_Y, 1728.0f, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, a);
  {
    char resS[160];
    int pDec = CQD_DECADA_INI + picoK * 10;
    snprintf(resS, sizeof resS, i18n("Década mais vista: %ds (%d títulos) · %d títulos no total"),
             pDec, picoQ > 0 ? picoQ : 0, tot);
    escreverTokBruta(papelBody(), resS, NV_C_GLASS_FG_45, PF_PAGE_X, MP_RESUMO_Y, 1728.0f, a);
  }
}

// --- Eventos e navegacao ----------------------------------------------------
static FocoZ1 primeiraPortaOuTentar(void) {
  return errosBloqueantesEstado(estado) ? Z1_TENTAR : Z1_PORTA_DIARIO;
}

static void eventoVisaoGeral(SDL_Keycode k, int ok, int voltar) {
  int nD = nCards();
  int temComp = (!mesInfantilVazio() && !errosBloqueantesEstado(estado) &&
                 estado != PERFIL_ESTADO_SEM_ATIVIDADE &&
                 estado != PERFIL_ESTADO_DESCONECTADO &&
                 estado != PERFIL_ESTADO_CARREGANDO);

  if (voltar) {
    perfil_fechar();
    return;
  }

  if (focoZ1 == Z1_MES) {
    if (k == SDLK_LEFT) {
      int na = mesSelAno, nm = mesSelMes - 1;
      if (nm < 1) { nm = 12; na--; }
      if (na >= 1970) carregarMesSelecionado(na, nm, 1);
    } else if (k == SDLK_RIGHT) {
      if (!mesNoLimite(mesSelAno, mesSelMes)) {
        int na = mesSelAno, nm = mesSelMes + 1;
        if (nm > 12) { nm = 1; na++; }
        carregarMesSelecionado(na, nm, 1);
      } else {
        focoZ1 = Z1_SEG;
        segIdx = 0;
      }
    } else if (k == SDLK_DOWN) {
      if (errosBloqueantesEstado(estado)) focoZ1 = Z1_TENTAR;
      else if (nD > 0) { focoZ1 = Z1_DEST; if (item >= nD) item = 0; }
      else if (temComp) focoZ1 = Z1_COMP;
      else focoZ1 = Z1_PORTA_DIARIO;
    } else if (ok) {
      // Contrato Ss2Zr: OK em perfil:mes é NO-OP
    }
    return;
  }

  if (focoZ1 == Z1_SEG) {
    if (k == SDLK_LEFT) {
      if (segIdx == 1) segIdx = 0;
      else focoZ1 = Z1_MES;
    } else if (k == SDLK_RIGHT) {
      if (segIdx == 0) segIdx = 1;
    } else if (k == SDLK_DOWN) {
      if (temComp) focoZ1 = Z1_COMP;
      else if (errosBloqueantesEstado(estado)) focoZ1 = Z1_TENTAR;
      else if (nD > 0) { focoZ1 = Z1_DEST; item = nD - 1; }
      else focoZ1 = Z1_PORTA_CELULARES;
    } else if (ok) {
      pagAtual = segIdx;
      if (pagAtual == 1) {
        assegurarSobre();
        focoZ2 = Z2_HORA;
      } else {
        focoZ1 = primeiraPortaOuTentar();
      }
    }
    return;
  }

  if (focoZ1 == Z1_COMP) {
    if (k == SDLK_LEFT) focoZ1 = Z1_MES;
    else if (k == SDLK_UP) focoZ1 = Z1_SEG;
    else if (k == SDLK_DOWN) {
      if (nD > 0) { focoZ1 = Z1_DEST; item = nD - 1; }
      else focoZ1 = Z1_PORTA_CELULARES;
    } else if (ok) {
      clickAmigoBotao(socialvis_n_amigos() <= 0, 0);
    }
    return;
  }

  if (focoZ1 == Z1_TENTAR) {
    if (k == SDLK_LEFT) sair = 1;
    else if (k == SDLK_UP) focoZ1 = Z1_MES;
    else if (k == SDLK_DOWN) focoZ1 = estado == PERFIL_ESTADO_INDISPONIVEL ? Z1_PORTA_CELULARES : Z1_PORTA_DIARIO;
    else if (ok) clickTentar(0, 0);
    return;
  }

  if (focoZ1 == Z1_DEST) {
    if (k == SDLK_LEFT) {
      if (item > 0) item--;
      else sair = 1;
    } else if (k == SDLK_RIGHT) {
      if (item + 1 < nD) item++;
    } else if (k == SDLK_UP) {
      focoZ1 = (item < 2) ? Z1_MES : (temComp ? Z1_COMP : Z1_SEG);
    } else if (k == SDLK_DOWN) {
      focoZ1 = (FocoZ1)(Z1_PORTA_DIARIO + (item < 4 ? item : 0));
    } else if (ok) {
      escolhido = item;
    }
    return;
  }

  if (focoZ1 >= Z1_PORTA_DIARIO && focoZ1 <= Z1_PORTA_CELULARES) {
    int pIdx = (int)(focoZ1 - Z1_PORTA_DIARIO);
    if (k == SDLK_LEFT) {
      if (pIdx > 0 && estado != PERFIL_ESTADO_INDISPONIVEL) focoZ1 = (FocoZ1)(Z1_PORTA_DIARIO + pIdx - 1);
      else sair = 1;
    } else if (k == SDLK_RIGHT) {
      if (pIdx < 3) focoZ1 = (FocoZ1)(Z1_PORTA_DIARIO + pIdx + 1);
    } else if (k == SDLK_UP) {
      if (errosBloqueantesEstado(estado)) focoZ1 = Z1_TENTAR;
      else if (nD > 0) {
        focoZ1 = Z1_DEST;
        item = pIdx < nD ? pIdx : nD - 1;
      } else if (pIdx >= 2 && temComp) {
        focoZ1 = Z1_COMP;
      } else {
        focoZ1 = pIdx >= 2 ? Z1_SEG : Z1_MES;
      }
    } else if (ok) {
      ativarPorta(pIdx);
    }
  }
}

static void eventoMapaCheio(SDL_Keycode k, int ok, int voltar) {
  if (voltar) {
    mapaAberto = 0;
    emMapaSeg = 0;
    focoZ2 = Z2_MAPA;
    return;
  }
  if (emMapaSeg) {
    if (k == SDLK_LEFT) {
      if (segIdx == 1) segIdx = 0;
      else emMapaSeg = 0;
    } else if (k == SDLK_RIGHT && segIdx == 0) {
      segIdx = 1;
    } else if (k == SDLK_DOWN) {
      emMapaSeg = 0;
    } else if (ok) {
      if (segIdx == 0) {
        mapaAberto = 0;
        emMapaSeg = 0;
        pagAtual = 0;
        focoZ1 = Z1_PORTA_DIARIO;
      } else {
        emMapaSeg = 0;
      }
    }
    return;
  }
  if (k == SDLK_LEFT) {
    if (mapaDecIdx > 0) { mapaDecIdx--; mapaDecEscolhido = 1; }
    else sair = 1;
  } else if (k == SDLK_RIGHT) {
    if (mapaDecIdx + 1 < CQD_DECADAS) { mapaDecIdx++; mapaDecEscolhido = 1; }
  } else if (k == SDLK_UP) {
    emMapaSeg = 1;
    segIdx = 1;
  }
}

static void eventoSobreVoce(SDL_Keycode k, int ok, int voltar) {
  int ns = sobreDados.nSonos < 2 ? sobreDados.nSonos : 2;
  if (mapaAberto) {
    eventoMapaCheio(k, ok, voltar);
    return;
  }
  if (voltar) {
    perfil_fechar();
    return;
  }
  if (focoZ2 == Z2_SEG) {
    if (k == SDLK_LEFT) {
      if (segIdx == 1) segIdx = 0;
      else focoZ2 = Z2_MES;
    } else if (k == SDLK_RIGHT) {
      if (segIdx == 0) segIdx = 1;
    } else if (k == SDLK_DOWN) {
      focoZ2 = Z2_HORA;
    } else if (ok) {
      pagAtual = segIdx;
      if (pagAtual == 0) focoZ1 = primeiraPortaOuTentar();
    }
    return;
  }
  if (focoZ2 == Z2_MES) {
    if (k == SDLK_LEFT) {
      int na = mesSelAno, nm = mesSelMes - 1;
      if (nm < 1) { nm = 12; na--; }
      if (na >= 1970) carregarMesSelecionado(na, nm, 1);
    } else if (k == SDLK_RIGHT) {
      if (!mesNoLimite(mesSelAno, mesSelMes)) {
        int na = mesSelAno, nm = mesSelMes + 1;
        if (nm > 12) { nm = 1; na++; }
        carregarMesSelecionado(na, nm, 1);
      } else {
        focoZ2 = Z2_SEG;
        segIdx = 0;
      }
    } else if (k == SDLK_DOWN) {
      focoZ2 = Z2_HORA;
    } else if (ok) {
      // Contrato Ss2Zr: OK em perfil:mes é NO-OP
    }
    return;
  }
  if (focoZ2 == Z2_HORA) {
    if (k == SDLK_LEFT) {
      if (horaModo > 0) horaModo--;
      else sair = 1;
    } else if (k == SDLK_RIGHT) {
      if (horaModo < 2) horaModo++;
      else focoZ2 = Z2_MAPA;
    } else if (k == SDLK_UP) {
      focoZ2 = Z2_SEG;
      segIdx = 1;
    } else if (k == SDLK_DOWN) {
      focoZ2 = ns > 0 ? Z2_SONO : Z2_MAPA;
      sonoIdx = 0;
    }
    return;
  }
  if (focoZ2 == Z2_SONO) {
    if (k == SDLK_UP) {
      if (sonoIdx > 0) sonoIdx--;
      else focoZ2 = Z2_HORA;
    } else if (k == SDLK_DOWN && sonoIdx + 1 < ns) {
      sonoIdx++;
    } else if (k == SDLK_RIGHT) {
      focoZ2 = Z2_MAPA;
    } else if (k == SDLK_LEFT) {
      sair = 1;
    } else if (ok && sonoIdx >= 0 && sonoIdx < ns) {
      sonoPedido = sobreDados.sonos[sonoIdx];
      pedirSono = 1;
    }
    return;
  }
  if (focoZ2 == Z2_MAPA) {
    if (k == SDLK_LEFT) {
      focoZ2 = ns > 0 ? Z2_SONO : Z2_HORA;
    } else if (k == SDLK_UP) {
      focoZ2 = Z2_SEG;
      segIdx = 1;
    } else if (ok) {
      clickMapaAbrir(0, 0);
    }
  }
}

// --- Ciclo de vida e API publica --------------------------------------------
int perfil_iniciar(void) {
  aberto = sair = pediuRelogio = emTravas = companionAberto = 0;
  pagAtual = mapaAberto = emMapaSeg = segIdx = 0;
  t01Reset();
  memset(&vistaT, 0, sizeof vistaT);
  vistaDe = vistaPara = 0;
  focoZ1 = Z1_PORTA_DIARIO;
  focoZ2 = Z2_HORA;
  item = horaModo = corIdx = sonoIdx = 0;
  mapaDecIdx = 9; // 2010
  mapaDecEscolhido = 0;
  temDados = carregando = cargaTemInicio = 0;
  cargaInicioMs = 0;
  geracaoT9 = 1;
  t9Limpar();
  syncEpochAtivo = 0;
  escolhido = -1;
  dTemPedido = pedirAmigo = pedirCaca = pedirDiario = pedirConquistas = 0;
  pedirAtualizar = pedirSono = pedirLogin = pedirBloqueio = 0;
  bloqIdx = -1;
  dId[0] = erro[0] = 0;
  estado = PERFIL_ESTADO_PRONTO;
  overSobre = temSobre = temMapa = jorValido = 0;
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

void perfil_encerrar(void) { aberto = 0; t01Reset(); }

// Volta de uma pagina aberta pela porta (T-01): o morph recolhe de p=1 a p=0
// (1 - B(s/500)); qualquer outra reabertura do hub comeca limpa, sem morph.
static void t01AoReabrir(void) {
  memset(&vistaT, 0, sizeof vistaT);
  vistaDe = vistaPara = 0;
  if (t01VoltaPend && t01Porta >= 0 && t01.p > 0.0f) {
    t01VoltaPend = 0;
    entrada = 1.0f;                        // o alfa do hub e do morph, nao do fade de entrada
    f07_morph_fechar(&t01, ajustes_animacoes_reduzidas());
    t01Pend = 0;
  } else {
    t01Reset();
  }
}

void perfil_abrir(void) {
  aberto = 1;
  sair = pediuRelogio = emTravas = companionAberto = 0;
  mapaAberto = emMapaSeg = 0;
  pagAtual = 0;
  segIdx = 0;
  t01AoReabrir();
  item = 0;
  focoZ1 = errosBloqueantesEstado(estado) ? Z1_TENTAR : Z1_PORTA_DIARIO;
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
  assegurarResumoJornadas(1);
  focoZ1 = errosBloqueantesEstado(estado) ? Z1_TENTAR : Z1_PORTA_DIARIO;
}

void perfil_fechar(void) {
  aberto = 0;
  sair = 1;
  emTravas = companionAberto = jorValido = 0;
  mapaAberto = emMapaSeg = 0;
  ponteiro_ocultar();
}

void perfil_suspender(void) { aberto = 0; sair = 0; pediuRelogio = 0; }
void perfil_retomar(void) { aberto = 1; sair = 0; overSobre = 0; previasGen = 0; t01AoReabrir(); assegurarResumoJornadas(1); ponteiro_ocultar(); }

int perfil_aberto(void) { return aberto; }
int perfil_quer_sair(void) { int q = sair; sair = 0; return q; }
int perfil_pediu_relogio(void) { int p = pediuRelogio; pediuRelogio = 0; return p; }

void perfil_abrir_aba(int aba) {
  pagAtual = aba ? 1 : 0;
  segIdx = pagAtual;
  mapaAberto = 0;
  emMapaSeg = 0;
  vistaDe = vistaPara = pagAtual;          // abrir ja na aba: sem T2
  memset(&vistaT, 0, sizeof vistaT);
  vistaT.atual = (float)pagAtual;
  if (pagAtual == 0) focoZ1 = primeiraPortaOuTentar();
  else { assegurarSobre(); focoZ2 = Z2_HORA; }
}

void perfil_definir_carregando(int c) {
  int p = perfis_ativo();
  carregando = c ? 1 : 0;
  if (carregando) {
    // H-11 perde a ação Tentar no quadro em que reaparecem as portas.
    if (focoZ1 == Z1_TENTAR) focoZ1 = Z1_PORTA_DIARIO;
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
  jorValido = 0;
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
  if (focoZ1 == Z1_TENTAR) focoZ1 = Z1_PORTA_DIARIO;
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
  jorValido = 0;
  if (mensagem) snprintf(erro, sizeof erro, "%s", mensagem);
  else erro[0] = 0;

  if (est == PERFIL_ESTADO_DESCONECTADO) {
    if (temDados || t9.esqueleto > 0.0f) t9Iniciar(T9_OFF);
    else t9Limpar();
    temDados = 0;
    estado = PERFIL_ESTADO_DESCONECTADO;
    focoZ1 = Z1_PORTA_DIARIO;
    return;
  }
  if (est == PERFIL_ESTADO_PRIVADO || est == PERFIL_ESTADO_SEM_ATIVIDADE) {
    t9Limpar();
    estado = est;
    focoZ1 = errosBloqueantesEstado(est) ? Z1_TENTAR : Z1_PORTA_DIARIO;
    return;
  }
  // T9: falha com cache do MESMO mes vira STALE; outro mes nunca preenche
  if ((est == PERFIL_ESTADO_INDISPONIVEL || est == PERFIL_ESTADO_ERRO) && sl) {
    dados = sl->dados;
    syncEpochAtivo = sl->syncEpoch;
    temDados = 1;
    t9Iniciar(T9_STALE);
    estado = PERFIL_ESTADO_STALE;
    if (focoZ1 == Z1_TENTAR) focoZ1 = Z1_PORTA_DIARIO;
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
int perfil_foco_conquistas(void) { return pagAtual == 0 && focoZ1 == Z1_PORTA_JORNADAS; }

int perfil_item_selecionado(PerfilDestaque *saida) {
  if (escolhido < 0 || escolhido >= nCards()) return 0;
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
int perfil_pediu_login(void) { int v = pedirLogin; pedirLogin = 0; return v; }
int perfil_pediu_bloqueio(void) { int v = pedirBloqueio; pedirBloqueio = 0; return v; }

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

void perfil_voltar_ao_duelo(void) { pagAtual = 0; focoZ1 = Z1_COMP; ponteiro_ocultar(); }

void perfil_focar_chave(const char *chave) {
  if (!chave) return;
  if (strcmp(chave, "porta:diario") == 0) { pagAtual = 0; focoZ1 = Z1_PORTA_DIARIO; }
  else if (strcmp(chave, "porta:jornadas") == 0) { pagAtual = 0; focoZ1 = Z1_PORTA_JORNADAS; }
  else if (strcmp(chave, "porta:travas") == 0) { pagAtual = 0; focoZ1 = Z1_PORTA_TRAVAS; }
  else if (strcmp(chave, "porta:celulares") == 0) { pagAtual = 0; focoZ1 = Z1_PORTA_CELULARES; }
  else if (strcmp(chave, "perfil:mes") == 0) { pagAtual = 0; focoZ1 = Z1_MES; }
  else if (strcmp(chave, "perfil:tentar") == 0) { pagAtual = 0; focoZ1 = Z1_TENTAR; }
  else if (strcmp(chave, "sobre:horarios") == 0) { pagAtual = 1; mapaAberto = 0; focoZ2 = Z2_HORA; }
  else if (strcmp(chave, "sobre:mapa") == 0) { pagAtual = 1; mapaAberto = 0; focoZ2 = Z2_MAPA; }
  else if (strncmp(chave, "perfil:aba:", 11) == 0) {
    if (chave[11] == 'g') { pagAtual = 0; segIdx = 0; mapaAberto = 0; focoZ1 = Z1_SEG; }
    else if (chave[11] == 's') { pagAtual = 1; segIdx = 1; mapaAberto = 0; focoZ2 = Z2_SEG; }
  } else if (strncmp(chave, "des", 3) == 0 && strncmp(chave + 3, "taque:", 6) == 0) {
    const char *id = chave + 9;
    int k;
    pagAtual = 0;
    mapaAberto = 0;
    focoZ1 = Z1_DEST;
    item = 0;
    for (k = 0; k < dados.nDestaques && k < 4; k++) {
      if (strcmp(dados.destaques[k].id, id) == 0) { item = k; break; }
    }
  }
  t01ConferirVolta();
}

static const char *chavePref(const char *a, const char *b, const char *c) {
  snprintf(chaveFocoBuf, sizeof chaveFocoBuf, "%s%s:%s", a, b, c);
  return chaveFocoBuf;
}

static const char *chavePref2(const char *a, const char *b, const char *c, const char *d) {
  snprintf(chaveFocoBuf, sizeof chaveFocoBuf, "%s%s:%s%s", a, b, c, d);
  return chaveFocoBuf;
}

static const char *chavePref3(const char *a, const char *b, const char *c, const char *d,
                              const char *e, const char *f) {
  snprintf(chaveFocoBuf, sizeof chaveFocoBuf, "%s%s:%s%s-%s%s", a, b, c, d, e, f);
  return chaveFocoBuf;
}

const char *perfil_foco_chave(void) {
  if (pagAtual == 1) {
    if (mapaAberto) {
      if (emMapaSeg) {
        return segIdx == 0 ? chavePref("per", "fil", "aba:geral")
                           : chavePref2("per", "fil", "aba:so", "bre");
      }
      snprintf(chaveFocoBuf, sizeof chaveFocoBuf, "decada:%d", CQD_DECADA_INI + mapaDecIdx * 10);
      return chaveFocoBuf;
    }
    switch (focoZ2) {
      case Z2_MES: return chavePref("per", "fil", "mes");
      case Z2_SEG:
        return segIdx == 0 ? chavePref("per", "fil", "aba:geral")
                           : chavePref2("per", "fil", "aba:so", "bre");
      case Z2_HORA: return chavePref("sob", "re", "horarios");
      case Z2_CORES: return chavePref("sob", "re", "cores");
      case Z2_PARCEIROS: return chavePref("sob", "re", "parceiros");
      case Z2_SONO: {
        char nb[16];
        snprintf(nb, sizeof nb, "sono:%d", sonoIdx);
        return chavePref("sob", "re", nb);
      }
      case Z2_MAPA: return chavePref("sob", "re", "mapa");
    }
  }
  switch (focoZ1) {
    case Z1_MES: return chavePref("per", "fil", "mes");
    case Z1_SEG:
      return segIdx == 0 ? chavePref("per", "fil", "aba:geral")
                         : chavePref2("per", "fil", "aba:so", "bre");
    case Z1_COMP:
      return socialvis_n_amigos() > 0
                 ? chavePref("per", "fil", "comparar")
                 : chavePref3("per", "fil", "adi", "cionar", "ami", "go");
    case Z1_TENTAR: return chavePref("per", "fil", "tentar");
    case Z1_DEST:
      if (item >= 0 && item < nCards() && dados.destaques[item].id[0]) {
        return chavePref("des", "taque", dados.destaques[item].id);
      }
      return chavePref("des", "taque", "0");
    case Z1_PORTA_DIARIO: return "porta:diario";
    case Z1_PORTA_JORNADAS: return "porta:jornadas";
    case Z1_PORTA_TRAVAS: return "porta:travas";
    case Z1_PORTA_CELULARES: return "porta:celulares";
  }
  return "porta:diario";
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

  // T-01 em curso (ida): Back reverte sem salto; antes do marco M o D-pad (1 evento, o
  // ultimo vence) fica na fila e roda ao cruzar M; depois de M o OK < 300 ms e descartado.
  int aguardando = t01Pend || pedirDiario || pedirCaca;
  if (t01Porta >= 0 && (t01.dir > 0 || aguardando)) {
    if (e->type == SDL_KEYDOWN && !e->key.repeat) {
      SDL_Keycode kk = e->key.keysym.sym;
      int back = kk == SDLK_ESCAPE || kk == SDLK_AC_BACK || kk == SDLK_BACKSPACE ||
                 e->key.keysym.scancode == NV_SCANCODE_BACK;
      int okk = kk == SDLK_RETURN || kk == SDLK_KP_ENTER || kk == SDLK_SPACE;
      if (back) { t01Fechar(); return; }
      if (aguardando) {
        if (kk == SDLK_LEFT || kk == SDLK_RIGHT || kk == SDLK_UP || kk == SDLK_DOWN) {
          t01FilaCtl = (F07Fila){ 1, (int)kk };
          t01Fila = *e;
        }
        return;
      }
      if (okk && f07_morph_descarta_ok(&t01)) return;
    } else if (aguardando) {
      return;
    }
  }

  if (companionAberto) {
    // Enquanto a porta for dona do evento, a tecla nunca chega ao Hub,
    // mesmo se Celulares a ignorar ou se fechar no mesmo quadro.
    if (companionui_aberta()) companionui_evento(e);
    if (!companionui_aberta()) { companionAberto = 0; t01Fechar(); }
    return;
  }
  if (emTravas) {
    if (!travaui_perfil_evento(e)) { emTravas = 0; t01Fechar(); }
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
  if (pagAtual == 0) eventoVisaoGeral(k, ok, voltar);
  else eventoSobreVoce(k, ok, voltar);
  t01ConferirVolta();
}

// --- Vistas do hub (T2) + cena T-01 -----------------------------------------
// Vista 0 = Visao geral, 1 = Sobre voce, 2 = Mapa de Descobertas.
static int vistaAtual(void) { return (pagAtual == 1 && mapaAberto) ? 2 : pagAtual; }

static void desenharVista(int v, Uint32 ms, float a) {
  if (v == 2) { desenharMapaTelaCheia(a); return; }
  if (v == 0) {
    if (mesInfantilVazio()) {
      desenharEstadoCentro(a);
    } else {
      desenharMetricas(ms, a);
      desenharAmigos(a);
      desenharDestaques(ms, a);
    }
    desenharPortas(ms, a, NULL);
  } else {
    assegurarSobre();
    desenharSobreHorarios(a);
    desenharSobreDireita(a);
  }
}

// Corpo do hub (sem fundo). T2: a vista antiga sai 24 px e a nova entra 24 px,
// crossfade de 160 ms (janela 60-220), nunca fade do preto; cabecalho parado.
static void desenharHubCorpo(Uint32 ms, float a) {
  int comMapa = vistaT.ativo && (vistaDe == 2 || vistaPara == 2);
  if (!comMapa && !(!vistaT.ativo && vistaAtual() == 2)) {
    desenharCabecalhoPerfil(ms, a);
    desenharLinhaControles(a, PF_CTRL_Y);
  }
  if (vistaT.ativo) {
    float u = f07_seg_u(&vistaT);
    float dir = vistaPara > vistaDe ? -1.0f : 1.0f;
    gfx_transformar(0.0f, 0.0f, 1.0f, f07_seg_dx_sai(&vistaT, dir), 0.0f);
    desenharVista(vistaDe, ms, a * (1.0f - u));
    gfx_sem_transformar();
    gfx_transformar(0.0f, 0.0f, 1.0f, f07_seg_dx_ent(&vistaT, dir), 0.0f);
    desenharVista(vistaPara, ms, a * u);
    gfx_sem_transformar();
  } else {
    desenharVista(vistaAtual(), ms, a);
  }
}

// T-01, quatro portas. A Ilha é composta pelo roteador, fora deste cache.
// A miniatura usa a resolução da UI, inclusive em aparelhos com painel 4K.
static void t01Hub(Uint32 ms, float alfa) {
  if (alfa <= .001f) return;
  float dy = f07_morph_hub_dy(&t01);
  int vidro = ajustes_vidro(), idioma = ajustes_idioma();
  float cr, cg, cb;
  ajustes_acento(&cr, &cg, &cb);
  if (!t01Foto.fbo || t01Foto.w != NV_TELA_W || t01Foto.h != NV_TELA_H ||
      t01Vidro != vidro || t01Idioma != idioma ||
      cr != t01Cor[0] || cg != t01Cor[1] || cb != t01Cor[2] ||
      t01Perfil != perfis_ativo() || t01Dono != diario_dono_geracao()) {
    t01LiberarFoto();
    if (!gfx_efeitos_minimos() && !gfx_mini_ativo() &&
        NV_TELA_W == NV_TELA_BASE_W && NV_TELA_H == NV_TELA_BASE_H &&
        gfx_mini_alvo(&t01Foto, NV_TELA_BASE_W, NV_TELA_BASE_H)) {
      t01Vidro = vidro;
      t01Idioma = idioma;
      t01Cor[0] = cr; t01Cor[1] = cg; t01Cor[2] = cb;
      t01Perfil = perfis_ativo();
      t01Dono = diario_dono_geracao();
      gfx_mini_comecar(&t01Foto, 0, 0, 1.f);
#ifdef NV_PERFIL_TEST
      t01Capturas++;
#endif
      desenharHubCorpo(ms, 1.f);
      gfx_mini_terminar();
    }
  }
  if (t01Foto.fbo) {
    gfx_mini_desenhar(&t01Foto, (GfxRect){ 0, dy, NV_TELA_W, NV_TELA_H }, 0, alfa);
    if (vidro && !t01Capturado && !t01.red && t01.dir > 0) {
      t01Capturado = 1;
      t01Blur = gfx_modal_blur_obter();
    }
  } else {
    if (dy > .01f && !vistaT.ativo) gfx_transformar(0, 0, 1, 0, dy);
    desenharHubCorpo(ms, alfa);
    if (dy > .01f && !vistaT.ativo) gfx_sem_transformar();
  }
}

static int t01ListaCelulares(void) {
  return t01Porta == 3 && t01.dir && (companionAberto || t01.dir < 0) && companionui_lista_p5();
}

// S-01 e S-15 têm o mesmo cabeçalho, centrado em y=86. O título
// percorre a porta uma única vez, já alinhado ao entrar o subtítulo.
static void t01TituloSocial(GfxRect r, float tam, float a) {
  TxtLinha l = txt_linha_corta_bruta(TXT_VOD_40B, tituloPorta(t01Porta),
                                     GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PF_CARD_W * 2.f);
  float t = t01ProgressoPorta();
  float x = r.x + PF_DOOR_R + (PF_PAGE_X - T01_PAG_X - PF_DOOR_R) * t;
  float topo = PF_AV_Y + NV_SP_BLOCKS + NV_SP_FLOW00_HAIRLINE - T01_PAG_Y - l.h * .5f;
  float base = r.y + (PF_DOOR_TIT_Y + NV_TXT_TITLE_SIZE) * (1.f - t)
             + (topo + NV_TXT_DISPLAY_SIZE) * t;
  gfx_transformar(x, base, tam / NV_TXT_DISPLAY_SIZE, 0, 0);
  txt_desenhar_alpha(l, x, base - NV_TXT_DISPLAY_SIZE, a);
  gfx_sem_transformar();
}

// P5 compartilha origem, retrato, deslocamento, recorte e retorno nas
// quatro portas. Só o Diário mantém o painel no destino.
static void desenharCenaMorph(Uint32 ms, float a, void (*pagina)(float alfa)) {
  int diario = t01Porta == 0;
  float p = t01.p, u = t01ConteudoA();
  float hub = t01HubA();
  float q = t01.red ? 1.f : p;
  float x0 = PF_PAGE_X + (float)t01Porta * (PF_DOOR_W + PF_DOOR_GAP);
  float origem[4] = { x0, PF_DOOR_Y, PF_DOOR_W, PF_DOOR_H };
  float destino[4] = { T01_PAG_X, T01_PAG_Y, T01_PAG_W, T01_PAG_H }, o[4];
  f07_rect_lerp(origem, destino, q, o);
  GfxRect r = { o[0], o[1], o[2], o[3] };

  // O retrato é o mesmo nos dois sentidos. Em movimento reduzido, Back
  // devolve o foco imediatamente, inclusive ao reverter uma entrada.
  if (t01.red && t01.dir < 0 && hubComFoco())
    f07_hd_foco((GfxRect){ x0, PF_DOOR_Y, PF_DOOR_W, PF_DOOR_H }, PF_DOOR_R, a);
  t01Hub(ms, a * hub);
  if (!t01.red && hub > 0.f) {
    if (t01Blur && p > 0.f) {
      gfx_recorte(r.x, r.y, r.w, r.h);
      gfx_rect((GfxRect){ 0, f07_morph_hub_dy(&t01), NV_TELA_W, NV_TELA_H },
               t01Blur, GFX_SNAP, 0, 0, 1, 0, 1, 1, 1, a * hub);
      gfx_recorte(0, 0, NV_TELA_W, PF_LIM_Y);
    }
    corTok((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0,
           ajustes_vidro() ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a * p * hub);
  }
  float painel = diario ? (t01.red ? u : 1.f) : (t01.red ? 0.f : 1.f - u);
  if (!t01.red && p <= 0.f) f07_hd_foco(r, PF_DOOR_R, a);
  else f07_hd_painel(r, PF_DOOR_R, q, a * painel);
  gfx_recorte(r.x, r.y, r.w, r.h);
  // R8.9b: S-15 volta dentro de P5. Só a folha de S-38 fica com o app
  // e segue a própria curva T1, independente do conteúdo desta página.
  int celulares = t01ListaCelulares();
  int travas = t01Porta == 2 && (emTravas || t01.dir < 0);
  if (((diario && pagina) || travas || celulares) && (u > .001f || t01.red)) {
    if (!t01.red) gfx_transformar(0, 0, 1, r.x - T01_PAG_X, r.y - T01_PAG_Y);
    if (travas)
      travaui_perfil_desenhar_p5(PF_PAGE_X, PF_AV_Y, PF_PAGE_R - PF_PAGE_X, PF_LIM_Y - PF_AV_Y,
                                 a * u, emTravas, t01.red);
    else if (celulares) companionui_desenhar_lista_p5(ms, a * u, t01.red);
    else pagina(a * u);
    if (!t01.red) gfx_sem_transformar();
  }
  if (!t01.red && u < 1.f) desenharPortas(ms, a * (1.f - u), &r);
  // Uma textura Display 40 do início ao fim. Em redução não há viagem:
  // cada página social traz o próprio cabeçalho com a opacidade da página.
  float tam = NV_TXT_TITLE_SIZE + (NV_TXT_DISPLAY_SIZE - NV_TXT_TITLE_SIZE) * q;
  if (!t01.red && t01Porta >= 2) {
    t01TituloSocial(r, tam, a);
  } else if (painel > .001f) {
    float x = (x0 + PF_DOOR_R) * (1.f - q) + PF_PAGE_X * q;
    float base = (PF_DOOR_Y + PF_DOOR_TIT_Y + NV_TXT_TITLE_SIZE) * (1.f - q)
               + (T01_TIT_Y + NV_TXT_DISPLAY_SIZE) * q;
    gfx_transformar(x, base, tam / NV_TXT_DISPLAY_SIZE, 0, 0);
    escreverTokBruta(papelDisplay(), tituloPorta(t01Porta), NV_C_GLASS_FG, x, base - NV_TXT_DISPLAY_SIZE,
                     diario ? T01_TIT_W : PF_CARD_W * 2.f, a * painel);
    gfx_sem_transformar();
  }
  gfx_recorte(0, 0, NV_TELA_W, PF_LIM_Y);
}

int perfil_t01_ativo(void) { return t01Porta >= 0 && t01.dir != 0; }
int perfil_t01_visivel(void) { return t01Porta >= 0 && (t01.dir != 0 || t01.p > 0.0f); }
void perfil_t01_voltar(void) {
  if (t01Porta == 0 && t01.p > 0.f) diarioui_t01_reter(1);
  if (t01Porta >= 0) t01VoltaPend = 1;
}
int perfil_t01_fila_tomar(int destinoPronto, SDL_Event *e) {
  if (!t01FilaCtl.ok || t01Pend || pedirDiario || pedirCaca || !destinoPronto ||
      (t01Porta != 0 && t01Porta != 1)) return 0;
  *e = t01Fila;
  t01FilaCtl.ok = 0;
  return 1;
}
int perfil_t01_descarta_ok(void) { return t01Porta >= 0 && f07_morph_descarta_ok(&t01); }

void perfil_t01_desenhar(Uint32 agora, void (*pagina)(float alfa)) {
  Uint32 ms = atualMs(agora);
  desenharFundo(1.0f);
  gfx_recorte(0.0f, 0.0f, NV_TELA_W, PF_LIM_Y);
  desenharCenaMorph(ms, 1.0f, pagina);
  gfx_sem_recorte();
}

void perfil_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  dt = f07_dt(dt);                                   // clamp unico (main.c: 100 ms)

  // T-01: corre mesmo com o hub fechado (a pagina destino ja esta na frente).
  if (t01.dir != 0) {
    int fim = f07_morph_passo(&t01, dt);
    if (t01Pend && (t01.dir > 0 || (fim && t01.p >= 1.0f)) &&
        (t01.red || t01.s > 120.f)) t01Emitir();
    if (fim && t01.p <= 0.0f) t01Reset();
    else if (fim) t01LiberarFoto();
  }

  if (aberto) {
    // Reduzido: fade linear de 120 ms (nunca spd=100); normal: mola do veu (k=9).
    entrada = red ? fminf(1.0f, entrada + dt / (NV_MOTION_FADE_REDUCED_MS / 1000.0f))
                  : anim_mola(entrada, 1.0f, dt, NV_MOTION_VEIL_K);
    tCena += dt;
    if (bloqIdx >= 0) { bloqMs += dt * 1000.0f; if (bloqMs >= 400.0f || red) bloqIdx = -1; }
    int coberto = ilha_modal_visivel();
    for (int i = 0; i < 4; i++) {
      if (coberto) { doorFocoMola[i] = 0.f; continue; }
      int foco = pagAtual == 0 && focoZ1 == (FocoZ1)(Z1_PORTA_DIARIO + i);
      doorFocoMola[i] = layout_tv_ativo() ? mov_mola_assenta(&doorFocoV[i], doorFocoMola[i], foco ? 1.0f : 0.0f, dt, 22.0f, foco ? 0.72f : 1.0f)
                      : anim_mola(doorFocoMola[i], foco ? 1.0f : 0.0f, dt,
                                  foco ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
    // T2: a transicao da vista roda no relogio proprio (320 ms expo).
    { int v = vistaAtual();
      if (v != vistaPara) {
        vistaDe = vistaPara;
        vistaPara = v;
        f07_seg_ir(&vistaT, (float)v, red);
        vistaT.ativo = 1;
        vistaT.ms = 0.0f;
      }
      f07_seg_passo(&vistaT, dt);
      if (!vistaT.ativo) vistaDe = vistaPara; }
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
    // Fila de 1: o D-pad guardado antes do marco roda assim que o destino (Travas/Celulares,
    // dentro do hub) existe. Jornadas/Diario recebem pelo roteador (perfil_t01_fila_tomar).
    if (t01FilaCtl.ok && !t01Pend && (t01Porta == 2 || t01Porta == 3)) {
      SDL_Event ev = t01Fila;
      t01FilaCtl.ok = 0;
      perfil_evento(&ev);
    }
    // Pagina que nao abriu (hub ainda na frente com o morph em p=1): recolhe sozinho.
    if (t01.dir == 0 && t01.p >= 1.0f && !pedirDiario && t01Porta != 1 && !(t01Porta == 2 && emTravas) &&
        !(t01Porta == 3 && companionAberto)) t01Fechar();
    // Jornadas também pode fechar antes dos 500 ms. Espere apenas que
    // o roteador tenha consumido a abertura, preservando o progresso.
    if (t01Porta == 1 && !t01Pend && !pedirCaca && t01.dir >= 0 && !conquistas_aberto())
      t01Fechar();
    if (emTravas) travaui_perfil_atualizar(dt);
    if (companionAberto) {
      companionui_atualizar(dt, agora);
      if (!companionui_aberta()) { companionAberto = 0; t01Fechar(); }
    }
  } else {
    entrada = 0.0f;
  }
}

void perfil_desenhar(Uint32 agora) {
  float a = entrada > 0.0f ? entrada : 1.0f;
  Uint32 ms = atualMs(agora);

  if (t01Porta >= 2 && t01.dir) {
    // Uma luz só. Do Hub (0x66) à página social (0x55) e de volta.
    unsigned luz = (unsigned)(0x66 - (0x66 - 0x55) * t01ConteudoA() + .5f);
    f07_fundo_radial(a, NV_C_HERO_PURPLE, luz, .08f, .02f);
  } else if (emTravas) f07_social_fundo(a);
  else desenharFundo(a);
  gfx_recorte(0.0f, 0.0f, NV_TELA_W, PF_LIM_Y);

  if (emTravas && t01Porta == 2 && t01.dir == 0 && t01.p >= 1.0f) {
    travaui_perfil_desenhar(PF_PAGE_X, PF_AV_Y, PF_PAGE_R - PF_PAGE_X, PF_LIM_Y - PF_AV_Y, a);
  } else if (perfil_t01_visivel()) {
    // Jornadas e os passos internos de Celulares compõem as próprias páginas.
    if (t01.dir) desenharCenaMorph(ms, a, t01Porta == 0 ? diarioui_desenhar_conteudo : NULL);
  } else if (emTravas) {
    travaui_perfil_desenhar(PF_PAGE_X, PF_AV_Y, PF_PAGE_R - PF_PAGE_X, PF_LIM_Y - PF_AV_Y, a);
  } else {
    desenharHubCorpo(ms, a);
  }

  gfx_sem_recorte();

  if (companionAberto && companionui_aberta() && !t01ListaCelulares()) {
    companionui_desenhar(ms);
  }
}

#ifdef NV_PERFIL_TEST
void perfil_teste_t01_avancar(float dt) { f07_morph_passo(&t01, dt); }

float perfil_teste_t01_progresso(float *conteudo) {
  if (conteudo) *conteudo = t01ConteudoA();
  return t01.p;
}

unsigned perfil_teste_t01_capturas(void) { return t01Capturas; }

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
  pagAtual = 1;
  segIdx = 1;
  mapaAberto = abrir ? 1 : 0;
  emMapaSeg = 0;
  assegurarSobre();
  if (!abrir) focoZ2 = Z2_MAPA;
}

void perfil_teste_sobre_focar(int z, int idxS, int idxD) {
  pagAtual = 1;
  segIdx = 1;
  focoZ2 = (FocoZ2)z;
  sonoIdx = idxS;
  mapaDecIdx = idxD >= 0 && idxD < CQD_DECADAS ? idxD : 9;
  mapaDecEscolhido = 1;
}

void perfil_teste_definir_aba(int aba) {
  perfil_abrir_aba(aba);
}
#endif
