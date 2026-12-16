// Perfil Único do Amigo 2.1 (mockup-perfil-amigo-21-v2.html). Ver amigoperfil.h.
#include "amigoperfil.h"
#include "socialvis.h"
#include "catalogo.h"
extern __attribute__((weak)) void farolsinal_uso_limpar_alvo(const CatItem *ci);
#include "svdesenho.h"
#include "ajustes.h"
#include "anim.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "layout.h"
#include "idioma.h"
#include "recomenda.h"
#include "badges.h"
#include "salvos.h"
#include "atividade.h"
#include "ilhasalvar.h"
#include "trakt.h"
#include "simkl.h"
#include "conquistasarte.h"
#include "conquistasregra.h"
#include "plrui.h"
#undef NV_ESCALA_TELA_ATIVA
#undef NV_ESCALA_TELA
#define NV_TXT_TELA
#include "tela21.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define AP_PRAT_MAX   6
#define AP_REV_MAX    6
#define AP_AMIGO_MAX  SV_AMIGOS_MAX

enum {
  AP_F_AMIGOS = 0,
  AP_F_HERO,
  AP_F_LINK,
  AP_F_CARTAZ,
  AP_F_SALVAR,
  AP_F_N
};

enum {
  AP_R_VOLTAR = 0,
  AP_R_SPOILER,
  AP_R_ACOES,
  AP_R_N
};

typedef struct {
  char imdb[24], tipo[8], titulo[160], poster[NV_ARTE_URL_MAX], arte[512], sub[160];
} ApItem;

// Simbolos preservados exatamente para tests/amigoperfil_estados.c.
static char pessoa[96];
static SvPerfil perf;
static int temPerfil;
static int fila, col;
static float entrada;
static int sair, temPedido, pediuRelogio;
static char pedido[24];

static unsigned apRevPerf = ~0u;
static int apVisao;
static ApItem apPrat[AP_PRAT_MAX];
static int apNPrat, apTodosVistos;
static int apSpoilerVisivel[AP_REV_MAX];
static int apRevSel, apIndSel, apJuntosEnviado;
static int apTemPedidoJuntos, apTemPedidoTrava;
static char apPedidoJuntos[96], apPedidoTrava[96];
static float apAmigosScroll;
static float apFocoAmigo[AP_AMIGO_MAX];
static float apFocoHero[2];
static float apFocoLink;
static float apFocoCartaz[AP_PRAT_MAX];
static float apFocoSalvar[AP_PRAT_MAX];
static float apFocoRev[AP_R_N][3];
#ifdef NV_TOUCH_UI
static ToqueRolagem apToqueShelf;
static float apToqueX;
#endif

static int nColVisao0(int f) {
  switch (f) {
    case AP_F_AMIGOS: return socialvis_n_amigos() > 0 ? socialvis_n_amigos() : 0;
    case AP_F_HERO:   return temPerfil ? 2 : 0;
    case AP_F_LINK:   return temPerfil ? 1 : 0;
    case AP_F_CARTAZ:
    case AP_F_SALVAR: return apNPrat;
    default:          return 0;
  }
}

static int revAtualTemSpoiler(void) {
  if (!temPerfil || apRevSel < 0 || apRevSel >= perf.nResenhas) return 0;
  return perf.resenhas[apRevSel].spoiler != 0;
}

static int nColVisao1(int f) {
  switch (f) {
    case AP_R_VOLTAR:  return (temPerfil && perf.nResenhas > 1) ? 3 : 1;
    case AP_R_SPOILER: return revAtualTemSpoiler() ? 1 : 0;
    case AP_R_ACOES:   return 2;
    default:           return 0;
  }
}

static int temColunas(int v, int f) {
  return v ? nColVisao1(f) : nColVisao0(f);
}

static void apLimparInteracao(void) {
  memset(apSpoilerVisivel, 0, sizeof apSpoilerVisivel);
  apRevSel = 0;
  apIndSel = 0;
  apJuntosEnviado = 0;
}

static void apPreencherDeCat(ApItem *it, const char *imdb) {
  int k = (imdb && imdb[0]) ? cat_indice_por_imdb(imdb) : -1;
  const CatItem *ci = k >= 0 ? cat_item(k) : NULL;
  if (!ci) return;
  if (!it->titulo[0] && ci->titulo[0]) snprintf(it->titulo, sizeof it->titulo, "%s", ci->titulo);
  if (!it->poster[0] && ci->poster[0]) snprintf(it->poster, sizeof it->poster, "%s", ci->poster);
  if (!it->arte[0] && ci->backdrop[0]) snprintf(it->arte, sizeof it->arte, "%s", ci->backdrop);
  if (!it->tipo[0] && ci->tipo[0]) snprintf(it->tipo, sizeof it->tipo, "%s", ci->tipo);
  if (!it->sub[0]) {
    const char *tp = !strcmp(it->tipo, "series") ? i18n("Série") : i18n("Filme");
    if (ci->meta[0]) snprintf(it->sub, sizeof it->sub, "%s \xc2\xb7 %s", tp, ci->meta);
    else snprintf(it->sub, sizeof it->sub, "%s", tp);
  }
}

static int apAdicionarCandidato(const char *imdb, const char *tipo, const char *titulo,
                                const char *poster, const char *arte,
                                int filtrarVistos, int *viuAlgum) {
  int i;
  ApItem *it;
  if (!imdb || strncmp(imdb, "tt", 2) != 0 || apNPrat >= AP_PRAT_MAX) return 0;
  for (i = 0; i < apNPrat; i++) if (!strcmp(apPrat[i].imdb, imdb)) return 0;
  if (filtrarVistos && socialvis_meu_estado(imdb, NULL, NULL, NULL) == 2) {
    if (viuAlgum) *viuAlgum = 1;
    return 0;
  }
  it = &apPrat[apNPrat++];
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%s", imdb);
  snprintf(it->tipo, sizeof it->tipo, "%s", tipo ? tipo : "");
  snprintf(it->titulo, sizeof it->titulo, "%s", titulo ? titulo : "");
  snprintf(it->poster, sizeof it->poster, "%s", poster ? poster : "");
  snprintf(it->arte, sizeof it->arte, "%s", arte ? arte : "");
  apPreencherDeCat(it, imdb);
  if (!it->titulo[0]) snprintf(it->titulo, sizeof it->titulo, "%s", imdb);
  if (!it->sub[0]) {
    const char *tp = !strcmp(it->tipo, "series") ? i18n("Série") : i18n("Filme");
    snprintf(it->sub, sizeof it->sub, "%s", tp);
  }
  return 1;
}

static void apColetarPrateleira(int filtrarVistos, int *viuAlgum) {
  int i;
  for (i = 0; i < perf.nGostou && apNPrat < AP_PRAT_MAX; i++)
    apAdicionarCandidato(perf.gostou[i].imdb, perf.gostou[i].tipo,
                         perf.gostou[i].titulo, perf.gostou[i].poster,
                         perf.gostou[i].arte, filtrarVistos, viuAlgum);
  for (i = 0; i < perf.nAssistindo && apNPrat < AP_PRAT_MAX; i++)
    apAdicionarCandidato(perf.assistindo[i].imdb, perf.assistindo[i].tipo,
                         perf.assistindo[i].titulo, perf.assistindo[i].poster,
                         perf.assistindo[i].arte, filtrarVistos, viuAlgum);
  for (i = 0; i < perf.a.nTit && apNPrat < AP_PRAT_MAX; i++)
    apAdicionarCandidato(perf.a.tit[i].imdb, perf.a.tit[i].tipo,
                         perf.a.tit[i].titulo, perf.a.tit[i].poster,
                         perf.a.tit[i].arte, filtrarVistos, viuAlgum);
}

static void apMontarPrateleira(void) {
  int viuAlgum = 0;
  apNPrat = 0;
  apTodosVistos = 0;
  if (!temPerfil || perf.estado == SV_PERFIL_NEGADO || perf.compartilha == 0) return;
  apColetarPrateleira(1, &viuAlgum);
  if (apNPrat == 0 && viuAlgum) {
    apColetarPrateleira(0, NULL);
    if (apNPrat > 0) apTodosVistos = 1;
  }
}

static void apAjustarFoco(void) {
  if (!apVisao) {
    if (fila < 0 || fila >= AP_F_N || temColunas(0, fila) == 0) {
      if (apNPrat > 0) { fila = AP_F_CARTAZ; col = 0; }
      else if (temPerfil) { fila = AP_F_HERO; col = 0; }
      else { fila = -1; col = 0; }
    } else if (col >= temColunas(0, fila)) {
      col = temColunas(0, fila) - 1;
    }
    if (col < 0) col = 0;
    return;
  }
  if (fila < 0 || fila >= AP_R_N || temColunas(1, fila) == 0) {
    fila = revAtualTemSpoiler() ? AP_R_SPOILER : AP_R_ACOES;
    col = 0;
  } else if (col >= temColunas(1, fila)) {
    col = temColunas(1, fila) - 1;
  }
  if (col < 0) col = 0;
}

static void recarregar(void) {
  int ok = socialvis_perfil(pessoa, &perf);
  if (!ok) memset(&perf, 0, sizeof perf);
  temPerfil = ok;
  apRevPerf = socialvis_revisao();
  apMontarPrateleira();
  if (apRevSel >= perf.nResenhas) apRevSel = perf.nResenhas > 0 ? perf.nResenhas - 1 : 0;
  if (apIndSel >= perf.nMandou) apIndSel = perf.nMandou > 0 ? perf.nMandou - 1 : 0;
  apAjustarFoco();
}

static void trocarAmigo(const char *novoId, int manterBarra) {
  int keepCol = col;
  if (!novoId || !novoId[0] || !strcmp(novoId, pessoa)) return;
  snprintf(pessoa, sizeof pessoa, "%s", novoId);
  apVisao = 0;
  apLimparInteracao();
  temPedido = 0;
  apTemPedidoJuntos = 0;
  apTemPedidoTrava = 0;
  socialvis_abrir_perfil(pessoa);
  recarregar();
  socialvis_marcar_visto(pessoa);
  if (manterBarra && nColVisao0(AP_F_AMIGOS) > 0) {
    fila = AP_F_AMIGOS;
    col = keepCol < nColVisao0(AP_F_AMIGOS) ? keepCol : nColVisao0(AP_F_AMIGOS) - 1;
  }
}

void amigoperfil_abrir(const char *id) {
  snprintf(pessoa, sizeof pessoa, "%s", id ? id : "");
  fila = -1;
  col = 0;
  sair = 0;
  temPedido = 0;
  pediuRelogio = 0;
  apVisao = 0;
  apTemPedidoJuntos = 0;
  apTemPedidoTrava = 0;
  apAmigosScroll = 0.0f;
  apLimparInteracao();
  entrada = 0.0f;
#ifdef NV_TOUCH_UI
  memset(&apToqueShelf, 0, sizeof apToqueShelf);
  apToqueX = 0.0f;
#endif
  memset(apFocoAmigo, 0, sizeof apFocoAmigo);
  memset(apFocoHero, 0, sizeof apFocoHero);
  apFocoLink = 0.0f;
  memset(apFocoCartaz, 0, sizeof apFocoCartaz);
  memset(apFocoSalvar, 0, sizeof apFocoSalvar);
  memset(apFocoRev, 0, sizeof apFocoRev);
  socialvis_atualizar();
  socialvis_abrir_perfil(pessoa);
  recarregar();
  socialvis_marcar_visto(pessoa);
}

int amigoperfil_quer_sair(void) { int v = sair; sair = 0; return v; }
int amigoperfil_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int amigoperfil_pediu_titulo(char *imdb, size_t tam) {
  if (!temPedido) return 0;
  temPedido = 0;
  if (imdb && tam) snprintf(imdb, tam, "%s", pedido);
  if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
  return 1;
}
int amigoperfil_pediu_juntos(char *pessoaId, size_t tam) {
  if (!apTemPedidoJuntos) return 0;
  apTemPedidoJuntos = 0;
  if (pessoaId && tam) snprintf(pessoaId, tam, "%s", apPedidoJuntos);
  return 1;
}
int amigoperfil_pediu_trava(char *pessoaId, size_t tam) {
  if (!apTemPedidoTrava) return 0;
  apTemPedidoTrava = 0;
  if (pessoaId && tam) snprintf(pessoaId, tam, "%s", apPedidoTrava);
  return 1;
}
int amigoperfil_teste_foco(int *coluna) { if (coluna) *coluna = col; return fila; }

static void apAlternarSalvo(const char *imdb, const char *tipo,
                            const char *titulo, const char *poster) {
  CatItem ci;
  int k;
  const CatItem *orig;
  if (!imdb || !imdb[0]) return;
  memset(&ci, 0, sizeof ci);
  k = cat_indice_por_imdb(imdb);
  orig = k >= 0 ? cat_item(k) : NULL;
  if (orig) ci = *orig;
  snprintf(ci.imdb, sizeof ci.imdb, "%s", imdb);
  if (!ci.tipo[0]) snprintf(ci.tipo, sizeof ci.tipo, "%s", (tipo && tipo[0]) ? tipo : "movie");
  if (!ci.titulo[0]) snprintf(ci.titulo, sizeof ci.titulo, "%s", (titulo && titulo[0]) ? titulo : imdb);
  if (!ci.poster[0] && poster) snprintf(ci.poster, sizeof ci.poster, "%s", poster);
  int entrar = !salvos_tem(imdb);
  if (ilhasalvar_perguntar(&ci, entrar)) return;
  salvos_definir(&ci, entrar);
  atividade_salvo(&ci, entrar);
  ilhasalvar_remoto_fila(&ci, entrar);
  cat_definir_na_lista_imdb(imdb, entrar);
  if (entrar) {
    if (ajustes_salvos_no_trakt() && trakt_ativo())
      cat_marcar_fonte_imdb(imdb, CAT_FONTE_TRAKT);
    else if (ajustes_salvos_no_simkl() && simkl_ativo())
      cat_marcar_fonte_imdb(imdb, CAT_FONTE_SIMKL);
  }
  ilhasalvar_aviso(&ci, entrar);
}

static void apDestaqueIndicacao(ApItem *out) {
  memset(out, 0, sizeof *out);
  if (temPerfil && perf.nMandou > 0) {
    int idx = (apIndSel >= 0 && apIndSel < perf.nMandou) ? apIndSel : 0;
    snprintf(out->imdb, sizeof out->imdb, "%s", perf.mandou[idx].imdb);
    snprintf(out->titulo, sizeof out->titulo, "%s", perf.mandou[idx].titulo);
    snprintf(out->poster, sizeof out->poster, "%s", perf.mandou[idx].poster);
  } else if (temPerfil && perf.nResenhas > 0) {
    int idx = (apRevSel >= 0 && apRevSel < perf.nResenhas) ? apRevSel : 0;
    snprintf(out->imdb, sizeof out->imdb, "%s", perf.resenhas[idx].imdb);
    snprintf(out->tipo, sizeof out->tipo, "%s", perf.resenhas[idx].midia);
  } else if (apNPrat > 0) {
    *out = apPrat[0];
    return;
  }
  apPreencherDeCat(out, out->imdb);
  if (!out->titulo[0] && out->imdb[0]) {
    int i;
    for (i = 0; i < apNPrat; i++) {
      if (!strcmp(apPrat[i].imdb, out->imdb)) { *out = apPrat[i]; return; }
    }
    snprintf(out->titulo, sizeof out->titulo, "%s", out->imdb);
  }
}

static void apAbrirSubvisaoReviews(void) {
  apVisao = 1;
  apLimparInteracao();
  fila = revAtualTemSpoiler() ? AP_R_SPOILER : AP_R_ACOES;
  col = 0;
}

static void apFecharSubvisaoReviews(void) {
  apVisao = 0;
  apLimparInteracao();
  fila = AP_F_LINK;
  col = 0;
}

static void ativarFoco(int f, int c) {
  if (!apVisao) {
    if (f == AP_F_AMIGOS) {
      const SvAmigo *am = socialvis_amigo(c);
      if (am) trocarAmigo(am->id, 1);
    } else if (f == AP_F_HERO) {
      const char *pid = (temPerfil && perf.a.id[0]) ? perf.a.id : pessoa;
      if (c == 0) { snprintf(apPedidoJuntos, sizeof apPedidoJuntos, "%s", pid); apTemPedidoJuntos = 1; }
      else        { snprintf(apPedidoTrava,  sizeof apPedidoTrava,  "%s", pid); apTemPedidoTrava = 1; }
    } else if (f == AP_F_LINK) {
      apAbrirSubvisaoReviews();
    } else if (f == AP_F_CARTAZ && c >= 0 && c < apNPrat) {
      snprintf(pedido, sizeof pedido, "%s", apPrat[c].imdb);
      temPedido = 1;
    } else if (f == AP_F_SALVAR && c >= 0 && c < apNPrat) {
      apAlternarSalvo(apPrat[c].imdb, apPrat[c].tipo, apPrat[c].titulo, apPrat[c].poster);
    }
    return;
  }
  if (f == AP_R_VOLTAR) {
    if (c == 0) apFecharSubvisaoReviews();
    else if (c == 1 && perf.nResenhas > 1)
      apRevSel = (apRevSel + perf.nResenhas - 1) % perf.nResenhas;
    else if (c == 2 && perf.nResenhas > 1)
      apRevSel = (apRevSel + 1) % perf.nResenhas;
  } else if (f == AP_R_SPOILER && revAtualTemSpoiler()) {
    apSpoilerVisivel[apRevSel] = !apSpoilerVisivel[apRevSel];
  } else if (f == AP_R_ACOES) {
    if (c == 0) {
      ApItem ind;
      apDestaqueIndicacao(&ind);
      apAlternarSalvo(ind.imdb, ind.tipo, ind.titulo, ind.poster);
    } else if (c == 1) {
      const char *pid = (temPerfil && perf.a.id[0]) ? perf.a.id : pessoa;
      apJuntosEnviado = 1;
      snprintf(apPedidoJuntos, sizeof apPedidoJuntos, "%s", pid);
      apTemPedidoJuntos = 1;
    }
  }
}

static void ponteiroFocar(int f, int c) {
  int nc = temColunas(apVisao, f);
  if (c < 0 || c >= nc) return;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&apToqueShelf);
#endif
  fila = f;
  col = c;
}

static void ponteiroAtivar(int f, int c) {
  ponteiroFocar(f, c);
  ativarFoco(f, c);
}

void amigoperfil_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int nc;
  pediuRelogio = 0;
  if (!e || e->type != SDL_KEYDOWN) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toquerol_limpar(&apToqueShelf);
#endif
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (apVisao) apFecharSubvisaoReviews();
    else sair = 1;
    return;
  }
  if (fila < 0) {
    if (k == SDLK_UP) pediuRelogio = 1;
    return;
  }
  nc = temColunas(apVisao, fila);
  if (k == SDLK_LEFT) {
    if (col > 0) {
      col--;
      if (!apVisao && fila == AP_F_AMIGOS) {
        const SvAmigo *am = socialvis_amigo(col);
        if (am) trocarAmigo(am->id, 1);
      }
    } else if (!apVisao && (fila == AP_F_CARTAZ || fila == AP_F_SALVAR)) {
      sair = 1;
    }
  } else if (k == SDLK_RIGHT) {
    if (col + 1 < nc) {
      col++;
      if (!apVisao && fila == AP_F_AMIGOS) {
        const SvAmigo *am = socialvis_amigo(col);
        if (am) trocarAmigo(am->id, 1);
      }
    }
  } else if (k == SDLK_UP || k == SDLK_DOWN) {
    int d = (k == SDLK_UP) ? -1 : 1;
    int maxF = apVisao ? AP_R_N : AP_F_N;
    int nf;
    for (nf = fila + d; nf >= 0 && nf < maxF; nf += d) {
      int ncc = temColunas(apVisao, nf);
      if (ncc > 0) {
        int mesmoCol = (!apVisao && ((fila == AP_F_CARTAZ && nf == AP_F_SALVAR) ||
                                     (fila == AP_F_SALVAR && nf == AP_F_CARTAZ)));
        fila = nf;
        if (!mesmoCol && col >= ncc) col = ncc - 1;
        else if (mesmoCol && col >= ncc) col = ncc - 1;
        break;
      }
    }
    if (k == SDLK_UP && nf < 0) pediuRelogio = 1;
  } else if (k == SDLK_s && !apVisao && (fila == AP_F_CARTAZ || fila == AP_F_SALVAR)) {
    if (col >= 0 && col < apNPrat)
      apAlternarSalvo(apPrat[col].imdb, apPrat[col].tipo, apPrat[col].titulo, apPrat[col].poster);
  } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    ativarFoco(fila, col);
  }
}

void amigoperfil_atualizar(float dt, Uint32 agora) {
  int i, f, c, red = ajustes_animacoes_reduzidas();
  static Uint32 ult;
  socialvis_atualizar();
  // Recarrega so quando a revisao do socialvis muda; enquanto o perfil ainda
  // "indo" (atualizando) ou so para renovar "Amigos ha N dias" (a cada 60 s).
  // Parado, nada de refazer a prateleira a cada segundo.
  if (apRevPerf != socialvis_revisao() ||
      (perf.estado == SV_PERFIL_INDO && agora - ult > 1000u) || agora - ult > 60000u) {
    ult = agora; recarregar();
  }
  entrada = red ? 1.0f : anim_mola(entrada, 1.0f, dt, NV_MOLA_TELA);
  for (i = 0; i < AP_AMIGO_MAX; i++) {
    float alvo = (!apVisao && fila == AP_F_AMIGOS && col == i) ? 1.0f : 0.0f;
    apFocoAmigo[i] = red ? alvo : anim_mola(apFocoAmigo[i], alvo, dt, NV_MOLA_FOCO);
  }
  for (i = 0; i < 2; i++) {
    float alvo = (!apVisao && fila == AP_F_HERO && col == i) ? 1.0f : 0.0f;
    apFocoHero[i] = red ? alvo : anim_mola(apFocoHero[i], alvo, dt, NV_MOLA_FOCO);
  }
  { float alvo = (!apVisao && fila == AP_F_LINK) ? 1.0f : 0.0f;
    apFocoLink = red ? alvo : anim_mola(apFocoLink, alvo, dt, NV_MOLA_FOCO); }
  for (i = 0; i < AP_PRAT_MAX; i++) {
    float ac = (!apVisao && fila == AP_F_CARTAZ && col == i) ? 1.0f : 0.0f;
    float as = (!apVisao && fila == AP_F_SALVAR && col == i) ? 1.0f : 0.0f;
    apFocoCartaz[i] = red ? ac : anim_mola(apFocoCartaz[i], ac, dt, NV_MOLA_FOCO);
    apFocoSalvar[i] = red ? as : anim_mola(apFocoSalvar[i], as, dt, NV_MOLA_FOCO);
  }
  for (f = 0; f < AP_R_N; f++)
    for (c = 0; c < 3; c++) {
      float alvo = (apVisao && fila == f && col == c) ? 1.0f : 0.0f;
      apFocoRev[f][c] = red ? alvo : anim_mola(apFocoRev[f][c], alvo, dt, NV_MOLA_FOCO);
    }
}

// Mantido identico para tests/amigoperfil_estados.c (contrato de estado).
static int __attribute__((unused)) soFonte(void) {
  return perf.estado == SV_PERFIL_NAO_ACHOU && perf.porOnde != SV_FONTE_NUVIO;
}
static int __attribute__((unused)) semNumeros(void) {
  int final = perf.estado == SV_PERFIL_NAO_ACHOU || perf.estado == SV_PERFIL_NEGADO || perf.compartilha == 0;
  return final && perf.minutosMes < 0 && perf.filmesMes < 0 && perf.seriesCurso < 0 &&
         !(perf.recsVistas >= 0 && perf.recsTotal > 0);
}

static void apCorTok(GfxRect r, float raio, unsigned tok, float a) {
  gfx_cor(r, raio, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}

static void vidroPainel(GfxRect r, float a) {
  apCorTok(r, 28.0f / r.h, ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, a);
}

static int cqFamiliaDeChave(const char *chave) {
  if (!chave) return CQ_FAM_TRILHA;
  if (!strncmp(chave, "dir:", 4) || !strncmp(chave, "ator:", 5)) return CQ_FAM_DIRETOR;
  if (!strncmp(chave, "top:", 4) || !strncmp(chave, "trakt:", 6)) return CQ_FAM_PREMIO;
  if (!strncmp(chave, "trilha:", 7)) return CQ_FAM_TRILHA;
  return CQ_FAM_EXPLORADOR;
}

static void desdeTexto(char *dst, size_t tam) {
  dst[0] = 0;
  if (!strncmp(pessoa, "perfil:", 7)) {
    snprintf(dst, tam, "%s", i18n("Perfil desta conta"));
    return;
  }
  if (perf.desde > 0) {
    long long d = (long long)time(NULL) - perf.desde;
    int meses = (int)(d / (30 * 86400));
    int anos = (int)(d / (365 * 86400));
    if (anos >= 2) snprintf(dst, tam, i18n("Amigos há %d anos"), anos);
    else if (anos == 1) snprintf(dst, tam, "%s", i18n("Amigos há 1 ano"));
    else if (meses >= 2) snprintf(dst, tam, i18n("Amigos há %d meses"), meses);
    else if (meses == 1) snprintf(dst, tam, "%s", i18n("Amigos há 1 mês"));
    else {
      int dias = (int)(d / 86400);
      if (dias < 1) dias = 1;
      snprintf(dst, tam, dias == 1 ? i18n("Amigos há 1 dia") : i18n("Amigos há %d dias"), dias);
    }
  } else if (perf.porOnde != SV_FONTE_NUVIO) {
    snprintf(dst, tam, i18n("Via %s"), socialvis_fonte_nome(perf.porOnde));
  } else {
    snprintf(dst, tam, "%s", i18n("Amigo no Nuvio"));
  }
  if (perf.estado == SV_PERFIL_INDO) {
    size_t k = strlen(dst);
    snprintf(dst + k, tam - k, " \xc2\xb7 %s", i18n("Atualizando…"));
  } else if (soFonte()) {
    size_t k = strlen(dst);
    snprintf(dst + k, tam - k, " \xc2\xb7 %s", socialvis_fonte_nome(perf.porOnde));
  }
}

static void desenharCartazTipografico(GfxRect r, const char *titulo, const char *sub,
                                      const char *imdb, float raio, float a) {
  static const float PAL[][3] = {
    {0.19f, 0.12f, 0.13f}, {0.11f, 0.15f, 0.22f}, {0.14f, 0.17f, 0.14f},
    {0.18f, 0.14f, 0.20f}, {0.13f, 0.14f, 0.17f}, {0.20f, 0.15f, 0.11f}
  };
  unsigned h = 2166136261u;
  const char *s = (imdb && imdb[0]) ? imdb : (titulo ? titulo : "nv");
  int idx;
  for (; *s; s++) { h ^= (unsigned char)*s; h *= 16777619u; }
  idx = (int)(h % 6u);
  gfx_cor(r, raio, PAL[idx][0], PAL[idx][1], PAL[idx][2], a);
  gfx_luz_canto(r, raio, r.w * 0.85f, r.h * 0.15f, r.w * 0.85f,
                1.0f, 0.92f, 0.84f, 0.10f * a);
  if (sub && sub[0]) {
    TxtLinha ls = txt_linha_corta_bruta(TXT_ILHA_HORA, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 224, r.w - 28.0f);
    txt_desenhar_alpha(ls, r.x + 14.0f, r.y + 14.0f, a);
  }
  if (titulo && titulo[0]) {
    txt_bloco_bruto(TXT_ROW_TITULO, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                    r.x + 14.0f, r.y + r.h * 0.34f, r.w - 28.0f, 30.0f, a, 3);
  }
}

static void desenharPosterOuTipografia(GfxRect r, const ApItem *it, float f, float a) {
  GfxRect lifted = {
    r.x - r.w * 0.03f * f,
    r.y - r.h * 0.03f * f,
    r.w * (1.0f + 0.06f * f),
    r.h * (1.0f + 0.06f * f)
  };
  float raio = NV_RAIO_CARD * lifted.w / lifted.h;
  GLuint tex = it->poster[0] ? tex_obter_larg(it->poster, lifted.w) : 0;
  svd_aro_foco(lifted, raio, f, a);
  if (tex) svd_poster(lifted, it->poster, raio, a);
  else desenharCartazTipografico(lifted, it->titulo, it->sub, it->imdb, raio, a);
}

static void desenharBarraAmigos(float cx, float cy, float cw, float a) {
  int n = socialvis_n_amigos();
  float x = cx - apAmigosScroll, fimX = cx + cw;
  int i;
  if (n <= 0) return;
  GfxRecorteAnt clip = gfx_recorte_dentro(cx - 6.0f, cy - 6.0f, cw + 12.0f, 50.0f);
  for (i = 0; i < n; i++) {
    const SvAmigo *am = socialvis_amigo(i);
    char curto[64];
    float f = i < AP_AMIGO_MAX ? apFocoAmigo[i] : 0.0f;
    int ativo = !strcmp(am->id, pessoa);
    TxtLinha ln;
    float pw, ph = 38.0f;
    if (!am) continue;
    socialvis_nome_curto(am->nome, curto, sizeof curto);
    ln = txt_linha_bruta(TXT_ILHA_SEG, curto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    pw = 12.0f + 22.0f + 8.0f + (float)ln.w + 14.0f;
    if (ativo && x + pw > fimX) apAmigosScroll += (x + pw - fimX) + 16.0f;
    if (ativo && x < cx) { apAmigosScroll -= (cx - x); if (apAmigosScroll < 0.0f) apAmigosScroll = 0.0f; }
    {
      GfxRect pr = { x, cy, pw, ph };
      if (pr.x + pr.w >= cx - 4.0f && pr.x <= fimX + 4.0f) {
        if (f > 0.01f) plrui_pilula_foco(pr, a * f);
        if (f < 0.99f) {
          if (ativo) apCorTok(pr, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * (1.0f - f));
          else plrui_material_plano(pr, ph * 0.5f, a * (1.0f - f));
        }
        svd_avatar((GfxRect){ pr.x + 8.0f, pr.y + 8.0f, 22.0f, 22.0f },
                   am->avatar, am->nome, am->id, a);
        {
          int ink = (f > 0.5f) ? plrui_tinta() : ativo ? 245 : 210;
          TxtLinha lt = txt_linha_bruta(TXT_ILHA_SEG, curto, ink, ink, ink, 255);
          txt_desenhar_alpha(lt, pr.x + 38.0f, pr.y + (ph - (float)lt.h) * 0.5f, a);
        }
        ponteiro_alvo(pr.x, pr.y, pr.w, pr.h, ponteiroFocar, ponteiroAtivar, AP_F_AMIGOS, i);
      }
    }
    x += pw + 10.0f;
  }
  gfx_recorte_voltar(clip);
}

static void desenharColunaAfinidade(GfxRect r, float a) {
  TxtLinha rot = txt_linha(TXT_ILHA_SUB, "Afinidade", GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
  const SvCmp *m = &perf.cmp[SV_CMP_MATCH];
  char sub[96] = "", pct[16];
  txt_desenhar_alpha(rot, r.x, r.y, a);
  if (m->estado == SV_CMPE_OK) {
    float ar, ag, ab;
    TxtLinha val, ls;
    ajustes_acento(&ar, &ag, &ab);
    snprintf(pct, sizeof pct, "%d%%", m->pct);
    val = txt_linha_bruta(TXT_TITULO2, pct, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(val, r.x, r.y + 30.0f, a);
    plrui_trilho((GfxRect){ r.x + (float)val.w + 14.0f, r.y + 50.0f, 92.0f, 5.0f },
                 anim_clamp((float)m->pct / 100.0f, 0.0f, 1.0f), ar, ag, ab, a);
    ls = txt_linha(TXT_ILHA_SUB, "Gostos em comum", GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
    txt_desenhar_alpha(ls, r.x, r.y + 78.0f, a);
  } else if (m->estado == SV_CMPE_POUCOS) {
    TxtLinha val = txt_linha(TXT_ILHA_NOME, "Em formação", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    TxtLinha ls;
    txt_desenhar_alpha(val, r.x, r.y + 34.0f, a);
    snprintf(sub, sizeof sub, i18n("%d de %d em comum"), m->total, SV_CMP_MIN);
    ls = txt_linha_corta_bruta(TXT_ILHA_SUB, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 158, r.w - 8.0f);
    txt_desenhar_alpha(ls, r.x, r.y + 76.0f, a);
  } else {
    const char *tit = m->estado == SV_CMPE_CARREGANDO ? i18n("Carregando…")
                    : (m->estado == SV_CMPE_PRIVADO || m->estado == SV_CMPE_EU_PRIVADO)
                      ? i18n("Privado") : i18n("Sem dados");
    const char *ap = m->estado == SV_CMPE_CARREGANDO ? i18n("Calculando afinidade")
                   : m->estado == SV_CMPE_EU_PRIVADO ? i18n("Ative sua atividade para comparar")
                   : m->estado == SV_CMPE_PRIVADO    ? i18n("Atividade ocultada por este perfil")
                   : soFonte()                       ? i18n("Sem perfil Nuvio vinculado")
                                                     : i18n("Aguardando atividade em comum");
    TxtLinha val = txt_linha_bruta(TXT_ILHA_NOME, tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 224);
    TxtLinha ls  = txt_linha_corta_bruta(TXT_ILHA_SUB, ap, GFX_TOK_BYTES(NV_C_GLASS_FG), 158, r.w - 8.0f);
    txt_desenhar_alpha(val, r.x, r.y + 34.0f, a);
    txt_desenhar_alpha(ls, r.x, r.y + 76.0f, a);
  }
}

static void desenharColunaVistos(GfxRect r, float a) {
  TxtLinha rot = txt_linha(TXT_ILHA_SUB, "Vistos pelos dois", GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
  const SvCmp *c = &perf.cmp[SV_CMP_COMUM];
  txt_desenhar_alpha(rot, r.x, r.y, a);
  if (c->estado == SV_CMPE_OK) {
    char pF[32], pS[32], lin[96];
    TxtLinha val, ls;
    const char *sub;
    snprintf(pF, sizeof pF, c->filmes == 1 ? i18n("%d filme") : i18n("%d filmes"), c->filmes);
    snprintf(pS, sizeof pS, c->series == 1 ? i18n("%d série") : i18n("%d séries"), c->series);
    snprintf(lin, sizeof lin, "%s \xc2\xb7 %s", pF, pS);
    val = txt_linha_corta_bruta(TXT_ILHA_NOME, lin, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - 8.0f);
    sub = perf.generosComum[0] ? perf.generosComum
        : (c->filmes + c->series == 0 ? i18n("Nenhum título em comum ainda")
                                      : i18n("Títulos em comum"));
    ls = txt_linha_corta_bruta(TXT_ILHA_SUB, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 158, r.w - 8.0f);
    txt_desenhar_alpha(val, r.x, r.y + 34.0f, a);
    txt_desenhar_alpha(ls, r.x, r.y + 76.0f, a);
  } else {
    const char *tit = c->estado == SV_CMPE_CARREGANDO ? i18n("Carregando…")
                    : (c->estado == SV_CMPE_PRIVADO || c->estado == SV_CMPE_EU_PRIVADO)
                      ? i18n("Privado") : "\xe2\x80\x94";
    const char *ap = (c->estado == SV_CMPE_PRIVADO || c->estado == SV_CMPE_EU_PRIVADO)
                     ? i18n("Sem histórico compartilhado") : i18n("Sem histórico em comum");
    TxtLinha val = txt_linha_bruta(TXT_ILHA_NOME, tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 224);
    TxtLinha ls  = txt_linha_corta_bruta(TXT_ILHA_SUB, ap, GFX_TOK_BYTES(NV_C_GLASS_FG), 158, r.w - 8.0f);
    txt_desenhar_alpha(val, r.x, r.y + 34.0f, a);
    txt_desenhar_alpha(ls, r.x, r.y + 76.0f, a);
  }
}

static void desenharColunaSelos(GfxRect r, const char *shortName, float a) {
  char hdr[96];
  TxtLinha rot;
  int i, n;
  snprintf(hdr, sizeof hdr, i18n("Selos de %s"), shortName);
  rot = txt_linha_corta_bruta(TXT_ILHA_SUB, hdr, GFX_TOK_BYTES(NV_C_GLASS_FG), 158, r.w - 4.0f);
  txt_desenhar_alpha(rot, r.x, r.y, a);
  if (perf.estado == SV_PERFIL_NEGADO || perf.compartilha == 0) {
    TxtLinha ls = txt_linha(TXT_ILHA_SUB, "Privado", GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
    txt_desenhar_alpha(ls, r.x, r.y + 42.0f, a);
    return;
  }
  n = perf.nConquistas < 6 ? perf.nConquistas : 6;
  if (n <= 0) {
    const char *msg = perf.estado == SV_PERFIL_INDO ? i18n("Carregando…") : i18n("Nenhum selo ainda");
    TxtLinha ls = txt_linha_bruta(TXT_ILHA_SUB, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
    txt_desenhar_alpha(ls, r.x, r.y + 42.0f, a);
    return;
  }
  for (i = 0; i < n; i++) {
    char arq[48], sub[80], cam[512];
    int fam = cqFamiliaDeChave(perf.conquistas[i].chave);
    int niv = perf.conquistas[i].nivel > 0 ? perf.conquistas[i].nivel : 1;
    float lado = 52.0f, sx = r.x + (float)i * (lado + 8.0f), sy = r.y + 36.0f;
    GfxRect sr = { sx, sy, lado, lado };
    GLuint tex = 0;
    if (sx + lado > r.x + r.w + 2.0f) break;
    if (cqarte_arquivo(perf.conquistas[i].chave, fam, niv, arq, sizeof arq)) {
      snprintf(sub, sizeof sub, "conquistas/%s", arq);
      gfx_arte_caminho(sub, cam, sizeof cam);
      tex = tex_obter_larg(cam, lado);
    }
    if (tex) {
      gfx_rect(sr, tex, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
    } else {
      CqTinta t = cqarte_tinta(perf.conquistas[i].chave, fam, niv);
      gfx_cor(sr, 0.32f, t.r / 255.0f, t.g / 255.0f, t.b / 255.0f, 0.90f * a);
      gfx_icone((GfxRect){ sx + 13.0f, sy + 13.0f, 26.0f, 26.0f }, "aj_star", 1, 1, 1, a);
    }
  }
}

static void desenharVisaoPerfil(float cx, float cw, float a, Uint32 agora) {
  char shortNome[64], subHero[96], titShelf[128];
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  // 1. Barra de amigos em (96,48); sem breadcrumb caixa-alta.
  desenharBarraAmigos(cx, 48.0f, cw - (ajustes_relogio_ligado() ? ANC(132.0f) : 0.0f), a);
  if (!temPerfil) {
    TxtLinha v = txt_linha(TXT_TITULO2, "Perfil indisponível", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(v, cx, 210.0f, a);
    return;
  }
  socialvis_nome_curto(perf.a.nome[0] ? perf.a.nome : pessoa, shortNome, sizeof shortNome);
  // 2. Hero.
  {
    GfxRect avR = { cx, 152.0f, 78.0f, 78.0f };
    TxtLinha nm = txt_linha_bruta(TXT_TITULO2, shortNome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    TxtLinha ds;
    float wJ = plrui_botao_largura("Assistir Juntos", "aj_users");
    float wT = plrui_botao_largura("Travar série", "aj_lock");
    float bxJ = cx, bxT = bxJ + wJ + 12.0f, by = 476.0f;   // acoes em (96,476), gap 12
    svd_avatar(avR, perf.a.avatar, perf.a.nome, perf.a.id, a);
    if (perf.a.agora) svd_ponto_vivo(avR.x + 68.0f, avR.y + 68.0f, 12.0f, 3.0f, a, agora);
    txt_desenhar_alpha(nm, cx + 96.0f, 146.0f, a);
    if (perf.a.selo[0]) {
      const char *sl = !strcmp(perf.a.selo, "criador") ? i18n("Criador") : perf.a.selo;
      TxtLinha ls = txt_linha_bruta(TXT_ILHA_HORA, sl, GFX_TOK_BYTES(NV_C_STATUS_YELLOW), 255);
      GfxRect sr = { cx + 96.0f + (float)nm.w + 14.0f, 158.0f, (float)ls.w + 20.0f, 26.0f };
      gfx_cor(sr, 0.5f, ar, ag, ab, 0.18f * a);
      txt_desenhar_alpha(ls, sr.x + 10.0f, sr.y + (sr.h - (float)ls.h) * 0.5f, a);
    }
    desdeTexto(subHero, sizeof subHero);
    ds = txt_linha_corta_bruta(TXT_ILHA_SUB, subHero, GFX_TOK_BYTES(NV_C_GLASS_FG), 158, cx + cw - (cx + 112.0f) - 360.0f);
    txt_desenhar_alpha(ds, cx + 96.0f, 210.0f, a);
    plrui_botao(bxJ, by, "Assistir Juntos", "aj_users", apFocoHero[0], a);
    ponteiro_alvo(bxJ, by, wJ, 60.0f, ponteiroFocar, ponteiroAtivar, AP_F_HERO, 0);
    plrui_botao(bxT, by, "Travar série", "aj_lock", apFocoHero[1], a);
    ponteiro_alvo(bxT, by, wT, 60.0f, ponteiroFocar, ponteiroAtivar, AP_F_HERO, 1);
  }
  // 3. Faixa comparativa em vidro de 3 colunas.
  {
    GfxRect strip = { cx, 332.0f, cw, 130.0f };
    float w1 = cw * 0.28f, w2 = cw * 0.35f, w3 = cw - w1 - w2;
    vidroPainel(strip, a);
    desenharColunaAfinidade((GfxRect){ strip.x + 24.0f, strip.y + 16.0f, w1 - 36.0f, 98.0f }, a);
    apCorTok((GfxRect){ strip.x + w1, strip.y + 18.0f, 1.0f, strip.h - 36.0f }, 0, NV_C_GLASS_DIVIDER, a);
    desenharColunaVistos((GfxRect){ strip.x + w1 + 24.0f, strip.y + 16.0f, w2 - 36.0f, 98.0f }, a);
    apCorTok((GfxRect){ strip.x + w1 + w2, strip.y + 18.0f, 1.0f, strip.h - 36.0f }, 0, NV_C_GLASS_DIVIDER, a);
    desenharColunaSelos((GfxRect){ strip.x + w1 + w2 + 24.0f, strip.y + 16.0f, w3 - 38.0f, 98.0f },
                       shortNome, a);
  }
  // 4. Fileira inferior + link Avaliacoes e indicacoes.
  {
    TxtLinha lLink = txt_linha(TXT_ILHA_SEG, "Avaliações e indicações \xe2\x86\x92",
                               apFocoLink > 0.5f ? plrui_tinta() : 214,
                               apFocoLink > 0.5f ? plrui_tinta() : 213,
                               apFocoLink > 0.5f ? plrui_tinta() : 220, 255);
    GfxRect rLink = { cx + cw - ((float)lLink.w + 28.0f), 184.0f, (float)lLink.w + 28.0f, 40.0f };   // segmentado em (1572,184)
    TxtLinha tSec;
    snprintf(titShelf, sizeof titShelf,
             apTodosVistos ? i18n("O que %s curtiu")
                           : i18n("O que %s gostou e você ainda não viu"),
             shortNome);
    tSec = txt_linha_corta_bruta(TXT_V2_GRUPO, titShelf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
    txt_desenhar_alpha(tSec, cx, 580.0f, a);   // titulo da fileira em y 580
    if (apFocoLink > 0.01f) plrui_pilula_foco(rLink, a * apFocoLink);
    if (apFocoLink < 0.99f) plrui_material_plano(rLink, rLink.h * 0.5f, a * (1.0f - apFocoLink));
    txt_desenhar_alpha(lLink, rLink.x + 14.0f, rLink.y + (rLink.h - (float)lLink.h) * 0.5f, a);
    ponteiro_alvo(rLink.x, rLink.y, rLink.w, rLink.h, ponteiroFocar, ponteiroAtivar, AP_F_LINK, 0);
  }
  // 5. Cartazes 2:3 + chip Salvar / ✓ Salvo.
  if (apNPrat <= 0) {
    GfxRect vaz = { cx, 628.0f, cw, 160.0f };
    const char *msg = (perf.estado == SV_PERFIL_NEGADO || perf.compartilha == 0)
                      ? i18n("Este perfil não compartilha atividade com você")
                      : i18n("Nenhum título curtido ou recomendado ainda");
    TxtLinha lm = txt_linha_bruta(TXT_ILHA_NOME, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), 168);
    vidroPainel(vaz, a);
    txt_desenhar_alpha(lm, vaz.x + 28.0f, vaz.y + (vaz.h - (float)lm.h) * 0.5f, a);
  } else {
    float cardW = 212.0f, cardH = 318.0f;
    float gap = (cw - (float)AP_PRAT_MAX * cardW) / (float)(AP_PRAT_MAX - 1);
    float y0 = 628.0f;
    int i;
    gap = 20.0f;   // posters com gap 20
    for (i = 0; i < apNPrat; i++) {
      const ApItem *it = &apPrat[i];
      GfxRect r = { cx + (float)i * (cardW + gap), y0, cardW, cardH };
      int salvo = salvos_tem(it->imdb);
      float fc = apFocoCartaz[i], fs = apFocoSalvar[i];
      const char *rotChip = salvo ? i18n("Salvo") : i18n("Salvar");
      TxtLinha lc = txt_linha_bruta(TXT_ILHA_HORA, rotChip,
                              fs > 0.5f ? plrui_tinta() : salvo ? 245 : 230,
                              fs > 0.5f ? plrui_tinta() : salvo ? 244 : 229,
                              fs > 0.5f ? plrui_tinta() : salvo ? 242 : 235, 255);
      float chipW = 10.0f + 15.0f + 5.0f + (float)lc.w + 10.0f, chipH = 30.0f;
      GfxRect chipR = { r.x + r.w - chipW - 9.0f, r.y + r.h - chipH - 9.0f, chipW, chipH };
      TxtLinha lt = txt_linha_corta_bruta(TXT_ILHA_SUB, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cardW);
      TxtLinha lm = txt_linha_corta_bruta(TXT_ILHA_HORA, it->sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 158, cardW);
      desenharPosterOuTipografia(r, it, fc, a);
      ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFocar, ponteiroAtivar, AP_F_CARTAZ, i);
      if (fs > 0.01f) plrui_pilula_foco(chipR, a * fs);
      if (fs < 0.99f) apCorTok(chipR, 0.5f, (NV_C_BG & 0xFFFFFF00u) | 0xDBu, a * (1.0f - fs));
      {
        float ic = fs > 0.5f ? (float)plrui_tinta() / 255.0f : salvo ? ar : 0.90f;
        float ig = fs > 0.5f ? (float)plrui_tinta() / 255.0f : salvo ? ag : 0.90f;
        float ib = fs > 0.5f ? (float)plrui_tinta() / 255.0f : salvo ? ab : 0.92f;
        gfx_icone((GfxRect){ chipR.x + 10.0f, chipR.y + 7.5f, 15.0f, 15.0f },
                  salvo ? "aj_check" : "aj_bookmark", ic, ig, ib, a);
      }
      txt_desenhar_alpha(lc, chipR.x + 30.0f, chipR.y + (chipH - (float)lc.h) * 0.5f, a);
      ponteiro_alvo(chipR.x, chipR.y, chipR.w, chipR.h, ponteiroFocar, ponteiroAtivar, AP_F_SALVAR, i);
      txt_desenhar_alpha(lt, r.x, r.y + r.h + 12.0f, a);
      txt_desenhar_alpha(lm, r.x, r.y + r.h + 40.0f, a);
    }
  }
}

static void desenharVisaoReviews(float cx, float cw, float a) {
  char shortNome[64], titCard[128], notaTxt[32];
  ApItem ind;
  float artW = cw * 0.36f, rx = cx + artW + 28.0f, rw = cw - artW - 28.0f;
  float cardY = 104.0f;
  const SvResenha *rv = (temPerfil && perf.nResenhas > 0 && apRevSel >= 0 && apRevSel < perf.nResenhas)
                        ? &perf.resenhas[apRevSel] : NULL;
  socialvis_nome_curto(perf.a.nome[0] ? perf.a.nome : pessoa, shortNome, sizeof shortNome);
  apDestaqueIndicacao(&ind);
  // 1. Breadcrumb e voltar.
  {
    float bw = plrui_botao_largura("Perfil", "aj_arrow-left");
    TxtLinha sep = txt_linha_bruta(TXT_ILHA_SUB, "  /  ", GFX_TOK_BYTES(NV_C_GLASS_FG), 97);
    TxtLinha dst = txt_linha(TXT_ILHA_SUB, "Avaliações e indicações", GFX_TOK_BYTES(NV_C_GLASS_FG), 224);
    GfxRect br = { cx, 34.0f, bw, 52.0f };
    float f = apFocoRev[AP_R_VOLTAR][0];
    if (f > 0.01f) plrui_pilula_foco(br, a * f);
    if (f < 0.99f) plrui_material_plano(br, br.h * 0.5f, a * (1.0f - f));
    {
      int ink = f > 0.5f ? plrui_tinta() : 230;
      float k = (float)ink / 255.0f;
      TxtLinha lp = txt_linha(TXT_ILHA_SEG, "Perfil", ink, ink, ink, 255);
      gfx_icone((GfxRect){ br.x + 18.0f, br.y + 16.0f, 20.0f, 20.0f }, "aj_arrow-left", k, k, k, a);
      txt_desenhar_alpha(lp, br.x + 46.0f, br.y + (br.h - (float)lp.h) * 0.5f, a);
      ponteiro_alvo(br.x, br.y, br.w, br.h, ponteiroFocar, ponteiroAtivar, AP_R_VOLTAR, 0);
      txt_desenhar_alpha(sep, br.x + br.w + 8.0f, 48.0f, a);
      txt_desenhar_alpha(dst, br.x + br.w + 8.0f + (float)sep.w, 48.0f, a);
    }
    if (temPerfil && perf.nResenhas > 1) {
      char pag[32];
      TxtLinha lp;
      float px = cx + cw - 110.0f;
      snprintf(pag, sizeof pag, "%d / %d", apRevSel + 1, perf.nResenhas);
      lp = txt_linha_bruta(TXT_ILHA_NUM, pag, GFX_TOK_BYTES(NV_C_GLASS_FG), 168);
      {
        GfxRect rP = { px - 44.0f, 40.0f, 38.0f, 38.0f };
        GfxRect rN = { px + 56.0f, 40.0f, 38.0f, 38.0f };
        float fp = apFocoRev[AP_R_VOLTAR][1], fn = apFocoRev[AP_R_VOLTAR][2];
        if (fp > 0.01f) plrui_pilula_foco(rP, a * fp); else plrui_material_plano(rP, 19.0f, a);
        gfx_icone((GfxRect){ rP.x + 9.0f, rP.y + 9.0f, 20.0f, 20.0f }, "aj_chevron-left",
                  fp > 0.5f ? (float)plrui_tinta() / 255.0f : 0.9f,
                  fp > 0.5f ? (float)plrui_tinta() / 255.0f : 0.9f,
                  fp > 0.5f ? (float)plrui_tinta() / 255.0f : 0.9f, a);
        ponteiro_alvo(rP.x, rP.y, rP.w, rP.h, ponteiroFocar, ponteiroAtivar, AP_R_VOLTAR, 1);
        txt_desenhar_alpha(lp, px + (50.0f - (float)lp.w) * 0.5f, 48.0f, a);
        if (fn > 0.01f) plrui_pilula_foco(rN, a * fn); else plrui_material_plano(rN, 19.0f, a);
        gfx_icone((GfxRect){ rN.x + 9.0f, rN.y + 9.0f, 20.0f, 20.0f }, "aj_chevron-right",
                  fn > 0.5f ? (float)plrui_tinta() / 255.0f : 0.9f,
                  fn > 0.5f ? (float)plrui_tinta() / 255.0f : 0.9f,
                  fn > 0.5f ? (float)plrui_tinta() / 255.0f : 0.9f, a);
        ponteiro_alvo(rN.x, rN.y, rN.w, rN.h, ponteiroFocar, ponteiroAtivar, AP_R_VOLTAR, 2);
      }
    }
  }
  // 2. Esquerda: arte do titulo em destaque.
  {
    GfxRect arR = { cx, cardY, artW, 740.0f };
    const char *img = ind.poster[0] ? ind.poster : ind.arte;
    GLuint tex = img[0] ? tex_obter_larg(img, arR.w) : 0;
    float raio = 20.0f / arR.h;
    if (tex) {
      gfx_card_forcar_cover_atual = 1.0f;
      svd_poster(arR, img, raio, a);
      gfx_card_forcar_cover_atual = 0.0f;
      gfx_veu_base(arR, raio, 0.68f, 0.94f * a);
    } else {
      desenharCartazTipografico(arR, ind.titulo[0] ? ind.titulo : shortNome,
                                ind.sub, ind.imdb, raio, a);
      gfx_veu_base(arR, raio, 0.55f, 0.72f * a);
    }
    if (ind.titulo[0]) {
      TxtLinha ey = txt_linha_bruta(TXT_V2_KICK,
                                    !strcmp(ind.tipo, "series") ? i18n("SÉRIE") : i18n("FILME"),
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 224);
      TxtLinha tt = txt_linha_corta_bruta(TXT_TITULO2, ind.titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, arR.w - 48.0f);
      TxtLinha sb = txt_linha_corta_bruta(TXT_ILHA_SUB, ind.sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 168, arR.w - 48.0f);
      txt_desenhar_alpha(ey, arR.x + 24.0f, arR.y + arR.h - 140.0f, a);
      txt_desenhar_alpha(tt, arR.x + 24.0f, arR.y + arR.h - 110.0f, a);
      txt_desenhar_alpha(sb, arR.x + 24.0f, arR.y + arR.h - 54.0f, a);
    }
  }
  // 3. Direita superior: Avaliacao de <Nome>.
  {
    GfxRect revR = { rx, cardY, rw, 392.0f };
    float tx = revR.x + 28.0f, ty = revR.y + 24.0f, tw = revR.w - 56.0f;
    vidroPainel(revR, a);
    snprintf(titCard, sizeof titCard, i18n("Avaliação de %s"), shortNome);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_ILHA_NOME, titCard, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw - 140.0f),
                       tx, ty, a);
    if (rv && rv->nota10 > 0) {
      socialvis_nota_texto(rv->nota10, notaTxt, sizeof notaTxt);
      {
        TxtLinha ln = txt_linha_bruta(TXT_ILHA_SEG, notaTxt, GFX_TOK_BYTES(NV_C_STATUS_YELLOW), 255);
        txt_desenhar_alpha(ln, tx + tw - (float)ln.w, ty + 3.0f, a);
      }
    }
    ty += 44.0f;
    if (!rv) {
      TxtLinha lv = txt_linha(TXT_ILHA_SUB, "Sem avaliações escritas ainda", GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
      txt_desenhar_alpha(lv, tx, ty + 20.0f, a);
    } else {
      // Tag pills
      float px = tx;
      int bit, nTags = 0;
      for (bit = 0; bit < 15 && nTags < 4; bit++) {
        const char *tn;
        if (!(rv->tags & (1 << bit))) continue;
        tn = socialvis_tag_nome(bit);
        if (!tn || !tn[0]) continue;
        {
          TxtLinha lt = txt_linha_bruta(TXT_ILHA_HORA, tn, GFX_TOK_BYTES(NV_C_GLASS_FG), 224);
          float pw = (float)lt.w + 22.0f;
          if (px + pw > tx + tw) break;
          plrui_material_plano((GfxRect){ px, ty, pw, 28.0f }, 14.0f, a);
          txt_desenhar_alpha(lt, px + 11.0f, ty + (28.0f - (float)lt.h) * 0.5f, a);
          px += pw + 8.0f;
          nTags++;
        }
      }
      if (nTags > 0) ty += 40.0f;
      if (rv->spoiler && !apSpoilerVisivel[apRevSel]) {
        GfxRect spR = { tx, ty + 4.0f, tw, 180.0f };
        float wb = plrui_botao_largura("Mostrar spoiler", "aj_eye");
        float bx = spR.x + (spR.w - wb) * 0.5f, by = spR.y + 84.0f;
        plrui_material_plano(spR, 14.0f, a);
        apCorTok((GfxRect){ spR.x + 20.0f, spR.y + 24.0f, tw * 0.72f, 16.0f }, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
        apCorTok((GfxRect){ spR.x + 20.0f, spR.y + 50.0f, tw * 0.54f, 16.0f }, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG : NV_C_SOLID_SEG, a);
        {
          TxtLinha av = txt_linha(TXT_ILHA_HORA, "Contém spoiler", GFX_TOK_BYTES(NV_C_STATUS_YELLOW), 255);
          txt_desenhar_alpha(av, spR.x + (spR.w - (float)av.w) * 0.5f, spR.y + 42.0f, a);
        }
        plrui_botao(bx, by, "Mostrar spoiler", "aj_eye", apFocoRev[AP_R_SPOILER][0], a);
        ponteiro_alvo(bx, by, wb, 60.0f, ponteiroFocar, ponteiroAtivar, AP_R_SPOILER, 0);
      } else {
        if (rv->texto[0]) {
          txt_bloco_bruto(TXT_V2_26, rv->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), tx, ty + 8.0f, tw, 32.0f, a, 5);
        } else {
          TxtLinha sn = txt_linha(TXT_ILHA_SUB, "Avaliou sem comentário escrito", GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
          txt_desenhar_alpha(sn, tx, ty + 16.0f, a);
        }
        if (rv->spoiler) {
          float wb = plrui_botao_largura("Ocultar", "aj_eye-off");
          float by = revR.y + revR.h - 76.0f;
          plrui_botao(tx, by, "Ocultar", "aj_eye-off", apFocoRev[AP_R_SPOILER][0], a);
          ponteiro_alvo(tx, by, wb, 60.0f, ponteiroFocar, ponteiroAtivar, AP_R_SPOILER, 0);
        }
      }
    }
  }
  // 4. Direita inferior: Indicacoes.
  {
    GfxRect indR = { rx, cardY + 412.0f, rw, 328.0f };
    float tx = indR.x + 28.0f, ty = indR.y + 24.0f, tw = indR.w - 56.0f;
    char hdr[128], msg[256], qTxt[48] = "";
    int salvo = ind.imdb[0] ? salvos_tem(ind.imdb) : 0;
    float wS, wJ, by = indR.y + 158.0f;
    vidroPainel(indR, a);
    snprintf(hdr, sizeof hdr, i18n("Indicação para %s"), shortNome);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_ILHA_NOME, hdr, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw - 120.0f),
                       tx, ty, a);
    if (temPerfil && perf.nMandou > 0) {
      socialvis_quando(perf.mandou[apIndSel].quando, qTxt, sizeof qTxt);
      if (qTxt[0]) {
        TxtLinha lq = txt_linha_bruta(TXT_ILHA_HORA, qTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
        txt_desenhar_alpha(lq, tx + tw - (float)lq.w, ty + 4.0f, a);
      }
      if (perf.mandou[apIndSel].resposta[0])
        snprintf(msg, sizeof msg, "\"%s\"", perf.mandou[apIndSel].resposta);
      else
        snprintf(msg, sizeof msg, "%s \xc2\xb7 %s", ind.titulo,
                 socialvis_enviada_rotulo(&perf.mandou[apIndSel], NULL));
    } else if (ind.titulo[0]) {
      snprintf(msg, sizeof msg, i18n("Que tal assistir %s juntos?"), ind.titulo);
    } else {
      snprintf(msg, sizeof msg, "%s", i18n("Nenhuma indicação recente"));
    }
    txt_bloco_bruto(TXT_V2_26, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), tx, ty + 48.0f, tw, 32.0f, a, 2);
    wS = plrui_botao_largura("Salvei", salvo ? "aj_check" : "aj_bookmark");
    wJ = plrui_botao_largura("Vamos ver juntos!", apJuntosEnviado ? "aj_check" : "aj_users");
    plrui_botao(tx, by, "Salvei", salvo ? "aj_check" : "aj_bookmark", apFocoRev[AP_R_ACOES][0], a);
    ponteiro_alvo(tx, by, wS, 60.0f, ponteiroFocar, ponteiroAtivar, AP_R_ACOES, 0);
    plrui_botao(tx + wS + 14.0f, by, "Vamos ver juntos!",
                apJuntosEnviado ? "aj_check" : "aj_users", apFocoRev[AP_R_ACOES][1], a);
    ponteiro_alvo(tx + wS + 14.0f, by, wJ, 60.0f, ponteiroFocar, ponteiroAtivar, AP_R_ACOES, 1);
    if (salvo || apJuntosEnviado) {
      char st[192];
      if (apJuntosEnviado) snprintf(st, sizeof st, i18n("Convite enviado a %s."), shortNome);
      else snprintf(st, sizeof st, i18n("%s está nos seus salvos."), ind.titulo);
      txt_desenhar_alpha(txt_linha_corta_bruta(TXT_ILHA_HORA, st, GFX_TOK_BYTES(NV_C_STATUS_GREEN), 255, tw),
                         tx, by + 76.0f, a);
    }
  }
}

void amigoperfil_desenhar(Uint32 agora) {
  float a = anim_clamp(entrada, 0.0f, 1.0f), cx, cw;
  if (a <= 0.01f) return;
  TXT_INI();
  apCorTok((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0, (NV_C_BG & 0xFFFFFF00u) | 0xF5u, a);
  t21_inicio(&cx, &cw);
  if (apVisao) desenharVisaoReviews(cx, cw, a);
  else desenharVisaoPerfil(cx, cw, a, agora);
  TXT_FIM();
}
