// Perfil do amigo, S-13/S-14. O histórico vem só das fontes autorizadas para a pessoa.
#include "amigoperfil.h"
#include "artechega.h"
#include "focovivo.h"
#include "movfoco.h"
#include "pessoas.h"
#include "f07_social.h"
#include "f07_motion.h"
#include "okgesto.h"
#include "perfis.h"
#include "conquistasdados.h"
#include "socialvis.h"
#include "catalogo.h"
extern __attribute__((weak)) void farolsinal_uso_limpar_alvo(const CatItem *ci);
// Alguns testes do perfil são ligados sem o módulo de travas.
#include "travaui.h"
__attribute__((weak)) int travaui_aberta(void) { return 0; }
#include "svdesenho.h"
#include "ajustes.h"
#include "anim.h"
#include "fusao.h"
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

#define AP_PRAT_MAX   13
#define AP_REV_MAX    6
#define AP_AMIGO_MAX  SV_AMIGOS_MAX

enum {
  AP_F_AMIGOS = 0,
  AP_F_HERO,
  AP_F_LINK,
  AP_F_COMUM,
  AP_F_COMUM_SALVAR,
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
static ApItem apPrat[AP_PRAT_MAX], apComum[AP_PRAT_MAX];
static int apNComum, apSelosComuns, apVistosAmigo;
static F07Seg apAbas;
static int apDescer;
static float apReviewsDe;
static int apNPrat, apTodosVistos;
static int apSpoilerVisivel[AP_REV_MAX];
static int apRevSel, apJuntosEnviado;
static int apTemPedidoJuntos, apTemPedidoTrava;
static char apPedidoJuntos[96], apPedidoTrava[96];
static float apAmigosScroll;
static float apFocoAmigo[AP_AMIGO_MAX];
static float apFocoHero[2];
static float apFocoLink;
static float apFocoCartaz[2][AP_PRAT_MAX];
static float apFocoSalvar[2][AP_PRAT_MAX];
static float apFocoRev[AP_R_N][3];
// O TAMANHO sai do mesmo foco (movimento.h), com a mola que passa um pouco e volta; a luz
// fica nos arranjos de cima. O alvo do ponteiro e sempre o do repouso.
static int apTravaAtiva(void);
static AnimBorda apBordaX, apBordaY;   // seta alem do ultimo item
static MovFoco apHeroMov;
static GfxTransforma apItemIni(GfxRect r, const void *dono, int i, int foco, float max) {
  foco = foco && !apTravaAtiva();   // com a folha na frente, ninguem aqui tem o foco
  GfxTransforma t = gfx_item_ini(r, foco_vivo_escala(dono, i, foco, max));
  if (foco && (apBordaX.x != 0.f || apBordaY.x != 0.f)) gfx_transformar_sobre(0, 0, 1, apBordaX.x, apBordaY.x);
  return t;
}
#ifdef NV_TOUCH_UI
static ToqueRolagem apToqueShelf;
static float apToqueX;
#endif

static int apSuspenso;
static OkGesto apOk;

static void apLimparDestaques(void) {
  memset(apFocoAmigo, 0, sizeof apFocoAmigo);
  memset(apFocoHero, 0, sizeof apFocoHero);
  apFocoLink = 0.0f;
  memset(apFocoCartaz, 0, sizeof apFocoCartaz);
  memset(apFocoSalvar, 0, sizeof apFocoSalvar);
  memset(apFocoRev, 0, sizeof apFocoRev);
}

// T1 de S-04. A folha recebe o foco no OK e o devolve no Back, mesmo
// durante a animação de saída. A chave (fila, col) continua sendo a origem.
static int apTravaAtiva(void) {
  return apTemPedidoTrava || travaui_aberta();
}

static int apSincronizarTrava(void) {
  int ativa = apTravaAtiva();
  if (ativa != apSuspenso) {
    apSuspenso = ativa;
    if (ativa) apLimparDestaques();
    else if (!apVisao && fila == AP_F_HERO && col >= 0 && col < 2) apFocoHero[col] = 1.f;
  }
  return ativa;
}

static int nColVisao0(int f) {
  switch (f) {
    case AP_F_AMIGOS: return socialvis_n_amigos() > 0 ? socialvis_n_amigos() : 0;
    case AP_F_HERO:   return temPerfil ? 2 : 0;
    case AP_F_LINK:   return temPerfil ? 1 : 0;
    case AP_F_COMUM:
    case AP_F_COMUM_SALVAR: return apNComum;
    case AP_F_CARTAZ:
    case AP_F_SALVAR: return apNPrat;
    default:          return 0;
  }
}

static int apTotalResenhas(void) {
  return temPerfil && perf.estado != SV_PERFIL_NEGADO ? perf.nResenhas + perf.nMandou : 0;
}

static int revAtualTemSpoiler(void) {
  if (!temPerfil || apRevSel < 0 || apRevSel >= perf.nResenhas) return 0;
  return perf.resenhas[apRevSel].spoiler != 0;
}

static int nColVisao1(int f) {
  switch (f) {
    case AP_R_VOLTAR:  return 1;
    case AP_R_SPOILER: return revAtualTemSpoiler() ? 1 : 0;
    case AP_R_ACOES:   return apTotalResenhas() ? 2 : 0;
    default:           return 0;
  }
}

static int temColunas(int v, int f) {
  return v ? nColVisao1(f) : nColVisao0(f);
}

static void apLimparInteracao(void) {
  memset(apSpoilerVisivel, 0, sizeof apSpoilerVisivel);
  apRevSel = 0;
  apDescer = 0;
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

static void apAdicionarCandidato(const SvEvento *e, int emComum) {
  int *n = emComum ? &apNComum : &apNPrat;
  ApItem *lista = emComum ? apComum : apPrat;
  if (!e || *n >= AP_PRAT_MAX || strncmp(e->imdb, "tt", 2)) return;
  for (int i = 0; i < *n; ++i)
    if (!strcmp(lista[i].imdb, e->imdb)) return;
  ApItem *it = &lista[(*n)++];
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%s", e->imdb);
  snprintf(it->tipo, sizeof it->tipo, "%s", e->tipo);
  snprintf(it->titulo, sizeof it->titulo, "%s", e->titulo);
  snprintf(it->poster, sizeof it->poster, "%s", e->poster);
  snprintf(it->arte, sizeof it->arte, "%s", e->arte);
  apPreencherDeCat(it, it->imdb);
  if (!it->titulo[0]) snprintf(it->titulo, sizeof it->titulo, "%s", it->imdb);
  if (!it->sub[0]) snprintf(it->sub, sizeof it->sub, "%s",
                             !strcmp(it->tipo, "series") ? i18n("Série") : i18n("Filme"));
}

static void apAlternativas(const SvEvento *lista, int n, int vistos) {
  for (int i = 0; i < n && apNPrat < AP_PRAT_MAX; ++i) {
    if ((socialvis_meu_estado(lista[i].imdb, NULL, NULL, NULL) == 2) == vistos)
      apAdicionarCandidato(&lista[i], 0);
  }
}

static void apMontarPrateleira(void) {
  apNPrat = apNComum = apTodosVistos = apVistosAmigo = apSelosComuns = 0;
  if (!temPerfil || perf.estado == SV_PERFIL_NEGADO || perf.compartilha == 0 ||
      (perf.estado == SV_PERFIL_NAO_ACHOU && perf.porOnde == SV_FONTE_NUVIO)) return;
  if (perf.nConquistas > 0) {
    CqEstado local;
    cqd_carregar(&local);
    for (int i = 0; i < perf.nConquistas; ++i) {
      const CqEntrada *s = cqregra_buscar(&local, perf.conquistas[i].chave);
      if (s && s->nivel > 0 && perf.conquistas[i].nivel > 0) ++apSelosComuns;
    }
  }
  // Só um término comprova que o amigo assistiu. Curtidas, sugestões e
  // reproduções em curso continuam acessíveis como opções, sem esse rótulo.
  int n = socialvis_n_brutos();
  for (int i = 0; i < n && (apNComum < AP_PRAT_MAX || apNPrat < AP_PRAT_MAX); ++i) {
    const SvEvento *e = socialvis_bruto(i);
    if (e && e->acao == SV_FIM && !strcmp(e->pessoaId, pessoa))
      apAdicionarCandidato(e, socialvis_meu_estado(e->imdb, NULL, NULL, NULL) == 2);
  }
  apVistosAmigo = apNPrat > 0;
  for (int vistos = 0; !apNPrat && vistos <= 1; ++vistos) {
    if (vistos && apNComum) break;
    apAlternativas(perf.gostou, perf.nGostou, vistos);
    apAlternativas(perf.assistindo, perf.nAssistindo, vistos);
    apAlternativas(perf.a.tit, perf.a.nTit, vistos);
    if (vistos && apNPrat) apTodosVistos = 1;
  }
  if (!apNPrat && apNComum) {
    memcpy(apPrat, apComum, sizeof apComum);
    apNPrat = apNComum;
    apNComum = 0;
    apTodosVistos = apVistosAmigo = 1;
  }
}

static void apAjustarFoco(void) {
  if (!apVisao) {
    if (fila < 0 || fila >= AP_F_N || temColunas(0, fila) == 0) {
      if (apNPrat > 0) { fila = apNComum ? AP_F_COMUM : AP_F_CARTAZ; col = 0; }
      else if (temPerfil) { fila = AP_F_HERO; col = 0; }
      else { fila = -1; col = 0; }
    } else if (col >= temColunas(0, fila)) {
      col = temColunas(0, fila) - 1;
    }
    if (col < 0) col = 0;
    return;
  }
  if (fila < 0 || fila >= AP_R_N || temColunas(1, fila) == 0) {
    fila = !apTotalResenhas() ? AP_R_VOLTAR : revAtualTemSpoiler() ? AP_R_SPOILER : AP_R_ACOES;
    col = 0;
  } else if (col >= temColunas(1, fila)) {
    col = temColunas(1, fila) - 1;
  }
  if (col < 0) col = 0;
}

static void recarregar(void) {
  // Uma revisão nova do feed pode reordenar ou substituir as resenhas.
  // Revelar um spoiler só vale para o conteúdo que a pessoa confirmou.
  SvResenha anteriores[AP_REV_MAX];
  if (apVisao) memcpy(anteriores, perf.resenhas, sizeof anteriores);
  int ok = socialvis_perfil(pessoa, &perf);
  if (!ok) memset(&perf, 0, sizeof perf);
  if (apVisao) for (int i = 0; i < AP_REV_MAX; ++i) {
    if (!apSpoilerVisivel[i]) continue;
    const SvResenha *antes = &anteriores[i], *agora = &perf.resenhas[i];
    if (i >= perf.nResenhas || antes->atualizado != agora->atualizado ||
        strcmp(antes->imdb, agora->imdb) || strcmp(antes->texto, agora->texto))
      apSpoilerVisivel[i] = 0;
  }
  temPerfil = ok;
  apRevPerf = socialvis_revisao();
  apMontarPrateleira();
  if (apRevSel >= apTotalResenhas()) apRevSel = apTotalResenhas() ? apTotalResenhas() - 1 : 0;
  apAjustarFoco();
}

static void trocarAmigo(const char *novoId, int manterBarra) {
  int keepCol = col;
  if (!novoId || !novoId[0] || !strcmp(novoId, pessoa)) return;
  snprintf(pessoa, sizeof pessoa, "%s", novoId);
  apVisao = 0;
  apAbas = (F07Seg){0};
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
  apAbas = (F07Seg){0};
  apLimparInteracao();
  entrada = 0.0f;
#ifdef NV_TOUCH_UI
  memset(&apToqueShelf, 0, sizeof apToqueShelf);
  apToqueX = 0.0f;
#endif
  apSuspenso = 0;
  apLimparDestaques();
  socialvis_atualizar();
  socialvis_abrir_perfil(pessoa);
  recarregar();
  if (temPerfil) fila = AP_F_HERO;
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

static void apDestaqueIndicacao(ApItem *out, int i) {
  memset(out, 0, sizeof *out);
  if (i < 0 || i >= apTotalResenhas()) return;
  if (i >= perf.nResenhas) {
    const SvEnviada *m = &perf.mandou[i - perf.nResenhas];
    snprintf(out->imdb, sizeof out->imdb, "%s", m->imdb);
    snprintf(out->titulo, sizeof out->titulo, "%s", m->titulo);
    snprintf(out->poster, sizeof out->poster, "%s", m->poster);
  } else {
    snprintf(out->imdb, sizeof out->imdb, "%s", perf.resenhas[i].imdb);
    snprintf(out->tipo, sizeof out->tipo, "%s", perf.resenhas[i].midia);
  }
  apPreencherDeCat(out, out->imdb);
  if ((!out->titulo[0] || !out->poster[0]) && out->imdb[0]) {
    for (int j = 0; j < apNPrat; ++j)
      if (!strcmp(apPrat[j].imdb, out->imdb)) { *out = apPrat[j]; return; }
    for (int j = 0; j < apNComum; ++j)
      if (!strcmp(apComum[j].imdb, out->imdb)) { *out = apComum[j]; return; }
    if (!out->titulo[0]) snprintf(out->titulo, sizeof out->titulo, "%s", out->imdb);
  }
}

static float apAlphaReviews(void) {
  return apReviewsDe + ((float)apVisao - apReviewsDe) * f07_seg_u(&apAbas);
}

static void apTrocarVisao(int reviews) {
  apReviewsDe = apAlphaReviews();
  apVisao = reviews;
  f07_seg_ir(&apAbas, (float)reviews, ajustes_animacoes_reduzidas());
  if (apAbas.red) apAbas.atual = apAbas.para;
  apLimparInteracao();
}

static void apAbrirSubvisaoReviews(void) {
  apTrocarVisao(1);
  fila = !apTotalResenhas() ? AP_R_VOLTAR : revAtualTemSpoiler() ? AP_R_SPOILER : AP_R_ACOES;
  col = 0;
}

static void apFecharSubvisaoReviews(void) {
  apTrocarVisao(0);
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
      else {
        snprintf(apPedidoTrava, sizeof apPedidoTrava, "%s", pid);
        apTemPedidoTrava = 1;
        apSincronizarTrava();
      }
    } else if (f == AP_F_LINK) {
      apAbrirSubvisaoReviews();
    } else if (f >= AP_F_COMUM && c >= 0 && c < nColVisao0(f)) {
      const ApItem *it = f < AP_F_CARTAZ ? &apComum[c] : &apPrat[c];
      if (f == AP_F_CARTAZ || f == AP_F_COMUM) {
        snprintf(pedido, sizeof pedido, "%s", it->imdb);
        temPedido = 1;
      } else apAlternarSalvo(it->imdb, it->tipo, it->titulo, it->poster);
    }
    return;
  }
  if (f == AP_R_VOLTAR) {
    apFecharSubvisaoReviews();
  } else if (f == AP_R_SPOILER && revAtualTemSpoiler()) {
    apSpoilerVisivel[apRevSel] = !apSpoilerVisivel[apRevSel];
  } else if (f == AP_R_ACOES) {
    if (c == 0) {
      ApItem ind;
      apDestaqueIndicacao(&ind, apRevSel);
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
  if (apTravaAtiva()) return;
  int nc = temColunas(apVisao, f);
  if (c < 0 || c >= nc) return;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&apToqueShelf);
#endif
  fila = f;
  col = c;
}

static void ponteiroAtivar(int f, int c) {
  if (apTravaAtiva()) return;
  ponteiroFocar(f, c);
  ativarFoco(f, c);
}

static int apNaAba(void) {
  return fila == (apVisao ? AP_R_VOLTAR : AP_F_LINK);
}

static void apDescerDaAba(void) {
  apDescer = 0;
  if (!apNaAba()) return;
  int n = apVisao ? AP_R_N : AP_F_N;
  for (int i = fila + 1; i < n; ++i)
    if (temColunas(apVisao, i)) { fila = i; col = 0; return; }
}

int amigoperfil_gesto(const SDL_Event *e) {
  return e && okgesto_filtrar(&apOk, e, -1, 0);
}

void amigoperfil_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int nc;
  pediuRelogio = 0;
  if (!e) return;
  int coberto = apTravaAtiva();
  if (okgesto_filtrar(&apOk, e, coberto ? -1 : 0, 0) || e->type != SDL_KEYDOWN || coberto) return;
  if (e->key.repeat && okgesto_tecla_ok(e->key.keysym.sym)) return;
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
  if (k == SDLK_DOWN && apNaAba()) {
    if (apAbas.ativo && !apAbas.red && apAbas.ms < F07_T1_ABRE_MS * .5f)
      apDescer = 1;
    else apDescerDaAba();
  } else if (apVisao && fila == AP_R_VOLTAR && k == SDLK_LEFT) {
    apFecharSubvisaoReviews();
  } else if (!apVisao && fila == AP_F_LINK && k == SDLK_RIGHT) {
    apAbrirSubvisaoReviews();
    fila = AP_R_VOLTAR;
  } else if (k == SDLK_LEFT) {
    if (col > 0) {
      col--;
      if (!apVisao && fila == AP_F_AMIGOS) {
        const SvAmigo *am = socialvis_amigo(col);
        if (am) trocarAmigo(am->id, 1);
      }
    } else if (!apVisao && fila >= AP_F_COMUM) {
      sair = 1;
    }
  } else if (k == SDLK_RIGHT) {
    if (col + 1 < nc) {
      col++;
      if (!apVisao && fila == AP_F_AMIGOS) {
        const SvAmigo *am = socialvis_amigo(col);
        if (am) trocarAmigo(am->id, 1);
      }
    } else if (!apVisao && fila == AP_F_HERO) movfoco_borda(&apHeroMov, 1);
    else anim_borda_bater(&apBordaX, 1.f);
  } else if (k == SDLK_UP || k == SDLK_DOWN) {
    int d = (k == SDLK_UP) ? -1 : 1;
    if (apVisao && ((d > 0 && fila == AP_R_ACOES && apRevSel + 1 < apTotalResenhas()) ||
        (d < 0 && apRevSel > 0 && (fila == AP_R_SPOILER ||
                                   (fila == AP_R_ACOES && !revAtualTemSpoiler()))))) {
      apRevSel += d;
      fila = d > 0 && revAtualTemSpoiler() ? AP_R_SPOILER : AP_R_ACOES;
      col = 0;
      return;
    }
    int maxF = apVisao ? AP_R_N : AP_F_N;
    int nf;
    for (nf = fila + d; nf >= 0 && nf < maxF; nf += d) {
      int ncc = temColunas(apVisao, nf);
      if (ncc > 0) {
        fila = nf;
        if (col >= ncc) col = ncc - 1;
        break;
      }
    }
    if (k == SDLK_UP && nf < 0) pediuRelogio = 1;
    if (k == SDLK_DOWN && nf >= maxF) anim_borda_bater(&apBordaY, 1.f);
  } else if (k == SDLK_s && !apVisao && fila >= AP_F_COMUM) {
    ativarFoco(fila < AP_F_CARTAZ ? AP_F_COMUM_SALVAR : AP_F_SALVAR, col);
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
  f07_seg_passo(&apAbas, dt);
  if (apAbas.red) apAbas.atual = apAbas.para;
  if (apDescer && (!apAbas.ativo || apAbas.ms >= F07_T1_ABRE_MS * .5f)) apDescerDaAba();
  entrada = fusao_mola(entrada, 1.0f, dt, NV_MOLA_TELA);
  anim_borda_passo(&apBordaX, dt, red);
  anim_borda_passo(&apBordaY, dt, red);
  if (apSincronizarTrava()) return;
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
  for (int j = 0; j < 2; ++j) {
    for (i = 0; i < AP_PRAT_MAX; i++) {
      int aqui = !apVisao && col == i;
      float ac = aqui && fila == (j ? AP_F_CARTAZ : AP_F_COMUM);
      float as = aqui && fila == (j ? AP_F_SALVAR : AP_F_COMUM_SALVAR);
      apFocoCartaz[j][i] = red ? ac : anim_mola(apFocoCartaz[j][i], ac, dt, NV_MOLA_FOCO);
      apFocoSalvar[j][i] = red ? as : anim_mola(apFocoSalvar[j][i], as, dt, NV_MOLA_FOCO);
    }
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


// Pranchas oOn5F/hq0PJ. As duas visões compartilham as mesmas âncoras.
#define NV_AP_X             96.f
#define NV_AP_AMIGOS_Y      80.f
#define NV_AP_AMIGOS_D      52.f
#define NV_AP_AMIGOS_PASSO  80.f
#define NV_AP_AMIGOS_ARO     6.f
#define NV_AP_AVATAR_Y     152.f
#define NV_AP_AVATAR_D     120.f
#define NV_AP_NOME_Y       200.f
#define NV_AP_DESDE_Y      240.f
#define NV_AP_ABAS_Y       184.f
#define NV_AP_DUPLA_D       88.f
#define NV_AP_DUPLA_Y      334.f
#define NV_AP_AFINIDADE_X  292.f
#define NV_AP_AFINIDADE_Y  362.f
#define NV_AP_DETALHE_Y    412.f
#define NV_AP_ACOES_Y      476.f
#define NV_AP_DIVISOR_Y    556.f
#define NV_AP_TITULO_Y     597.f
#define NV_AP_FILA_Y       620.f
#define NV_AP_FILA_PASSO   232.f
#define NV_AP_POSTER_W     112.f
#define NV_AP_POSTER_H     168.f
#define NV_AP_POSTER_RAIO   10.f
#define NV_AP_RESENHA_W     80.f
#define NV_AP_RESENHA_H    120.f
#define NV_AP_RESENHAS_POR_PAGINA 3

static void apMaterial(GfxRect r, float raio, unsigned vidro, unsigned solido, float a) {
  unsigned tok = ajustes_vidro() ? vidro : solido;
  gfx_cor(r, raio, GFX_TOK_RGB(tok), a * GFX_TOK_A(tok));
  if (vidro == NV_C_GLASS_CHIP && !gfx_efeitos_minimos())
    gfx_anel(r, raio, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
             GFX_TOK_A(NV_C_STROKE_SOFT) * .5f * a);
}

static float apTexto(TxtEstilo est, const char *s, unsigned tok, float x, float cy, float max, float a) {
  if (!s || !*s || max <= 0) return 0;
  TxtLinha t = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(tok), 255, max);
  txt_desenhar_alpha(t, x, cy - t.h * .5f, a * GFX_TOK_A(tok));
  return t.w;
}

static void apAnexar(char *buf, size_t cap, const char *s) {
  size_t n = strlen(buf);
  if (s && *s && n < cap)
    snprintf(buf + n, cap - n, "%s%s", n ? " · " : "", s);
}

static unsigned apCorAmigo(int i) {
  static const unsigned cores[] = {
    NV_C_PROFILE_2, NV_C_PROFILE_3, NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
  };
  return cores[(i < 0 ? 0 : i) % (sizeof cores / sizeof cores[0])];
}

static void apAlvo(GfxRect r, int f, int c) {
  if (apSuspenso) return;
  ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFocar, ponteiroAtivar, f, c);
}

static void apIrAmigo(int f, int c) {
  if (apTravaAtiva()) return;
  if (apVisao) apFecharSubvisaoReviews();
  ponteiroAtivar(f, c);
}

static void apBarra(int ativo, float a) {
  const float d = NV_AP_AMIGOS_D, gap = NV_AP_AMIGOS_ARO;
  int n = socialvis_n_amigos();
  int visiveis = (int)((NV_TELA_W - NV_AP_X * 4) / NV_AP_AMIGOS_PASSO);
  if (visiveis < 1) visiveis = 1;
  int idx = (!apVisao && fila == AP_F_AMIGOS) ? col : ativo;
  if (idx < apAmigosScroll) apAmigosScroll = (float)idx;
  if (idx >= apAmigosScroll + visiveis) apAmigosScroll = (float)(idx - visiveis + 1);
  apAmigosScroll = anim_clamp(apAmigosScroll, 0, fmaxf(0, n - visiveis));
  // A fileira desliza ate o rosto novo; o que sobra em cada ponta apaga no caminho.
  static float rola, rolaV;
  if (anim_dt_quadro <= 0.f || anim_politica_reduzida || fabsf(rola - apAmigosScroll) > visiveis) { rola = apAmigosScroll; rolaV = 0; }
  else rola = anim_mola2(&rolaV, rola, apAmigosScroll, anim_dt_quadro, NV_MOLA2_SCROLL);
  if (fabsf(rola - apAmigosScroll) < .002f) rola = apAmigosScroll;
  const float aFila = a;
  for (int i = rola > 0 ? (int)rola : 0; i < n && i < rola + visiveis; ++i) {
    const SvAmigo *am = socialvis_amigo(i);
    if (!am) continue;
    a = aFila * anim_clamp(fminf(1.f + i - rola, rola + visiveis - i), 0.f, 1.f);
    float x = NV_AP_X + (i - rola) * NV_AP_AMIGOS_PASSO;
    GfxRect r = {x + gap, NV_AP_AMIGOS_Y - d * .5f, d, d};
    GfxTransforma tr = apItemIni(r, apFocoAmigo, i, !apVisao && fila == AP_F_AMIGOS && col == i,
                                 fminf(NV_MOTION_FOCUS_FACE, 1.f + (NV_AP_AMIGOS_PASSO - d) / d));
    pessoas_avatar(r, am->avatar, am->nome, apCorAmigo(i), TXT_VOD_14B, a);
    GfxRect aro = {x, r.y - gap, d + gap * 2, d + gap * 2};
    float f = i < AP_AMIGO_MAX ? apFocoAmigo[i] : 0;
    // O aro marca quem esta aberto; o do foco so com o contorno ligado (o rosto ja cresce).
    if (!ajustes_vidro_contorno()) f = 0;
    if (i == ativo || f > .001f) {
      float cr, cg, cb;
      ajustes_acento_tinta(&cr, &cg, &cb);
      gfx_anel_fora(r, .5f, NV_SP_ICON_LABEL, NV_FOCUS_RING_W, 1.f + f * (cr - 1.f),
               1.f + f * (cg - 1.f), 1.f + f * (cb - 1.f), (i == ativo ? 1.f : f) * a);
    }
    gfx_transforma_por(tr);
    if (!apSuspenso)
      ponteiro_alvo(aro.x, aro.y, aro.w, aro.h, apVisao ? NULL : ponteiroFocar,
                    apIrAmigo, AP_F_AMIGOS, i);
  }
}

static void apCabecalho(unsigned cor, float a) {
  const char *abas[] = {i18n("Perfil"), i18n("Resenhas")};
  GfxRect alvos[2];
  float w = NV_SP_ICON_LABEL * 3 + NV_SP_BLOCKS * 4 +
            txt_largura(NV_PE_FONTE(BODY_L), abas[0]) + txt_largura(NV_PE_FONTE(BODY_L), abas[1]);
  w = fminf(w, NV_TELA_W * .4f);
  float fim = NV_TELA_W - NV_AP_X + NV_SP_BUTTONS;
  pessoas_abas(fim - w, NV_AP_ABAS_Y, w, abas, NULL, 2, apAbas.atual,
                apVisao ? apFocoRev[AP_R_VOLTAR][0] : apFocoLink, a, alvos);
  apAlvo(alvos[apVisao ? 0 : 1], apVisao ? AP_R_VOLTAR : AP_F_LINK, 0);

  GfxRect r = {NV_AP_X, NV_AP_AVATAR_Y, NV_AP_AVATAR_D, NV_AP_AVATAR_D};
  if (!gfx_efeitos_minimos()) {
    GfxRect halo = {r.x - r.w * .5f, r.y - r.h * .5f, r.w * 2, r.h * 2};
    // A luz acompanha o contorno do disco nos dois materiais. Deixar o
    // centro transparente preserva o degradê da pessoa sobre a página.
    static const float pos[] = {0, .5f, 1};
    unsigned rgb = cor & ~255u;
    unsigned grad[] = {rgb, rgb | (unsigned)(a * GFX_TOK_A(NV_C_STROKE_SOFT) * 255.f), rgb};
    gfx_degrade_radial(halo, .5f, .55f, .42f, .42f, 3, pos, grad);
  }
  pessoas_avatar(r, perf.a.avatar, perf.a.nome, cor, NV_PE_DISPLAY, a);
  if (!gfx_efeitos_minimos())
    gfx_anel(r, .5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
             GFX_TOK_A(NV_C_STROKE_SOFT) * a);
  float x = r.x + r.w + NV_SP_FLOW00_ROW, max = fim - w - x - NV_SP_BLOCKS;
  apTexto(NV_PE_DISPLAY, perf.a.nome, NV_C_GLASS_FG, x, NV_AP_NOME_Y, max, a);
  char sub[512], tmp[256];
  desdeTexto(sub, sizeof sub);
  if (perf.desde > 0 && perf.viaCodigo && strncmp(pessoa, "perfil:", 7))
    apAnexar(sub, sizeof sub, i18n("via código"));
  for (int i = 0; perf.a.agora && i < perf.nAssistindo; ++i) {
    if (perf.assistindo[i].acao != SV_AGORA || !perf.assistindo[i].titulo[0]) continue;
    snprintf(tmp, sizeof tmp, i18n("assistindo %s agora"), perf.assistindo[i].titulo);
    apAnexar(sub, sizeof sub, tmp);
    break;
  }
  apTexto(NV_PE_FONTE(CAPTION), sub, NV_C_GLASS_FG_66, x, NV_AP_DESDE_Y, max, a);
}

static void apAfinidade(unsigned cor, float a) {
  const ContaPerfil *eu = perfis_item_ativo();
  GfxRect r = {NV_AP_X, NV_AP_DUPLA_Y, NV_AP_DUPLA_D, NV_AP_DUPLA_D};
  for (int i = 0; i < 2; ++i) {
    gfx_anel_fora(r, .5f, 0, NV_SP_ICON_LABEL, GFX_TOK_RGB(NV_C_BG), a);
    pessoas_avatar(r, i ? perf.a.avatar : eu ? eu->avatarUrl : NULL,
                    i ? perf.a.nome : eu ? eu->nome : i18n("Você"),
                    i ? cor : NV_C_PROFILE_1, NV_PE_FONTE(BODY_L), a);
    r.x += r.w - NV_SP_FLOW00_COMPACT;
  }
  const SvCmp *m = &perf.cmp[SV_CMP_MATCH], *c = &perf.cmp[SV_CMP_COMUM];
  char titulo[160], sub[512] = "", tmp[256];
  if (m->estado == SV_CMPE_OK) {
    snprintf(titulo, sizeof titulo, i18n("%d%% de afinidade"), m->pct);
  } else if (m->estado == SV_CMPE_POUCOS) {
    snprintf(titulo, sizeof titulo, "%s", i18n("Em formação"));
    snprintf(sub, sizeof sub, i18n("%d de %d em comum"), m->total, SV_CMP_MIN);
  } else {
    const char *t = m->estado == SV_CMPE_CARREGANDO ? i18n("Carregando…") :
                    m->estado == SV_CMPE_PRIVADO || m->estado == SV_CMPE_EU_PRIVADO
                    ? i18n("Privado") : i18n("Sem dados");
    const char *d = m->estado == SV_CMPE_CARREGANDO ? i18n("Calculando afinidade") :
                    m->estado == SV_CMPE_EU_PRIVADO ? i18n("Ative sua atividade para comparar") :
                    m->estado == SV_CMPE_PRIVADO ? i18n("Atividade ocultada por este perfil") :
                    soFonte() ? i18n("Sem perfil Nuvio vinculado") : i18n("Aguardando atividade em comum");
    snprintf(titulo, sizeof titulo, "%s", t);
    apAnexar(sub, sizeof sub, d);
  }
  if (c->estado == SV_CMPE_OK) {
    snprintf(tmp, sizeof tmp, i18n("%d títulos em comum"), c->filmes + c->series);
    apAnexar(sub, sizeof sub, tmp);
  }
  if (apSelosComuns) {
    snprintf(tmp, sizeof tmp, i18n("%d selos em comum"), apSelosComuns);
    apAnexar(sub, sizeof sub, tmp);
  }
  if (perf.generosComum[0]) {
    snprintf(tmp, sizeof tmp, i18n("ambos gostam de %s"), perf.generosComum);
    apAnexar(sub, sizeof sub, tmp);
  }
  const float w = NV_TELA_W - NV_AP_AFINIDADE_X - NV_AP_X;
  apTexto(NV_PE_HERO, titulo, NV_C_GLASS_FG, NV_AP_AFINIDADE_X, NV_AP_AFINIDADE_Y, w, a);
  apTexto(NV_PE_FONTE(BODY), sub, NV_C_GLASS_FG_66, NV_AP_AFINIDADE_X, NV_AP_DETALHE_Y, w, a);
}

static void apSelos(float limite, float dx, float a) {
  const char *selos[2];
  int n = 0;
  if (!strcmp(perf.a.selo, "criador")) selos[n++] = i18n("Criador");
  for (int i = 0; i < perf.nConquistas && n < 2; ++i) {
    const char *nome = perf.conquistas[i].nome;
    if (*nome && (!n || strcmp(selos[0], nome))) selos[n++] = nome;
  }
  if (!n) return;
  float x = NV_TELA_W - NV_AP_X + NV_SP_BLOCKS + dx;
  float h = NV_SP_FLOW00_INSET, cy = NV_AP_ACOES_Y + NV_PESSOAS_CONTROLE_H * .5f;
  for (int i = n - 1; i >= 0; --i) {
    const float w = NV_SP_BUTTONS * 2 + txt_largura(TXT_VOD_14S, selos[i]);
    if (x - w <= limite) break;
    x -= w;
    apMaterial((GfxRect){x, cy - h * .5f, w, h}, NV_R_BADGE / h,
               NV_C_GLASS_CHIP, NV_C_SOLID_CHIP, a);
    apTexto(TXT_VOD_14S, selos[i], NV_C_GLASS_FG_88, x + NV_SP_BUTTONS, cy, w, a);
    x -= NV_SP_BUTTONS;
  }
  const char *titulo = i18n("Selos");
  float w = txt_largura(NV_PE_FONTE(CAPTION), titulo);
  if (x - w > limite) apTexto(NV_PE_FONTE(CAPTION), titulo, NV_C_GLASS_FG_66, x - w, cy, w, a);
}

static void apPoster(GfxRect r, const ApItem *it, float raio, float f, float a) {
  float rr = raio / r.h;
  if (f > .001f) svd_aro_foco(r, rr, f, a);
  // A capa sobe sobre a placa com o nome, em vez de a trocar num quadro.
  float chega = arte_chega(it->poster, it->poster[0] && tex_obter_larg(it->poster, r.w), SDL_GetTicks());
  if (chega < 1.f) {
    pessoas_poster(r, "", raio, a);
    float pad = NV_SP_IN_BADGE;
    txt_bloco_bruto(NV_PE_FONTE(CAPTION_STRONG), it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                    r.x + pad, r.y + pad, r.w - 2 * pad, NV_SP_FLOW00_COMPACT, a, 4);
  }
  if (chega > 0.f) pessoas_poster(r, it->poster, raio, a * chega);
}

static void apPrateleira(int j, float dy, float dx, float a) {
  int n = j ? apNPrat : apNComum;
  int base = j ? AP_F_CARTAZ : AP_F_COMUM;
  char titulo[256];
  if (!j || (apVistosAmigo && apTodosVistos)) {
    snprintf(titulo, sizeof titulo, "%s", i18n("Em comum"));
  } else {
    snprintf(titulo, sizeof titulo, apVistosAmigo ? i18n("Só %s assistiu") :
             apTodosVistos ? i18n("O que %s curtiu") : i18n("O que %s gostou e você ainda não viu"), perf.a.nome);
  }
  apTexto(NV_PE_FONTE(TITLE), titulo, NV_C_GLASS_FG, NV_AP_X + dx, NV_AP_TITULO_Y + dy,
          NV_TELA_W - 2 * NV_AP_X, a);
  for (int i = 0; i < n; ++i) {
    const ApItem *it = j ? &apPrat[i] : &apComum[i];
    GfxRect r = {NV_AP_X + dx + i * (NV_AP_POSTER_W + NV_SP_FLOW00_COMPACT),
                 NV_AP_FILA_Y + dy, NV_AP_POSTER_W, NV_AP_POSTER_H};
    float f = apFocoSalvar[j][i], ativo = fmaxf(f, apFocoCartaz[j][i]);
    // Cartaz e chip sao uma peca so: cresce com o foco em qualquer dos dois.
    int emCartaz = !apVisao && col == i && fila == base, emChip = !apVisao && col == i && fila == base + 1;
    GfxTransforma tr = apItemIni(r, apFocoCartaz, j * AP_PRAT_MAX + i, emCartaz || emChip, NV_FOCUS_SCALE);
    apPoster(r, it, NV_AP_POSTER_RAIO, ativo, a);
    if (!gfx_efeitos_minimos())
      gfx_anel(r, NV_AP_POSTER_RAIO / r.h, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
               GFX_TOK_A(NV_C_STROKE_SOFT) * .5f * a);
    if (!apVisao) apAlvo(r, base, i);
    if (ativo <= .001f) { gfx_transforma_por(tr); continue; }
    const char *s = salvos_tem(it->imdb) ? i18n("Salvo") : i18n("Salvar");
    GfxRect chip = {r.x + NV_SP_ICON_LABEL, r.y + r.h - NV_SP_FLOW00_PANEL,
                    r.w - NV_SP_ICON_LABEL * 2, NV_SP_COLUMNS};
    gfx_cor(chip, .5f, GFX_TOK_RGB(NV_C_BG), a * ativo);
    apItemIni(chip, apFocoSalvar, j * AP_PRAT_MAX + i, emChip, NV_FOCUS_SCALE);
    pessoas_botao(chip, s, NULL, f, a * ativo);
    gfx_transforma_por(tr);
    if (!apVisao) apAlvo(chip, base + 1, i);
  }
}

static void apPerfil(float dx, float a) {
  const char *rot[] = {i18n("Assistir Juntos"), i18n("Travar série")};
  const char *ic[] = {"aj_users", "aj_lock"};
  float x = NV_AP_X + dx;
  int emHero = !apVisao && fila == AP_F_HERO && !apSuspenso ? col : -1;
  static unsigned heroQ;
  if (heroQ != anim_quadro_id || !heroQ) {
    heroQ = anim_quadro_id;
    movfoco_passo(&apHeroMov, emHero, 0, anim_dt_quadro);
    if (emHero >= 0) apHeroMov.toqueEsc = foco_vivo_toque(&apHeroMov, emHero, 1);
  }
  for (int i = 0; i < 2; ++i) {
    float f = apFocoHero[i];
    GfxRect r = {x, NV_AP_ACOES_Y, pessoas_botao_largura(rot[i], ic[i], f), NV_PESSOAS_CONTROLE_H};
    GfxTransforma tr = movfoco_ini(r, movfoco_pose_faixa(&apHeroMov, i, MOVF_BOTAO, 0, 1));
    pessoas_botao(r, rot[i], ic[i], f, a);
    if (f < 1 && !gfx_efeitos_minimos())
      gfx_anel(r, .5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
               GFX_TOK_A(NV_C_STROKE_SOFT) * .5f * (1 - f) * a);
    movfoco_fim(tr);
    if (!apVisao) apAlvo(r, AP_F_HERO, i);
    x += r.w + NV_SP_BUTTONS;
  }
  apSelos(x, dx, a);
  if (apNComum) apPrateleira(0, 0, dx, a);
  if (apNPrat) apPrateleira(1, apNComum ? NV_AP_FILA_PASSO : 0, dx, a);
  else {
    const char *s = perf.estado == SV_PERFIL_NEGADO || perf.compartilha == 0 ?
                    i18n("Este perfil não compartilha atividade com você") :
                    i18n("Nenhum título curtido ou recomendado ainda");
    apTexto(NV_PE_FONTE(BODY), s, NV_C_GLASS_FG_66, NV_AP_X + dx, NV_AP_TITULO_Y, NV_TELA_W - 2 * NV_AP_X, a);
  }
}

static void apFocarResenha(int i, int acao) {
  if (apTravaAtiva()) return;
  if (!apVisao || i < 0 || i >= apTotalResenhas()) return;
  apRevSel = i;
  fila = acao < 0 && revAtualTemSpoiler() ? AP_R_SPOILER : AP_R_ACOES;
  col = acao > 0 ? 1 : 0;
}

static void apAtivarResenha(int i, int acao) {
  if (apTravaAtiva()) return;
  if (!apVisao || i < 0 || i >= apTotalResenhas()) return;
  apFocarResenha(i, acao);
  if (acao >= 0 || fila == AP_R_SPOILER) ativarFoco(fila, col);
}

static void apResenhaTexto(int i, const ApItem *it, char *titulo, size_t tc, char *meta, size_t mc) {
  snprintf(titulo, tc, "%s", it->titulo);
  meta[0] = 0;
  if (i >= perf.nResenhas) {
    snprintf(meta, mc, i18n("Indicação para %s"), perf.a.nome);
    return;
  }
  const SvResenha *rv = &perf.resenhas[i];
  if (!strcmp(rv->midia, "series")) {
    for (int j = 0; j < perf.nAssistindo; ++j) {
      const SvEvento *e = &perf.assistindo[j];
      if (e->temporada > 0 && !strcmp(e->imdb, rv->imdb)) {
        char t[64];
        snprintf(t, sizeof t, i18n("T%d"), e->temporada);
        apAnexar(titulo, tc, t);
        break;
      }
    }
  }
  if (rv->nota10 > 0) snprintf(meta, mc, "%s %d", i18n("Avaliou"), rv->nota10);
  if (rv->atualizado > 0) {
    time_t ts = (time_t)rv->atualizado;
    struct tm *dt = localtime(&ts);
    if (dt) {
      char data[96];
      int idioma = ajustes_idioma();
      idioma_data_curta(idioma, dt->tm_mday, idioma_mes_curto(idioma, dt->tm_mon), 0, data, sizeof data);
      apAnexar(meta, mc, data);
    }
  }
}

static void apReviews(float dx, float a) {
  const int n = apTotalResenhas();
  if (!n) {
    apTexto(NV_PE_FONTE(BODY), i18n("Nenhuma indicação recente"), NV_C_GLASS_FG_66,
            NV_AP_X + dx, NV_AP_TITULO_Y, NV_TELA_W - 2 * NV_AP_X, a);
    return;
  }
  const float pad = NV_SP_BLOCKS, x = NV_AP_X - pad + dx, w = NV_TELA_W - 2 * (NV_AP_X - pad);
  int inicio = apRevSel >= NV_AP_RESENHAS_POR_PAGINA ? apRevSel - NV_AP_RESENHAS_POR_PAGINA + 1 : 0;
  // A lista rola ate a linha focada; a que sobra em cada ponta apaga no caminho.
  static float rola, rolaV;
  if (anim_dt_quadro <= 0.f || anim_politica_reduzida || fabsf(rola - inicio) > NV_AP_RESENHAS_POR_PAGINA) { rola = inicio; rolaV = 0; }
  else rola = anim_mola2(&rolaV, rola, inicio, anim_dt_quadro, NV_MOLA2_SCROLL);
  if (fabsf(rola - inicio) < .002f) rola = inicio;
  const float aLista = a;
  for (int i = rola > 0 ? (int)rola : 0; i < n && i < rola + NV_AP_RESENHAS_POR_PAGINA; ++i) {
    a = aLista * anim_clamp(fminf(1.f + i - rola, rola + NV_AP_RESENHAS_POR_PAGINA - i), 0.f, 1.f);
    ApItem it;
    apDestaqueIndicacao(&it, i);
    GfxRect row = {x, NV_AP_ACOES_Y + (i - rola) * (NV_AP_POSTER_H + NV_SP_ITEMS), w, NV_AP_POSTER_H};
    float cy = row.y + row.h * .5f;
    int foco = !apSuspenso && apVisao && i == apRevSel && fila != AP_R_VOLTAR;
    float aceso = foco_vivo(&apRevSel, i, foco);
    // Linha larga nao cresce: acende e afunda no OK.
    GfxTransforma tr = apItemIni(row, &apRevSel, i, foco, 1.f);
    if (aceso > 0.f)
      apMaterial(row, NV_R_PANEL / row.h, NV_C_GLASS_ROW_FOCUS, NV_C_SOLID_ROW_FOCUS, a * aceso);
    if (apVisao && !apSuspenso)
      ponteiro_alvo(row.x, row.y, row.w, row.h, apFocarResenha, apAtivarResenha, i, -1);
    GfxRect p = {x + pad, row.y + pad, NV_AP_RESENHA_W, NV_AP_RESENHA_H};
    if (!gfx_efeitos_minimos()) {
      unsigned sombra = (unsigned)(GFX_TOK_A(NV_C_FLOW00_SHADOW) * a * 255.f);
      gfx_sombra_caixa_sob(p, NV_R_COMPACT, 0, NV_SP_BUTTONS, NV_SP_BLOCKS, sombra, a);
    }
    apPoster(p, &it, NV_R_COMPACT, 0, a);
    float tx = p.x + p.w + pad, fim = row.x + row.w - pad;
    if (aceso > 0.f) {
      int juntos = foco && fila == AP_R_ACOES && col == 1;
      int salvo = salvos_tem(it.imdb);
      const char *s = juntos ? i18n("Assistir Juntos") : salvo ? i18n("Salvo") : i18n("Salvar");
      const char *ic = juntos ? "aj_users" : salvo ? "aj_check" : "aj_bookmark";
      float f = juntos ? apFocoRev[AP_R_ACOES][1] : 0;
      float bw = pessoas_botao_largura(s, ic, f);
      GfxRect b = {fim - bw, cy - NV_PESSOAS_CONTROLE_H * .5f, bw, NV_PESSOAS_CONTROLE_H};
      GfxTransforma trB = apItemIni(b, apFocoRev, i, foco && juntos, NV_FOCUS_SCALE);
      pessoas_botao(b, s, ic, f, a * aceso);
      gfx_transforma_por(trB);
      if (apVisao && foco) ponteiro_alvo(b.x, b.y, b.w, b.h, apFocarResenha, apAtivarResenha, i, juntos);
      fim = b.x - pad;
    }
    char titulo[256], meta[192];
    apResenhaTexto(i, &it, titulo, sizeof titulo, meta, sizeof meta);
    float xx = tx + apTexto(NV_PE_FONTE(BODY_L), titulo, NV_C_GLASS_FG, tx, cy - NV_SP_FLOW00_COMPACT,
                             fim - tx - txt_largura(NV_PE_FONTE(CAPTION), meta) - NV_SP_BUTTONS, a);
    xx += NV_SP_BUTTONS;
    apTexto(NV_PE_FONTE(CAPTION), meta, NV_C_GLASS_FG_66, xx, cy - NV_SP_ITEMS, fim - xx, a);
    const char *texto;
    if (i >= perf.nResenhas) {
      const SvEnviada *env = &perf.mandou[i - perf.nResenhas];
      texto = env->resposta[0] ? env->resposta : i18n("Recomendações");
    } else {
      const SvResenha *rv = &perf.resenhas[i];
      texto = rv->spoiler && !apSpoilerVisivel[i] ? i18n("Contém spoiler · OK para ler") :
              rv->texto[0] ? rv->texto : i18n("Avaliou sem comentário escrito");
    }
    float yy = cy + NV_SP_ITEMS;
    if (txt_largura(NV_PE_FONTE(BODY), texto) > fim - tx) {
      txt_bloco_bruto(NV_PE_FONTE(BODY), texto, GFX_TOK_BYTES(NV_C_GLASS_FG_88), tx,
                      yy - NV_SP_BUTTONS, fim - tx, NV_SP_BLOCKS, a * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
    } else apTexto(NV_PE_FONTE(BODY), texto, NV_C_GLASS_FG_88, tx, yy, fim - tx, a);
    float aro = foco_vivo(&apSpoilerVisivel, i, foco && fila == AP_R_SPOILER);
    if (aro > 0.f && ajustes_vidro_contorno())
      gfx_anel(row, NV_R_PANEL / row.h, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a * aro);
    gfx_transforma_por(tr);
  }
}

void amigoperfil_desenhar(Uint32 agora) {
  (void)agora;
  apSincronizarTrava();
  float a = anim_clamp(entrada, 0, 1);
  if (a <= .001f) return;
  ESCALA_SE_COUBER_INI(NV_TELA_BASE_W, NV_TELA_BASE_H);
  int ativo = socialvis_amigo_indice(pessoa);
  unsigned cor = apCorAmigo(ativo);
  f07_social_fundo_amigo(a, cor);
  apBarra(ativo, a);
  if (!temPerfil) {
    apTexto(NV_PE_FONTE(TITLE), i18n("Perfil indisponível"), NV_C_GLASS_FG,
            NV_AP_X, NV_AP_NOME_Y, NV_TELA_W - 2 * NV_AP_X, a);
  } else {
    apCabecalho(cor, a);
    apAfinidade(cor, a);
    gfx_cor((GfxRect){NV_AP_X, NV_AP_DIVISOR_Y, NV_TELA_W - NV_AP_X * 2, NV_BORDER_FLOW00_HAIRLINE},
            0, GFX_TOK_RGB(NV_C_STROKE_SOFT), a * GFX_TOK_A(NV_C_STROKE_SOFT) * .55f);
    float u = apAlphaReviews();
    float delta = apAbas.red ? 0 : NV_MOTION_SIDE_DX;
    if (u < 1.f) apPerfil(-apAbas.atual * delta, (1.f - u) * a);
    if (u > 0.f) apReviews((1.f - apAbas.atual) * delta, u * a);
  }
  ESCALA_SE_COUBER_FIM();
}
