// FAROLGOSTOUI — ver farolgostoui.h.
// Sem armazenamento por thread; zero log com titulo, perfil ou gosto.
#include "farolgostoui.h"
#include "farolcolecao.h"
#include "catalogo.h"
#include "diario.h"
#include "mapa.h"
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
enum { AP_GENEROS, AP_TEMAS, AP_PESSOAS, AP_REGRAS, AP_VOLTAR, AP_ZERAR };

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
static int foco;
static int colunaGosto, anteriorGosto, origemFolha;
static int usoVisivel;
static SenseRegras resumoRegras;
static int resumoPesos[3];
static int pesoGenero(const FarolGosto *modelo, const char *nome, uint16_t dia);
static struct { char id[12][DIARIO_ID_MAX]; int n; } recentes;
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
static char regrasFeedback[320];

static int podeEditarRegras(void) {
  return !perfil_infantil_ativo() && !perfil_ajustes_travados(perfis_ativo());
}

static int regrasUndoDisponivel(void) {
  return regrasTemUndo && senseregras_revisao() == regrasUndoRev;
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

static int coletarRecentes(const DiarioEntrada *e, void *ctx) {
  (void)ctx;
  if (!e->id[0]) return 1;
  for (int i = 0; i < recentes.n; i++) if (!strcmp(recentes.id[i], e->id)) return 1;
  snprintf(recentes.id[recentes.n], sizeof recentes.id[0], "%s", e->id);
  return ++recentes.n < (int)(sizeof recentes.id / sizeof recentes.id[0]);
}

void farolgostoui_abrir_aprendeu(void) {
  farolgostoui_resumo(&resumoCache);
  memset(resumoPesos, 0, sizeof resumoPesos);
  memset(&resumoRegras, 0, sizeof resumoRegras);
  senseregras_ler(perfis_ativo(), &resumoRegras);
  if (resumoCache.nGeneros > 0) {
    FarolGosto modelo;
    if (farolsinal_modelo(&modelo)) {
      uint16_t dia = farolsinal_dia_atual();
      for (int i = 0; i < resumoCache.nGeneros && i < 3; i++)
        resumoPesos[i] = pesoGenero(&modelo, resumoCache.generos[i], dia);
    }
  }
  usoInfantil = perfil_infantil_ativo() ? 1 : 0;
  recentes.n = 0;
  if (usoInfantil) memset(&usoCache, 0, sizeof usoCache);
  else {
    farolsinal_uso_obter(&usoCache);
    DiarioFiltro filtro = {.decrescente = 1};
    diario_percorrer(perfis_ativo(), &filtro, coletarRecentes, NULL);
  }
  modoAtual = FGUI_APRENDEU;
  querAberto = 1;
  origemFolha = FGUI_FECHADO;
  usoVisivel = 0;
  colunaGosto = anteriorGosto = foco = AP_GENEROS;
}

static void voltarDoGosto(int focoAnterior) {
  farolgostoui_abrir_aprendeu();
  foco = anteriorGosto = focoAnterior;
  colunaGosto = focoAnterior <= AP_REGRAS ? focoAnterior : AP_GENEROS;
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
  origemFolha = modoAtual == FGUI_APRENDEU && querAberto ? FGUI_APRENDEU : FGUI_FECHADO;
  modoAtual = FGUI_REGRAS;
  querAberto = 1;
  foco = 0;
}

void farolgostoui_abrir_zerar(void) {
  if (perfil_ajustes_travados(perfis_ativo())) return;
  origemFolha = modoAtual == FGUI_APRENDEU && querAberto ? FGUI_APRENDEU : FGUI_FECHADO;
  modoAtual = FGUI_ZERAR;
  querAberto = 1;
  foco = 1; // Inicia no botao seguro ("Cancelar"), nunca no destrutivo.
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
  memset(&resumoRegras, 0, sizeof resumoRegras);
  memset(resumoPesos, 0, sizeof resumoPesos);
  memset(&recentes, 0, sizeof recentes);
  memset(&usoCache, 0, sizeof usoCache);
  memset(&regrasEdit, 0, sizeof regrasEdit);
  memset(&regrasPrev, 0, sizeof regrasPrev);
  regrasUndoRev = 0;
  regrasTemUndo = 0;
  regrasFeedback[0] = 0;
  regrasFeedbackErro = 0;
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
  if (origemFolha == FGUI_APRENDEU) voltarDoGosto(AP_GENEROS);
  else querAberto = 0;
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

int farolgostoui_celular_regra(const char *bruto) {
  char buf[192];
  size_t s = 0, n = 0;
  SenseRegras atual, nova;
  SenseRegraLivre comp;
  int parcial = 0;
  if (!podeEditarRegras() || !bruto) return 0;
  while (bruto[s] && (unsigned char)bruto[s] <= ' ') s++;
  n = strlen(bruto + s);
  while (n > 0 && (unsigned char)bruto[s + n - 1] <= ' ') n--;
  if (n >= sizeof buf) n = sizeof buf - 1;
  memcpy(buf, bruto + s, n);
  buf[n] = 0;
  memset(&atual, 0, sizeof atual);
  senseregras_ler(perfis_ativo(), &atual);
  nova = atual;
  if (!buf[0]) {
    memset(&nova.livre, 0, sizeof nova.livre);
  } else {
    memset(&comp, 0, sizeof comp);
    if (!senseregras_compilar_ex(buf, &comp, &parcial)) return 0;
    nova.livre = comp;
  }
  if (!senseregras_gravar(perfis_ativo(), nv_perfil_sessao_ler(), &nova)) return 0;
  regrasEdit = nova;
  farol_gosto_atualizado();
  return 1;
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
    if (origemFolha == FGUI_APRENDEU) voltarDoGosto(AP_REGRAS);
    else querAberto = 0;
  } else if (id == FGUI_RG_DESFAZER) {
    if (regrasUndoDisponivel()) {
      aplicarRegrasUi(&regrasPrev, 0);
      foco = FGUI_RG_VOLTAR;
    }
  }
}

static void voltarFolha(void) {
  if (modoAtual == FGUI_REGRAS) voltarDoGosto(AP_REGRAS);
  else if (origemFolha == FGUI_APRENDEU && modoAtual == FGUI_ZERAR) voltarDoGosto(AP_ZERAR);
  else querAberto = 0;
}

static void onHoverBotao(int id, int b) {
  (void)b;
  if (!querAberto) return;
  foco = id;
  if (modoAtual == FGUI_APRENDEU && id <= AP_REGRAS) {
    if (colunaGosto != id) usoVisivel = 0;
    colunaGosto = anteriorGosto = id;
  }
}

static void onClickBotao(int id, int b) {
  onHoverBotao(id, b);
  if (!querAberto) return;
  if (modoAtual == FGUI_APRENDEU) {
    if (id == AP_REGRAS && podeEditarRegras()) farolgostoui_abrir_regras();
    else if (id == AP_ZERAR) farolgostoui_abrir_zerar();
    else if (id == AP_VOLTAR) voltarFolha();
  } else if (modoAtual == FGUI_ZERAR) {
    if (id == 0) confirmarZerar();
    else voltarFolha();
  } else if (modoAtual == FGUI_REGRAS) ativarFocoRegras(id);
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
    if (!e->key.repeat) voltarFolha();
    return;
  }
  if (okKey(k)) {
    if (!e->key.repeat) onClickBotao(foco, 0);
    return;
  }
  if (modoAtual == FGUI_APRENDEU) {
    if (k == SDLK_UP) {
      if (foco >= AP_VOLTAR) onHoverBotao(anteriorGosto, 0);
      else if (foco > AP_GENEROS) onHoverBotao(foco - 1, 0);
    } else if (k == SDLK_DOWN && foco < AP_VOLTAR) {
      int ultima = podeEditarRegras() ? AP_REGRAS : AP_PESSOAS;
      if (foco < ultima) onHoverBotao(foco + 1, 0);
      else foco = AP_VOLTAR;
    } else if (k == SDLK_LEFT) {
      if (foco == AP_ZERAR) foco = AP_VOLTAR;
      else if (foco <= AP_REGRAS) usoVisivel = 0;
    } else if (k == SDLK_RIGHT) {
      if (foco == AP_VOLTAR && !perfil_ajustes_travados(perfis_ativo())) foco = AP_ZERAR;
      else if (foco <= AP_REGRAS && !usoInfantil) usoVisivel = 1;
    }
  } else if (modoAtual == FGUI_ZERAR) {
    // G12 (TJe9w): "Cancelar" (1) a esquerda, "Zerar gosto" (0) a direita.
    if (k == SDLK_LEFT || k == SDLK_UP) foco = 1;
    else if (k == SDLK_RIGHT || k == SDLK_DOWN) foco = 0;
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

static int contaRegras(const SenseRegras *regras) {
  int n = 0;
  for (int i = 0; i < FGUI_RG_N; i++) n += !!(regras->flags & FGUI_RG_MASKS[i]);
  return n;
}

static void linhaResumo(char *dst, size_t cap, const char itens[][64], int n) {
  size_t pos = 0;
  dst[0] = 0;
  for (int i = 0; i < n && pos < cap; i++) {
    int escrito = snprintf(dst + pos, cap - pos, "%s%s", i ? ", " : "", itens[i]);
    if (escrito < 0 || (size_t)escrito >= cap - pos) break;
    pos += (size_t)escrito;
  }
}

static int pesoGenero(const FarolGosto *modelo, const char *nome, uint16_t dia) {
  static const struct { int id; const char *pt, *en; } generos[] = {
    {28, "Ação", "Action"}, {12, "Aventura", "Adventure"}, {16, "Animação", "Animation"},
    {35, "Comédia", "Comedy"}, {80, "Crime", "Crime"}, {99, "Documentário", "Documentary"},
    {18, "Drama", "Drama"}, {10751, "Família", "Family"}, {14, "Fantasia", "Fantasy"},
    {36, "História", "History"}, {27, "Terror", "Horror"}, {10402, "Música", "Music"},
    {9648, "Mistério", "Mystery"}, {10749, "Romance", "Romance"}, {878, "Ficção científica", "Science Fiction"},
    {53, "Suspense", "Thriller"}, {10752, "Guerra", "War"}, {37, "Faroeste", "Western"},
    {10759, "Ação", "Action & Adventure"}, {10762, "Infantil", "Kids"}, {10763, "Notícias", "News"},
    {10764, "Reality", "Reality"}, {10765, "Ficção científica", "Sci-Fi & Fantasy"},
    {10766, "Novela", "Soap"}, {10767, "Talk show", "Talk"}, {10768, "Guerra", "War & Politics"}
  };
  int peso = 0;
  for (size_t i = 0; i < sizeof generos / sizeof generos[0]; i++) {
    if (strcmp(nome, i18n(generos[i].pt))) continue;
    const int32_t ids[] = {generos[i].id, mapa_hash_nome(generos[i].pt), mapa_hash_nome(generos[i].en)};
    for (int j = 0; j < 3; j++) {
      int p = farolgosto_peso(modelo, FG_DIM_GENERO, ids[j], dia);
      if (p > peso) peso = p;
    }
  }
  return peso;
}

static void desenharAprendeu(GfxRect palco, float a) {
  const char *const nomes[] = {"Gêneros", FT_GOSTO_TEMAS, "Atores ou diretores", FT_SENSE_REGRAS_TITULO};
  const char *const icones[] = {"aj_clapperboard", "aj_sparkles", "aj_users", "aj_sliders-horizontal"};
  const char (*itens[])[64] = {resumoCache.generos, resumoCache.temas, resumoCache.pessoas};
  const int ns[] = {resumoCache.nGeneros, resumoCache.nTemas, resumoCache.nPessoas};
  float x = palco.x + NV_COLECAO_PAD, y = palco.y + NV_COLECAO_CORPO_Y;
  float w = NV_COLECAO_CORPO_W, by = palco.y + palco.h - 99;
  SenseRegras regras = resumoRegras;
  char meta[340], nRegras[40];
  sense_palco(palco, i18n("O que o Sense aprendeu sobre meu gosto?"), NULL, NULL, a);
  colecao_titulos(x, y, w, i18n(FT_GOSTO_APRENDEU),
    i18n("Montado neste perfil pelo que você assiste e avalia — privado nesta TV."), a);
  y += 118;
  for (int i = AP_GENEROS; i <= AP_REGRAS; i++) {
    GfxRect row = {x, y + i * 104, 816, 94};
    nRegras[0] = 0;
    if (i == AP_REGRAS) {
      snprintf(meta, sizeof meta, "%s%s%s", regras.flags & SR_F_SEM_TERROR ? i18n(FT_SENSE_REGRA_SEM_TERROR) : "",
        (regras.flags & (SR_F_SEM_TERROR | SR_F_FILME_ATE_105)) == (SR_F_SEM_TERROR | SR_F_FILME_ATE_105) ? " · " : "",
        regras.flags & SR_F_FILME_ATE_105 ? i18n("Filmes até 1 h 45") : "");
      int total = contaRegras(&regras) + !!regras.livre.ativa;
      snprintf(nRegras, sizeof nRegras, i18n(total == 1 ? "%d ativa" : "%d ativas"), total);
    } else linhaResumo(meta, sizeof meta, itens[i], ns[i]);
    if (i > 1) colecao_fio(x, row.y - 4, row.w, 1,
      a * (1 - farol_foco(i18n(nomes[i]), foco == i)) * (1 - farol_foco(i18n(nomes[i - 1]), foco == i - 1)));
    int habilitada = i != AP_REGRAS || podeEditarRegras();
    colecao_linha_opcao(row, foco == i, icones[i], i18n(nomes[i]),
      meta[0] ? meta : i18n(FT_GOSTO_NENHUM_AINDA), nRegras[0] ? 105 : 0, habilitada, a);
    if (nRegras[0]) {
      float f = farol_foco(i18n(nomes[i]), foco == i);
      colecao_direita(TXT_PAPEL_LABEL_S, nRegras, x + row.w - 67, row.y + 35, 105, NV_C_GLASS_FG_66, a * (1 - f));
      colecao_direita(TXT_PAPEL_LABEL_S, nRegras, x + row.w - 67, row.y + 35, 105, NV_COLECAO_TINTA, a * f);
    }
    if (querAberto && modoAtual == FGUI_APRENDEU && habilitada) ponteiro_alvo(row.x, row.y, row.w, row.h, onHoverBotao, onClickBotao, i, 0);
  }
  colecao_fio(x + 864, y, 1, 420, a);
  float px = x + 913, pw = w - 913;
  if (usoVisivel) desenharUsoTv(px, y, pw, by - 26, a, 0);
  else {
    int cat = colunaGosto <= AP_PESSOAS ? colunaGosto : AP_GENEROS;
    const char *const rotulos[] = {"PRINCIPAIS GÊNEROS", "PRINCIPAIS TEMAS", "PRINCIPAIS PESSOAS"};
    colecao_texto(TXT_PAPEL_MIN, i18n(rotulos[cat]), px, y, pw, NV_C_GLASS_FG_66, a);
    if (!ns[cat]) colecao_texto(TXT_PAPEL_BODY, i18n(FT_GOSTO_APRENDEU_VAZIO), px, y + 34, pw, NV_C_GLASS_FG_66, a);
    int n = ns[cat] < 3 ? ns[cat] : 3;
    int maior = 0;
    if (cat == AP_GENEROS)
      for (int i = 0; i < n; i++) if (resumoPesos[i] > maior) maior = resumoPesos[i];
    for (int i = 0; i < n; i++) {
      float iy = y + 44 + i * 49;
      colecao_texto(TXT_PAPEL_LABEL_S, itens[cat][i], px, iy, pw, NV_C_GLASS_FG, a);
      if (resumoPesos[i] && maior) {
        float fracao = (float)resumoPesos[i] / maior;
        colecao_fio(px, iy + 30, pw, 4, a);
        colecao_cor((GfxRect){px, iy + 30, pw * .9f * fracao, 4}, 0.5f,
                     i ? NV_C_GLASS_FG_66 : NV_COLECAO_PAPEL, a);
        colecao_direita(TXT_PAPEL_CAPTION, i18n(fracao >= 0.7f ? "Forte" : "Crescendo"),
                         px + pw, iy, 110, NV_C_GLASS_FG_66, a);
      }
    }
    if (recentes.n && !usoInfantil && !resumoCache.vazio) {
      int nMini = 0;
      colecao_fio(px, y + 191, pw, 1, a);
      for (int i = 0; i < recentes.n && nMini < 3; i++) {
        const CatItem *c = cat_item(cat_indice_por_imdb(recentes.id[i]));
        if (!c || !c->poster[0]) continue;
        if (!nMini) colecao_texto(TXT_PAPEL_MIN, i18n("MOLDADO PELOS RECENTES"), px, y + 215, pw, NV_C_GLASS_FG_66, a);
        colecao_arte((GfxRect){px + nMini++ * 128, y + 258, 112, 168}, c->poster, 0, a);
      }
    }
  }
  colecao_fio(x, by - 24, w, 1, a);
  const char *voltar = i18n(FT_ACAO_VOLTAR);
  GfxRect b = {x, by, colecao_botao_largura(voltar, "aj_arrow-left"), MODAL21_BOTAO_H};
  colecao_botao(b, voltar, "aj_arrow-left", foco == AP_VOLTAR, 1, a);
  if (querAberto && modoAtual == FGUI_APRENDEU) ponteiro_alvo(b.x, b.y, b.w, b.h, onHoverBotao, onClickBotao, AP_VOLTAR, 0);
  if (!perfil_ajustes_travados(perfis_ativo())) {
    const char *zerar = i18n("Zerar gosto");
    b.x += b.w + NV_SP_BUTTONS;
    b.w = colecao_botao_largura(zerar, "aj_rotate-ccw");
    float f = farol_foco(zerar, foco == AP_ZERAR);
    if (f < 1) modal21_botao(b, zerar, "aj_rotate-ccw", 0, MODAL21_BTN_PERIGO, a * farol_repouso(f));
    if (f > 0) colecao_botao_pintar(b, zerar, "aj_rotate-ccw", 1, 0, 1, a * f);
    if (querAberto && modoAtual == FGUI_APRENDEU) ponteiro_alvo(b.x, b.y, b.w, b.h, onHoverBotao, onClickBotao, AP_ZERAR, 0);
  }
  colecao_direita(TXT_PAPEL_CAPTION, i18n("Só neste perfil · Salvo localmente nesta TV"),
    x + w, by + 18, w / 2, NV_C_GLASS_FG_45, a);
}

static void corMista(GfxRect r, unsigned c0, unsigned c1, float k, float a) {
  gfx_cor(r, 0.5f, anim_mistura(GFX_TOK_R(c0), GFX_TOK_R(c1), k), anim_mistura(GFX_TOK_G(c0), GFX_TOK_G(c1), k),
          anim_mistura(GFX_TOK_B(c0), GFX_TOK_B(c1), k), anim_mistura(GFX_TOK_A(c0), GFX_TOK_A(c1), k) * a);
}
static const char *regraRotulo(int i) {
  return i == 1 ? "Filmes até 1 h 45" : i == 4 ? "Preferir dublado" : FGUI_RG_LABELS[i];
}

static void desenharRegras(GfxRect palco, Uint32 agora, float a) {
  static const char *const desc[] = {"Oculta títulos de terror das indicações e comparações",
    "Prioriza filmes mais curtos nos dias de semana", "Exclui séries e filmes de anime",
    "Pula séries com mais de 30 episódios", "Prioriza fontes com áudio em português"};
  float w = 960, x = palco.x + (palco.w - w) / 2, y = palco.y + NV_COLECAO_CORPO_Y;
  float by = palco.y + palco.h - 96;
  int livre = foco == FGUI_RG_EDITAR || foco == FGUI_RG_APAGAR;
  int alvos = querAberto && !(regrasTecladoAtivo && teclado_aberto());
  char contagem[48];
  snprintf(contagem, sizeof contagem, i18n("%d de %d ativas"), contaRegras(&regrasEdit), FGUI_RG_N);
  sense_palco(palco, i18n("Editar minhas regras de gosto"), NULL, NULL, a);
  colecao_titulos(x, y, w - 128, i18n("Regras de gosto"),
    i18n("O Sense segue as regras ativas sempre que indica ou compara títulos."), a);
  colecao_direita(TXT_PAPEL_LABEL_S, contagem, x + w, y + 57, 125, NV_C_GLASS_FG_66, a);
  y += 110;
  // A linha da regra escrita entra por baixo: a lista rola um passo em vez de saltar.
  float rola = foco_vivo_k(&regrasEdit, -1, livre, 14.0f);
  for (int i = rola >= 1.0f; i < FGUI_RG_N; i++) {
    GfxRect r = {x, y + (i - rola) * 96, w, 90};
    float aTela = a, a = i ? aTela : aTela * (1 - rola);
    int f = foco == i, ligado = (regrasEdit.flags & FGUI_RG_MASKS[i]) != 0;
    const char *rot = regraRotulo(i);
    float fv = farol_foco(i18n(rot), f), lig = foco_vivo(&regrasEdit, i, ligado);
    if (i > 1) colecao_fio(x, r.y - 4, w, 1,
                           a * (1 - fv) * (1 - farol_foco(i18n(regraRotulo(i - 1)), foco == i - 1)));
    colecao_linha_opcao(r, f, NULL, i18n(rot), i18n(desc[i]), 74, 0, a);
    GfxRect trilha = {x + w - 24 - 56, r.y + (r.h - 32) / 2, 56, 32};
    unsigned off = ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS;
    GfxRect disco = {trilha.x + 4 + 24 * lig, trilha.y + 4, 24, 24};
    corMista(trilha, off, NV_COLECAO_PAPEL, lig, a * farol_repouso(fv));
    corMista(disco, NV_C_GLASS_FG_45, NV_COLECAO_TINTA, lig, a * farol_repouso(fv));
    colecao_cor(trilha, 0.5f, NV_COLECAO_TINTA, a * fv);
    colecao_cor(disco, 0.5f, NV_COLECAO_PAPEL, a * fv);
    if (alvos && i >= livre) ponteiro_alvo(r.x, r.y, r.w, r.h, onHoverBotao, onClickBotao, i, 0);
  }
  if (rola > 0.0f) {
    float aTela = a, a = aTela * rola;
    int alvosLivre = alvos && livre;
    char regra[192] = "";
    if (regrasEdit.livre.ativa) senseregras_reconstruir(&regrasEdit.livre, regra, sizeof regra);
    GfxRect r = {x, y + (5 - rola) * 96, w, 90};
    colecao_linha_pintar(r, 1, NULL, i18n(FT_SENSE_REGRA_FRASE),
                       regra[0] ? regra : i18n("Desligado"), 430, 0, a);
    const char *ed = i18n(FT_SENSE_REGRA_EDITAR), *ap = i18n(FT_SENSE_REGRA_APAGAR);
    GfxRect b = {x + w - 412, r.y + 16, 200, MODAL21_BOTAO_H};
    colecao_botao(b, ed, NULL, foco == FGUI_RG_EDITAR, 1, a);
    if (alvosLivre) ponteiro_alvo(b.x, b.y, b.w, b.h, onHoverBotao, onClickBotao, FGUI_RG_EDITAR, 0);
    if (regrasEdit.livre.ativa) {
      b.x += b.w + NV_SP_BUTTONS;
      colecao_botao(b, ap, NULL, foco == FGUI_RG_APAGAR, 1, a);
      if (alvosLivre) ponteiro_alvo(b.x, b.y, b.w, b.h, onHoverBotao, onClickBotao, FGUI_RG_APAGAR, 0);
    }
  }
  colecao_fio(x, by - 24, w, 1, a);
  const char *voltar = i18n(FT_ACAO_VOLTAR);
  GfxRect b = {x, by, colecao_botao_largura(voltar, "aj_arrow-left"), MODAL21_BOTAO_H};
  colecao_botao(b, voltar, "aj_arrow-left", foco == FGUI_RG_VOLTAR, 1, a);
  if (alvos) ponteiro_alvo(b.x, b.y, b.w, b.h, onHoverBotao, onClickBotao, FGUI_RG_VOLTAR, 0);
  if (regrasUndoDisponivel()) {
    const char *undo = i18n("Desfazer");
    b.x += b.w + NV_SP_BUTTONS;
    b.w = colecao_botao_largura(undo, NULL);
    colecao_botao(b, undo, NULL, foco == FGUI_RG_DESFAZER, 0, a);
    if (alvos) ponteiro_alvo(b.x, b.y, b.w, b.h, onHoverBotao, onClickBotao, FGUI_RG_DESFAZER, 0);
  }
  colecao_direita(TXT_PAPEL_CAPTION, regrasFeedback[0] ? regrasFeedback : i18n("Vale na hora para este perfil"),
                  x + w, by + 18, x + w - b.x - b.w - 16,
                  regrasFeedbackErro ? NV_C_PRESSURE_CRIT : NV_C_GLASS_FG_45, a);
  if (regrasTecladoAtivo && teclado_aberto()) teclado_desenhar(agora);
}

void farolgostoui_desenhar(Uint32 agora) {
  if (modoAtual == FGUI_FECHADO || entradaProg <= 0.002f) return;
  float a = anim_suave(entradaProg);
  float sw = NV_LAYOUT_REAL_W, sh = NV_LAYOUT_REAL_H;
  if (querAberto && a > 0.5f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, sw, sh, NULL, NULL, 0, 0);
  }
  if (modoAtual != FGUI_ZERAR) {
    float ajuste = fminf(sw / NV_TELA_BASE_W, sh / NV_TELA_BASE_H);
    float escalaAnt = gfx_escala();
    gfx_escala_sair(ajuste);
    colecao_veu(a);
    float x = (sw / ajuste - NV_COLECAO_PALCO_W) / 2;
    float oy = (sh / ajuste - NV_TELA_BASE_H) / 2;
    if (modoAtual == FGUI_APRENDEU) desenharAprendeu((GfxRect){x, oy + 124, NV_COLECAO_PALCO_W, 812}, a);
    else desenharRegras((GfxRect){x, oy + 98, NV_COLECAO_PALCO_W, 834}, agora, a);
    gfx_escala_sair(escalaAnt);
    return;
  }
  if (origemFolha == FGUI_APRENDEU) {
    colecao_veu(a);
    float ajuste = fminf(sw / NV_TELA_BASE_W, sh / NV_TELA_BASE_H);
    float escalaAnt = gfx_escala();
    gfx_escala_sair(ajuste);
    int focoModal = foco;
    foco = AP_ZERAR;
    desenharAprendeu((GfxRect){(sw / ajuste - NV_COLECAO_PALCO_W) / 2,
                              (sh / ajuste - NV_TELA_BASE_H) / 2 + 124, NV_COLECAO_PALCO_W, 812}, a);
    foco = focoModal;
    gfx_escala_sair(escalaAnt);
    ponteiro_camada();
    ponteiro_alvo(0, 0, sw, sh, NULL, NULL, 0, 0);
  }
  float s = anim_mistura(T21_SHEET_SCALE, 1.0f, a);
  float sheetW = fminf(MODAL21_PERGUNTA_W, sw - 2 * T21_SHEET_MARGIN) * s;
  const char *corpoZ = i18n("O Sense esquece os gêneros, temas e pessoas aprendidos neste perfil. Isso não pode ser desfeito.");
  float corpoH = txt_bloco_corta(TXT_PAPEL_BODY_L, corpoZ, GFX_TOK_BYTES(NV_C_GLASS_FG), 0, -4000.0f,
                                 MODAL21_PERGUNTA_W - 2.0f * MODAL21_PERGUNTA_PAD, MODAL21_LINHA, 0.0f, 3);
  float sheetH = fminf(2.0f * MODAL21_PERGUNTA_PAD + MODAL21_CAB_H + corpoH + MODAL21_ACOES_VAO + MODAL21_BOTAO_H,
                       sh - 2 * T21_SHEET_MARGIN) * s;
  GfxRect r = {(sw - sheetW) / 2, (sh - sheetH) / 2, sheetW, sheetH};
  modal21_desenhar_fundo((GfxRect){0, 0, sw, sh}, r, NV_R_ISLAND, a);
  float pad = MODAL21_PERGUNTA_PAD;
  float areaW = r.w - 2.0f * pad;
  float y = modal21_cabecalho_relogio(r, pad, r.y + pad, i18n("Zerar o que o Sense aprendeu?"), a);
  txt_bloco_corta(TXT_PAPEL_BODY_L, corpoZ,
                  GFX_TOK_BYTES(NV_C_GLASS_FG), r.x + pad, y, areaW,
                  MODAL21_LINHA, a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  const char *labels[2] = { i18n("Cancelar"), i18n("Zerar gosto") };
  float natW[2] = { modal21_botao_largura(labels[0], NULL),
                    modal21_botao_largura(labels[1], NULL) };
  float outW[2] = { natW[0], natW[1] };
  modal21_botoes_dividir(areaW, 2, natW, outW);
  float bx = r.x + pad, by = r.y + r.h - pad - MODAL21_BOTAO_H;
  for (int i = 0; i < 2; i++) {
    GfxRect br = { bx, by, outW[i], MODAL21_BOTAO_H };
    int id = 1 - i;   // ids de sempre: 0 zera, 1 cancela
    modal21_botao(br, labels[i], NULL, foco == id, i ? MODAL21_BTN_PERIGO : MODAL21_BTN_NORMAL, a);
    if (querAberto && a > 0.5f)
      ponteiro_alvo(br.x, br.y, br.w, br.h, onHoverBotao, onClickBotao, id, 0);
    bx += outW[i] + MODAL21_BOTAO_GAP;
  }
}
