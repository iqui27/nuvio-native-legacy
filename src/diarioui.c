// Fluxo 07 · Perfil (Lote 1: Diário e folhas D-01..D-16)
#include "diarioui.h"
#include "diario.h"
#include "diarioperfil.h"
#include "diarionuvem.h"
#include "dormiu.h"
#include "ajustes.h"
#include "anim.h"
#include "focovivo.h"
#include "f07_motion.h"
#include "f07_hubdiario.h"
#include "corviva.h"
#include "gfx.h"
#include "layout.h"
#include "modal21.h"
#include "modal21_topo.h"
#include "redesaude.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "menu.h"
#include "perfis.h"
#include "plrui.h"
#include "ponteiro.h"
#include "simkl.h"
#include "tex_cache.h"
#include "text.h"
#include "fluxo00_ui.h"
#include "trakt.h"
#include "perfisessao.h"

#include "artechega.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// O executável isolado do Diário não vincula o módulo de Travas.
__attribute__((weak)) int travaui_foco_espera(void) { return 0; }
__attribute__((weak)) int travaui_foco_origem(void) { return 0; }
__attribute__((weak)) float travaui_progresso_espera(void) { return 0.f; }
__attribute__((weak)) void reacao_nota_sincronizar(const char *imdb, int nota);

#ifndef DIARIO_ORIG_SIMKL
#define DIARIO_ORIG_SIMKL 's'
#endif

#ifdef NV_DIARIOUI_SEM_NUVEM_H
typedef struct {
  int disponivel, ligado, sincronizando, pendentes, erro;
  long long ultimaSync, revisao;
} DiarioNuvemStatus;
void diarionuvem_status(DiarioNuvemStatus *s);
void diarionuvem_sincronizar_agora(void);
void diarionuvem_definir(int ligado);
void diarionuvem_pedir_desligar(void);
#endif

#ifdef NV_DIARIOUI_TEST
long long diarioui_relogio_teste;
#endif

#define DU_CHIP_PAD      NV_R_PANEL
#define DU_CHIP_ICON     NV_R_CONTAINER
#define DU_CHIP_GAP      10.0f

#define TAG_COLS          4
#define TAG_LIMITE        3

enum {
  DF_TUDO = 0,
  DF_FILMES,
  DF_SERIES,
  DF_COM_NOTA,
  DF_SONO,
  DF_JUNTOS,
  DF_N
};

enum {
  Z_CAB = 0,
  Z_FILTROS,
  Z_ACOES,
  Z_MURAL
};

enum {
  FOLHA_NADA = 0,
  FOLHA_NOTA,
  FOLHA_ACOES,
  FOLHA_SYNC,
  FOLHA_DIAS
};

enum {
  ACT_DATA = 0,
  ACT_RETOMAR,
  ACT_NAO_DORMI,
  ACT_APAGAR,
  ACT_ENVIAR_TRAKT,
  ACT_ENVIAR_SIMKL,
  ACT_NOTA,
  ACT_DETALHES,
  ACT_EPISODIO,   // o cartaz junta as vezes do dia; aqui se escolhe qual delas
  ACT_MAX
};

static const char *const FILTRO_ROT[DF_N] = {
  "Tudo", "Filmes", "Séries", "Com nota", "Sono", "Juntos"
};

static const char *const MESES[12] = {
  "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho",
  "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"
};

static const char *const DIAS_SEM[7] = {
  "Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado"
};

static const char *const TAG_ROT[DIARIO_TAG_N] = {
  "Visual", "Trilha sonora", "Atuações", "Roteiro",
  "Final", "Ritmo lento", "Chorei", "Ri muito",
  "Assustador", "Quero rever", "Superestimado", "Subestimado"
};

typedef struct {
  int aberto, querSair, pediuRelogio;
  int pediuTitulo, pediuRetomar, pediuSync, pediuLogin;
  char titId[DIARIO_ID_MAX];
  char titTipo;
  char retId[DIARIO_ID_MAX];
  int retT, retE, retSeg, retDur;

  int ano, mes;
  int anoAtual, mesAtual;
  int filtro;
  int muralSel;
  int zona, focoIdx;

  int folha;          // folha ativa no modelo (0..4)
  int folhaVisivel;   // folha sendo desenhada durante fechamento T1

  DiarioEntrada folhaEnt;
  NvPerfilSessao folhaSessao;
  unsigned folhaDono;
  int folhaPerfil;
  int notaLinha, notaCol;
  int acaoLinha;
  int envioAberto, envioFoco, envioVisto;
  int syncFoco;       // 0 = botao principal, 1 = interruptor Cofre (quando conectado)

  int nDiasMes, diaHoje;

  DiarioEntrada *itens;
  int nItens, capItens;
  int nFiltro[DF_N];

  unsigned ultGeracao, ultDono;
  int ultPerfil;

  int focoTravaPendente;
  unsigned focoTravaQuadro;
  GfxRect focoTravaRect;

  float entrada;
  char focoChave[96];

#ifdef NV_DIARIOUI_TEST
  int syncSimAtivo, syncSimDisp, syncSimLigado;
  int syncSimTraktAtivo, syncSimTraktErr, syncSimTraktSync;
  int syncSimSimklAtivo, syncSimSimklErr, syncSimSimklSync;
  int syncSimCofreErr, syncSimCofreSync, syncSimPend;
  int syncSimOffline; long long syncSimUltima;
  char syncSimTraktMsg[96], syncSimSimklMsg[96];
#endif
} Estado;

static Estado S;

typedef struct {
  unsigned seq;
  int destino, perfil;
  char vinculo[DIARIO_PROV_VINCULO_TAM];
} EnvioContaJob;

static pthread_mutex_t envioTrava = PTHREAD_MUTEX_INITIALIZER;
static struct {
  // Cada abertura ganha uma sequencia nova; respostas antigas descartam sob trava.
  int estado, destino, perfil;
  unsigned dono, seq;
  NvPerfilSessao sessao;
  DiarioEntrada nota;
  char vinculo[DIARIO_PROV_VINCULO_TAM], conta[96];
} envioNota;

static void cancelarEnvio(void) {
  S.envioAberto = 0;
  S.envioFoco = S.envioVisto = 0;
  pthread_mutex_lock(&envioTrava);
  if (++envioNota.seq == 0) envioNota.seq = 1;
  envioNota.estado = 0;
  envioNota.conta[0] = 0;
  pthread_mutex_unlock(&envioTrava);
}

typedef struct {
  int ids[ACT_MAX];
  int n;
} ListaAcoes;

// --- Helpers de token, cor e papel tipografico -----------------------------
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
static TxtEstilo papelDisplay(void) { return F00_TXT(DISPLAY); }
static TxtEstilo papelTitle(void)   { return F00_TXT(TITLE); }
static TxtEstilo papelBodyL(void)   { return F00_TXT(BODY_L); }
static TxtEstilo papelBody(void)    { return F00_TXT(BODY); }
static TxtEstilo papelCap(void)     { return F00_TXT(CAPTION); }

static float escreverTokBruta(TxtEstilo e, const char *s, uint32_t tok,
                              float x, float y, float maxW, float alpha) {
  int r, g, b, ta;
  tokRgbInt(tok, &r, &g, &b, &ta);
  TxtLinha l = maxW > 0.0f ? txt_linha_corta_bruta(e, s ? s : "", r, g, b, 255, maxW)
                           : txt_linha_bruta(e, s ? s : "", r, g, b, 255);
  float af = ((float)ta / 255.0f) * alpha;
  if (l.tex && af > 0.002f) txt_desenhar_alpha(l, floorf(x + 0.5f), floorf(y + 0.5f), af);
  return (float)l.w;
}

static void acento(float *r, float *g, float *b) { ajustes_acento(r, g, b); }

// --- Tempo, datas e filtros ------------------------------------------------
static long long agoraParede(void) {
#ifdef NV_DIARIOUI_TEST
  if (diarioui_relogio_teste) return diarioui_relogio_teste;
#endif
  return (long long)time(NULL);
}

static void dataDeEpoch(long long q, int *ano, int *mes, int *dia) {
  time_t t = (time_t)q;
  struct tm m;
  memset(&m, 0, sizeof m);
  localtime_r(&t, &m);
  if (ano) *ano = m.tm_year + 1900;
  if (mes) *mes = m.tm_mon + 1;
  if (dia) *dia = m.tm_mday;
}

static void diaSemanaEpoch(int ano, int mes, int dia, int *wday) {
  struct tm m;
  struct tm out;
  time_t t;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = dia;
  m.tm_isdst = -1;
  t = mktime(&m);
  if (wday) *wday = localtime_r(&t, &out) ? out.tm_wday : 0;
}

static int diasNoMesLocal(int ano, int mes) {
  static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (mes < 1 || mes > 12) return 30;
  if (mes == 2 && (ano % 4 == 0 && (ano % 100 != 0 || ano % 400 == 0))) return 29;
  return dm[mes - 1];
}

static void janelaMes(int ano, int mes, long long *de, long long *ate) {
  struct tm m;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  *de = (long long)mktime(&m);
  memset(&m, 0, sizeof m);
  m.tm_year = mes == 12 ? ano - 1900 + 1 : ano - 1900;
  m.tm_mon = mes == 12 ? 0 : mes;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  *ate = (long long)mktime(&m);
}

static int filtroCasa(const DiarioEntrada *e, int f) {
  if (!e) return 0;
  switch (f) {
    case DF_FILMES:   return e->tipo == DIARIO_FILME;
    case DF_SERIES:   return e->tipo == DIARIO_SERIE;
    case DF_COM_NOTA: return e->nota10 > 0;
    case DF_SONO:     return (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) != 0;
    case DF_JUNTOS:   return (e->flags & DIARIO_F_JUNTOS) != 0 || e->comPerfis != 0;
    default:          return 1;
  }
}

static unsigned alternarTagComLimite(unsigned tags, int idx, int limite) {
  unsigned bit;
  int cont = 0, i;
  if (idx < 0 || idx >= DIARIO_TAG_N) return tags;
  bit = 1u << idx;
  if (tags & bit) return tags & ~bit;
  for (i = 0; i < DIARIO_TAG_N; i++) if (tags & (1u << i)) cont++;
  if (cont >= limite) return tags;
  return tags | bit;
}

static int contarTags(unsigned tags) {
  int i, c = 0;
  for (i = 0; i < DIARIO_TAG_N; i++) if (tags & (1u << i)) c++;
  return c;
}

static int noMesAtual(void) { return S.ano == S.anoAtual && S.mes == S.mesAtual; }

static const DiarioEntrada *entradaFoco(void) {
  if (!S.itens || S.nItens <= 0) return NULL;
  int indice = S.muralSel;
  if (indice < 0 || indice >= S.nItens) return NULL;
  return &S.itens[indice];
}

static int paginaCoberta(void) {
  return S.folha != FOLHA_NADA || ilha_modal_aberto() ||
         travaui_foco_espera();
}

// A zona fica guardada para o retorno. As acoes sem mola tambem cedem o foco.
static int focoNaZona(int zona) {
  return S.zona == zona && !paginaCoberta();
}

static int mesmoRegistro(const DiarioEntrada *a, const DiarioEntrada *b) {
  return a && b && a->quando == b->quando &&
         a->temporada == b->temporada && a->episodio == b->episodio &&
         strcmp(a->id, b->id) == 0;
}

typedef struct {
  int id;
  DiarioEntrada *itens;
  int n, cap;
  int nFiltro[DF_N];
  int ano, mes;
} ColetaMes;

static int visitarEntradaMes(const DiarioEntrada *e, void *ctx) {
  ColetaMes *c = (ColetaMes *)ctx;
  int f;
  for (f = 0; f < DF_N; f++) if (filtroCasa(e, f)) c->nFiltro[f]++;
  if (!filtroCasa(e, S.filtro)) return 1;
  if (c->n >= c->cap) {
    int ncap = c->cap ? c->cap * 2 : 32;
    DiarioEntrada *ni = (DiarioEntrada *)realloc(c->itens, (size_t)ncap * sizeof *ni);
    if (!ni) return 0;
    c->itens = ni;
    c->cap = ncap;
  }
  c->itens[c->n++] = *e;
  return 1;
}

static void recarregar(int preservar) {
  ColetaMes c;
  DiarioFiltro fl;
  DiarioEntrada selAnt;
  int tinhaSel = preservar && entradaFoco() != NULL;
  if (tinhaSel) selAnt = *entradaFoco();
  memset(&c, 0, sizeof c);
  c.ano = S.ano;
  c.mes = S.mes;
  memset(&fl, 0, sizeof fl);
  janelaMes(S.ano, S.mes, &fl.de, &fl.ate);
  fl.decrescente = 1;
  diario_percorrer(0, &fl, visitarEntradaMes, &c);

  free(S.itens);
  S.itens = c.itens;
  S.nItens = c.n;
  S.capItens = c.cap;
  memcpy(S.nFiltro, c.nFiltro, sizeof S.nFiltro);
  S.nDiasMes = diasNoMesLocal(S.ano, S.mes);
  if (noMesAtual()) {
    int dm;
    dataDeEpoch(agoraParede(), NULL, NULL, &dm);
    S.diaHoje = dm;
  } else {
    S.diaHoje = 0;
  }

  S.ultGeracao = diario_geracao(0);
  S.ultDono = diario_dono_geracao();
  S.ultPerfil = perfis_ativo();

  int prevSel = S.muralSel;
  S.muralSel = 0;
  if (tinhaSel) {
    int i, achou = 0;
    for (i = 0; i < S.nItens; i++) {
      if (mesmoRegistro(&S.itens[i], &selAnt)) {
        S.muralSel = i;
        achou = 1;
        break;
      }
    }
    if (!achou && S.nItens > 0) {
      int novoSel = prevSel < 0 ? 0 : (prevSel >= S.nItens ? S.nItens - 1 : prevSel);
      S.muralSel = novoSel;
    }
  }
  if (S.muralSel >= S.nItens) S.muralSel = S.nItens > 0 ? S.nItens - 1 : 0;
}

static void nomeParaUi(const DiarioEntrada *e, char *titulo, size_t tt,
                       char *poster, size_t tp) {
  if (titulo && tt) titulo[0] = 0;
  if (poster && tp) poster[0] = 0;
  if (!e) return;
  diario_nome(e->id, titulo, tt, NULL, poster, tp);
  if (poster && tp && !poster[0] && strncmp(e->id, "tt", 2) == 0) {
    snprintf(poster, tp, "https://images.metahub.space/poster/medium/%s/img", e->id);
  }
  if (titulo && tt && !titulo[0])   // o id nunca e texto de tela
    snprintf(titulo, tt, "%s", e->tipo == DIARIO_SERIE || e->temporada || e->episodio
                                 ? i18n("S\xc3\xa9rie") : i18n("Filme"));
}


static void formatarDuracaoCol(int minutos, char *dst, size_t tam) {
  if (minutos < 60) snprintf(dst, tam, i18n("%d min"), minutos);
  else {
    int h = minutos / 60, m = minutos % 60;
    if (m) snprintf(dst, tam, i18n("%d h %d"), h, m);
    else snprintf(dst, tam, i18n("%d h"), h);
  }
}

// --- Acoes e folhas --------------------------------------------------------
static int vinculoEnvio(int destino, int perfil, char *out) {
#ifndef __EMSCRIPTEN__
  if (destino == 0)
    return !trakt_recusada() && trakt_nota_vinculo(perfil, out);
  return simkl_nota_vinculo(perfil, out);
#else
  (void)destino; (void)perfil; (void)out;
  return 0;
#endif
}

static const char *provedorEnvio(int destino) {
  return i18n(destino == 0 ? "Trakt" : "Simkl");
}

static int folhaEnvioAtual(void) {
  return S.folhaDono == diario_dono_geracao() && S.folhaPerfil == perfis_ativo() &&
         nv_perfil_sessao_atual(S.folhaSessao);
}

static int dfVezes(const DiarioEntrada *e, int *qual);
static void dfVezTrocar(int d, int volta);

static void montarAcoesFolha(const DiarioEntrada *e, ListaAcoes *out) {
  out->n = 0;
  if (!e) return;
  if (dfVezes(e, NULL) > 1) out->ids[out->n++] = ACT_EPISODIO;
  if (e->dormiuSeg > 0 && (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS))) {
    out->ids[out->n++] = ACT_RETOMAR;
  }
  if (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL)) {
    out->ids[out->n++] = ACT_NAO_DORMI;
  }
  out->ids[out->n++] = ACT_DATA;
  out->ids[out->n++] = ACT_NOTA;
  out->ids[out->n++] = ACT_DETALHES;
  if (e->nota10 && !strncmp(e->id, "tt", 2) && folhaEnvioAtual()) {
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    int perfil = S.folhaPerfil;
    if (vinculoEnvio(0, perfil, vinculo)) out->ids[out->n++] = ACT_ENVIAR_TRAKT;
    if (!(e->tipo == DIARIO_SERIE && e->episodio > 0) &&
        vinculoEnvio(1, perfil, vinculo)) out->ids[out->n++] = ACT_ENVIAR_SIMKL;
  }
  out->ids[out->n++] = ACT_APAGAR;
}

static void fecharFolha(void) {
  if (S.folha == FOLHA_NADA) return;
  S.folha = FOLHA_NADA;
  cancelarEnvio();
  ponteiro_ocultar();
}

static void consultarSync(DiarioNuvemStatus *st, char *coS, size_t coN,
                          char *trS, size_t trN, char *siS, size_t siN,
                          int *coErr, int *trErr, int *siErr,
                          int *semConn, int *semConta);

static void abrirFolha(int qual) {
  const DiarioEntrada *e = entradaFoco();
  if (qual != FOLHA_SYNC && qual != FOLHA_DIAS && !e) return;
  S.folha = qual;
  S.folhaVisivel = qual;
  if (e) S.folhaEnt = *e;
  else memset(&S.folhaEnt, 0, sizeof S.folhaEnt);
  S.folhaDono = S.ultDono;
  S.folhaPerfil = S.ultPerfil;
  S.folhaSessao = nv_perfil_sessao_ler();

  S.notaLinha = 0;
  S.notaCol = e && e->nota10 <= 10 ? (int)e->nota10 : 0;
  S.acaoLinha = 0;
  cancelarEnvio();
  S.syncFoco = 0;
  if (qual == FOLHA_SYNC) {
    DiarioNuvemStatus st;
    char coS[128], trS[96], siS[96];
    int coErr, trErr, siErr, semConn, semConta;
    consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                  &coErr, &trErr, &siErr, &semConn, &semConta);
    // D-13 mantém o foco em Sincronizar agora durante o envio. Só a falta
    // de uma fonte conectada transfere o foco inicial para o Cofre.
    S.syncFoco = !semConta && semConn && st.disponivel;
  }
  ponteiro_ocultar();
}

static void pedirDetalhes(const DiarioEntrada *e) {
  if (!e || !e->id[0]) return;
  snprintf(S.titId, sizeof S.titId, "%s", e->id);
  S.titTipo = e->tipo ? e->tipo : DIARIO_FILME;
  S.pediuTitulo = 1;
  ponteiro_ocultar();
}

static void pedirRetomar(const DiarioEntrada *e) {
  if (!e || !e->id[0] || e->dormiuSeg <= 0) return;
  snprintf(S.retId, sizeof S.retId, "%s", e->id);
  S.retT = e->temporada;
  S.retE = e->episodio;
  S.retSeg = e->dormiuSeg;
  S.retDur = e->durSeg;
  S.pediuRetomar = 1;
  fecharFolha();
}

static int pediuTocar;                  // Assistir de novo: o episodio vai em retT/retE
static void pedirTocar(const DiarioEntrada *e) {
  if (!e || !e->id[0]) return;
  snprintf(S.titId, sizeof S.titId, "%s", e->id);
  S.retT = e->temporada;
  S.retE = e->episodio;
  pediuTocar = 1;
  ponteiro_ocultar();
}

static void sincronizarFolhaEntrada(void) {
  const DiarioEntrada *e = entradaFoco();
  if (e && !strcmp(e->id, S.folhaEnt.id) &&
      e->temporada == S.folhaEnt.temporada &&
      e->episodio == S.folhaEnt.episodio) {
    S.folhaEnt = *e;
  }
}

static void avisarPendenteFolha(void) {
  // Edicao duravel no journal mas ainda nao aplicada: nem recusa nem fato
  // consumado — o replay aplica e o recarregar do ouvinte atualiza a tela.
  ilha_avisar("diario:pendente", ILHA_INFO, "aj_refresh-cw", i18n("Na fila"), 3000u, 0);
}

static void avisarRecusaFolha(int apagar) {
  ilha_avisar("diario:recusa", ILHA_ERRO, "aj_triangle-alert",
              i18n(apagar ? "Não foi possível apagar"
                          : "Não foi possível salvar. O valor anterior foi mantido."),
              6000u, 0);
}

static void definirNotaEntrada(int nota10) {
  if (nota10 < 0) nota10 = 0;
  if (nota10 > 10) nota10 = 10;
  { int rNota = diario_definir_nota(0, S.folhaEnt.id, S.folhaEnt.temporada,
                          S.folhaEnt.episodio, S.folhaEnt.quando, nota10);
  if (rNota == 2) { avisarPendenteFolha(); return; }
  if (rNota == 1) {
    char idNota[64];
    int ehEp = S.folhaEnt.tipo == DIARIO_SERIE && S.folhaEnt.episodio > 0;
    S.folhaEnt.nota10 = (unsigned char)nota10;
    if (!ehEp) diario_avaliar(0, S.folhaEnt.id, S.folhaEnt.tipo, nota10);
    if (ehEp) snprintf(idNota, sizeof idNota, "%s:%d:%d", S.folhaEnt.id, S.folhaEnt.temporada, S.folhaEnt.episodio);
    else snprintf(idNota, sizeof idNota, "%s", S.folhaEnt.id);
    if (reacao_nota_sincronizar) reacao_nota_sincronizar(idNota, nota10);
    // o envio aos provedores e despachado pelo proprio Diario na edicao
    // aceita — intencao e edicao no mesmo registro duravel (ver diario.h)
    recarregar(1);
    sincronizarFolhaEntrada();
  } else {
    avisarRecusaFolha(0);
  } }
}

static void alternarCoracaoEntrada(void) {
  unsigned tem = (S.folhaEnt.flags & DIARIO_F_CORACAO) != 0;
  { int rCor = diario_definir_flags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                           S.folhaEnt.episodio, S.folhaEnt.quando,
                           tem ? 0u : DIARIO_F_CORACAO,
                           tem ? DIARIO_F_CORACAO : 0u);
  if (rCor == 2) { avisarPendenteFolha(); return; }
  if (rCor == 1) {
    recarregar(1);
    sincronizarFolhaEntrada();
  } else {
    avisarRecusaFolha(0);
  } }
}

static void alternarTagEntrada(int tagIdx) {
  unsigned novas = alternarTagComLimite(S.folhaEnt.tags, tagIdx, TAG_LIMITE);
  if (novas == (unsigned)S.folhaEnt.tags) return;
  { int rTag = diario_definir_tags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                          S.folhaEnt.episodio, S.folhaEnt.quando, novas);
  if (rTag == 2) { avisarPendenteFolha(); return; }
  if (rTag == 1) {
    S.folhaEnt.tags = (unsigned short)novas;
    recarregar(1);
    sincronizarFolhaEntrada();
  } else {
    avisarRecusaFolha(0);
  } }
}

static int podeMudarDataMais(const DiarioEntrada *e) {
  return e && e->quando > 0 && e->quando + 86400LL <= agoraParede();
}

static void mudarDataEntrada(int deltaDias) {
  long long novo = S.folhaEnt.quando + (long long)deltaDias * 86400LL;
  int aNovo, mNovo, i;
  if (deltaDias > 0 && !podeMudarDataMais(&S.folhaEnt)) return;
  if (novo <= 0) return;
  { int rData = diario_definir_data(0, S.folhaEnt.id, S.folhaEnt.temporada,
                           S.folhaEnt.episodio, S.folhaEnt.quando, novo);
  if (rData == 2) { avisarPendenteFolha(); return; }
  if (!rData) {
    avisarRecusaFolha(0);
    return;
  } }
  S.folhaEnt.quando = novo;
  S.folhaEnt.flags &= (unsigned short)~DIARIO_F_DATA_APROX;
  dataDeEpoch(novo, &aNovo, &mNovo, NULL);
  if (aNovo > 0 && mNovo >= 1 && mNovo <= 12) { S.ano = aNovo; S.mes = mNovo; }
  recarregar(0);
  for (i = 0; i < S.nItens; i++) {
    if (mesmoRegistro(&S.itens[i], &S.folhaEnt)) {
      S.muralSel = i;
      S.folhaEnt = S.itens[i];
      break;
    }
  }
  // Noutro dia a vez pode ficar sozinha e a linha Episodio sai: o foco segue na Data.
  ListaAcoes la;
  montarAcoesFolha(&S.folhaEnt, &la);
  for (i = 0; i < la.n; i++) if (la.ids[i] == ACT_DATA) S.acaoLinha = i;
}

static void limparSonoEntrada(void) {
  unsigned mask = DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL;
  { int rSono = diario_definir_flags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                            S.folhaEnt.episodio, S.folhaEnt.quando, 0u, mask);
  if (rSono == 2) { avisarPendenteFolha(); return; }
  if (!rSono) {
    avisarRecusaFolha(0);
    return;
  } }
  recarregar(1);
  if (S.filtro == DF_SONO) { fecharFolha(); return; }
  sincronizarFolhaEntrada();
  ListaAcoes la;
  montarAcoesFolha(&S.folhaEnt, &la);
  S.acaoLinha = 0;
  (void)la;
}

static void apagarEntradaDiario(void) {
  int prevSel = S.muralSel;
  if (!diario_apagar(0, S.folhaEnt.id, S.folhaEnt.temporada,
                      S.folhaEnt.episodio, S.folhaEnt.quando)) {
    avisarRecusaFolha(1);
    return;
  }
  recarregar(0);
  fecharFolha();
  // A vizinha da direita fica com o foco; sem nenhuma, os botoes do mes vazio.
  S.muralSel = prevSel < 0 ? 0 : prevSel >= S.nItens ? (S.nItens > 0 ? S.nItens - 1 : 0) : prevSel;
  S.zona = Z_MURAL;
  S.focoIdx = 0;
}

// --- Superficie Vidro / Solido e Botoes ------------------------------------
// Superficie de repouso que cede ao acento, e a mesma linha nas duas tintas.
static void fundoFoco(GfxRect r, unsigned repouso, float f, float a) {
  if (f < 0.995f) corTok(r, 0.5f, repouso, a * (1.0f - f));
  if (f > 0.005f) plrui_pilula_foco(r, a * f);
}
static uint32_t tintaSobreFoco(void) { return ajustes_tinta_foco() < 128 ? NV_C_OSK_FOCUS_INK : NV_C_ACCENT_INK; }
static void escreverFoco(TxtEstilo e, const char *s, uint32_t repouso, float f, float x, float y, float w, float a) {
  if (f < 0.995f) escreverTokBruta(e, s, repouso, x, y, w, a * (1.0f - f));
  if (f > 0.005f) escreverTokBruta(e, s, tintaSobreFoco(), x, y, w, a * f);
}
static void desenharChip(GfxRect r, const char *rot, const char *ico,
                         float f, float ajuste, float af) {
  fundoFoco(r, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, f, af);
  float ink = anim_mistura(243.0f, f > 0.0f ? (float)ajustes_tinta_foco() : 243.0f, f) / 255.0f;
  float cx = r.x + DU_CHIP_PAD + ajuste;
  if (ico && ico[0]) {
    gfx_icone((GfxRect){ cx, r.y + (r.h - DU_CHIP_ICON) * .5f, DU_CHIP_ICON, DU_CHIP_ICON }, ico, ink, ink, ink, af);
    cx += DU_CHIP_ICON + DU_CHIP_GAP;
  }
  escreverFoco(papelBodyL(), rot, NV_C_GLASS_FG, f, cx, r.y + (r.h - NV_R_PANEL) * .5f, r.w - (cx - r.x) - 16.0f, af);
}

static float largChip(const char *rot, const char *ico) {
  float w = DU_CHIP_PAD + NV_R_PANEL_LG + (float)txt_largura_familia(papelBodyL(), rot, txt_fonte_interface());
  if (ico && ico[0]) w += DU_CHIP_ICON + DU_CHIP_GAP;
  return w < 110.0f ? 110.0f : w;
}

// --- Desenho: Principal (D-01, D-02, D-04, D-05, D-06, D-07) ----------------
static void ptrFecharFolha(int a, int b) { (void)a; (void)b; fecharFolha(); }

static void consultarSync(DiarioNuvemStatus *st, char *coS, size_t coN,
                          char *trS, size_t trN, char *siS, size_t siN,
                          int *coErr, int *trErr, int *siErr,
                          int *semConn, int *semConta) {
  memset(st, 0, sizeof *st);
  diarionuvem_status(st);
  *coErr = *trErr = *siErr = 0;

#ifdef NV_DIARIOUI_TEST
  if (S.syncSimAtivo) {
    int tot = diario_n(0);
    st->disponivel = S.syncSimDisp;
    st->ligado = S.syncSimLigado;
    st->sincronizando = S.syncSimCofreSync;
    st->erro = S.syncSimCofreErr;
    st->pendentes = S.syncSimPend;
    if (!st->disponivel) snprintf(coS, coN, "%s", i18n("Indisponível · precisa de conta Nuvio"));
    else if (!st->ligado) {
      snprintf(coS, coN, "%s", i18n("Desligado · o Diário fica só nesta TV"));
    } else if (st->erro) {
      *coErr = 1;
      if (st->pendentes > 0) snprintf(coS, coN, i18n("Erro · %d pendentes"), st->pendentes);
      else snprintf(coS, coN, "%s", i18n("Erro"));
    } else if (st->sincronizando) {
      if (st->pendentes > 0) snprintf(coS, coN, i18n("Sincronizando… · %d pendentes"), st->pendentes);
      else snprintf(coS, coN, "%s", i18n("Sincronizando…"));
    } else {
      snprintf(coS, coN, i18n("Em dia · %d registros na sua conta"), tot);
    }
    snprintf(trS, trN, "%s", S.syncSimTraktMsg[0] ? S.syncSimTraktMsg : i18n("Desconectado"));
    *trErr = S.syncSimTraktErr;
    snprintf(siS, siN, "%s", S.syncSimSimklMsg[0] ? S.syncSimSimklMsg : i18n("Desconectado"));
    *siErr = S.syncSimSimklErr;
    int sc = (!st->disponivel && !S.syncSimTraktAtivo && !S.syncSimSimklAtivo);
    int sn = ((!st->disponivel || !st->ligado) && !S.syncSimTraktAtivo && !S.syncSimSimklAtivo);
    if (semConta) *semConta = sc;
    if (semConn) *semConn = sn;
    return;
  }
#endif

  if (!st->disponivel) {
    snprintf(coS, coN, "%s", i18n("Indisponível · precisa de conta Nuvio"));
  } else if (!st->ligado) {
    snprintf(coS, coN, "%s", i18n("Desligado · o Diário fica só nesta TV"));
  } else if (st->erro) {
    *coErr = 1;
    if (st->pendentes > 0) snprintf(coS, coN, i18n("Erro · %d pendentes"), st->pendentes);
    else snprintf(coS, coN, "%s", i18n("Erro"));
  } else if (st->sincronizando) {
    if (st->pendentes > 0) snprintf(coS, coN, i18n("Sincronizando… · %d pendentes"), st->pendentes);
    else snprintf(coS, coN, "%s", i18n("Sincronizando…"));
  } else {
    snprintf(coS, coN, i18n("Em dia · %d registros na sua conta"), diario_n(0));
  }

  if (trakt_ativo()) {
    if (trakt_recusada() || trakt_sessao_e_morta()) {
      *trErr = 1;
      snprintf(trS, trN, "%s", i18n("Erro · sua sessão do Trakt expirou"));
    } else {
      const char *status = i18n("Conectado");
#ifndef __EMSCRIPTEN__
      char vinculo[DIARIO_PROV_VINCULO_TAM];
      if (!trakt_nota_vinculo(perfis_ativo(), vinculo))
        status = i18n("Para enviar novas notas, reconecte em Ajustes");
#endif
      snprintf(trS, trN, "%s", status);
    }
  } else if (trakt_aguardando()) snprintf(trS, trN, "%s", i18n("Sincronizando…"));
  else snprintf(trS, trN, "%s", i18n("Desconectado"));

  if (simkl_ativo()) {
    const char *status = i18n("Conectado");
#ifndef __EMSCRIPTEN__
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    if (!simkl_nota_vinculo(perfis_ativo(), vinculo))
      status = i18n("Para enviar novas notas, reconecte em Ajustes");
#endif
    snprintf(siS, siN, "%s", status);
  } else if (simkl_aguardando()) snprintf(siS, siN, "%s", i18n("Sincronizando…"));
  else snprintf(siS, siN, "%s", i18n("Desconectado"));

  if (semConta) *semConta = (!st->disponivel && !trakt_ativo() && !simkl_ativo());
  if (semConn) *semConn = ((!st->disponivel || !st->ligado) && !trakt_ativo() && !simkl_ativo());
}

// G08: ha uma fonte ligada, mas a TV esta sem rede. A folha vira uma pergunta
// curta. Sem fonte ligada a rede nao muda nada: D-11 (Entrar) continua valendo,
// e a conta com o Cofre desligado mantem a folha com o interruptor.
static int syncSemRede(int semConn) {
#ifdef NV_DIARIOUI_TEST
  if (S.syncSimAtivo) return S.syncSimOffline && !semConn;
#endif
  return !semConn && rede_saude_offline();
}
static int syncDisponivel(void) {
  DiarioNuvemStatus st;
  char coS[128], trS[96], siS[96];
  int coErr, trErr, siErr, semConn, semConta;
  consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                &coErr, &trErr, &siErr, &semConn, &semConta);
  return !semConta && !semConn && !st.sincronizando;
}

// A reserva pertence à origem real neste quadro. Não há outro alvo de
// ponteiro, nem desenho se a tela, o titular ou o foco tiverem mudado.
static int focoAcoesNaTrava(void) {
  return S.aberto && S.folhaVisivel == FOLHA_NADA && S.ultPerfil == perfis_ativo() &&
         S.ultDono == diario_dono_geracao() && focoNaZona(Z_ACOES) &&
         S.focoIdx == 3 && travaui_foco_origem();
}

void diarioui_desenhar_foco_trava(void) {
  if (!S.focoTravaPendente) return;
  S.focoTravaPendente = 0;
  if (S.focoTravaQuadro != gfx_quadro_n || !focoAcoesNaTrava()) return;

  GfxRect r = S.focoTravaRect;
  float blur = NV_TXT_LABEL_SIZE, dy = NV_SP_BUTTONS * .5f;
  gfx_rect((GfxRect){ r.x - blur, r.y + dy - blur, r.w + 2 * blur, r.h + 2 * blur },
           0, GFX_SOMBRA, 1.f, 0, 0, .5f, 0, 0, 0, .36f);
  corTok(r, .5f, NV_C_HOME21_C_F4F5F7FF, 1.f);
  TxtLinha rot = txt_linha_corta_bruta(TXT_VOD_22B, i18n("Opções"),
                                       GFX_TOK_BYTES(NV_C_GLASS_BG), 255,
                                       r.w - DU_CHIP_ICON - DU_CHIP_GAP - 2 * NV_R_COMPACT);
  float x = r.x + (r.w - DU_CHIP_ICON - DU_CHIP_GAP - rot.w) * .5f;
  gfx_icone((GfxRect){ x, r.y + (r.h - DU_CHIP_ICON) * .5f, DU_CHIP_ICON, DU_CHIP_ICON },
            "aj_ellipsis", GFX_TOK_RGB(NV_C_GLASS_BG), 1.f);
  txt_desenhar_alpha(rot, x + DU_CHIP_ICON + DU_CHIP_GAP, r.y + (r.h - rot.h) * .5f, 1.f);
}

// So o texto apaga na troca de registro. A arte antiga fica ate a nova estar pronta, e
// a nova sobe por cima dela: o quadro grande nunca passa por vazio.
static void clickNota(int val, int b) { (void)b; S.notaLinha = 0; S.notaCol = val; definirNotaEntrada(val); }
static void clickCoracao(int u, int b) { (void)u; (void)b; S.notaLinha = 1; alternarCoracaoEntrada(); }
static void clickTag(int t, int b) { (void)b; alternarTagEntrada(t); }

static void *lerContaEnvio(void *ctx) {
  EnvioContaJob *job = ctx;
  char conta[sizeof envioNota.conta] = "";
  int ok = job->destino == 0
    ? trakt_nota_conta(job->perfil, job->vinculo, conta, sizeof conta)
    : simkl_nota_conta(job->perfil, job->vinculo, conta, sizeof conta);
  pthread_mutex_lock(&envioTrava);
  if (envioNota.seq == job->seq) {
    if (ok) {
      snprintf(envioNota.conta, sizeof envioNota.conta, "%s", conta);
      envioNota.estado = 2;
    } else {
      envioNota.conta[0] = 0;
      envioNota.estado = 0;
    }
  }
  pthread_mutex_unlock(&envioTrava);
  memset(conta, 0, sizeof conta);
  memset(job, 0, sizeof *job);
  free(job);
  return NULL;
}

static void abrirEnvio(int destino) {
  pthread_t fio;
  char vinculo[DIARIO_PROV_VINCULO_TAM];
  if (!folhaEnvioAtual() || !vinculoEnvio(destino, S.folhaPerfil, vinculo)) return;
  EnvioContaJob *job = calloc(1, sizeof *job);
  if (!job) return;
  pthread_mutex_lock(&envioTrava);
  if (++envioNota.seq == 0) envioNota.seq = 1;
  unsigned seq = envioNota.seq;
  envioNota.estado = 1;
  envioNota.perfil = S.folhaPerfil;
  envioNota.destino = destino;
  envioNota.dono = S.folhaDono;
  envioNota.sessao = S.folhaSessao;
  envioNota.nota = S.folhaEnt;
  snprintf(envioNota.vinculo, sizeof envioNota.vinculo, "%s", vinculo);
  envioNota.conta[0] = 0;
  job->seq = seq;
  job->destino = destino;
  job->perfil = S.folhaPerfil;
  snprintf(job->vinculo, sizeof job->vinculo, "%s", vinculo);
  pthread_mutex_unlock(&envioTrava);
  S.envioAberto = 1;
  S.envioFoco = S.envioVisto = 0;
  if (pthread_create(&fio, NULL, lerContaEnvio, job) == 0) {
    pthread_detach(fio);
  } else {
    memset(job, 0, sizeof *job);
    free(job);
    pthread_mutex_lock(&envioTrava);
    if (envioNota.seq == seq) envioNota.estado = 0;
    pthread_mutex_unlock(&envioTrava);
  }
  ponteiro_ocultar();
}

static int envioContaValida(int destino, int perfil, unsigned dono,
                            NvPerfilSessao sessao, const char *vinculo) {
  char atual[DIARIO_PROV_VINCULO_TAM];
  return perfil == perfis_ativo() && nv_perfil_sessao_atual(sessao) &&
         dono == diario_dono_geracao() &&
         vinculoEnvio(destino, perfil, atual) &&
         !strcmp(atual, vinculo);
}

static void clickEnvio(int enviar, int b) {
  (void)b;
  if (!S.envioAberto) return;
  if (enviar) {
    int estado, destino, perfil;
    unsigned dono;
    NvPerfilSessao sessao;
    DiarioEntrada nota;
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    pthread_mutex_lock(&envioTrava);
    estado = envioNota.estado;
    destino = envioNota.destino;
    perfil = envioNota.perfil;
    dono = envioNota.dono;
    sessao = envioNota.sessao;
    nota = envioNota.nota;
    snprintf(vinculo, sizeof vinculo, "%s", envioNota.vinculo);
    pthread_mutex_unlock(&envioTrava);
    if (!S.envioVisto || estado != 2 ||
        !envioContaValida(destino, perfil, dono, sessao, vinculo)) return;
    int r = diario_provedor_confirmar(destino, perfil, dono, &nota, vinculo);
    if (r == 1) {
      char msg[96];
      snprintf(msg, sizeof msg, "%s · %s", provedorEnvio(destino), i18n("Na fila"));
      ilha_avisar("diario:envio", ILHA_INFO, "aj_refresh-cw", msg, 3000u, 0);
    } else if (r == 2) {
      char msg[96];
      snprintf(msg, sizeof msg, "%s · %s", provedorEnvio(destino), i18n("Confirmado"));
      ilha_avisar("diario:envio", ILHA_OK, "aj_check", msg, 3000u, 0);
    } else {
      ilha_avisar("diario:envio", ILHA_ERRO, "aj_triangle-alert",
                  i18n("Não foi possível confirmar agora."), 6000u, 0);
    }
  }
  cancelarEnvio();
  ponteiro_ocultar();
}

static void desenharConfirmarEnvio(float x, float y, float w, float a, int ptr) {
  char texto[160], valor[96], contaBuf[sizeof envioNota.conta];
  char vinculo[DIARIO_PROV_VINCULO_TAM];
  int estado, destino, perfil, nota10;
  unsigned dono;
  NvPerfilSessao sessao;
  pthread_mutex_lock(&envioTrava);
  estado = envioNota.estado;
  destino = envioNota.destino;
  perfil = envioNota.perfil;
  dono = envioNota.dono;
  sessao = envioNota.sessao;
  nota10 = envioNota.nota.nota10;
  snprintf(vinculo, sizeof vinculo, "%s", envioNota.vinculo);
  snprintf(contaBuf, sizeof contaBuf, "%s", envioNota.conta);
  pthread_mutex_unlock(&envioTrava);

  int pronto = estado == 2 && envioContaValida(destino, perfil, dono, sessao, vinculo);
  if (pronto && txt_largura_familia(papelBodyL(), contaBuf, txt_fonte_interface()) > w)
    pronto = 0;  // Uma conta cortada nao serve para pedir consentimento.
  const char *conta = pronto ? contaBuf : estado == 1 ? i18n("Carregando…")
                                        : i18n("Não foi possível confirmar agora.");
  if (!pronto) S.envioFoco = 0;
  snprintf(texto, sizeof texto, "%s · %s", i18n("Conta"), provedorEnvio(destino));
  snprintf(valor, sizeof valor, "%s %d / 10", i18n("Nota"), nota10);
  escreverTokBruta(papelCap(), texto, NV_C_GLASS_FG_45, x, y, w, a);
  escreverTokBruta(papelBodyL(), conta, NV_C_GLASS_FG, x, y + 30.0f, w, a);
  escreverTokBruta(papelBody(), valor, NV_C_GLASS_FG, x, y + 74.0f, w, a);

  const char *cancelar = "Cancelar", *enviar = "Enviar";
  float wc = modal21_botao_largura(cancelar, NULL), we = modal21_botao_largura(enviar, NULL);
  GfxRect bc = { x, y + 144.0f, wc, MODAL21_BOTAO_H };
  GfxRect be = { x + wc + MODAL21_BOTAO_GAP, bc.y, we, bc.h };
  modal21_botao(bc, cancelar, NULL, S.envioFoco == 0 || !pronto, MODAL21_BTN_NORMAL, a);
  modal21_botao(be, enviar, NULL, S.envioFoco == 1 && pronto,
                pronto ? MODAL21_BTN_NORMAL : MODAL21_BTN_DESABILITADO, a);
  S.envioVisto = pronto && ptr;
  if (ptr) {
    ponteiro_alvo(bc.x, bc.y, bc.w, bc.h, NULL, clickEnvio, 0, 0);
    if (pronto) ponteiro_alvo(be.x, be.y, be.w, be.h, NULL, clickEnvio, 1, 0);
  }
}

static void clickAcaoItem(int act, int b) {
  (void)b;
  if (act == ACT_EPISODIO) dfVezTrocar(1, 1);
  else if (act == ACT_DATA) mudarDataEntrada(-1);
  else if (act == ACT_RETOMAR) pedirRetomar(&S.folhaEnt);
  else if (act == ACT_NAO_DORMI) limparSonoEntrada();
  else if (act == ACT_APAGAR) apagarEntradaDiario();
  else if (act == ACT_NOTA) { S.folha = S.folhaVisivel = FOLHA_NOTA; S.notaLinha = 0; S.notaCol = S.folhaEnt.nota10; }
  else if (act == ACT_DETALHES) { pedirDetalhes(&S.folhaEnt); fecharFolha(); }
  else if (act == ACT_ENVIAR_TRAKT || act == ACT_ENVIAR_SIMKL)
    abrirEnvio(act == ACT_ENVIAR_SIMKL);
}

static void clickSyncBtn(int entrar, int b) {
  (void)b;
  if (S.folha != FOLHA_SYNC || !folhaEnvioAtual()) return;
  if (entrar) {
    S.pediuLogin = 1;
    fecharFolha();
  } else if (syncDisponivel()) {
    // O envio pode ter começado depois que o ponteiro recebeu o alvo.
    diarionuvem_sincronizar_agora();
    S.pediuSync = 1;
    fecharFolha();
  }
}

static void alternarCofre(const DiarioNuvemStatus *st) {
  if (S.folha != FOLHA_SYNC || !folhaEnvioAtual() || !st->disponivel || st->sincronizando) return;
  if (st->ligado) {
    // G07 precisa da Ilha visível. Só a confirmação nela pode apagar a cópia.
    fecharFolha();
    diarionuvem_pedir_desligar();
  } else {
    diarionuvem_definir(1);
  }
}

static void clickCofreSwitch(int a, int b) {
  (void)a; (void)b;
  if (S.folha != FOLHA_SYNC) return;
  DiarioNuvemStatus st;
  memset(&st, 0, sizeof st);
  diarionuvem_status(&st);
  alternarCofre(&st);
}

// Frase + "Ultima sincronizacao": o corpo do G08. Devolve a altura; com a = 0
// so mede (as linhas vem do cache de texto).
static float corpoSemRede(float x, float y, float w, float a) {
  const char *frase = i18n("A sincroniza\xc3\xa7\xc3\xa3o fica indispon\xc3\xadvel enquanto a TV est\xc3\xa1 offline. Seu Di\xc3\xa1rio continua salvando aqui.");
  float h = txt_bloco_corta_bruto(papelBodyL(), frase, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 29.0f,
                                  a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  DiarioNuvemStatus st;
  memset(&st, 0, sizeof st);
  diarionuvem_status(&st);
#ifdef NV_DIARIOUI_TEST
  if (S.syncSimAtivo) st.ultimaSync = S.syncSimUltima;
#endif
  if (st.ultimaSync > 0) {
    char hora[16], frs[160];
    time_t t = (time_t)st.ultimaSync, ag = time(NULL);
    struct tm a1, b1;
    hora_tela_t(hora, sizeof hora, t);
    int temT = localtime_r(&t, &a1) != NULL, temA = localtime_r(&ag, &b1) != NULL;
    if (temT && temA && a1.tm_year == b1.tm_year && a1.tm_yday == b1.tm_yday)
      snprintf(frs, sizeof frs, i18n("\xc3\x9altima sincroniza\xc3\xa7\xc3\xa3o hoje \xc3\xa0s %s"), hora);
    else {
      char dia[32];
      idioma_data_curta(ajustes_idioma(), temT ? a1.tm_mday : 1,
                        idioma_mes_curto(ajustes_idioma(), temT ? a1.tm_mon : 0), 0, dia, sizeof dia);
      snprintf(frs, sizeof frs, i18n("\xc3\x9altima sincroniza\xc3\xa7\xc3\xa3o em %s"), dia);
    }
    escreverTokBruta(papelCap(), frs, NV_C_GLASS_FG_88, x, y + h + 24.0f, w, a);
    h += 24.0f + 22.0f;
  }
  return h;
}
#include "diariofita.inc"

// --- Eventos e teclado -----------------------------------------------------
static void eventoFolha(SDL_Keycode k, int ok, int voltar) {
  if (S.folha == FOLHA_ACOES && S.envioAberto) {
    if (voltar) clickEnvio(0, 0);
    else if (k == SDLK_LEFT) S.envioFoco = 0;
    else if (k == SDLK_RIGHT && S.envioVisto) S.envioFoco = 1;
    else if (ok) clickEnvio(S.envioFoco, 0);
    return;
  }
  if (voltar) { fecharFolha(); return; }
  if (S.folha == FOLHA_DIAS) { dfDiasEvento(k, ok); return; }

  if (S.folha == FOLHA_NOTA) {
    // 0 a escada da nota, 1..3 as tags, 4 os dois botoes.
    int dx = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0, dy = k == SDLK_DOWN ? 1 : k == SDLK_UP ? -1 : 0;
    int cols = S.notaLinha == 0 ? 11 : S.notaLinha == 4 ? 2 : TAG_COLS;
    if (dx) { if (S.notaCol + dx >= 0 && S.notaCol + dx < cols) S.notaCol += dx; }
    else if (dy || (ok && S.notaLinha == 0)) {
      if (S.notaLinha + dy < 0) return;
      // Sair da escada ja guarda a nota: ninguem perde o que escolheu.
      if (S.notaLinha == 0 && S.notaCol != S.folhaEnt.nota10) definirNotaEntrada(S.notaCol);
      if (ok) dy = 1;
      if (S.notaLinha + dy > 4) return;
      if (S.notaLinha == 0) S.notaCol = 0;
      S.notaLinha += dy;
      if (S.notaLinha == 0) S.notaCol = S.folhaEnt.nota10;
      else if (S.notaLinha == 4 && S.notaCol > 1) S.notaCol = 1;
    } else if (ok && S.notaLinha == 4) { if (S.notaCol) alternarCoracaoEntrada(); else fecharFolha(); }
    else if (ok) alternarTagEntrada((S.notaLinha - 1) * TAG_COLS + S.notaCol);
    return;
  }

  if (S.folha == FOLHA_ACOES) {
    ListaAcoes la;
    montarAcoesFolha(&S.folhaEnt, &la);
    if (la.n <= 0) return;
    if (S.acaoLinha < 0) S.acaoLinha = 0;
    if (S.acaoLinha >= la.n) S.acaoLinha = la.n - 1;
    int id = la.ids[S.acaoLinha];
    if (k == SDLK_UP && S.acaoLinha > 0) S.acaoLinha--;
    else if (k == SDLK_DOWN && S.acaoLinha + 1 < la.n) S.acaoLinha++;
    else if (id == ACT_EPISODIO && (k == SDLK_LEFT || k == SDLK_RIGHT)) dfVezTrocar(k == SDLK_RIGHT ? 1 : -1, 0);
    else if (id == ACT_DATA && k == SDLK_LEFT) mudarDataEntrada(-1);
    else if (id == ACT_DATA && k == SDLK_RIGHT) mudarDataEntrada(1);
    else if (ok) clickAcaoItem(id, 0);
    return;
  }

  if (S.folha == FOLHA_SYNC) {
    DiarioNuvemStatus st;
    char coS[128], trS[128], siS[128];
    int coErr, trErr, siErr, semConn, semConta;
    consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                  &coErr, &trErr, &siErr, &semConn, &semConta);
    if (syncSemRede(semConn)) {   // G08: so Fechar responde
      if (ok) fecharFolha();
    } else if (semConta) {
      S.syncFoco = 0;
      if (ok) { S.pediuLogin = 1; fecharFolha(); }
    } else if (semConn) {
      S.syncFoco = st.disponivel ? 1 : 0;
      if (ok) alternarCofre(&st);
    } else {
      if (k == SDLK_UP && st.disponivel) S.syncFoco = 1;
      else if (k == SDLK_DOWN) S.syncFoco = 0;
      else if (ok) {
        if (S.syncFoco == 1 && st.disponivel) {
          alternarCofre(&st);
        } else if (!st.sincronizando) {
          diarionuvem_sincronizar_agora();
          S.pediuSync = 1;
          fecharFolha();
        }
      }
    }
  }
}

// --- Ciclo de vida e API publica --------------------------------------------
void diarioui_abrir_mes(int ano, int mes) {
  int aH, mH;
  dataDeEpoch(agoraParede(), &aH, &mH, NULL);
  S.anoAtual = aH; S.mesAtual = mH;
  S.ano = (ano >= 2000 && ano <= aH) ? ano : aH;
  S.mes = (mes >= 1 && mes <= 12) ? mes : mH;
  if (S.ano == S.anoAtual && S.mes > S.mesAtual) S.mes = S.mesAtual;
  S.aberto = 1;
  S.querSair = S.pediuRelogio = S.pediuTitulo = S.pediuRetomar = S.pediuSync = S.pediuLogin = 0;
  S.filtro = DF_TUDO;
  S.muralSel = 0;
  S.folha = FOLHA_NADA;
  S.folhaVisivel = FOLHA_NADA;
  recarregar(0);
  dfRecarregar(0);
  D.folha.x = D.folha.v = D.folha.alvo = 0;
  D.doPerfil = D.pediuBusca = 0;
  S.zona = Z_MURAL;
  S.focoIdx = 0;
  ponteiro_ocultar();
}

void diarioui_abrir(void) {
  int aH, mH;
  dataDeEpoch(agoraParede(), &aH, &mH, NULL);
  diarioui_abrir_mes(aH, mH);
}

// Vindo do Perfil: os cartazes partem da fita de la, no mesmo lugar da tela.
void diarioui_do_perfil(void) {
  D.doPerfil = !ajustes_animacoes_reduzidas_usuario();
  D.vivos = 0;
  S.entrada = 1.0f;
}

void diarioui_fechar(void) {
  cancelarEnvio();
  S.aberto = 0;
  S.focoTravaPendente = 0;
  S.folha = FOLHA_NADA;
  S.folhaVisivel = FOLHA_NADA;
  free(S.itens);
  S.itens = NULL;
  S.nItens = S.capItens = 0;
}

int diarioui_aberto(void) { return S.aberto; }
int diarioui_cobre_ilha(void) {
  return (S.aberto || S.entrada > 0.002f) && S.folha == FOLHA_SYNC;
}
int diarioui_quer_sair(void) { int r = S.querSair; S.querSair = 0; return r; }
int diarioui_pediu_relogio(void) { int r = S.pediuRelogio; S.pediuRelogio = 0; return r; }
int diarioui_pediu_sync(void) { int r = S.pediuSync; S.pediuSync = 0; return r; }
int diarioui_pediu_login(void) { int r = S.pediuLogin; S.pediuLogin = 0; return r; }

int diarioui_pediu_titulo(char *id, size_t tam, char *tipo) {
  if (!S.pediuTitulo) return 0;
  if (id && tam) snprintf(id, tam, "%s", S.titId);
  if (tipo) *tipo = S.titTipo;
  S.pediuTitulo = 0;
  return 1;
}

int diarioui_pediu_tocar(char *id, size_t tam, int *t, int *e) {
  if (!pediuTocar) return 0;
  pediuTocar = 0;
  snprintf(id, tam, "%s", S.titId);
  *t = S.retT;
  *e = S.retE;
  return 1;
}

int diarioui_pediu_retomar(char *id, size_t tam, int *t, int *e, int *seg, int *dur) {
  if (!S.pediuRetomar) return 0;
  if (id && tam) snprintf(id, tam, "%s", S.retId);
  if (t) *t = S.retT;
  if (e) *e = S.retE;
  if (seg) *seg = S.retSeg;
  if (dur) *dur = S.retDur;
  S.pediuRetomar = 0;
  return 1;
}

static const char *duChave(const char *a, const char *b, const char *c) {
  snprintf(S.focoChave, sizeof S.focoChave, "%s:%s%s", a, b, c);
  return S.focoChave;
}

const char *diarioui_foco_chave(void) {
  if (S.folha == FOLHA_DIAS) { snprintf(S.focoChave, sizeof S.focoChave, "dias:%d", D.dia); return S.focoChave; }
  if (S.folha == FOLHA_NOTA) {
    if (S.notaLinha == 0) snprintf(S.focoChave, sizeof S.focoChave, "nota:%d", S.notaCol);
    else if (S.notaLinha == 4) snprintf(S.focoChave, sizeof S.focoChave, S.notaCol ? "nota:coracao" : "nota:salvar");
    else {
      int t = (S.notaLinha - 1) * TAG_COLS + S.notaCol;
      snprintf(S.focoChave, sizeof S.focoChave, "nota:tag:%d", t);
    }
    return S.focoChave;
  }
  if (S.folha == FOLHA_ACOES) {
    if (S.envioAberto) return S.envioFoco ? "envio:confirmar" : "envio:cancelar";
    ListaAcoes la;
    montarAcoesFolha(&S.folhaEnt, &la);
    int id = (S.acaoLinha >= 0 && S.acaoLinha < la.n) ? la.ids[S.acaoLinha] : ACT_DATA;
    if (id == ACT_EPISODIO) return duChave("acao", "epis", "odio");
    if (id == ACT_DATA) return "acao:data";
    if (id == ACT_RETOMAR) return "acao:retomar";
    if (id == ACT_NAO_DORMI) return duChave("acao", "na", "o-dormiu");
    if (id == ACT_ENVIAR_TRAKT) return "acao:enviar-trakt";
    if (id == ACT_ENVIAR_SIMKL) return "acao:enviar-simkl";
    if (id == ACT_NOTA) return "acao:nota";
    if (id == ACT_DETALHES) return "acao:detalhes";
    return "acao:apagar";
  }
  if (S.folha == FOLHA_SYNC) {
    DiarioNuvemStatus st;
    char a1[64], a2[64], a3[64];
    int c1, c2, c3, semConn, semConta;
    consultarSync(&st, a1, sizeof a1, a2, sizeof a2, a3, sizeof a3, &c1, &c2, &c3, &semConn, &semConta);
    if (semConta) return "sync:entrar";
    if (syncSemRede(semConn)) return duChave("sync", "fec", "har");
    if (semConn) return st.disponivel ? "sync:cofre" : duChave("sync", "ag", "ora");
    return S.syncFoco == 1 ? "sync:cofre" : duChave("sync", "ag", "ora");
  }
  switch (S.zona) {
    case Z_CAB:
      return "diario:mes";
    case Z_FILTROS:
      {
        static const char *const FILTRO_CHAVE[DF_N] = {
          "tudo", "filmes", "series", "nota", "sono", "juntos"
        };
        int ids[DF_CHIPS], n = dfChips(ids), fi = S.focoIdx >= 0 && S.focoIdx < n ? ids[S.focoIdx] : 0;
        if (fi == DF_N) return "diario:cofre";
        snprintf(S.focoChave, sizeof S.focoChave, "diario:filtro:%s", FILTRO_CHAVE[fi]);
      }
      return S.focoChave;
    case Z_ACOES:
      return S.focoIdx == BT_VER ? "diario:acao:ver" : S.focoIdx == BT_NOTA ? "diario:acao:nota"
           : S.focoIdx == BT_DETALHES ? "diario:acao:detalhes" : "diario:acao:acoes";
    case Z_MURAL:
      if (!D.f.n) {
        static const char *const VAZIO[3] = { "diario:vazio:mes-anterior", "diario:vazio:mes-seguinte", "diario:vazio:adicionar" };
        int ids[3], n = dfVazios(ids);
        return VAZIO[ids[S.focoIdx >= 0 && S.focoIdx < n ? S.focoIdx : 0]];
      }
      {
        const DiarioEntrada *e = entradaFoco();
        if (e && e->id[0]) {
          if (e->tipo == DIARIO_SERIE && (e->temporada || e->episodio)) {
            snprintf(S.focoChave, sizeof S.focoChave, "diario:%s:%d:%d", e->id, e->temporada, e->episodio);
          } else {
            snprintf(S.focoChave, sizeof S.focoChave, "diario:%s", e->id);
          }
          return S.focoChave;
        }
      }
      return "diario:0";
  }
  return "diario:mes";
}

void diarioui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok, voltar;
  if (!S.aberto || !e) return;
  if (e->type == SDL_MOUSEMOTION || e->type == SDL_MOUSEBUTTONDOWN ||
      e->type == SDL_MOUSEBUTTONUP) {
    ponteiro_evento(e, diarioui_evento);
    return;
  }
  if (e->type == SDL_MOUSEWHEEL) {
    if (S.folha == FOLHA_NADA && e->wheel.y) { S.zona = Z_MURAL; eventoDiario(e->wheel.y < 0 ? SDLK_RIGHT : SDLK_LEFT, 0, 0, 0, 0); }
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  voltar = k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
           e->key.keysym.scancode == NV_SCANCODE_BACK;
  if (voltar && e->key.repeat) return;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat;

  if (S.folha != FOLHA_NADA) eventoFolha(k, ok, voltar);
  else eventoDiario(k, ok, voltar, (k == SDLK_MENU || k == SDLK_m) && !e->key.repeat, !e->key.repeat);
  if (S.aberto && D.ger != S.ultGeracao) dfRecarregar(1);
}

void diarioui_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas_usuario();
  (void)agora;
  dt = f07_dt(dt);                                   // clamp unico (main.c: 100 ms)
  if (!S.aberto) {
    S.entrada = 0.0f;
    return;
  }
  if (S.ultGeracao != diario_geracao(0) || S.ultDono != diario_dono_geracao() ||
      S.ultPerfil != perfis_ativo()) {
    recarregar(1);
  }
  // Veu de entrada: mola k=9 (2.0.8); reduzido = fade linear de 120 ms, nunca spd=100.
  S.entrada = red ? fminf(1.0f, S.entrada + dt / (NV_MOTION_FADE_REDUCED_MS / 1000.0f))
                  : anim_mola(S.entrada, 1.0f, dt, NV_MOTION_VEIL_K);

  if (D.ger != S.ultGeracao || D.f.ano != S.ano || D.f.mes != S.mes) dfRecarregar(S.folha != FOLHA_NADA || (D.f.ano == S.ano && D.f.mes == S.mes));
  dfPasso(dt, red);
}

void diarioui_desenhar(Uint32 agora) {
  float a = S.entrada > 0.0f ? S.entrada : 1.0f;
  (void)agora;
  dfDesenhar(a, S.aberto && !paginaCoberta() && a > .5f);
}

int diarioui_teste_sync_foco(void) { return S.syncFoco; }
int diarioui_teste_sync_disponivel(void) { return syncDisponivel(); }

#ifdef NV_DIARIOUI_TEST
void diarioui_teste_abrir_nota(void)  { abrirFolha(FOLHA_NOTA); }
void diarioui_teste_abrir_acoes(void) { abrirFolha(FOLHA_ACOES); }
void diarioui_teste_abrir_sync(void)  { abrirFolha(FOLHA_SYNC); }

static int simMsgAtivo(const char *m, int err, int sync) {
  if (err || sync) return 1;
  if (!m || !m[0]) return 0;
  return strcmp(m, "Offline") != 0 && strcmp(m, "Desconectado") != 0;
}

void diarioui_teste_sync_sim_ex(int temOv, int disp, int lig,
                                const char *trMsg, int trAtivo, int trErr, int trSync,
                                const char *siMsg, int siAtivo, int siErr, int siSync,
                                int coErr, int coSync, int pend) {
  S.syncSimAtivo = temOv ? 1 : 0;
  S.syncSimDisp = disp ? 1 : 0;
  S.syncSimLigado = lig ? 1 : 0;
  S.syncSimTraktAtivo = trAtivo ? 1 : 0;
  S.syncSimTraktErr = trErr; S.syncSimTraktSync = trSync;
  S.syncSimSimklAtivo = siAtivo ? 1 : 0;
  S.syncSimSimklErr = siErr; S.syncSimSimklSync = siSync;
  S.syncSimCofreErr = coErr; S.syncSimCofreSync = coSync;
  S.syncSimPend = pend;
  snprintf(S.syncSimTraktMsg, sizeof S.syncSimTraktMsg, "%s", trMsg ? trMsg : "");
  snprintf(S.syncSimSimklMsg, sizeof S.syncSimSimklMsg, "%s", siMsg ? siMsg : "");
}

void diarioui_teste_sync_sim(int temOv, int ativo, const char *trMsg,
                             int trErr, int trSync, const char *siMsg,
                             int siErr, int siSync, int coErr, int coSync, int pend) {
  int trAt = simMsgAtivo(trMsg, trErr, trSync);
  int siAt = simMsgAtivo(siMsg, siErr, siSync);
  diarioui_teste_sync_sim_ex(temOv, ativo, ativo, trMsg, trAt, trErr, trSync,
                             siMsg, siAt, siErr, siSync, coErr, coSync, pend);
}

float diarioui_teste_folha_anim(void) { return D.folha.x; }


int diarioui_teste_n(void) { return S.nItens; }
int diarioui_teste_item(int i, DiarioEntrada *s) {
  if (!S.itens || i < 0 || i >= S.nItens) return 0;
  if (s) *s = S.itens[i];
  return 1;
}
void diarioui_teste_sync_offline(int offline, long long ultima) {
  S.syncSimOffline = offline; S.syncSimUltima = ultima;
}
void diarioui_teste_mes(int *ano, int *mes) {
  if (ano) *ano = S.ano;
  if (mes) *mes = S.mes;
}
int diarioui_teste_filtro(void) { return D.filtro; }
int diarioui_teste_fita_n(void) { return D.f.n; }
int diarioui_teste_fita_sel(void) { return D.sel; }
int diarioui_teste_folha(void) { return S.folha; }
int diarioui_teste_zona(int *foco) { if (foco) *foco = S.focoIdx; return S.zona; }
int diarioui_teste_mural_sel(void) { return S.muralSel; }
int diarioui_teste_filtro_contagem(int f) { return (f >= 0 && f < DF_N) ? D.nFiltro[f] : 0; }
unsigned diarioui_teste_alternar_tag(unsigned tags, int idx, int lim) {
  return alternarTagComLimite(tags, idx, lim);
}
int diarioui_teste_acoes_folha(int *ids, int max) {
  ListaAcoes la;
  int i;
  montarAcoesFolha(&S.folhaEnt, &la);
  for (i = 0; i < la.n && i < max; i++) ids[i] = la.ids[i];
  return la.n;
}
#endif
