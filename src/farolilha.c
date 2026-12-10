// Farol na Ilha — a politica de silencio. Ver farolilha.h.
#include "farolilha.h"
#include "farolregra.h"     // FAROL_C_*, FAROL_A_* (so constantes)
#include "faroltexto.h"     // FT_*
#include "nv_tokens.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

unsigned farolilha_sense_rgb(FarolIlhaSense estado) {
  switch (estado) {
    case FAROLILHA_SENSE_PENSANDO: return NV_C_SENSE_VIOLET >> 8;
    case FAROLILHA_SENSE_PRONTO: return NV_C_SENSE_BLUE >> 8;
    case FAROLILHA_SENSE_FEITO: return NV_C_SENSE_MAGENTA >> 8;
    default: return NV_C_SENSE_CYAN >> 8;
  }
}

static float fm1Suave(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return t * t * (3.0f - 2.0f * t);
}

void farolilha_fm1_amostrar(int tempoMs, int reduzido, int idx, FarolFm1Pose *out) {
  static const float TILTS[FAROL_FM1_CARDS] = { 10.0f, -6.0f, 4.0f, -8.0f, 7.0f, -5.0f };
  static const float OPEN_TILTS[FAROL_FM1_CARDS] = { 6.0f, -9.0f, 3.0f, -7.0f, 8.0f, -4.0f };
  int i = (idx >= 0 && idx < FAROL_FM1_CARDS) ? idx : 0;
  if (!out) return;
  memset(out, 0, sizeof *out);
  out->scale = 1.0f;

  if (reduzido) {
    // Reduzido: sem embaralhar nem giro; fade limpo de 200 ms.
    int cue = FAROL_FM1_REDUCED_FADE_MS;
    if (tempoMs <= cue) {
      out->novaCapaAlpha = 0.0f;
      out->focoVisivel = 0;
    } else if (tempoMs < cue + FAROL_FM1_REDUCED_FADE_MS) {
      out->novaCapaAlpha = (float)(tempoMs - cue) / (float)FAROL_FM1_REDUCED_FADE_MS;
      out->focoVisivel = 0;
    } else {
      out->novaCapaAlpha = 1.0f;
      out->focoVisivel = (i == 0) ? 1 : 0;
      if (i == 0) out->scale = NV_FOCUS_SCALE;
    }
    return;
  }

  // Normal: collapse (360ms) -> roll (420ms) -> gather/spread shuffle (280ms) -> settle (240ms).
  int tRollIni = FAROL_FM1_COLLAPSE_MS;
  int tRollFim = tRollIni + FAROL_FM1_ROLL_MS;
  int tGatherIni = tRollFim + i * 40;
  int tGatherFim = tGatherIni + FAROL_FM1_SHUFFLE_MS;
  int tSpreadIni = tRollFim + 470 + i * 12;
  int tSpreadFim = tSpreadIni + FAROL_FM1_SHUFFLE_MS;
  int tSettleIni = tRollFim + 760 + i * 60;
  int tSettleFim = tSettleIni + FAROL_FM1_SETTLE_MS;
  float baseX = 48.0f + 144.0f * (float)i;
  float gatherX = 296.0f + 36.0f * (float)i;
  float spreadX = 119.0f + 124.0f * (float)i;
  float offY = (i % 2) ? 8.0f : -3.0f;

  if (tempoMs < tRollIni) {
    out->dy = 160.0f;
  } else if (tempoMs < tRollFim) {
    float p = fm1Suave((float)(tempoMs - tRollIni) / (float)FAROL_FM1_ROLL_MS);
    out->dy = 160.0f * (1.0f - p);
  } else if (tempoMs < tGatherIni) {
    out->dy = 0.0f;
  } else if (tempoMs < tGatherFim) {
    float p = fm1Suave((float)(tempoMs - tGatherIni) / (float)FAROL_FM1_SHUFFLE_MS);
    out->dx = (gatherX - baseX) * p;
    out->dy = (3.0f + offY) * p;
    out->rotDeg = TILTS[i] * p;
    out->scale = 1.0f + (0.929f - 1.0f) * p;
  } else if (tempoMs < tSpreadIni) {
    out->dx = gatherX - baseX;
    out->dy = 3.0f + offY;
    out->rotDeg = TILTS[i];
    out->scale = 0.929f;
  } else if (tempoMs < tSpreadFim) {
    float p = fm1Suave((float)(tempoMs - tSpreadIni) / (float)FAROL_FM1_SHUFFLE_MS);
    out->dx = (gatherX - baseX) + (spreadX - gatherX) * p;
    out->dy = 4.0f + offY;
    out->rotDeg = TILTS[i] + (OPEN_TILTS[i] - TILTS[i]) * p;
    out->scale = 0.929f + (0.965f - 0.929f) * p;
    out->novaCapaAlpha = fm1Suave((float)(tempoMs - (tSpreadIni - 35)) / 90.0f);
  } else if (tempoMs < tSettleIni) {
    out->dx = spreadX - baseX;
    out->dy = 4.0f + offY;
    out->rotDeg = OPEN_TILTS[i];
    out->scale = 0.965f;
    out->novaCapaAlpha = 1.0f;
  } else if (tempoMs < tSettleFim) {
    float p = fm1Suave((float)(tempoMs - tSettleIni) / (float)FAROL_FM1_SETTLE_MS);
    out->dx = (spreadX - baseX) * (1.0f - p);
    out->dy = (4.0f + offY) * (1.0f - p);
    out->rotDeg = OPEN_TILTS[i] * (1.0f - p);
    out->scale = 0.965f + (1.0f - 0.965f) * p;
    out->novaCapaAlpha = 1.0f;
  } else {
    out->novaCapaAlpha = 1.0f;
    out->focoVisivel = (i == 0) ? 1 : 0;
    if (i == 0) out->scale = NV_FOCUS_SCALE;
  }
}

static long long relogioSeg(void) { return (long long)time(NULL); }
static unsigned relogioMs(void) {
#ifdef CLOCK_MONOTONIC
  struct timespec ts;
  if (!clock_gettime(CLOCK_MONOTONIC, &ts))
    return (unsigned)((unsigned long long)ts.tv_sec * 1000ull + (unsigned long long)ts.tv_nsec / 1000000ull);
#endif
  return (unsigned)((unsigned long long)time(NULL) * 1000ull);
}

static long long (*agoraSeg)(void) = relogioSeg;
static unsigned (*agoraMs)(void) = relogioMs;

static int ativo = 1;

// Titulos ja avisados nesta sessao (o teto de 1 por titulo).
static char titulos[FAROLILHA_TITULOS][FAROLILHA_TITULO_MAX];
static int nTitulos;
static int codigoVez = -1;

// Codigos dispensados com Voltar e quando.
typedef struct { int codigo; long long quando; } Dispensa;
static Dispensa disp[FAROLILHA_DISPENSAS];
static int nDisp;

// Conserto calado: o ultimo, para nao abrir duas pilulas do mesmo.
static int consAcao = -1;
static unsigned consMs;

// Atividade: desde quando esta ocupada (0 = livre).
static int atvOcupada;
static unsigned atvDesde;

void farolilha_relogio(long long (*seg)(void), unsigned (*ms)(void)) {
  agoraSeg = seg ? seg : relogioSeg;
  agoraMs = ms ? ms : relogioMs;
}

void farolilha_sessao_nova(void) {
  memset(titulos, 0, sizeof titulos);
  nTitulos = 0;
  codigoVez = -1;
  consAcao = -1;
  consMs = 0;
  atvOcupada = 0;
  atvDesde = 0;
}

void farolilha_zerar(void) {
  farolilha_sessao_nova();
  memset(disp, 0, sizeof disp);
  nDisp = 0;
  ativo = 1;
}

void farolilha_definir_ativo(int ligado) { ativo = ligado ? 1 : 0; }
int  farolilha_ativo(void) { return ativo; }

static const char *chaveTitulo(const char *t) { return t ? t : ""; }

static int tituloAvisado(const char *t) {
  int i;
  for (i = 0; i < nTitulos; i++)
    if (!strncmp(titulos[i], t, FAROLILHA_TITULO_MAX - 1)) return 1;
  return 0;
}

static void tituloMarcar(const char *t) {
  if (nTitulos == FAROLILHA_TITULOS) {
    memmove(titulos[0], titulos[1], sizeof titulos[0] * (size_t)(FAROLILHA_TITULOS - 1));
    nTitulos--;
  }
  snprintf(titulos[nTitulos++], sizeof titulos[0], "%s", t);
}

static int dispIndice(int codigo) {
  int i;
  for (i = 0; i < nDisp; i++) if (disp[i].codigo == codigo) return i;
  return -1;
}

int farolilha_dispensado(int codigo) {
  int i = dispIndice(codigo);
  long long agora;
  if (i < 0) return 0;
  agora = agoraSeg();
  // Relogio que andou para tras (TV sem hora no arranque): na duvida, cala.
  if (agora < disp[i].quando) return 1;
  return agora - disp[i].quando < FAROLILHA_DISPENSA_S;
}

void farolilha_dispensar(int codigo) {
  int i = dispIndice(codigo);
  if (i < 0) {
    if (nDisp == FAROLILHA_DISPENSAS) {
      // Cheio: sai a mais velha.
      int j, velha = 0;
      for (j = 1; j < nDisp; j++) if (disp[j].quando < disp[velha].quando) velha = j;
      i = velha;
    } else i = nDisp++;
  }
  disp[i].codigo = codigo;
  disp[i].quando = agoraSeg();
}

int farolilha_proativo(const FarolIlhaFatos *f) {
  const char *t;
  if (!f || !ativo) return 0;
  // Nunca com video andando: o aviso so nasce ja fora do player.
  if (f->playerAberto || f->videoAndando) return 0;
  if (f->falhasSeguidas < FAROLILHA_FALHAS_MIN && f->paradas5min < FAROLILHA_PARADAS_MIN) return 0;
  t = chaveTitulo(f->titulo);
  if (tituloAvisado(t)) return 0;
  if (farolilha_dispensado(f->codigo)) return 0;
  tituloMarcar(t);
  codigoVez = f->codigo;
  return 1;
}

int farolilha_sintoma(const FarolIlhaFatos *f) {
  if (f && f->falhasSeguidas < FAROLILHA_FALHAS_MIN && f->paradas5min >= FAROLILHA_PARADAS_MIN)
    return RES_S_TRAVA;
  return RES_S_NAO_COMECA;
}

int farolilha_codigo_vez(void) { return codigoVez; }

const char *farolilha_conserto_frase(int acao) {
  switch (acao) {
    case FAROL_A_PROXIMA_FONTE:
    case FAROL_A_FONTE_MENOR:
    case FAROL_A_FONTE_SEM_DV:
    case FAROL_A_FONTE_SEM_DTS:
    case FAROL_A_FONTE_OUTRO_FORMATO: return FT_FONTE_TROCADA_SIMPLES;
    case FAROL_A_CONVERTER_AUDIO:     return FT_AUDIO_CONVERTIDO;
    case FAROL_A_TROCAR_FAIXA:        return FT_AUDIO_OUTRA_FAIXA_L2;
    case FAROL_A_ISOLAR_ADDON:        return FT_ADDON_ISOLADO;
    case FAROL_A_RECONECTAR_REDE:     return FT_REDE_RECONECTADA;
    case FAROL_A_LIMPAR_CACHE:        return FT_CACHE_LIMPO;
    case FAROL_A_DESLIGAR_HDR:        return FT_HDR_DESLIGADO;
    case FAROL_A_ALIVIAR_REABRIR:     return FT_MEMORIA_LIBERADA;
    case FAROL_A_TENTAR_DE_NOVO:      return FT_VOLTOU_A_TOCAR;
    default:                          return NULL;
  }
}

const char *farolilha_conserto(int acao, int sozinho) {
  const char *frase;
  unsigned agora;
  if (!ativo || !sozinho) return NULL;
  frase = farolilha_conserto_frase(acao);
  if (!frase) return NULL;
  agora = agoraMs();
  if (consAcao == acao && agora - consMs < FAROLILHA_CONSERTO_MS) return NULL;
  consAcao = acao;
  consMs = agora;
  return frase;
}

int farolilha_atividade(int ocupado) {
  unsigned agora = agoraMs();
  if (!ocupado) { atvOcupada = 0; atvDesde = 0; return 0; }
  if (!atvOcupada) { atvOcupada = 1; atvDesde = agora; }
  return agora - atvDesde >= FAROLILHA_ATIVIDADE_MS;
}

size_t farolilha_exportar(char *dst, size_t tam) {
  size_t n = 0;
  int i;
  if (!dst || !tam) return 0;
  dst[0] = 0;
  for (i = 0; i < nDisp; i++) {
    int w = snprintf(dst + n, tam - n, "%d %lld\n", disp[i].codigo, disp[i].quando);
    if (w < 0 || (size_t)w >= tam - n) { dst[n] = 0; break; }
    n += (size_t)w;
  }
  return n;
}

void farolilha_importar(const char *s) {
  long long agora = agoraSeg();
  nDisp = 0;
  memset(disp, 0, sizeof disp);
  while (s && *s && nDisp < FAROLILHA_DISPENSAS) {
    char *fim;
    long cod = strtol(s, &fim, 10);
    long long quando;
    if (fim != s && *fim == ' ') {
      const char *q = fim + 1;
      quando = strtoll(q, &fim, 10);
      if (fim != q && (*fim == '\n' || *fim == 0) && cod >= 0 && cod < FAROL_C_N && quando > 0 &&
          (agora < quando || agora - quando < FAROLILHA_DISPENSA_S) && dispIndice((int)cod) < 0) {
        disp[nDisp].codigo = (int)cod;
        disp[nDisp].quando = quando;
        nDisp++;
      }
    }
    s = strchr(s, '\n');
    if (s) s++;
  }
}
