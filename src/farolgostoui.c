// FAROLGOSTOUI — ver farolgostoui.h.
// Sem armazenamento por thread; zero log com titulo, perfil ou gosto.
#include "farolgostoui.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "farol.h"
#include "farolgosto.h"
#include "farolsinal.h"
#include "faroltexto.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "perfisessao.h"
#include "plrui.h"
#include "ponteiro.h"
#include "senseregras.h"
#include "teclado.h"
#include "tela21.h"
#include "modal21.h"
#include "modal21_topo.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Ganchos fracos prontos para farolconsent (#53).
enum {
  FAROL_CONSENT_NAO_PERGUNTADO_VAL = 0,
  FAROL_CONSENT_SO_TV_VAL = 1,
  FAROL_CONSENT_SIM_VAL = 2
};
extern int  farolconsent_llm_ativo(void) __attribute__((weak));
extern int  farolconsent_estado(void) __attribute__((weak));
extern int  farolconsent_definir(int estado) __attribute__((weak));
extern void farolconsentui_abrir(void) __attribute__((weak));

enum { FGUI_FECHADO = 0, FGUI_APRENDEU = 1, FGUI_ZERAR = 2, FGUI_REGRAS = 3 };

enum {
  FGUI_RG_N = 5,
  FGUI_RG_EDITAR = 5,
  FGUI_RG_APAGAR = 6,
  FGUI_RG_VOLTAR = 7,
  FGUI_RG_DESFAZER = 8
};

static const char *REGRAS_ALFA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,:;!?'\"()-";

static int modoAtual = FGUI_FECHADO;
static int querAberto;
static int foco;          // APRENDEU: 0=Voltar,1=Regras; ZERAR: 0=Zerar,1=Cancelar; REGRAS: 0..8
static int scrollIdx;     // APRENDEU: deslocamento vertical leve para listas
static float entradaProg;
static FarolGostoResumo resumoCache;
static FarolUsoContadores usoCache;
static int usoInfantil;
static int llmConsentLocal;
static int llmPerfil = -1;
static SenseRegras regrasEdit;
static SenseRegras regrasPrev;
static uint64_t regrasUndoRev;
static int regrasTemUndo;
static int regrasTecladoAtivo;
static int regrasFeedbackErro;
static float regrasScrollY;
static char regrasFeedback[320];

static int podeEditarRegras(void) {
  return !perfil_infantil_ativo() && !perfil_ajustes_travados(perfis_ativo());
}

static int regrasUndoDisponivel(void) {
  return regrasTemUndo && senseregras_revisao() == regrasUndoRev;
}

static int aprMaxScroll(void) {
  return resumoCache.vazio ? 1 : 3;
}

static int backKey(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_AC_BACK ||
         e->key.keysym.scancode == NV_SCANCODE_BACK;
}

static int okKey(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE || k == SDLK_SELECT;
}

void farolgostoui_resumo(FarolGostoResumo *dst) {
  if (!dst) return;
  memset(dst, 0, sizeof *dst);
  dst->nGeneros = farol_gosto_top(FG_DIM_GENERO, dst->generos, FGUI_TOP_N);
  dst->nPessoas = farol_gosto_top(FG_DIM_PESSOA, dst->pessoas, FGUI_TOP_N);
  dst->nTemas   = farol_gosto_top(FG_DIM_TEMA, dst->temas, FGUI_TOP_N);
  dst->vazio = (dst->nGeneros == 0 && dst->nPessoas == 0 && dst->nTemas == 0);
}

void farolgostoui_abrir_aprendeu(void) {
  farolgostoui_resumo(&resumoCache);
  usoInfantil = perfil_infantil_ativo() ? 1 : 0;
  if (usoInfantil) memset(&usoCache, 0, sizeof usoCache);
  else farolsinal_uso_obter(&usoCache);
  modoAtual = FGUI_APRENDEU;
  querAberto = 1;
  scrollIdx = 0;
  foco = 0; // Voltar com foco inicial visivel; primeiro OK fecha como antes.
}

void farolgostoui_abrir_regras(void) {
  if (!podeEditarRegras()) return;
  if (regrasTecladoAtivo) {
    regrasTecladoAtivo = 0;
    teclado_esquecer();
  }
  senseregras_ler(perfis_ativo(), &regrasEdit);
  memset(&regrasPrev, 0, sizeof regrasPrev);
  regrasUndoRev = 0;
  regrasTemUndo = 0;
  regrasFeedback[0] = 0;
  regrasFeedbackErro = 0;
  regrasScrollY = 0.0f;
  modoAtual = FGUI_REGRAS;
  querAberto = 1;
  scrollIdx = 0;
  foco = 0;
}

void farolgostoui_abrir_zerar(void) {
  if (perfil_ajustes_travados(perfis_ativo())) return;
  modoAtual = FGUI_ZERAR;
  querAberto = 1;
  foco = 1; // Inicia no botao seguro ("Cancelar"), nunca no destrutivo.
  scrollIdx = 0;
}

void farolgostoui_fechar(void) {
  if (regrasTecladoAtivo) {
    regrasTecladoAtivo = 0;
    teclado_esquecer();
  }
  querAberto = 0;
  modoAtual = FGUI_FECHADO;
  entradaProg = 0.0f;
}

void farolgostoui_abrir_sessao(void) {
  farolgostoui_fechar();
  memset(&resumoCache, 0, sizeof resumoCache);
  memset(&usoCache, 0, sizeof usoCache);
  memset(&regrasEdit, 0, sizeof regrasEdit);
  memset(&regrasPrev, 0, sizeof regrasPrev);
  regrasUndoRev = 0;
  regrasTemUndo = 0;
  regrasFeedback[0] = 0;
  regrasFeedbackErro = 0;
  regrasScrollY = 0.0f;
  usoInfantil = 0;
  llmConsentLocal = 0;
  llmPerfil = -1;
}

int farolgostoui_aberto(void) {
  return querAberto || (modoAtual != FGUI_FECHADO && entradaProg > 0.002f);
}

int farolgostoui_modo(void) { return querAberto ? modoAtual : FGUI_FECHADO; }
int farolgostoui_foco(void) { return foco; }

int farolgostoui_llm_ativo(void) {
  int p = perfis_ativo();
  if (llmPerfil != p) {
    llmConsentLocal = 0;
    llmPerfil = p;
  }
  if (perfil_infantil_ativo()) return 0;
  if (farolconsent_llm_ativo) return farolconsent_llm_ativo() ? 1 : 0;
  if (farolconsent_estado)
    return (farolconsent_estado() == FAROL_CONSENT_SIM_VAL) ? 1 : 0;
  return llmConsentLocal;
}

int farolgostoui_llm_definir(int permitirLlm) {
  int p = perfis_ativo();
  int v = permitirLlm ? 1 : 0;
  if (llmPerfil != p) {
    llmConsentLocal = 0;
    llmPerfil = p;
  }
  if (perfil_infantil_ativo() || perfil_ajustes_travados(p)) return 0;
  if (farolconsent_definir) {
    int ok = farolconsent_definir(v ? FAROL_CONSENT_SIM_VAL : FAROL_CONSENT_SO_TV_VAL);
    llmConsentLocal = ok ? v : farolgostoui_llm_ativo();
    if (ok && v && farolconsentui_abrir) farolconsentui_abrir();
    return ok;
  }
  llmConsentLocal = v;
  if (v && farolconsentui_abrir) farolconsentui_abrir();
  return 1;
}

static void confirmarZerar(void) {
  if (perfil_ajustes_travados(perfis_ativo())) {
    querAberto = 0;
    return;
  }
  farol_gosto_zerar(NULL);
  ilha_avisar("farol-gosto", ILHA_OK, "check", i18n(FT_GOSTO_ZERADO), 4000u, 0);
  querAberto = 0;
}

static const uint32_t FGUI_RG_MASKS[FGUI_RG_N] = {
  SR_F_SEM_TERROR,
  SR_F_FILME_ATE_105,
  SR_F_SEM_ANIME,
  SR_F_SEM_SERIES_LONGAS,
  SR_F_PREFIRO_DUBLADO
};

static const char *const FGUI_RG_LABELS[FGUI_RG_N] = {
  FT_SENSE_REGRA_SEM_TERROR,
  FT_SENSE_REGRA_ATE_105,
  FT_SENSE_REGRA_SEM_ANIME,
  FT_SENSE_REGRA_SEM_SERIES_LONGAS,
  FT_SENSE_REGRA_PREFIRO_DUBLADO
};

static void aplicarRegrasUi(const SenseRegras *nova, int salvarUndo) {
  SenseRegras antes;
  if (!nova || !podeEditarRegras()) return;
  antes = regrasEdit;
  if (memcmp(&antes, nova, sizeof antes) == 0) {
    snprintf(regrasFeedback, sizeof regrasFeedback, "%s", i18n(FT_SENSE_REGRA_APLICADA));
    regrasFeedbackErro = 0;
    return;
  }
  if (!senseregras_gravar(perfis_ativo(), nv_perfil_sessao_ler(), nova)) {
    snprintf(regrasFeedback, sizeof regrasFeedback, "%s", i18n(FT_SENSE_REGRA_NAO_ENTENDIDA));
    regrasFeedbackErro = 1;
    return;
  }
  regrasEdit = *nova;
  farol_gosto_atualizado();
  if (salvarUndo) {
    regrasPrev = antes;
    regrasUndoRev = senseregras_revisao();
    regrasTemUndo = 1;
  } else {
    regrasTemUndo = 0;
    regrasUndoRev = 0;
  }
  snprintf(regrasFeedback, sizeof regrasFeedback, "%s", i18n(FT_SENSE_REGRA_APLICADA));
  regrasFeedbackErro = 0;
  ilha_avisar("sense-regras", ILHA_OK, "check", i18n(FT_SENSE_REGRA_APLICADA), 3500u, 0);
}

static void abrirTecladoRegra(void) {
  char initBuf[192] = "";
  if (!podeEditarRegras()) return;
  if (regrasEdit.livre.ativa)
    senseregras_reconstruir(&regrasEdit.livre, initBuf, sizeof initBuf);
  teclado_contexto(FT_SENSE_REGRAS_TITULO);
  teclado_abrir_com(FT_SENSE_REGRA_EDITAR, "", 160, REGRAS_ALFA,
                    initBuf[0] ? initBuf : NULL);
  teclado_aceitar_utf8(1);
  teclado_permitir_vazio(1);
  regrasTecladoAtivo = 1;
}

static void processarFraseTeclado(const char *bruto) {
  char buf[192], sug[192];
  size_t s = 0, n = 0;
  SenseRegraLivre comp;
  int parcial = 0;

  if (!podeEditarRegras() || !bruto) return;
  while (bruto[s] && (unsigned char)bruto[s] <= ' ') s++;
  n = strlen(bruto + s);
  while (n > 0 && (unsigned char)bruto[s + n - 1] <= ' ') n--;
  if (n >= sizeof buf) n = sizeof buf - 1;
  memcpy(buf, bruto + s, n);
  buf[n] = 0;

  if (!buf[0]) {
    SenseRegras nova = regrasEdit;
    memset(&nova.livre, 0, sizeof nova.livre);
    if (regrasEdit.livre.ativa) aplicarRegrasUi(&nova, 1);
    else {
      regrasFeedback[0] = 0;
      regrasFeedbackErro = 0;
    }
    return;
  }

  memset(&comp, 0, sizeof comp);
  if (senseregras_compilar_ex(buf, &comp, &parcial)) {
    SenseRegras nova = regrasEdit;
    nova.livre = comp;
    aplicarRegrasUi(&nova, 1);
    return;
  }

  regrasFeedbackErro = 1;
  if (parcial && senseregras_reconstruir(&comp, sug, sizeof sug)) {
    snprintf(regrasFeedback, sizeof regrasFeedback, "%.110s %.190s",
             i18n(FT_SENSE_REGRA_NAO_ENTENDIDA), sug);
  } else {
    snprintf(regrasFeedback, sizeof regrasFeedback, "%s",
             i18n(FT_SENSE_REGRA_NAO_ENTENDIDA));
  }
}

static void ativarFocoRegras(int id) {
  if (!podeEditarRegras()) {
    farolgostoui_fechar();
    return;
  }
  if (id >= 0 && id < FGUI_RG_N) {
    SenseRegras nova = regrasEdit;
    nova.flags ^= FGUI_RG_MASKS[id];
    aplicarRegrasUi(&nova, 1);
  } else if (id == FGUI_RG_EDITAR) {
    abrirTecladoRegra();
  } else if (id == FGUI_RG_APAGAR) {
    if (regrasEdit.livre.ativa) {
      SenseRegras nova = regrasEdit;
      memset(&nova.livre, 0, sizeof nova.livre);
      aplicarRegrasUi(&nova, 1);
      if (foco == FGUI_RG_APAGAR) foco = FGUI_RG_EDITAR;
    }
  } else if (id == FGUI_RG_VOLTAR) {
    farolgostoui_abrir_aprendeu();
  } else if (id == FGUI_RG_DESFAZER) {
    if (regrasUndoDisponivel()) {
      aplicarRegrasUi(&regrasPrev, 0);
      foco = FGUI_RG_VOLTAR;
    }
  }
}

static void onClickBotao(int id, int b) {
  (void)b;
  if (!querAberto) return;
  if (modoAtual == FGUI_APRENDEU) {
    if (id == 1 && podeEditarRegras()) farolgostoui_abrir_regras();
    else querAberto = 0;
  } else if (modoAtual == FGUI_ZERAR) {
    if (id == 0) confirmarZerar();
    else querAberto = 0;
  } else if (modoAtual == FGUI_REGRAS) {
    ativarFocoRegras(id);
  }
}

static void onHoverBotao(int id, int b) {
  (void)b;
  if (querAberto) foco = id;
}

void farolgostoui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!e || !querAberto) return;
  if (modoAtual == FGUI_REGRAS && regrasTecladoAtivo && teclado_aberto()) {
    teclado_evento(e);
    return;
  }
  if (e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_MOUSEMOTION ||
      e->type == SDL_MOUSEBUTTONUP || e->type == SDL_MOUSEWHEEL)
    return;
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (backKey(e)) {
    if (modoAtual == FGUI_REGRAS) farolgostoui_abrir_aprendeu();
    else querAberto = 0;
    return;
  }
  if (okKey(k)) {
    if (e->key.repeat) return;
    if (modoAtual == FGUI_APRENDEU) {
      if (foco == 0) querAberto = 0;
      else if (foco == 1 && podeEditarRegras()) farolgostoui_abrir_regras();
      else foco = 0;
    } else if (modoAtual == FGUI_ZERAR) {
      if (foco == 0) confirmarZerar();
      else querAberto = 0;
    } else if (modoAtual == FGUI_REGRAS) {
      ativarFocoRegras(foco);
    }
    return;
  }
  if (modoAtual == FGUI_APRENDEU) {
    int maxSc = aprMaxScroll();
    if (k == SDLK_UP) {
      if (scrollIdx > 0) scrollIdx--;
      foco = 0;
    } else if (k == SDLK_DOWN) {
      if (scrollIdx < maxSc) scrollIdx++;
      foco = 0;
    } else if (k == SDLK_LEFT) {
      foco = 0;
    } else if (k == SDLK_RIGHT) {
      foco = podeEditarRegras() ? 1 : 0;
    }
  } else if (modoAtual == FGUI_ZERAR) {
    if (k == SDLK_LEFT || k == SDLK_UP) foco = 0;
    else if (k == SDLK_RIGHT || k == SDLK_DOWN) foco = 1;
  } else if (modoAtual == FGUI_REGRAS) {
    if (k == SDLK_UP) {
      if (foco > 0 && foco < FGUI_RG_N) foco--;
      else if (foco == FGUI_RG_EDITAR || foco == FGUI_RG_APAGAR) foco = FGUI_RG_N - 1;
      else if (foco == FGUI_RG_VOLTAR || foco == FGUI_RG_DESFAZER) foco = FGUI_RG_EDITAR;
    } else if (k == SDLK_DOWN) {
      if (foco >= 0 && foco < FGUI_RG_N - 1) foco++;
      else if (foco == FGUI_RG_N - 1) foco = FGUI_RG_EDITAR;
      else if (foco == FGUI_RG_EDITAR || foco == FGUI_RG_APAGAR) foco = FGUI_RG_VOLTAR;
    } else if (k == SDLK_LEFT) {
      if (foco == FGUI_RG_APAGAR) foco = FGUI_RG_EDITAR;
      else if (foco == FGUI_RG_DESFAZER) foco = FGUI_RG_VOLTAR;
    } else if (k == SDLK_RIGHT) {
      if (foco == FGUI_RG_EDITAR && regrasEdit.livre.ativa) foco = FGUI_RG_APAGAR;
      else if (foco == FGUI_RG_VOLTAR && regrasUndoDisponivel()) foco = FGUI_RG_DESFAZER;
    }
  }
}

void farolgostoui_atualizar(float dt, Uint32 agora) {
  if (modoAtual == FGUI_REGRAS && regrasTecladoAtivo) {
    int tr;
    teclado_atualizar(dt, agora);
    tr = teclado_resultado();
    if (tr == TECLADO_PRONTO) {
      char tmp[192];
      snprintf(tmp, sizeof tmp, "%s", teclado_texto());
      teclado_esquecer();
      regrasTecladoAtivo = 0;
      processarFraseTeclado(tmp);
    } else if (tr == TECLADO_CANCELOU) {
      teclado_esquecer();
      regrasTecladoAtivo = 0;
    }
  }
  if (!querAberto && entradaProg <= 0.002f) {
    modoAtual = FGUI_FECHADO;
    entradaProg = 0.0f;
    return;
  }
  entradaProg = t21_entrada(entradaProg, dt, querAberto);
  if (!querAberto && entradaProg <= 0.002f) {
    modoAtual = FGUI_FECHADO;
    entradaProg = 0.0f;
  }
}

static float desenharGrupoTop(const char *titulo, const char (*itens)[64],
                              int n, float x, float y, float w, float a) {
  float ar, ag, ab, cy = y;
  int i;
  TxtLinha th = t21_texto_linha(T21_GROUP, i18n(titulo),
                                T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w);
  t21_texto_desenhar(th, x, cy, .85f * a);
  cy += th.h + 10.0f;
  ajustes_acento(&ar, &ag, &ab);
  if (n <= 0) {
    TxtLinha vz = t21_texto_linha(T21_SUPPORT, i18n(FT_GOSTO_NENHUM_AINDA),
                                  T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w);
    t21_texto_desenhar(vz, x, cy, T21_TEXT_SUPPORT * a);
    return (cy + vz.h + 18.0f) - y;
  }
  {
    float cx = x, linH = 40.0f;
    for (i = 0; i < n; i++) {
      TxtLinha li = t21_texto_linha(T21_CHIP, itens[i],
                                    T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w - 32.0f);
      float pw = li.w + 28.0f;
      if (cx > x && cx + pw > x + w) {
        cx = x;
        cy += linH + 8.0f;
      }
      gfx_cor((GfxRect){ cx, cy, pw, linH }, T21_R_PILL, ar, ag, ab, .16f * a);
      t21_texto_desenhar(li, cx + 14.0f, cy + (linH - li.h) * 0.5f, .95f * a);
      cx += pw + 10.0f;
    }
    cy += linH + 22.0f;
  }
  return cy - y;
}

static void desenharUsoTv(float x, float y, float w, float limY, float a, int focado) {
  typedef struct { const char *rot; uint32_t val; } UsoItem;
  const UsoItem itens[7] = {
    { i18n(FT_GOSTO_USO_VISTAS),     usoCache.vistas },
    { i18n(FT_GOSTO_USO_ABERTAS),    usoCache.abertas },
    { i18n(FT_GOSTO_USO_TOCADAS),    usoCache.tocadas },
    { i18n(FT_GOSTO_USO_TERMINADAS), usoCache.terminadas },
    { i18n(FT_GOSTO_USO_RECUSAS),    usoCache.recusas },
    { i18n(FT_GOSTO_USO_CENAS_TV),   usoCache.cenasTv },
    { i18n(FT_GOSTO_USO_CENAS_SERV), usoCache.cenasServidor },
  };
  float cy = y;
  int tudoZero = usoInfantil ||
    (!usoCache.vistas && !usoCache.abertas && !usoCache.tocadas &&
     !usoCache.terminadas && !usoCache.recusas &&
     !usoCache.cenasTv && !usoCache.cenasServidor);
  TxtLinha th;
  if (y + 64.0f > limY) return;
  th = t21_texto_linha(T21_GROUP, i18n(FT_GOSTO_USO_TITULO),
                       T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w);
  t21_texto_desenhar(th, x, cy, (focado ? 1.0f : .85f) * a);
  cy += th.h + 10.0f;

  if (usoInfantil) {
    TxtLinha vz = t21_texto_linha(T21_SUPPORT, i18n(FT_GOSTO_USO_VAZIO),
                                  T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w);
    t21_texto_desenhar(vz, x, cy, T21_TEXT_SUPPORT * a);
    return;
  }
  if (tudoZero) {
    TxtLinha vz = t21_texto_linha(T21_SUPPORT, i18n(FT_GOSTO_USO_VAZIO),
                                  T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w);
    t21_texto_desenhar(vz, x, cy, T21_TEXT_SUPPORT * a);
    cy += vz.h + 12.0f;
  } else {
    float colW = (w - 24.0f) * 0.5f, rowH = 34.0f;
    int i;
    for (i = 0; i < 7; i++) {
      int col = i & 1, row = i >> 1;
      float rx = x + (float)col * (colW + 24.0f);
      float ry = cy + (float)row * (rowH + 6.0f);
      char num[24];
      TxtLinha ll, ln;
      if (ry + rowH > limY - 30.0f) break;
      snprintf(num, sizeof num, "%u", (unsigned)itens[i].val);
      gfx_cor((GfxRect){ rx, ry, colW, rowH }, T21_R_ROW * 0.5f, 1, 1, 1,
              (focado ? .08f : .05f) * a);
      ll = t21_texto_linha(T21_SUPPORT, itens[i].rot,
                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, colW - 88.0f);
      ln = t21_texto_linha(T21_CHIP, num,
                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, 76.0f);
      t21_texto_desenhar(ll, rx + 12.0f, ry + (rowH - ll.h) * 0.5f, .88f * a);
      t21_texto_desenhar(ln, rx + colW - 12.0f - ln.w, ry + (rowH - ln.h) * 0.5f, a);
    }
    cy += 4.0f * (rowH + 6.0f) + 6.0f;
  }
  if (cy + 24.0f <= limY) {
    TxtLinha nota = t21_texto_linha(T21_SUPPORT,
      i18n(FT_GOSTO_USO_NOTA),
      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, w);
    t21_texto_desenhar(nota, x, cy, T21_TEXT_SUPPORT * a);
  }
}

void farolgostoui_desenhar(Uint32 agora) {
  float a, s, sw = NV_LAYOUT_REAL_W, sh = NV_LAYOUT_REAL_H;
  float sheetW, sheetH, sx, sy, px, py, pw;
  GfxRect r;
  (void)agora;
  if (modoAtual == FGUI_FECHADO || (!querAberto && entradaProg <= 0.002f)) return;
  a = anim_suave(entradaProg);
  if (a <= 0.002f) return;
  s = anim_mistura(T21_SHEET_SCALE, 1.0f, a);

  if (querAberto && a > 0.5f) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, sw, sh, NULL, NULL, 0, 0);
  }

  sheetW = modoAtual == FGUI_ZERAR ? MODAL21_PERGUNTA_W : 960.0f;
  sheetH = modoAtual == FGUI_ZERAR ? 256.0f : 680.0f;
  if (sheetW > sw - 2.0f * T21_SHEET_MARGIN) sheetW = sw - 2.0f * T21_SHEET_MARGIN;
  if (sheetH > sh - 2.0f * T21_SHEET_MARGIN) sheetH = sh - 2.0f * T21_SHEET_MARGIN;
  sx = (sw - sheetW) * 0.5f;
  sy = (sh - sheetH) * 0.5f;
  r = (GfxRect){ sx, sy, sheetW, sheetH };

  {
    float cx = sx + sheetW * 0.5f, cy = sy + sheetH * 0.5f;
    r.w *= s; r.h *= s;
    r.x = cx - r.w * 0.5f;
    r.y = cy - r.h * 0.5f;
  }
  if (modoAtual == FGUI_ZERAR) {
    modal21_desenhar_fundo((GfxRect){ 0.0f, 0.0f, sw, sh }, r, (float)NV_R_ISLAND_MODAL, a);
  } else {
    unsigned vtok = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    gfx_cor((GfxRect){ 0, 0, sw, sh }, 0.0f, GFX_TOK_RGB(vtok), T21_VEIL_BLUR * a);
    t21_ilha_folha(r, T21_R_SHEET, a);
  }

  px = r.x + T21_SHEET_PAD;
  py = r.y + T21_SHEET_PAD;
  pw = r.w - 2.0f * T21_SHEET_PAD;

  if (modoAtual != FGUI_ZERAR) {
    gfx_icone((GfxRect){ px, py + 4.0f, 28.0f, 28.0f }, "aj_farol", 1, 1, 1, .9f * a);
    {
      TxtLinha kicker = t21_texto_linha(T21_KICKER, i18n(FT_NOME),
                                        T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, pw - 40.0f);
      t21_texto_desenhar(kicker, px + 38.0f, py + 6.0f, .75f * a);
    }
    py += 42.0f;
  }

  if (modoAtual == FGUI_APRENDEU) {
    float btnY = r.y + r.h - T21_SHEET_PAD - T21_CTRL_H;
    float limY = btnY - 14.0f;
    TxtLinha tit = t21_texto_linha(T21_SHEET_TITLE, i18n(FT_GOSTO_APRENDEU),
                                   T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, pw);
    t21_texto_desenhar(tit, px, py, a);
    py += tit.h + 18.0f;

    if (resumoCache.vazio) {
      if (scrollIdx <= 0) {
        TxtLinha vz = t21_texto_linha(T21_SHEET_BODY,
          i18n(FT_GOSTO_APRENDEU_VAZIO),
          T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, pw);
        t21_texto_desenhar(vz, px, py + 4.0f, T21_TEXT_SECONDARY * a);
        py += vz.h + 20.0f;
      }
      desenharUsoTv(px, py, pw, limY, a, foco != 0);
    } else {
      if (scrollIdx <= 0 && py < limY - 80.0f)
        py += desenharGrupoTop("Gêneros", resumoCache.generos, resumoCache.nGeneros,
                               px, py, pw, a);
      if (scrollIdx <= 1 && py < limY - 80.0f)
        py += desenharGrupoTop("Pessoas", resumoCache.pessoas, resumoCache.nPessoas,
                               px, py, pw, a);
      if (scrollIdx <= 2 && py < limY - 80.0f)
        py += desenharGrupoTop(FT_GOSTO_TEMAS, resumoCache.temas, resumoCache.nTemas,
                               px, py, pw, a);
      if (py < limY - 80.0f || scrollIdx >= 3)
        desenharUsoTv(px, py, pw, limY, a, foco != 0 && scrollIdx >= 3);
    }
    {
      const char *rot = i18n("Voltar");
      TxtLinha bl = t21_texto_linha(T21_CHIP, rot, 255, 255, 255, 255, 220.0f);
      float bw = fmaxf(140.0f, bl.w + 48.0f);
      GfxRect br = { px, btnY, bw, T21_CTRL_H };
      if (foco == 0) {
        int ink = ajustes_tinta_foco();
        plrui_pilula_foco(br, a);
        bl = t21_texto_linha(T21_CHIP, rot, ink, ink, ink, 255, bw);
      } else {
        gfx_cor(br, T21_R_PILL, 1, 1, 1, T21_CHIP_REST * a);
      }
      t21_texto_desenhar(bl, br.x + (br.w - bl.w) * 0.5f,
                         br.y + (br.h - bl.h) * 0.5f, a);
      if (querAberto && a > 0.5f)
        ponteiro_alvo(br.x, br.y, br.w, br.h, onHoverBotao, onClickBotao, 0, 0);

      if (podeEditarRegras()) {
        const char *regRot = i18n(FT_SENSE_REGRAS_TITULO);
        TxtLinha rl = t21_texto_linha(T21_CHIP, regRot, 255, 255, 255, 255, 220.0f);
        float rw = fmaxf(150.0f, rl.w + 48.0f);
        GfxRect rr = { br.x + br.w + T21_GAP_CARD, btnY, rw, T21_CTRL_H };
        if (foco == 1) {
          int ink = ajustes_tinta_foco();
          plrui_pilula_foco(rr, a);
          rl = t21_texto_linha(T21_CHIP, regRot, ink, ink, ink, 255, rw);
        } else {
          gfx_cor(rr, T21_R_PILL, 1, 1, 1, T21_CHIP_REST * a);
        }
        t21_texto_desenhar(rl, rr.x + (rr.w - rl.w) * 0.5f,
                           rr.y + (rr.h - rl.h) * 0.5f, a);
        if (querAberto && a > 0.5f)
          ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, onHoverBotao, onClickBotao, 1, 0);
      }
    }
  } else if (modoAtual == FGUI_REGRAS) {
    float btnY = r.y + r.h - T21_SHEET_PAD - T21_CTRL_H;
    float limY = btnY - 14.0f;
    float listLimY = regrasFeedback[0] ? (limY - 32.0f) : limY;
    float ar, ag, ab, listTopY, rowH = 56.0f, rowGap = 6.0f, livreH = 76.0f;
    float focTop = 0.0f, focBot = rowH, visH;
    int i, undoOk = regrasUndoDisponivel();
    int regAlvos = (querAberto && a > 0.5f && !(regrasTecladoAtivo && teclado_aberto()));
    TxtLinha tit = t21_texto_linha(T21_SHEET_TITLE, i18n(FT_SENSE_REGRAS_TITULO),
                                   T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, pw);
    ajustes_acento(&ar, &ag, &ab);
    t21_texto_desenhar(tit, px, py, a);
    py += tit.h + 14.0f;
    listTopY = py;
    visH = listLimY - listTopY;
    if (visH < 0.0f) visH = 0.0f;

    if (foco >= 0 && foco < FGUI_RG_N) {
      focTop = (float)foco * (rowH + rowGap);
      focBot = focTop + rowH;
    } else if (foco == FGUI_RG_EDITAR || foco == FGUI_RG_APAGAR) {
      focTop = (float)FGUI_RG_N * (rowH + rowGap) + 4.0f;
      focBot = focTop + livreH;
    } else {
      focTop = 0.0f;
      focBot = 0.0f;
    }
    if (focBot - regrasScrollY > visH) regrasScrollY = focBot - visH;
    if (focTop - regrasScrollY < 0.0f) regrasScrollY = focTop;
    if (regrasScrollY < 0.0f) regrasScrollY = 0.0f;

    for (i = 0; i < FGUI_RG_N; i++) {
      float ry = listTopY + (float)i * (rowH + rowGap) - regrasScrollY;
      int ligado = (regrasEdit.flags & FGUI_RG_MASKS[i]) != 0;
      const char *stTxt = i18n(ligado ? "Ligado" : "Desligado");
      TxtLinha lb, st;
      GfxRect rowR = { px, ry, pw, rowH };
      GfxRect pillR;
      float pillW;

      if (ry < listTopY - 0.5f || ry + rowH > listLimY + 0.5f) continue;
      if (foco == i) plrui_linha_foco(rowR, T21_R_ROW, a);
      else gfx_cor(rowR, T21_R_ROW, 1, 1, 1, 0.05f * a);

      st = t21_texto_linha(T21_CHIP, stTxt, 255, 255, 255, 255, 160.0f);
      pillW = fmaxf(104.0f, st.w + 32.0f);
      pillR = (GfxRect){ rowR.x + rowR.w - 14.0f - pillW, rowR.y + (rowH - 36.0f) * 0.5f,
                         pillW, 36.0f };
      if (ligado) {
        gfx_cor(pillR, T21_R_PILL, ar, ag, ab, 0.24f * a);
      } else {
        gfx_cor(pillR, T21_R_PILL, 1, 1, 1, T21_CHIP_REST * a);
      }
      t21_texto_desenhar(st, pillR.x + (pillR.w - st.w) * 0.5f,
                         pillR.y + (pillR.h - st.h) * 0.5f,
                         (ligado ? 1.0f : T21_TEXT_SECONDARY) * a);

      lb = t21_texto_linha(T21_ROW_TITLE, i18n(FGUI_RG_LABELS[i]),
                           T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255,
                           pw - pillW - 48.0f);
      t21_texto_desenhar(lb, rowR.x + 18.0f, rowR.y + (rowH - lb.h) * 0.5f, a);
      if (regAlvos)
        ponteiro_alvo(rowR.x, rowR.y, rowR.w, rowR.h, onHoverBotao, onClickBotao, i, 0);
    }

    {
      float ly = listTopY + (float)FGUI_RG_N * (rowH + rowGap) + 4.0f - regrasScrollY;
      if (ly >= listTopY - 0.5f && ly + livreH <= listLimY + 0.5f) {
        GfxRect card = { px, ly, pw, livreH };
        char preview[192] = "";
        const char *edTxt = i18n(FT_SENSE_REGRA_EDITAR);
        const char *apTxt = i18n(FT_SENSE_REGRA_APAGAR);
        TxtLinha tEd = t21_texto_linha(T21_CHIP, edTxt, 255, 255, 255, 255, 190.0f);
        float wEd = fmaxf(132.0f, tEd.w + 34.0f);
        float wAp = 0.0f, rightX = card.x + card.w - 14.0f, textLimW;
        TxtLinha tAp = { 0 }, tK, tVal;
        GfxRect rAp = { 0 }, rEd;

        if (foco == FGUI_RG_EDITAR || foco == FGUI_RG_APAGAR)
          plrui_linha_foco(card, T21_R_ROW, a);
        else
          gfx_cor(card, T21_R_ROW, 1, 1, 1, 0.05f * a);

        if (regrasEdit.livre.ativa) {
          tAp = t21_texto_linha(T21_CHIP, apTxt, 255, 255, 255, 255, 180.0f);
          wAp = fmaxf(120.0f, tAp.w + 32.0f);
          rAp = (GfxRect){ rightX - wAp, card.y + (livreH - 42.0f) * 0.5f, wAp, 42.0f };
          rightX = rAp.x - 10.0f;
          if (foco == FGUI_RG_APAGAR) {
            int ink = ajustes_tinta_foco();
            plrui_pilula_foco(rAp, a);
            tAp = t21_texto_linha(T21_CHIP, apTxt, ink, ink, ink, 255, wAp);
          } else {
            gfx_cor(rAp, T21_R_PILL, 1, 1, 1, T21_CHIP_REST * a);
          }
          t21_texto_desenhar(tAp, rAp.x + (rAp.w - tAp.w) * 0.5f,
                             rAp.y + (rAp.h - tAp.h) * 0.5f, a);
          if (regAlvos)
            ponteiro_alvo(rAp.x, rAp.y, rAp.w, rAp.h, onHoverBotao, onClickBotao,
                          FGUI_RG_APAGAR, 0);
        }

        rEd = (GfxRect){ rightX - wEd, card.y + (livreH - 42.0f) * 0.5f, wEd, 42.0f };
        if (foco == FGUI_RG_EDITAR) {
          int ink = ajustes_tinta_foco();
          plrui_pilula_foco(rEd, a);
          tEd = t21_texto_linha(T21_CHIP, edTxt, ink, ink, ink, 255, wEd);
        } else {
          gfx_cor(rEd, T21_R_PILL, 1, 1, 1, T21_CHIP_REST * a);
        }
        t21_texto_desenhar(tEd, rEd.x + (rEd.w - tEd.w) * 0.5f,
                           rEd.y + (rEd.h - tEd.h) * 0.5f, a);
        if (regAlvos)
          ponteiro_alvo(rEd.x, rEd.y, rEd.w, rEd.h, onHoverBotao, onClickBotao,
                        FGUI_RG_EDITAR, 0);

        textLimW = (rEd.x - (card.x + 18.0f)) - 16.0f;
        if (textLimW < 80.0f) textLimW = 80.0f;
        tK = t21_texto_linha(T21_KICKER, i18n(FT_SENSE_REGRA_FRASE),
                             T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, textLimW);
        t21_texto_desenhar(tK, card.x + 18.0f, card.y + 12.0f, T21_TEXT_SUPPORT * a);

        if (regrasEdit.livre.ativa)
          senseregras_reconstruir(&regrasEdit.livre, preview, sizeof preview);
        tVal = t21_texto_linha(T21_ROW_TITLE,
                               preview[0] ? preview : i18n("Desligado"),
                               T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, 255, textLimW);
        t21_texto_desenhar(tVal, card.x + 18.0f, card.y + 36.0f,
                           (preview[0] ? 1.0f : T21_TEXT_SECONDARY) * a);
      }
    }

    if (regrasFeedback[0]) {
      TxtLinha fb = t21_texto_linha(T21_SUPPORT, regrasFeedback,
                                    regrasFeedbackErro ? 255 : 156,
                                    regrasFeedbackErro ? 172 : 238,
                                    regrasFeedbackErro ? 156 : 196,
                                    255, pw);
      t21_texto_desenhar(fb, px, listLimY + 6.0f, a);
    }

    {
      const char *rot = i18n("Voltar");
      TxtLinha bl = t21_texto_linha(T21_CHIP, rot, 255, 255, 255, 255, 220.0f);
      float bw = fmaxf(140.0f, bl.w + 48.0f);
      GfxRect br = { px, btnY, bw, T21_CTRL_H };
      if (foco == FGUI_RG_VOLTAR) {
        int ink = ajustes_tinta_foco();
        plrui_pilula_foco(br, a);
        bl = t21_texto_linha(T21_CHIP, rot, ink, ink, ink, 255, bw);
      } else {
        gfx_cor(br, T21_R_PILL, 1, 1, 1, T21_CHIP_REST * a);
      }
      t21_texto_desenhar(bl, br.x + (br.w - bl.w) * 0.5f,
                         br.y + (br.h - bl.h) * 0.5f, a);
      if (regAlvos)
        ponteiro_alvo(br.x, br.y, br.w, br.h, onHoverBotao, onClickBotao,
                      FGUI_RG_VOLTAR, 0);

      if (undoOk) {
        const char *uRot = i18n("Desfazer");
        TxtLinha ul = t21_texto_linha(T21_CHIP, uRot, 255, 255, 255, 255, 220.0f);
        float uw = fmaxf(150.0f, ul.w + 48.0f);
        GfxRect ur = { br.x + br.w + T21_GAP_CARD, btnY, uw, T21_CTRL_H };
        if (foco == FGUI_RG_DESFAZER) {
          int ink = ajustes_tinta_foco();
          plrui_pilula_foco(ur, a);
          ul = t21_texto_linha(T21_CHIP, uRot, ink, ink, ink, 255, uw);
        } else {
          gfx_cor(ur, T21_R_PILL, 1, 1, 1, T21_CHIP_REST * a);
        }
        t21_texto_desenhar(ul, ur.x + (ur.w - ul.w) * 0.5f,
                           ur.y + (ur.h - ul.h) * 0.5f, a);
        if (regAlvos)
          ponteiro_alvo(ur.x, ur.y, ur.w, ur.h, onHoverBotao, onClickBotao,
                        FGUI_RG_DESFAZER, 0);
      }
    }

    if (regrasTecladoAtivo && teclado_aberto()) {
      teclado_desenhar(agora);
    }
  } else if (modoAtual == FGUI_ZERAR) {
    float pad = 32.0f;
    float areaW = r.w - 2.0f * pad;
    float y = modal21_cabecalho_relogio(r, pad, r.y + pad, i18n("Zerar o que o Sense aprendeu?"), a);
    txt_bloco_corta(TXT_PAPEL_BODY_L, i18n(FT_GOSTO_ZERAR_CONF),
                    GFX_TOK_BYTES(NV_C_GLASS_FG), r.x + pad, y, areaW,
                    28.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
    const char *labels[2] = { i18n("Zerar o gosto"), i18n("Cancelar") };
    float natW[2] = { modal21_botao_largura(labels[0], NULL),
                      modal21_botao_largura(labels[1], NULL) };
    float outW[2] = { natW[0], natW[1] };
    modal21_botoes_dividir(areaW, 2, natW, outW);
    float bx = r.x + pad, by = r.y + r.h - pad - MODAL21_BOTAO_H;
    for (int i = 0; i < 2; i++) {
      GfxRect br = { bx, by, outW[i], MODAL21_BOTAO_H };
      modal21_botao(br, labels[i], NULL, foco == i,
                    i == 0 ? MODAL21_BTN_PERIGO : MODAL21_BTN_NORMAL, a);
      if (querAberto && a > 0.5f)
        ponteiro_alvo(br.x, br.y, br.w, br.h, onHoverBotao, onClickBotao, i, 0);
      bx += outW[i] + MODAL21_BOTAO_GAP;
    }
  }
}
