// Tela 7 do Farol — "Achados" (PLANO.md §2.9, §3.2 tela 7, §3.3 "Nada a achar",
// issue #25). Ver farolachaui.h.
#include "farolachaui.h"
#include "farolbusca.h"
#include "farolcolecao.h"
#include "farolcompara.h"
#include "farolsinal.h"
#include "horafmt.h"
#include "faroltexto.h"
#include "sensemix.h"
#include "sensepolitica.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "perfilinfantil.h"
#include "ponteiro.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "text.h"
#include "artechega.h"
#include "focoprof.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Ganchos fracos para manter testes de Tela 7 sem farolbusca.c / farolvozui.c / perfil*.c.
__attribute__((weak)) int farolvozui_disponivel(void) { return 0; }
__attribute__((weak)) const char *farolvozui_rotulo_botao(void) { return FT_ACAO_FALAR; }
__attribute__((weak)) const char *farolvozui_icone_botao(void) { return "aj_mic"; }
__attribute__((weak)) int perfil_infantil_ativo(void) { return 0; }
__attribute__((weak)) int perfil_regra_busca(const char *certificate) {
  return !perfil_infantil_ativo() || perfil_infantil_classif_ok(certificate);
}
__attribute__((weak)) FarolBuscaEstado farolbusca_estado(FarolBuscaInfo *info) {
  if (info) memset(info, 0, sizeof *info);
  return FB_OCIOSO;
}
__attribute__((weak)) int farolbusca_resolver(FarolBuscaItem *out, int max,
                                              unsigned *revisaoOut) {
  (void)out; (void)max;
  if (revisaoOut) *revisaoOut = cat_revisao();
  return 0;
}
__attribute__((weak)) int farolbusca_abrir_item(const FarolBuscaItem *it) {
  (void)it;
  return -1;
}
__attribute__((weak)) int sensesofa_ativo(void) { return 0; }
__attribute__((weak)) int sensesofa_explicacao(char *dst, size_t cap) {
  if (dst && cap) dst[0] = 0;
  return 0;
}
__attribute__((weak)) unsigned farol_selo(void) { return 0; }
__attribute__((weak)) void sensepolitica_atual(SensePoliticaSnap *snap) {
  if (snap) memset(snap, 0, sizeof *snap);
}
__attribute__((weak)) int farol_fileira_usuario_criar_estrito(
    const char *titulo, const char *mixTag, const FarolUsrItem *itens,
    int n, char *chaveOut, size_t chaveCap, int *jaExistiaOut) {
  (void)titulo; (void)mixTag; (void)itens; (void)n;
  if (chaveOut && chaveCap) chaveOut[0] = 0;
  if (jaExistiaOut) *jaExistiaOut = 0;
  return FAROL_USR_INVALIDO;
}
__attribute__((weak)) int farol_fileira_usuario_remover(const char *chave) {
  (void)chave;
  return 0;
}
__attribute__((weak)) const char *sensemix_tag_fileira(SenseMixTipo tipo) {
  (void)tipo;
  return "sense_usr_mix";
}
__attribute__((weak)) const char *sensemix_titulo_pt(SenseMixTipo tipo) {
  (void)tipo;
  return FT_SENSE_MIX_TITULO;
}
__attribute__((weak)) int sensemix_sortear(SenseMixTipo tipo, unsigned semente,
                                           const SensePolitica *p,
                                           SenseMixResultado *out) {
  (void)tipo; (void)semente; (void)p;
  if (out) memset(out, 0, sizeof *out);
  return 0;
}
__attribute__((weak)) int sensemix_revalidar_item(SenseMixTipo tipo,
                                                  const SenseMixItem *slot,
                                                  const SensePolitica *p,
                                                  int *catIdxOut) {
  (void)tipo; (void)slot; (void)p;
  if (catIdxOut) *catIdxOut = -1;
  return 0;
}
__attribute__((weak)) int sensemix_revalidar_resultado(SenseMixResultado *res,
                                                       const SensePolitica *p) {
  (void)res; (void)p;
  return 0;
}
__attribute__((weak)) int sensemix_para_usr_itens(const SenseMixResultado *res,
                                                  FarolUsrItem *dst, int cap) {
  (void)res; (void)dst; (void)cap;
  return 0;
}
static unsigned seloVisto;
#ifdef RESOLVER_TESTE
#pragma weak farolcompara_abrir_achados
#pragma weak farolcompara_desenhar_achados
#pragma weak farolcompara_pronto_nesta_tv
#pragma weak farolsinal_modelo
#pragma weak farolsinal_recomendar
#pragma weak farolsinal_dia_atual
#pragma weak farolficha_ler_item
#pragma weak farolgosto_peso
#pragma weak ajustes_relogio_12h
#pragma weak txt_bloco_bruto
#endif

#define ACHA_MARGEM    120.0f
#define ACHA_CARD_W    280.0f
#define ACHA_CARD_H    420.0f
#define ACHA_CARD_GAP   48.0f
#define ACHA_ROW_Y     326.0f
#define ACHA_VOLTAR_Y  888.0f
#define ACHA_FOCO_VOLTAR   FAROL_ACHA_FOCO_VOLTAR
#define ACHA_FOCO_VOZ      FAROL_ACHA_FOCO_VOZ
#define ACHA_FOCO_COMPARAR FAROL_ACHA_FOCO_COMPARAR
#define ACHA_FOCO_SORTEAR  (-4)
#define ACHA_FOCO_FIXAR    (-5)
#define ACHA_FOCO_REF_BASE FAROL_ACHA_FOCO_REF_BASE

#define ACHA_REF_N       6
#define ACHA_MIX_N       SENSE_MIX_N
#define ACHA_EXP_COLS    6
#define ACHA_EXP_W     244.0f
#define ACHA_EXP_H     360.0f
#define ACHA_EXP_GAP_X  42.0f
#define ACHA_EXP_REF_Y 242.0f
#define ACHA_EXP_TOP   308.0f
#define ACHA_EXP_VOLTAR_Y 900.0f

static struct {
  FarolAchaTipo     tipo;
  int               modoBusca;
  int               modoMix;
  unsigned          rodada;
  int               nElegiveis;
  uint32_t          regrasAchados;
  int               afinidadeIdx, afinidadePct, ordenadoPorGosto;
  unsigned          afinidadeRev;
  SenseMixTipo      mixTipo;
  int               mixFixado;
  char              mixChaveFixada[64];
  char              mixStatus[200];
  SenseMixResultado mixRes;
  int               expandido;
  int               refAtivo;
  uint64_t          buscaGenConfirmada;
  FarolBuscaItem    buscaItens[FAROL_ACHA_UI_MAX];
  int               maxMin;
  int               limEfetivo;
  char              genero[32];
  char              kicker[96];
  char              tituloOverride[200];
  char              buscaFraseEstado[200];
  char              l1Override[200];
  char              l2Override[200];
  char              excluirImdb[64];
  char              excluirTipo[8];
  unsigned          semente;
  unsigned          rev;
  FarolAchado       achados[FAROL_ACHA_UI_MAX];
  FarolAchaPedido   cards[FAROL_ACHA_UI_MAX];
  int               nAchados;
  int               fallbackAtivo;
  int               focoIdx;
  int               ultimoPoster;
  float             animCard[FAROL_ACHA_UI_MAX];
  float             animVoltar;
  float             animVoz;
  float             animComparar;
  float             animSortear;
  float             animFixar;
  float             animRef[ACHA_REF_N];
  int               paginaExp;
  int               pedidoTem;
  int               pedidoEpT;
  int               pedidoEpE;
  int               pediuVoz;
  int               pediuComparar;
  FarolAchaPedido   pedido;
} S;

static unsigned sementeSeq = 1u;

static int ehSerieTipo(const char *t) {
  return t && (!strcmp(t, "series") || !strcmp(t, "show"));
}

// "kitsu:41370", "kitsu:41370:5" e "tmdb:4321:1:2": com provedor, o id da obra
// e o segundo segmento numerico; o que vem depois e temporada/episodio.
static int baseComProvedor(const char *src, size_t *n) {
  const char *c = strchr(src, ':'), *p, *q;
  if (!c || c == src) return 0;
  for (q = src; q < c; q++)
    if (!isalpha((unsigned char)*q)) return 0;
  p = c + 1;
  while (*p >= '0' && *p <= '9') p++;
  if (p == c + 1 || (*p && *p != ':')) return 0;
  *n = (size_t)(p - src);
  return 1;
}

static void idBaseDe(const char *src, char *dst, size_t tam) {
  size_t n;
  if (!tam) return;
  if (!src || !src[0]) { dst[0] = '\0'; return; }
  if (!strncmp(src, "tt", 2)) {
    const char *dp = strchr(src, ':');
    n = dp ? (size_t)(dp - src) : strlen(src);
  } else if (!baseComProvedor(src, &n)) {
    const char *dp = strrchr(src, ':');
    n = strlen(src);
    if (dp && dp > src) {
      const char *p = dp + 1;
      int dig = *p != '\0';
      while (*p) {
        if (*p < '0' || *p > '9') { dig = 0; break; }
        p++;
      }
      if (dig) {
        const char *c1 = dp - 1;
        while (c1 > src && *c1 >= '0' && *c1 <= '9') c1--;
        if (*c1 == ':' && c1 > src && c1 + 1 < dp) n = (size_t)(c1 - src);
      }
    }
  }
  if (n >= tam) n = tam - 1;
  memcpy(dst, src, n);
  dst[n] = '\0';
}

static void formatarDuracaoCurta(int min, char *dst, size_t tam) {
  if (min <= 0) {
    if (tam) dst[0] = '\0';
    return;
  }
  if (min >= 60 && min % 60 == 0)
    snprintf(dst, tam, "%dh", min / 60);
  else if (min > 60)
    snprintf(dst, tam, "%dh%02d", min / 60, min % 60);
  else
    snprintf(dst, tam, i18n("%d min"), min);
}

static char linha1[220];
static char linha2[220];

static void montarTextos(void) {
  int n = S.nAchados, i;
  int todosNaoVi = n > 0;
  int todosCurtos = n > 0;
  int limPedido = S.maxMin > 0 ? S.maxMin : FAROL_ACHA_CURTO_PADRAO;
  char gen[64];
  int temGen = 0;

  linha1[0] = '\0';
  linha2[0] = '\0';
  gen[0] = '\0';

  for (i = 0; i < n; i++) {
    if (!(S.achados[i].motivo & FA_MOT_NAO_VI)) todosNaoVi = 0;
    if (!(S.achados[i].motivo & FA_MOT_CURTO)) todosCurtos = 0;
  }
  if (n > 0)
    temGen = farolacha_genero_comum(S.achados, n, S.rev, gen, sizeof gen);

  if (n == 0) {
    if (S.l1Override[0]) {
      snprintf(linha1, sizeof linha1, "%s", S.l1Override);
    } else if (S.tipo == FA_CURTO) {
      snprintf(linha1, sizeof linha1, i18n(FT_NADA_ACHAR_L1), limPedido);
    } else {
      snprintf(linha1, sizeof linha1, "%s", i18n("Nada encontrado"));
    }
    return;
  }

  if (S.l1Override[0]) {
    snprintf(linha1, sizeof linha1, "%s", S.l1Override);
  } else if (S.fallbackAtivo && S.tipo == FA_CURTO) {
    snprintf(linha1, sizeof linha1, i18n(FT_NADA_ACHAR_L1), limPedido);
  } else if (todosCurtos) {
    if (temGen) {
      char dur[32];
      formatarDuracaoCurta(S.limEfetivo, dur, sizeof dur);
      snprintf(linha1, sizeof linha1, i18n(FT_ACHA_L1), n, gen, dur);
    } else {
      snprintf(linha1, sizeof linha1, i18n(FT_ACHA_CURTOS_L1), n, S.limEfetivo);
    }
  } else if (S.tipo == FA_RETOMAR) {
    snprintf(linha1, sizeof linha1,
             i18n(n == 1 ? "%d título em andamento" : "%d títulos em andamento"), n);
  } else if (S.tipo == FA_NAO_VI) {
    if (temGen && n > 1)
      snprintf(linha1, sizeof linha1, i18n("%d títulos · %s"), n, gen);
    else
      snprintf(linha1, sizeof linha1,
               i18n(n == 1 ? "%d título para ver" : "%d títulos para ver"), n);
  } else {
    if (temGen && n > 1)
      snprintf(linha1, sizeof linha1, i18n("%d títulos · %s"), n, gen);
    else
      snprintf(linha1, sizeof linha1,
               i18n(n == 1 ? "%d título" : "%d títulos"), n);
  }

  if (S.l2Override[0]) {
    snprintf(linha2, sizeof linha2, "%s", S.l2Override);
  } else if (sensesofa_ativo()) {
    char sofaExp[200];
    if (sensesofa_explicacao(sofaExp, sizeof sofaExp))
      snprintf(linha2, sizeof linha2, "%s", sofaExp);
  } else if (S.fallbackAtivo && S.tipo == FA_CURTO) {
    if (n == 3 && todosCurtos)
      snprintf(linha2, sizeof linha2, "%s", i18n(FT_NADA_ACHAR_L2));
  } else if (!S.fallbackAtivo && todosNaoVi) {
    snprintf(linha2, sizeof linha2, "%s", i18n(FT_ACHA_L2_NAO_VISTO));
  }
}

static int achaMaxResultados(void) {
  return S.expandido ? FAROL_ACHA_UI_MAX : 3;
}

static const char *const REF_ROTS[ACHA_REF_N] = {
  FT_SENSE_REFINAR_LEVE, FT_SENSE_REFINAR_TENSO,
  FT_SENSE_REFINAR_ANTIGO, FT_SENSE_REFINAR_RECENTE,
  FT_SENSE_REFINAR_NOTA, FT_SENSE_REFINAR_FORA
};

static const char *const MIX_ROTS[ACHA_MIX_N] = {
  FT_SENSE_MIX_COMEDIA, FT_SENSE_MIX_ANOS_90, FT_SENSE_MIX_SERIES
};

static int topChipCount(void) {
  return S.modoMix ? ACHA_MIX_N : ACHA_REF_N;
}

static int ehFocoRef(int f) {
  int nc = topChipCount();
  return f <= ACHA_FOCO_REF_BASE && f > ACHA_FOCO_REF_BASE - nc;
}

static int idxFocoRef(int f) {
  return ACHA_FOCO_REF_BASE - f;
}

static int anoDeMeta(const char *meta) {
  const char *p = meta;
  if (!p) return 0;
  while (*p) {
    if (p[0] >= '1' && p[0] <= '2' && p[1] >= '0' && p[1] <= '9' &&
        p[2] >= '0' && p[2] <= '9' && p[3] >= '0' && p[3] <= '9') {
      int ano = (p[0] - '0') * 1000 + (p[1] - '0') * 100 +
                (p[2] - '0') * 10 + (p[3] - '0');
      if (ano >= 1900 && ano <= 2100) return ano;
    }
    p++;
  }
  return 0;
}

static int chaveRefino(const FarolAchado *a, unsigned rev, int ref) {
  const CatItem *c = farolacha_item(a, rev);
  int ano = c ? anoDeMeta(c->meta) : 0;
  int nota = c ? c->nota : 0;
  if (ref == 2) return ano > 0 ? -ano : -9999;   // mais antigo primeiro
  if (ref == 3) return ano;                      // mais recente primeiro
  if (ref == 4) return nota;                     // melhor nota primeiro
  return 0;
}

static void ordenarPoolRefino(FarolAchado *pool, int n, unsigned rev, int ref) {
  int i, j;
  if (ref < 2 || ref > 4 || n <= 1) return;
  for (i = 1; i < n; i++) {
    FarolAchado cur = pool[i];
    int k = chaveRefino(&cur, rev, ref);
    j = i - 1;
    while (j >= 0 && chaveRefino(&pool[j], rev, ref) < k) {
      pool[j + 1] = pool[j];
      j--;
    }
    pool[j + 1] = cur;
  }
}

static int achaBottomOrder(int *ids, int vozDisp) {
  int n = 0;
  ids[n++] = ACHA_FOCO_VOLTAR;
  if (S.modoMix) {
    if (S.nAchados > 0) {
      ids[n++] = ACHA_FOCO_SORTEAR;
      ids[n++] = ACHA_FOCO_FIXAR;
    }
    return n;
  }
  if (S.expandido && S.nAchados >= 2) ids[n++] = ACHA_FOCO_COMPARAR;
  if (vozDisp) ids[n++] = ACHA_FOCO_VOZ;
  return n;
}

static int ehFocoBottom(int f) {
  return f == ACHA_FOCO_VOLTAR || f == ACHA_FOCO_COMPARAR || f == ACHA_FOCO_VOZ ||
         f == ACHA_FOCO_SORTEAR || f == ACHA_FOCO_FIXAR;
}

static int achaPodeSortear(void) {
  return !S.expandido && !S.modoBusca && !S.modoMix &&
         S.nAchados > 0 && S.nElegiveis > S.nAchados;
}

static void identidadeCardDe(FarolAchaPedido *dst, unsigned rev, int indice,
                             const CatItem *c) {
  memset(dst, 0, sizeof *dst);
  dst->rev = rev;
  dst->indice = indice;
  if (!c) return;
  dst->tmdb = c->tmdb;
  snprintf(dst->imdb, sizeof dst->imdb, "%s", c->imdb);
  snprintf(dst->tipo, sizeof dst->tipo, "%s", c->tipo);
  snprintf(dst->titulo, sizeof dst->titulo, "%s", c->titulo);
  snprintf(dst->meta, sizeof dst->meta, "%s", c->meta);
}

static int itemBateSemId(const CatItem *c, const FarolAchaPedido *p) {
  if (!c || !p) return 0;
  if (c->imdb[0] || c->tmdb > 0) return 0;
  if (strcmp(c->tipo, p->tipo) != 0) return 0;
  if (strcmp(c->titulo, p->titulo) != 0) return 0;
  if (strcmp(c->meta, p->meta) != 0) return 0;
  return 1;
}

static int itemBateComId(const CatItem *c, const FarolAchaPedido *p,
                         const char *basePed, int temBase) {
  char baseCat[64];
  if (!c || !p) return 0;
  if (p->tipo[0] && c->tipo[0] && ehSerieTipo(p->tipo) != ehSerieTipo(c->tipo))
    return 0;
  if (p->imdb[0] && !strcmp(c->imdb, p->imdb)) return 1;
  if (temBase) {
    idBaseDe(c->imdb, baseCat, sizeof baseCat);
    if (baseCat[0] && !strcmp(baseCat, basePed)) return 1;
  }
  if (p->tmdb > 0) {
    if (c->tmdb == p->tmdb) return 1;
    if (c->tmdb <= 0 && !strncmp(c->imdb, "tmdb:", 5)) {
      char tbuf[32];
      snprintf(tbuf, sizeof tbuf, "tmdb:%ld", p->tmdb);
      if (!strcmp(c->imdb, tbuf)) return 1;
    }
  }
  if (!strncmp(p->imdb, "tmdb:", 5) && c->tmdb > 0) {
    char tbuf[32];
    snprintf(tbuf, sizeof tbuf, "tmdb:%ld", c->tmdb);
    if (!strcmp(p->imdb, tbuf)) return 1;
  }
  return 0;
}

static int itemBatePedido(const CatItem *c, const FarolAchaPedido *p) {
  char basePed[64];
  if (!c || !p) return 0;
  if (p->imdb[0] || p->tmdb > 0) {
    idBaseDe(p->imdb, basePed, sizeof basePed);
    return itemBateComId(c, p, basePed, basePed[0] != '\0');
  }
  return itemBateSemId(c, p);
}

static int mesmaIdentidadeCard(const FarolAchaPedido *a, const FarolAchaPedido *b) {
  int temIdA, temIdB;
  if (!a || !b) return 0;
  temIdA = (a->imdb[0] != '\0' || a->tmdb > 0);
  temIdB = (b->imdb[0] != '\0' || b->tmdb > 0);
  if (temIdA != temIdB) return 0;
  if (temIdA) {
    char ba[64], bb[64];
    if (a->tipo[0] && b->tipo[0] && ehSerieTipo(a->tipo) != ehSerieTipo(b->tipo))
      return 0;
    if (a->imdb[0] && b->imdb[0] && !strcmp(a->imdb, b->imdb)) return 1;
    idBaseDe(a->imdb, ba, sizeof ba);
    idBaseDe(b->imdb, bb, sizeof bb);
    if (ba[0] && bb[0] && !strcmp(ba, bb)) return 1;
    if (a->tmdb > 0 && b->tmdb > 0 && a->tmdb == b->tmdb) return 1;
    if (a->tmdb > 0 && !strncmp(b->imdb, "tmdb:", 5)) {
      char tbuf[32];
      snprintf(tbuf, sizeof tbuf, "tmdb:%ld", a->tmdb);
      if (!strcmp(b->imdb, tbuf)) return 1;
    }
    if (b->tmdb > 0 && !strncmp(a->imdb, "tmdb:", 5)) {
      char tbuf[32];
      snprintf(tbuf, sizeof tbuf, "tmdb:%ld", b->tmdb);
      if (!strcmp(a->imdb, tbuf)) return 1;
    }
    return 0;
  }
  return !strcmp(a->tipo, b->tipo) &&
         !strcmp(a->titulo, b->titulo) &&
         !strcmp(a->meta, b->meta);
}

static int contarSemIdExato(const FarolAchaPedido *p) {
  int tentativa;
  if (!p) return -1;
  for (tentativa = 0; tentativa < 3; tentativa++) {
    unsigned r = cat_revisao();
    int nc = cat_n(), i, matches = 0;
    for (i = 0; i < nc; i++) {
      const CatItem *c = cat_item(i);
      if (itemBateSemId(c, p)) matches++;
    }
    if (cat_revisao() == r) return matches;
  }
  return -1;
}

static int itemInfantilPermitido(const CatItem *c, int infantil) {
  if (!infantil) return 1;
  if (!c) return 0;
  return perfil_regra_busca(c->classificacao) &&
         perfil_infantil_classif_ok(c->classificacao);
}

static void formatarFraseEstadoBusca(char *dst, size_t cap,
                                     const FarolBuscaInfo *info, int n) {
  if (!dst || !cap) return;
  if (info && info->fraseEstado && info->fraseEstado[0]) {
    snprintf(dst, cap, "%s", i18n(info->fraseEstado));
  } else if (n > 0) {
    snprintf(dst, cap, i18n(n == 1 ? "%d título" : "%d títulos"), n);
  } else {
    snprintf(dst, cap, "%s", i18n("Nada encontrado"));
  }
}

static void ajustarFocoBusca(void) {
  if (S.nAchados <= 0) {
    if (S.focoIdx == ACHA_FOCO_COMPARAR)
      S.focoIdx = ACHA_FOCO_VOLTAR;
    else if (S.focoIdx != ACHA_FOCO_VOZ || !farolvozui_disponivel()) {
      if (!(S.expandido && ehFocoRef(S.focoIdx))) S.focoIdx = ACHA_FOCO_VOLTAR;
    }
  } else if (S.focoIdx >= S.nAchados) {
    S.focoIdx = S.nAchados - 1;
  } else if (S.focoIdx < 0 && S.focoIdx != ACHA_FOCO_VOLTAR &&
             S.focoIdx != ACHA_FOCO_VOZ &&
             !(S.expandido && (S.focoIdx == ACHA_FOCO_COMPARAR || ehFocoRef(S.focoIdx)))) {
    S.focoIdx = 0;
  }
  if (S.focoIdx == ACHA_FOCO_COMPARAR && (S.nAchados < 2 || (!S.expandido && S.modoBusca)))
    S.focoIdx = S.nAchados > 0 ? 0 : ACHA_FOCO_VOLTAR;
  if (S.focoIdx == ACHA_FOCO_VOZ && !farolvozui_disponivel())
    S.focoIdx = S.nAchados > 0 ? 0 : ACHA_FOCO_VOLTAR;
  if (S.ultimoPoster >= S.nAchados)
    S.ultimoPoster = S.nAchados > 0 ? S.nAchados - 1 : 0;
}

static void preencherCardsBusca(const FarolBuscaItem *bi, int n, unsigned r,
                                FarolAchado *ach, FarolAchaPedido *cards,
                                int *okOut) {
  int i;
  *okOut = 1;
  for (i = 0; i < n && i < FAROL_ACHA_UI_MAX; i++) {
    if (bi[i].noCatalogo) {
      const CatItem *ci = cat_item(bi[i].indice);
      if (!ci || cat_revisao() != r) { *okOut = 0; break; }
      ach[i].indice = bi[i].indice;
      ach[i].minutos = bi[i].minutos;
      ach[i].motivo = bi[i].motivoAcha;
      identidadeCardDe(&cards[i], r, bi[i].indice, ci);
    } else {
      ach[i].indice = -1;
      ach[i].minutos = bi[i].minutos;
      ach[i].motivo = 0;
      cards[i].rev = r;
      cards[i].indice = -1;
      cards[i].tmdb = bi[i].tmdb;
      snprintf(cards[i].imdb, sizeof cards[i].imdb, "%s", bi[i].imdb);
      snprintf(cards[i].tipo, sizeof cards[i].tipo, "%s", bi[i].tipo);
    }
  }
}

static int carregarBuscaNova(const char *titulo, uint64_t geracaoEsperada) {
  int red = ajustes_animacoes_reduzidas();
  int maxRes = achaMaxResultados();
  int exp = S.expandido;
  int tentativa;
  for (tentativa = 0; tentativa < 3; tentativa++) {
    FarolBuscaInfo info1, info2;
    FarolBuscaItem bi[FAROL_ACHA_UI_MAX];
    FarolAchado ach[FAROL_ACHA_UI_MAX];
    FarolAchaPedido cards[FAROL_ACHA_UI_MAX];
    unsigned r = 0;
    int n, i, ok = 1;

    memset(bi, 0, sizeof bi);
    memset(ach, 0, sizeof ach);
    memset(cards, 0, sizeof cards);

    if (farolbusca_estado(&info1) != FB_PRONTO) return 0;
    if (geracaoEsperada != 0 && info1.geracao != geracaoEsperada) return 0;

    n = farolbusca_resolver(bi, maxRes, &r);
    if (farolbusca_estado(&info2) != FB_PRONTO || info2.geracao != info1.geracao)
      continue;

    preencherCardsBusca(bi, n, r, ach, cards, &ok);

    if (ok && cat_revisao() == r) {
      memset(&S, 0, sizeof S);
      S.expandido = exp;
      S.refAtivo = -1;
      S.modoBusca = 1;
      S.tipo = FA_SURPRESA;
      S.buscaGenConfirmada = info1.geracao;
      S.rev = r;
      S.nAchados = n;
      S.fallbackAtivo = info1.usouLocal;
      memcpy(S.buscaItens, bi, sizeof S.buscaItens);
      memcpy(S.achados, ach, sizeof S.achados);
      memcpy(S.cards, cards, sizeof S.cards);
      snprintf(S.kicker, sizeof S.kicker, "%s › %s", i18n(FT_NOME), i18n(FT_BUSCA_FRASE));
      snprintf(S.tituloOverride, sizeof S.tituloOverride, "%s",
               (titulo && titulo[0]) ? titulo : i18n(FT_BUSCA_FRASE));
      formatarFraseEstadoBusca(S.buscaFraseEstado, sizeof S.buscaFraseEstado, &info1, n);
      snprintf(S.l1Override, sizeof S.l1Override, "%s", S.buscaFraseEstado);
      S.l2Override[0] = '\0';
      S.focoIdx = (S.nAchados > 0) ? 0 : ACHA_FOCO_VOLTAR;
      S.ultimoPoster = 0;
      if (red) {
        for (i = 0; i < FAROL_ACHA_UI_MAX; i++)
          S.animCard[i] = (S.nAchados > 0 && S.focoIdx == i) ? 1.0f : 0.0f;
        S.animVoltar = (S.focoIdx == ACHA_FOCO_VOLTAR) ? 1.0f : 0.0f;
        S.animVoz = (S.focoIdx == ACHA_FOCO_VOZ) ? 1.0f : 0.0f;
      }
      montarTextos();
      return 1;
    }
  }
  return 0;
}

// Revalida os cartazes ja confirmados contra o catalogo vivo sem consultar
// outra geracao em farolbusca (ex.: quando o usuario cancelou uma 2a busca).
static void revalidarCardsBuscaConfirmados(void) {
  int tentativa;
  int infantil = perfil_infantil_ativo() ? 1 : 0;

  for (tentativa = 0; tentativa < 3; tentativa++) {
    unsigned r = cat_revisao();
    FarolBuscaItem bi[FAROL_ACHA_UI_MAX];
    FarolAchado ach[FAROL_ACHA_UI_MAX];
    FarolAchaPedido cards[FAROL_ACHA_UI_MAX];
    int i, k = 0, retry = 0;

    memset(bi, 0, sizeof bi);
    memset(ach, 0, sizeof ach);
    memset(cards, 0, sizeof cards);

    for (i = 0; i < S.nAchados && i < FAROL_ACHA_UI_MAX; i++) {
      unsigned rItem = 0;
      int idx = farolachaui_resolver_pedido(&S.cards[i], &rItem);
      if (rItem != r || cat_revisao() != r) { retry = 1; break; }
      if (idx >= 0) {
        const CatItem *ci = cat_item(idx);
        if (!ci || cat_revisao() != r) { retry = 1; break; }
        if (!itemInfantilPermitido(ci, infantil)) continue;
        bi[k] = S.buscaItens[i];
        bi[k].noCatalogo = 1;
        bi[k].indice = idx;
        ach[k] = S.achados[i];
        ach[k].indice = idx;
        identidadeCardDe(&cards[k], r, idx, ci);
        k++;
      } else if (!S.fallbackAtivo && !infantil &&
                 (S.cards[i].imdb[0] || S.cards[i].tmdb > 0)) {
        bi[k] = S.buscaItens[i];
        bi[k].noCatalogo = 0;
        bi[k].indice = -1;
        ach[k] = S.achados[i];
        ach[k].indice = -1;
        cards[k] = S.cards[i];
        cards[k].rev = r;
        cards[k].indice = -1;
        k++;
      }
    }

    if (!retry && cat_revisao() == r) {
      memcpy(S.buscaItens, bi, sizeof S.buscaItens);
      memcpy(S.achados, ach, sizeof S.achados);
      memcpy(S.cards, cards, sizeof S.cards);
      S.nAchados = k;
      S.rev = r;
      if (S.nAchados <= 0) {
        snprintf(S.l1Override, sizeof S.l1Override, "%s", i18n("Nada encontrado"));
      } else if (S.buscaFraseEstado[0]) {
        snprintf(S.l1Override, sizeof S.l1Override, "%s", S.buscaFraseEstado);
      }
      S.l2Override[0] = '\0';
      ajustarFocoBusca();
      montarTextos();
      return;
    }
  }

  memset(S.buscaItens, 0, sizeof S.buscaItens);
  memset(S.achados, 0, sizeof S.achados);
  memset(S.cards, 0, sizeof S.cards);
  S.nAchados = 0;
  S.rev = cat_revisao();
  S.focoIdx = ACHA_FOCO_VOLTAR;
  S.ultimoPoster = 0;
  snprintf(S.l1Override, sizeof S.l1Override, "%s", i18n("Nada encontrado"));
  S.l2Override[0] = '\0';
  montarTextos();
}

static void recarregarBusca(void) {
  FarolBuscaInfo inf;
  int tentativa;

  if (S.buscaGenConfirmada == 0 ||
      farolbusca_estado(&inf) != FB_PRONTO ||
      inf.geracao != S.buscaGenConfirmada) {
    revalidarCardsBuscaConfirmados();
    return;
  }

  for (tentativa = 0; tentativa < 3; tentativa++) {
    FarolBuscaInfo info1, info2;
    FarolBuscaItem bi[FAROL_ACHA_UI_MAX];
    FarolAchado ach[FAROL_ACHA_UI_MAX];
    FarolAchaPedido cards[FAROL_ACHA_UI_MAX];
    unsigned r = 0;
    int n, ok = 1;

    memset(bi, 0, sizeof bi);
    memset(ach, 0, sizeof ach);
    memset(cards, 0, sizeof cards);

    if (farolbusca_estado(&info1) != FB_PRONTO ||
        info1.geracao != S.buscaGenConfirmada) {
      revalidarCardsBuscaConfirmados();
      return;
    }

    n = farolbusca_resolver(bi, achaMaxResultados(), &r);
    if (farolbusca_estado(&info2) != FB_PRONTO ||
        info2.geracao != S.buscaGenConfirmada) {
      if (info2.geracao != S.buscaGenConfirmada) {
        revalidarCardsBuscaConfirmados();
        return;
      }
      continue;
    }

    preencherCardsBusca(bi, n, r, ach, cards, &ok);

    if (ok && cat_revisao() == r) {
      memcpy(S.buscaItens, bi, sizeof S.buscaItens);
      memcpy(S.achados, ach, sizeof S.achados);
      memcpy(S.cards, cards, sizeof S.cards);
      S.nAchados = n;
      S.rev = r;
      S.fallbackAtivo = info1.usouLocal;
      formatarFraseEstadoBusca(S.buscaFraseEstado, sizeof S.buscaFraseEstado, &info1, n);
      snprintf(S.l1Override, sizeof S.l1Override, "%s", S.buscaFraseEstado);
      S.l2Override[0] = '\0';
      ajustarFocoBusca();
      montarTextos();
      return;
    }
  }

  revalidarCardsBuscaConfirmados();
}

static void carregarMix(void) {
  SensePoliticaSnap snap;
  int i;
  seloVisto = farol_selo();
  sensepolitica_atual(&snap);
  memset(&S.mixRes, 0, sizeof S.mixRes);
  memset(S.achados, 0, sizeof S.achados);
  memset(S.cards, 0, sizeof S.cards);
  S.nAchados = 0;
  S.rev = cat_revisao();
  S.fallbackAtivo = 0;
  S.paginaExp = 0;
  S.mixFixado = 0;
  S.mixChaveFixada[0] = 0;
  snprintf(S.kicker, sizeof S.kicker, "%s › %s", i18n(FT_NOME), i18n(FT_SENSE_MIX_TITULO));
  snprintf(S.tituloOverride, sizeof S.tituloOverride, "%s",
           i18n(sensemix_titulo_pt(S.mixTipo)));
  sensemix_sortear(S.mixTipo, S.semente, &snap.pol, &S.mixRes);
  S.rev = S.mixRes.revisao;
  S.nAchados = S.mixRes.n < FAROL_ACHA_UI_MAX ? S.mixRes.n : FAROL_ACHA_UI_MAX;
  for (i = 0; i < S.nAchados; i++) {
    const SenseMixItem mi = S.mixRes.itens[i];
    const CatItem *ci = cat_item(mi.catIdx);
    if (ci) {
      identidadeCardDe(&S.cards[i], S.rev, mi.catIdx, ci);
    } else {
      S.cards[i].rev = S.rev;
      S.cards[i].indice = mi.catIdx;
      snprintf(S.cards[i].imdb, sizeof S.cards[i].imdb, "%s", mi.imdb);
      snprintf(S.cards[i].tipo, sizeof S.cards[i].tipo, "%s", mi.tipo);
      snprintf(S.cards[i].titulo, sizeof S.cards[i].titulo, "%s", mi.titulo);
      snprintf(S.cards[i].meta, sizeof S.cards[i].meta, "%s", mi.meta);
    }
    S.achados[i].indice = mi.catIdx;
  }
  linha1[0] = 0;
  linha2[0] = 0;
  if (S.nAchados == 0) {
    snprintf(linha1, sizeof linha1, "%s", i18n(FT_SENSE_MIX_SEM_CANDIDATOS));
    if (!ehFocoRef(S.focoIdx)) S.focoIdx = ACHA_FOCO_VOLTAR;
  } else {
    if (S.focoIdx >= S.nAchados) S.focoIdx = 0;
    if (S.ultimoPoster >= S.nAchados) S.ultimoPoster = 0;
    snprintf(linha1, sizeof linha1,
             i18n(S.nAchados == 1 ? "%d título" : "%d títulos"), S.nAchados);
  }
  if (S.mixStatus[0])
    snprintf(linha2, sizeof linha2, "%s", S.mixStatus);
}

static int modeloAfinidadeAchados(FarolGosto *g) {
#ifdef RESOLVER_TESTE
  if (!farolsinal_modelo || !farolsinal_dia_atual ||
      !farolficha_ler_item || !farolgosto_peso) return 0;
#endif
  return farolsinal_modelo(g);
}

static int ordenarAchadosPorGosto(int n, unsigned rev) {
  FarolGosto g;
  int afinidades[FAROL_ACHA_UI_MAX];
  if (S.expandido || S.tipo != FA_CURTO || n < 2 || sensesofa_ativo()) return 0;
#ifdef RESOLVER_TESTE
  if (!farolsinal_recomendar) return 0;
#endif
  if (!farolsinal_recomendar() || !modeloAfinidadeAchados(&g)) return 0;
  uint16_t dia = farolsinal_dia_atual();
  // Só ordena uma seleção em que todos têm a mesma prioridade de não visto.
  int naoVisto = S.achados[0].motivo & FA_MOT_NAO_VI;
  for (int i = 0; i < n; i++) {
    if ((S.achados[i].motivo & FA_MOT_NAO_VI) != naoVisto) return 0;
    const CatItem *c = farolacha_item(&S.achados[i], rev);
    FarolFicha f;
    if (!c || !farolficha_ler_item(c, &f)) return 0;
    afinidades[i] = colecao_afinidade(&g, &f, dia);
    if (!afinidades[i]) return 0;
  }
  for (int i = 1; i < n; i++) {
    FarolAchado achado = S.achados[i];
    int afinidade = afinidades[i], j = i;
    while (j > 0 && afinidades[j - 1] < afinidade) {
      S.achados[j] = S.achados[j - 1];
      afinidades[j] = afinidades[j - 1];
      j--;
    }
    S.achados[j] = achado;
    afinidades[j] = afinidade;
  }
  return 1;
}

static void recarregar(void) {
  int lim = S.maxMin > 0 ? S.maxMin : FAROL_ACHA_CURTO_PADRAO;
  int limConsulta = (S.tipo == FA_CURTO) ? (lim > 1 ? lim - 1 : 1) : lim;
  int limFb = lim < 130 ? 130 : lim + 30;
  int limFbConsulta = limFb > 1 ? limFb - 1 : 1;
  int maxRes = achaMaxResultados();
  int tentativa;

  seloVisto = farol_selo();
  if (S.modoMix) {
    carregarMix();
    return;
  }
  if (S.modoBusca) {
    recarregarBusca();
    return;
  }

  S.ordenadoPorGosto = 0;
  if (!S.expandido) {
    SensePoliticaSnap snap;
    sensepolitica_atual(&snap);
    S.regrasAchados = snap.pol.regras.flags;
  }
  for (tentativa = 0; tentativa < 3; tentativa++) {
    int n = 0, i, ok = 1;
    unsigned r = 0;
    FarolAchado cand[24];
    FarolAchaTipo tipoQ = (S.expandido && S.refAtivo == 5) ? FA_SURPRESA : S.tipo;
    unsigned semQ = (S.expandido && S.refAtivo == 5) ? (S.semente ^ 2654435769u) : S.semente;
    int capQ = (!S.expandido || (S.refAtivo >= 2 && S.refAtivo <= 4)) ? 24 : maxRes;
    if (capQ > 24) capQ = 24;

    S.fallbackAtivo = 0;
    S.limEfetivo = lim;
    memset(cand, 0, sizeof cand);
    memset(S.achados, 0, sizeof S.achados);
    memset(S.cards, 0, sizeof S.cards);

    if (S.expandido && S.refAtivo == 0) {
      static const char *const GEN_LEVE[3] = { "Comédia", "Animação", "Família" };
      int gi;
      for (gi = 0; gi < 3 && n == 0; gi++)
        n = farolacha_listar_genero(tipoQ, limConsulta, GEN_LEVE[gi], cand, capQ, semQ, &r);
      if (n == 0)
        n = farolacha_listar_rev(FA_CURTO, limConsulta, cand, capQ, semQ, &r);
    } else if (S.expandido && S.refAtivo == 1) {
      static const char *const GEN_TENSO[3] = { "Suspense", "Ação", "Crime" };
      int gi;
      for (gi = 0; gi < 3 && n == 0; gi++)
        n = farolacha_listar_genero(tipoQ, limConsulta, GEN_TENSO[gi], cand, capQ, semQ, &r);
      if (n == 0)
        n = farolacha_listar_rev(tipoQ, limConsulta, cand, capQ, semQ, &r);
    } else if (S.genero[0]) {
      n = farolacha_listar_genero(tipoQ, limConsulta, S.genero, cand,
                                  capQ, semQ, &r);
      if (n == 0) {
        n = farolacha_listar_rev(tipoQ, limConsulta, cand,
                                 capQ, semQ, &r);
        if (n > 0) S.fallbackAtivo = 1;
      }
    } else {
      n = farolacha_listar_rev(tipoQ, limConsulta, cand,
                               capQ, semQ, &r);
    }

    if (n == 0 && S.tipo == FA_CURTO && !(S.expandido && S.refAtivo >= 0)) {
      n = farolacha_listar_rev(FA_CURTO, limFbConsulta, cand,
                               capQ, S.semente, &r);
      if (n > 0) {
        S.fallbackAtivo = 1;
        S.limEfetivo = limFb;
      }
    }

    if (S.expandido && S.refAtivo >= 2 && S.refAtivo <= 4 && n > 1)
      ordenarPoolRefino(cand, n, r, S.refAtivo);
    if (S.excluirImdb[0]) {
      static CatItem excluir;
      int k, m = 0;
      memset(&excluir, 0, sizeof excluir);
      snprintf(excluir.imdb, sizeof excluir.imdb, "%s", S.excluirImdb);
      snprintf(excluir.tipo, sizeof excluir.tipo, "%s", S.excluirTipo);
      for (k = 0; k < n; k++) {
        const CatItem *ck = farolacha_item(&cand[k], r);
        if (ck && farolacha_mesma_obra(ck, &excluir)) continue;
        cand[m++] = cand[k];
      }
      n = m;
    }
    S.nElegiveis = n;
    S.afinidadeIdx = -1;
    if (n > maxRes) n = maxRes;
    for (i = 0; i < n; i++) {
      unsigned pos = (unsigned)i;
      if (!S.expandido && S.nElegiveis > maxRes) pos += S.rodada * (unsigned)maxRes;
      S.achados[i] = cand[pos % (unsigned)S.nElegiveis];
    }

    int ordenadoPorGosto = ordenarAchadosPorGosto(n, r);
    for (i = 0; i < n; i++) {
      const CatItem *ci = farolacha_item(&S.achados[i], r);
      if (!ci) { ok = 0; break; }
      identidadeCardDe(&S.cards[i], r, S.achados[i].indice, ci);
    }

    if (ok && cat_revisao() == r) {
      S.nAchados = n;
      S.rev = r;
      S.ordenadoPorGosto = ordenadoPorGosto;
      if (S.nAchados <= 0) {
        if (!(S.expandido && ehFocoRef(S.focoIdx))) S.focoIdx = ACHA_FOCO_VOLTAR;
      } else if (S.focoIdx >= S.nAchados) {
        S.focoIdx = S.nAchados - 1;
      }
      if (S.focoIdx == ACHA_FOCO_COMPARAR && (S.nAchados < 2 || (!S.expandido && S.modoBusca)))
        S.focoIdx = S.nAchados > 0 ? 0 : ACHA_FOCO_VOLTAR;
      if (!S.expandido && S.focoIdx == ACHA_FOCO_SORTEAR && !achaPodeSortear())
        S.focoIdx = S.nAchados >= 2 ? ACHA_FOCO_COMPARAR : ACHA_FOCO_VOLTAR;
      if (S.ultimoPoster >= S.nAchados)
        S.ultimoPoster = S.nAchados > 0 ? S.nAchados - 1 : 0;
      montarTextos();
      return;
    }
  }

  S.nAchados = 0;
  S.rev = cat_revisao();
  S.fallbackAtivo = 0;
  S.limEfetivo = lim;
  memset(S.achados, 0, sizeof S.achados);
  memset(S.cards, 0, sizeof S.cards);
  if (!(S.expandido && ehFocoRef(S.focoIdx))) S.focoIdx = ACHA_FOCO_VOLTAR;
  S.ultimoPoster = 0;
  montarTextos();
}

void farolachaui_recarregar(void) {
  recarregar();
}

static void garantirRevisao(void) {
  int i;
  unsigned sNow = farol_selo();
  if (sNow != seloVisto) {
    seloVisto = sNow;
    recarregar();
    return;
  }
  if (S.modoMix) {
    if (cat_revisao() != S.rev) {
      recarregar();
      return;
    }
    return;
  }
  if (S.modoBusca) {
    if (cat_revisao() != S.rev) {
      recarregar();
      return;
    }
    for (i = 0; i < S.nAchados; i++) {
      if (S.buscaItens[i].noCatalogo) {
        const CatItem *ci = cat_item(S.buscaItens[i].indice);
        if (!ci || !itemBatePedido(ci, &S.cards[i])) {
          recarregar();
          return;
        }
      }
    }
    return;
  }
  if (cat_revisao() != S.rev) {
    recarregar();
    return;
  }
  for (i = 0; i < S.nAchados; i++) {
    if (!farolacha_item(&S.achados[i], S.rev)) {
      recarregar();
      return;
    }
  }
}

void farolachaui_reset(void) {
  memset(&S, 0, sizeof S);
  linha1[0] = '\0';
  linha2[0] = '\0';
  S.refAtivo = -1;
  S.focoIdx = ACHA_FOCO_VOLTAR;
}

int farolachaui_abrir_busca_geracao(const char *titulo, uint64_t geracao) {
  return carregarBuscaNova(titulo, geracao);
}

void farolachaui_abrir_busca(const char *titulo) {
  int exp = S.expandido;
  if (carregarBuscaNova(titulo, 0)) return;
  if (!S.modoBusca) {
    memset(&S, 0, sizeof S);
    S.expandido = exp;
    S.refAtivo = -1;
    S.modoBusca = 1;
    S.tipo = FA_SURPRESA;
    S.rev = cat_revisao();
    snprintf(S.kicker, sizeof S.kicker, "%s › %s", i18n(FT_NOME), i18n(FT_BUSCA_FRASE));
    snprintf(S.tituloOverride, sizeof S.tituloOverride, "%s",
             (titulo && titulo[0]) ? titulo : i18n(FT_BUSCA_FRASE));
    snprintf(S.buscaFraseEstado, sizeof S.buscaFraseEstado, "%s", i18n("Nada encontrado"));
    snprintf(S.l1Override, sizeof S.l1Override, "%s", S.buscaFraseEstado);
    S.focoIdx = ACHA_FOCO_VOLTAR;
    montarTextos();
  }
}

void farolachaui_abrir_op(const FarolAchaAbrir *op) {
  int red = ajustes_animacoes_reduzidas();
  int i;
  FarolAchaTipo t = op ? op->tipo : FA_CURTO;
  if (t != FA_CURTO && t != FA_NAO_VI && t != FA_RETOMAR && t != FA_SURPRESA)
    t = FA_CURTO;

  memset(&S, 0, sizeof S);
  S.refAtivo = -1;
  S.expandido = (op && op->expandido) ? 1 : 0;
  S.tipo = t;
  S.maxMin = (op && op->maxMin > 0) ? op->maxMin : FAROL_ACHA_CURTO_PADRAO;
  if (op && op->genero && op->genero[0])
    snprintf(S.genero, sizeof S.genero, "%s", op->genero);
  if (op && op->kicker && op->kicker[0])
    snprintf(S.kicker, sizeof S.kicker, "%s", op->kicker);
  if (op && op->l1Override && op->l1Override[0])
    snprintf(S.l1Override, sizeof S.l1Override, "%s", op->l1Override);
  if (op && op->l2Override && op->l2Override[0])
    snprintf(S.l2Override, sizeof S.l2Override, "%s", op->l2Override);
  if (op && op->excluirImdb && op->excluirImdb[0]) {
    snprintf(S.excluirImdb, sizeof S.excluirImdb, "%s", op->excluirImdb);
    if (op->excluirTipo && op->excluirTipo[0])
      snprintf(S.excluirTipo, sizeof S.excluirTipo, "%s", op->excluirTipo);
  }

  if (op && op->semente != 0u) {
    S.semente = op->semente;
  } else {
    unsigned ticks = (unsigned)SDL_GetTicks();
    S.semente = (ticks ^ (sementeSeq++ * 2654435761u)) | 1u;
  }

  S.focoIdx = 0;
  S.ultimoPoster = 0;
  recarregar();

  if (red) {
    for (i = 0; i < FAROL_ACHA_UI_MAX; i++)
      S.animCard[i] = (S.nAchados > 0 && S.focoIdx == i) ? 1.0f : 0.0f;
    S.animVoltar = (S.focoIdx == ACHA_FOCO_VOLTAR) ? 1.0f : 0.0f;
  }
}

void farolachaui_abrir(FarolAchaTipo tipo, int maxMin, unsigned semente) {
  FarolAchaAbrir op;
  memset(&op, 0, sizeof op);
  op.tipo = tipo;
  op.maxMin = maxMin;
  op.semente = semente;
  farolachaui_abrir_op(&op);
}

void farolachaui_abrir_mix(int mixTipo, unsigned semente) {
  int red = ajustes_animacoes_reduzidas();
  int i;
  if (mixTipo < 0 || mixTipo >= SENSE_MIX_N) mixTipo = SENSE_MIX_COMEDIA;
  memset(&S, 0, sizeof S);
  S.refAtivo = -1;
  S.expandido = 1;
  S.modoMix = 1;
  S.mixTipo = (SenseMixTipo)mixTipo;
  if (semente != 0u) {
    S.semente = semente;
  } else {
    unsigned ticks = (unsigned)SDL_GetTicks();
    S.semente = (ticks ^ (sementeSeq++ * 2654435761u)) | 1u;
  }
  S.focoIdx = 0;
  S.ultimoPoster = 0;
  carregarMix();
  if (red) {
    for (i = 0; i < FAROL_ACHA_UI_MAX; i++)
      S.animCard[i] = (S.nAchados > 0 && S.focoIdx == i) ? 1.0f : 0.0f;
    S.animVoltar = (S.focoIdx == ACHA_FOCO_VOLTAR) ? 1.0f : 0.0f;
  }
}

static int selecionarFocado(void) {
  FarolAchaPedido exibido;
  int focoAntes;
  unsigned revAtual;
  int infantil;
  const CatItem *c;

  if (S.focoIdx < 0 || S.focoIdx >= S.nAchados) return 0;
  exibido = S.cards[S.focoIdx];
  focoAntes = S.focoIdx;
  revAtual = cat_revisao();
  infantil = perfil_infantil_ativo() ? 1 : 0;

  if (S.modoMix) {
    SensePoliticaSnap snap;
    int novoIdx = -1;
    SenseMixItem slot = S.mixRes.itens[focoAntes];
    sensepolitica_atual(&snap);
    if (!sensemix_revalidar_item(S.mixTipo, &slot, &snap.pol, &novoIdx) || novoIdx < 0) {
      snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_DADOS_MUDARAM));
      carregarMix();
      return 0;
    }
    c = cat_item(novoIdx);
    if (!c) {
      snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_DADOS_MUDARAM));
      carregarMix();
      return 0;
    }
    identidadeCardDe(&S.pedido, cat_revisao(), novoIdx, c);
    S.pedidoEpT = slot.temEp ? slot.temporada : 0;
    S.pedidoEpE = slot.temEp ? slot.episodio : 0;
    S.pedidoTem = 1;
    return 1;
  }

  if (S.modoBusca) {
    if (!S.buscaItens[focoAntes].noCatalogo) {
      int idx, tentativa;
      unsigned revNova;
      if (infantil) return 0;
      idx = farolbusca_abrir_item(&S.buscaItens[focoAntes]);
      if (idx < 0) return 0;
      for (tentativa = 0; tentativa < 3; tentativa++) {
        revNova = cat_revisao();
        c = cat_item(idx);
        if (!c || !itemBatePedido(c, &exibido)) {
          idx = farolachaui_resolver_pedido(&exibido, &revNova);
          if (idx < 0) return 0;
          c = cat_item(idx);
        }
        if (!c || !itemBatePedido(c, &exibido)) continue;
        if (!itemInfantilPermitido(c, infantil)) return 0;
        identidadeCardDe(&S.pedido, revNova, idx, c);
        if (cat_revisao() == revNova) {
          S.pedidoTem = 1;
          return 1;
        }
        memset(&S.pedido, 0, sizeof S.pedido);
      }
      return 0;
    }
    if (revAtual != exibido.rev) {
      recarregar();
      if (focoAntes < 0 || focoAntes >= S.nAchados) return 0;
      if (!mesmaIdentidadeCard(&S.cards[focoAntes], &exibido)) return 0;
      if (!exibido.imdb[0] && exibido.tmdb <= 0 &&
          contarSemIdExato(&exibido) != 1)
        return 0;
      c = cat_item(S.buscaItens[focoAntes].indice);
      if (!c || !itemBatePedido(c, &exibido) ||
          !itemInfantilPermitido(c, infantil) || cat_revisao() != S.rev)
        return 0;
      S.pedido = S.cards[focoAntes];
      S.pedidoTem = 1;
      return 1;
    }
    c = cat_item(S.buscaItens[focoAntes].indice);
    if (!c || !itemBatePedido(c, &exibido) || cat_revisao() != exibido.rev) {
      recarregar();
      return 0;
    }
    if (!itemInfantilPermitido(c, infantil)) {
      recarregar();
      return 0;
    }
    S.pedido = exibido;
    S.pedidoTem = 1;
    return 1;
  }

  if (revAtual != exibido.rev) {
    recarregar();
    if (focoAntes < 0 || focoAntes >= S.nAchados) return 0;
    if (!mesmaIdentidadeCard(&S.cards[focoAntes], &exibido)) return 0;
    if (!exibido.imdb[0] && exibido.tmdb <= 0 &&
        contarSemIdExato(&exibido) != 1)
      return 0;
    c = farolacha_item(&S.achados[focoAntes], S.rev);
    if (!itemInfantilPermitido(c, infantil)) return 0;
    S.pedido = S.cards[focoAntes];
    S.pedidoTem = 1;
    return 1;
  }

  c = farolacha_item(&S.achados[focoAntes], exibido.rev);
  if (!c || !itemBatePedido(c, &exibido) || cat_revisao() != exibido.rev) {
    recarregar();
    return 0;
  }
  if (!itemInfantilPermitido(c, infantil)) return 0;

  S.pedido = exibido;
  S.pedidoTem = 1;
  return 1;
}

void farolachaui_definir_expandido(int ativo) {
  int nv = S.modoMix ? 1 : (ativo ? 1 : 0);
  if (S.expandido == nv) return;
  S.expandido = nv;
  if (!nv) { S.refAtivo = -1; S.paginaExp = 0; }
  recarregar();
}

static void acionarFixarMix(void) {
  if (S.mixFixado) {
    if (S.mixChaveFixada[0] && farol_fileira_usuario_remover(S.mixChaveFixada)) {
      S.mixFixado = 0;
      S.mixChaveFixada[0] = 0;
      snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_OV_DESFEITO));
    } else {
      S.mixFixado = 0;
      S.mixChaveFixada[0] = 0;
      S.mixStatus[0] = 0;
    }
    snprintf(linha2, sizeof linha2, "%s", S.mixStatus);
    return;
  }
  SensePoliticaSnap snap;
  FarolUsrItem usr[FAROL_USR_FIL_ITENS];
  char chave[64] = "";
  int ni, st, ja = 0;
  sensepolitica_atual(&snap);
  sensemix_revalidar_resultado(&S.mixRes, &snap.pol);
  if (S.mixRes.n <= 0) {
    snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_DADOS_MUDARAM));
    carregarMix();
    return;
  }
  ni = sensemix_para_usr_itens(&S.mixRes, usr, FAROL_USR_FIL_ITENS);
  if (ni <= 0) {
    snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_MIX_SEM_CANDIDATOS));
    snprintf(linha2, sizeof linha2, "%s", S.mixStatus);
    return;
  }
  st = farol_fileira_usuario_criar_estrito(i18n(sensemix_titulo_pt(S.mixTipo)),
                                           sensemix_tag_fileira(S.mixTipo),
                                           usr, ni, chave, sizeof chave, &ja);
  if (st == FAROL_USR_OK) {
    S.mixFixado = 1;
    snprintf(S.mixChaveFixada, sizeof S.mixChaveFixada, "%s", chave);
    snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_MIX_FIXADO));
  } else if (st == FAROL_USR_CHEIA) {
    snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_MIX_HOME_CHEIA));
  } else if (st == FAROL_USR_FALHA_GRAVAR) {
    snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_FALHA_GRAVAR));
  } else {
    snprintf(S.mixStatus, sizeof S.mixStatus, "%s", i18n(FT_SENSE_OV_BLOQUEADO));
  }
  snprintf(linha2, sizeof linha2, "%s", S.mixStatus);
}

int farolachaui_evento(const SDL_Event *e, int *pediuVoltar, int *pediuAbrir) {
  SDL_Keycode k;
  int vozDisp = farolvozui_disponivel() ? 1 : 0;
  if (pediuVoltar) *pediuVoltar = 0;
  if (pediuAbrir) *pediuAbrir = 0;
  if (!e || e->type != SDL_KEYDOWN) return 0;

  if (!S.expandido && !S.modoBusca && !S.modoMix && S.focoIdx == ACHA_FOCO_SORTEAR)
    garantirRevisao();
  k = e->key.keysym.sym;
  if (!S.expandido && !S.modoBusca && S.nAchados > 0) {
    int bots[4], nb = 0;
    if (achaPodeSortear()) bots[nb++] = ACHA_FOCO_SORTEAR;
    if (S.nAchados >= 2) bots[nb++] = ACHA_FOCO_COMPARAR;
    bots[nb++] = ACHA_FOCO_VOLTAR;
    if (vozDisp) bots[nb++] = ACHA_FOCO_VOZ;
    if (k == SDLK_DOWN && S.focoIdx >= 0) {
      S.ultimoPoster = S.focoIdx;
      S.focoIdx = bots[0];
      return 1;
    }
    if (ehFocoBottom(S.focoIdx)) {
      for (int i = 0; i < nb; i++) if (bots[i] == S.focoIdx) {
        if (k == SDLK_LEFT && i > 0) S.focoIdx = bots[i - 1];
        if (k == SDLK_RIGHT && i + 1 < nb) S.focoIdx = bots[i + 1];
        if (k == SDLK_LEFT || k == SDLK_RIGHT) return 1;
        break;
      }
      if (k == SDLK_UP) { S.focoIdx = S.ultimoPoster; return 1; }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
        if (e->key.repeat) return 1;
        if (S.focoIdx == ACHA_FOCO_SORTEAR && achaPodeSortear()) {
          S.rodada++;
          recarregar();
        } else if (S.focoIdx == ACHA_FOCO_COMPARAR) {
          S.pediuComparar = 1;
          int titulos[3];
#ifdef RESOLVER_TESTE
          if (!farolcompara_abrir_achados) return 1;
#endif
          int n = farolachaui_pediu_comparar(titulos, 3);
          if (n >= 2) farolcompara_abrir_achados(titulos, n);
        } else if (S.focoIdx == ACHA_FOCO_VOLTAR) {
          if (pediuVoltar) *pediuVoltar = 1;
        } else if (S.focoIdx == ACHA_FOCO_VOZ) S.pediuVoz = 1;
        return 1;
      }
    }
  }
  if (!S.expandido) {
    if (k == SDLK_LEFT) {
      if (S.focoIdx == ACHA_FOCO_VOZ) S.focoIdx = ACHA_FOCO_VOLTAR;
      else if (S.nAchados > 0 && S.focoIdx > 0) S.focoIdx--;
      return 1;
    }
    if (k == SDLK_RIGHT) {
      if (S.focoIdx == ACHA_FOCO_VOLTAR) {
        if (vozDisp) S.focoIdx = ACHA_FOCO_VOZ;
      } else if (S.nAchados > 0 && S.focoIdx >= 0 && S.focoIdx + 1 < S.nAchados) {
        S.focoIdx++;
      }
      return 1;
    }
    if (k == SDLK_DOWN) {
      if (S.focoIdx >= 0) {
        S.ultimoPoster = S.focoIdx;
        S.focoIdx = ACHA_FOCO_VOLTAR;
      }
      return 1;
    }
    if (k == SDLK_UP) {
      if ((S.focoIdx == ACHA_FOCO_VOLTAR || S.focoIdx == ACHA_FOCO_VOZ) && S.nAchados > 0) {
        S.focoIdx = (S.ultimoPoster >= 0 && S.ultimoPoster < S.nAchados)
                  ? S.ultimoPoster : 0;
      }
      return 1;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (e->key.repeat) return 1;
      if (S.focoIdx == ACHA_FOCO_VOLTAR) {
        if (pediuVoltar) *pediuVoltar = 1;
      } else if (S.focoIdx == ACHA_FOCO_VOZ) {
        if (vozDisp) S.pediuVoz = 1;
      } else if (selecionarFocado()) {
        if (pediuAbrir) *pediuAbrir = 1;
      }
      return 1;
    }
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
        k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
      if (pediuVoltar) *pediuVoltar = 1;
      return 1;
    }
    return 0;
  }

  // Navegacao expandida (12 resultados em grade 2x6 + 6 chips Refinar + Comparar top 3).
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (pediuVoltar) *pediuVoltar = 1;
    return 1;
  }
  if (ehFocoRef(S.focoIdx)) {
    int ci = idxFocoRef(S.focoIdx);
    int nc = topChipCount();
    if (k == SDLK_LEFT) {
      if (ci > 0) S.focoIdx = ACHA_FOCO_REF_BASE - (ci - 1);
      return 1;
    }
    if (k == SDLK_RIGHT) {
      if (ci + 1 < nc) S.focoIdx = ACHA_FOCO_REF_BASE - (ci + 1);
      return 1;
    }
    if (k == SDLK_DOWN) {
      if (S.nAchados > 0) {
        int c = ci < ACHA_EXP_COLS ? ci : ACHA_EXP_COLS - 1;
        S.focoIdx = c < S.nAchados ? c : S.nAchados - 1;
      } else {
        S.focoIdx = ACHA_FOCO_VOLTAR;
      }
      return 1;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (e->key.repeat) return 1;
      if (S.modoMix) {
        if (ci >= 0 && ci < ACHA_MIX_N) {
          S.mixTipo = (SenseMixTipo)ci;
          S.mixStatus[0] = 0;
          S.mixFixado = 0;
          S.mixChaveFixada[0] = 0;
          S.semente = (S.semente + 2654435769u) | 1u;
          S.ultimoPoster = 0;
          S.paginaExp = 0;
          recarregar();
          S.focoIdx = ACHA_FOCO_REF_BASE - ci;
        }
        return 1;
      }
      S.refAtivo = (S.refAtivo == ci) ? -1 : ci;
      S.ultimoPoster = 0;
      S.paginaExp = 0;
      recarregar();
      S.focoIdx = ACHA_FOCO_REF_BASE - ci;
      return 1;
    }
    return 0;
  }
  if (ehFocoBottom(S.focoIdx)) {
    int bots[4], nb = achaBottomOrder(bots, vozDisp), pos = 0, bi;
    for (bi = 0; bi < nb; bi++) if (bots[bi] == S.focoIdx) pos = bi;
    if (k == SDLK_LEFT) {
      if (pos > 0) S.focoIdx = bots[pos - 1];
      return 1;
    }
    if (k == SDLK_RIGHT) {
      if (pos + 1 < nb) S.focoIdx = bots[pos + 1];
      return 1;
    }
    if (k == SDLK_UP) {
      if (S.nAchados > 0)
        S.focoIdx = (S.ultimoPoster >= 0 && S.ultimoPoster < S.nAchados) ? S.ultimoPoster : 0;
      else if (!S.modoBusca)
        S.focoIdx = ACHA_FOCO_REF_BASE;
      return 1;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (e->key.repeat) return 1;
      if (S.focoIdx == ACHA_FOCO_VOLTAR) {
        if (pediuVoltar) *pediuVoltar = 1;
      } else if (S.focoIdx == ACHA_FOCO_COMPARAR) {
        if (S.nAchados >= 2) S.pediuComparar = 1;
      } else if (S.focoIdx == ACHA_FOCO_VOZ) {
        if (vozDisp) S.pediuVoz = 1;
      } else if (S.focoIdx == ACHA_FOCO_SORTEAR && S.modoMix) {
        S.mixStatus[0] = 0;
        S.mixFixado = 0;
        S.mixChaveFixada[0] = 0;
        S.semente = (S.semente + 2654435769u) | 1u;
        S.ultimoPoster = 0;
        S.paginaExp = 0;
        carregarMix();
        S.focoIdx = S.nAchados > 0 ? ACHA_FOCO_SORTEAR : ACHA_FOCO_VOLTAR;
      } else if (S.focoIdx == ACHA_FOCO_FIXAR && S.modoMix) {
        acionarFixarMix();
      }
      return 1;
    }
    return 0;
  }
  if (k == SDLK_LEFT) {
    if (S.nAchados > 0 && S.focoIdx > 0) S.focoIdx--;
    return 1;
  }
  if (k == SDLK_RIGHT) {
    if (S.nAchados > 0 && S.focoIdx >= 0 && S.focoIdx + 1 < S.nAchados) S.focoIdx++;
    return 1;
  }
  if (k == SDLK_UP) {
    if (S.focoIdx >= ACHA_EXP_COLS) {
      S.focoIdx -= ACHA_EXP_COLS;
    } else if (!S.modoBusca && S.focoIdx >= 0) {
      int nc = topChipCount();
      int ci = S.focoIdx < nc ? S.focoIdx : nc - 1;
      S.ultimoPoster = S.focoIdx;
      S.focoIdx = ACHA_FOCO_REF_BASE - ci;
    }
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (S.focoIdx >= 0) {
      if (S.focoIdx + ACHA_EXP_COLS < S.nAchados) {
        S.focoIdx += ACHA_EXP_COLS;
      } else if (S.focoIdx < ACHA_EXP_COLS && S.nAchados > ACHA_EXP_COLS) {
        S.focoIdx = S.nAchados - 1;
      } else {
        S.ultimoPoster = S.focoIdx;
        S.focoIdx = ACHA_FOCO_VOLTAR;
      }
    }
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (e->key.repeat) return 1;
    if (selecionarFocado()) {
      if (pediuAbrir) *pediuAbrir = 1;
    }
    return 1;
  }
  return 0;
}

void farolachaui_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  int i;
  (void)agora;
  garantirRevisao();
  for (i = 0; i < FAROL_ACHA_UI_MAX; i++) {
    float alvo = (S.nAchados > 0 && S.focoIdx == i) ? 1.0f : 0.0f;
    if (red) S.animCard[i] = alvo;
    else S.animCard[i] = anim_mola(S.animCard[i], alvo, dt,
                                   alvo > S.animCard[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  {
    int nc = topChipCount();
    for (i = 0; i < ACHA_REF_N; i++) {
      float alvo = (S.expandido && i < nc && S.focoIdx == ACHA_FOCO_REF_BASE - i) ? 1.0f : 0.0f;
      if (red) S.animRef[i] = alvo;
      else S.animRef[i] = anim_mola(S.animRef[i], alvo, dt,
                                    alvo > S.animRef[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
  }
  {
    int vozDisp = S.modoMix ? 0 : (farolvozui_disponivel() ? 1 : 0);
    float alvoV, alvoVoz, alvoCmp, alvoSort, alvoFix;
    int pg = 0;
    if (S.focoIdx == ACHA_FOCO_VOZ && !vozDisp)
      S.focoIdx = S.nAchados > 0 ? 0 : ACHA_FOCO_VOLTAR;
    if (S.focoIdx == ACHA_FOCO_COMPARAR && (S.nAchados < 2 || S.modoMix || (!S.expandido && S.modoBusca)))
      S.focoIdx = S.nAchados > 0 ? 0 : ACHA_FOCO_VOLTAR;
    if ((S.focoIdx == ACHA_FOCO_SORTEAR || S.focoIdx == ACHA_FOCO_FIXAR) &&
        (S.nAchados <= 0 || (!S.modoMix && (S.modoBusca || S.expandido))))
      S.focoIdx = S.nAchados > 0 ? 0 : ACHA_FOCO_VOLTAR;
    alvoV = (S.focoIdx == ACHA_FOCO_VOLTAR) ? 1.0f : 0.0f;
    alvoVoz = (S.focoIdx == ACHA_FOCO_VOZ && vozDisp) ? 1.0f : 0.0f;
    alvoCmp = (S.expandido && !S.modoMix && S.nAchados >= 2 && S.focoIdx == ACHA_FOCO_COMPARAR) ? 1.0f : 0.0f;
    alvoSort = (S.modoMix && S.nAchados > 0 && S.focoIdx == ACHA_FOCO_SORTEAR) ? 1.0f : 0.0f;
    alvoFix = (S.modoMix && S.nAchados > 0 && S.focoIdx == ACHA_FOCO_FIXAR) ? 1.0f : 0.0f;
    if (S.expandido && S.nAchados > ACHA_EXP_COLS) {
      if (S.focoIdx >= ACHA_EXP_COLS) pg = 1;
      else if (ehFocoBottom(S.focoIdx) && S.ultimoPoster >= ACHA_EXP_COLS) pg = 1;
    }
    S.paginaExp = pg;
    if (red) {
      S.animVoltar = alvoV;
      S.animVoz = alvoVoz;
      S.animComparar = alvoCmp;
      S.animSortear = alvoSort;
      S.animFixar = alvoFix;
    } else {
      S.animVoltar = anim_mola(S.animVoltar, alvoV, dt,
                               alvoV > S.animVoltar ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
      S.animVoz = anim_mola(S.animVoz, alvoVoz, dt,
                            alvoVoz > S.animVoz ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
      S.animComparar = anim_mola(S.animComparar, alvoCmp, dt,
                                 alvoCmp > S.animComparar ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
      S.animSortear = anim_mola(S.animSortear, alvoSort, dt,
                                alvoSort > S.animSortear ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
      S.animFixar = anim_mola(S.animFixar, alvoFix, dt,
                              alvoFix > S.animFixar ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
  }
}

static void pt_foco_acha(int id, int nada) {
  (void)nada;
  if (id == ACHA_FOCO_VOLTAR || id == ACHA_FOCO_VOZ ||
      (id == ACHA_FOCO_SORTEAR && (S.modoMix ? S.nAchados > 0 : achaPodeSortear())) ||
      (S.modoMix && S.nAchados > 0 && id == ACHA_FOCO_FIXAR) ||
      (S.nAchados >= 2 && !S.modoBusca && id == ACHA_FOCO_COMPARAR) ||
      (S.expandido && (id == ACHA_FOCO_COMPARAR || ehFocoRef(id)))) {
    S.focoIdx = id;
  } else if (id >= 0 && id < S.nAchados) {
    S.focoIdx = id;
    S.ultimoPoster = id;
  }
}

static void txt_em(TxtEstilo est, const char *s, float x, float y, float maxW,
                   int r, int g, int b, float a) {
  TxtLinha l = txt_linha_corta(est, s, r, g, b, 255, maxW);
  txt_desenhar_alpha(l, x, y, a);
}

static void painel_acha(GfxRect r, float raioPx, float a) {
  if (ajustes_vidro()) {
    gfx_vidro_painel(r, raioPx / r.h, 0.78f, a);
  } else {
    gfx_cor(r, raioPx / r.h, 0.12f, 0.125f, 0.145f, 0.90f * a);
    gfx_anel(r, raioPx / r.h, 1.0f, 1, 1, 1, 0.08f * a);
  }
}

static void desenha_card(int i, const CatItem *ci, float x, float y,
                         float cw, float ch, float clipTop, float clipBot, float a) {
  float f = S.animCard[i];
  float esc = 1.0f + foco_d1(0.05f) * f;
  GfxRect p = {
    x - cw * (esc - 1.0f) * 0.5f,
    y - ch * (esc - 1.0f) * 0.5f - 6.0f * f,
    cw * esc,
    ch * esc
  };
  float raio = 18.0f / p.h;
  const char *arte;
  GLuint tex;
  char sub[220];
  const SenseMixItem *mi = (S.modoMix && i >= 0 && i < S.mixRes.n) ? &S.mixRes.itens[i] : NULL;
  const char *tipoStr = ci ? ci->tipo : (mi ? mi->tipo : S.buscaItens[i].tipo);
  const char *titStr = ci ? (ci->titulo[0] ? ci->titulo : ci->imdb)
                          : (mi ? (mi->titulo[0] ? mi->titulo : mi->imdb)
                                : S.buscaItens[i].imdb);

  if (y + ch + 84.0f < clipTop || y > clipBot) return;
  {
    float py0 = y > clipTop ? y : clipTop;
    float py1 = (y + ch + 84.0f) < clipBot ? (y + ch + 84.0f) : clipBot;
    if (py1 > py0) ponteiro_alvo(x, py0, cw, py1 - py0, pt_foco_acha, NULL, i, 0);
  }

  if (f > 0.01f)
    botao_luz(p, f, a);

  if (ci) {
    arte = posterprov_card_addon(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->poster);
    if (!arte || !arte[0]) arte = ci->backdrop[0] ? ci->backdrop : NULL;
  } else if (mi) {
    arte = mi->poster[0] ? mi->poster : (mi->backdrop[0] ? mi->backdrop : NULL);
  } else {
    arte = posterprov_card_addon("", S.buscaItens[i].imdb, S.buscaItens[i].tmdb,
                                 S.buscaItens[i].tipo, S.buscaItens[i].poster);
  }
  tex = (arte && arte[0]) ? tex_obter_larg(arte, p.w) : 0;

  float k = arte_chega(arte, tex != 0, SDL_GetTicks());
  if (k < 1.0f) {
    if (arte && arte[0] && !tex_falhou(arte))
      gfx_esqueleto(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    else
      gfx_cor(p, raio, 0.14f, 0.15f, 0.17f, 0.92f * a);
    gfx_icone((GfxRect){ p.x + p.w * 0.5f - 28.0f, p.y + p.h * 0.5f - 28.0f, 56.0f, 56.0f },
              ehSerieTipo(tipoStr) ? "aj_tv-minimal-play" : "aj_film",
              0.72f, 0.74f, 0.78f, 0.45f * a);
  }
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(arte);
    gfx_rect(p, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a * k);
    gfx_tex_aspect_atual = 0.0f;
  }

  if (f > 0.01f) {
    float fr, fg, fb;
    botao_cor_foco(&fr, &fg, &fb);
    gfx_anel(p, raio, 3.0f, fr, fg, fb, f * a);
  } else {
    gfx_anel(p, raio, 1.0f, 1, 1, 1, 0.08f * a);
  }

  txt_em(TXT_ILHA_NOME, titStr,
         x, p.y + p.h + 14.0f, cw,
         S.focoIdx == i ? 248 : 220, S.focoIdx == i ? 249 : 224, S.focoIdx == i ? 252 : 232, a);

  sub[0] = '\0';
  if (mi) {
    if (mi->temEp && mi->episodio > 0) {
      const char *epTit = mi->epNome[0] ? mi->epNome : titStr;
      snprintf(sub, sizeof sub, i18n(FT_SENSE_MIX_EPISODIO),
               mi->temporada, mi->episodio, epTit);
    } else if (ci && ci->meta[0]) {
      snprintf(sub, sizeof sub, "%s", ci->meta);
    } else if (mi->meta[0]) {
      snprintf(sub, sizeof sub, "%s", mi->meta);
    }
  } else if (S.achados[i].minutos > 0) {
    formatarDuracaoCurta(S.achados[i].minutos, sub, sizeof sub);
  } else if (ci && ci->meta[0]) {
    snprintf(sub, sizeof sub, "%s", ci->meta);
  }
  if (sub[0]) {
    txt_em(TXT_CAPTION, sub, x, p.y + p.h + 46.0f, cw, 166, 172, 184, a);
  }
}

static int afinidadeAchado(const CatItem *c, int ativo) {
  if (S.afinidadeRev != S.rev || S.afinidadeIdx != ativo) {
    FarolGosto g;
    FarolFicha f;
    S.afinidadeRev = S.rev;
    S.afinidadeIdx = ativo;
    S.afinidadePct = 0;
    if (modeloAfinidadeAchados(&g) && farolficha_ler_item(c, &f))
      S.afinidadePct = colecao_afinidade(&g, &f, farolsinal_dia_atual());
  }
  return S.afinidadePct;
}

static void colecao_duracao_limite(int min, char *dst, size_t tam) {
  if (min < 60) snprintf(dst, tam, i18n("%d min"), min);
  else if (min % 60 == 0) snprintf(dst, tam, i18n("%d h"), min / 60);
  else snprintf(dst, tam, i18n("%d h %02d"), min / 60, min % 60);
}

static void colecao_achados(float ox, float oy, float a) {
  GfxRect palco = {ox + (NV_TELA_W - NV_COLECAO_PALCO_W) / 2, oy + 112, NV_COLECAO_PALCO_W, 808};
  float x = palco.x + NV_COLECAO_PAD, y = palco.y + NV_COLECAO_CORPO_Y;
  float w = NV_COLECAO_CORPO_W;
  const char *titulo = i18n(S.tipo == FA_CURTO ? "Curtos para hoje" : farolacha_rotulo(S.tipo));
  const char *pedido = i18n(S.tipo == FA_CURTO ? "Algo curto para hoje à noite" : farolacha_rotulo(S.tipo));
  char sub[240], regras[128] = "";
  snprintf(sub, sizeof sub, "%s", linha1);
  if (S.tipo == FA_CURTO && S.nAchados > 0 && !S.fallbackAtivo && !S.l1Override[0]) {
    int naoVistos = 1;
    for (int i = 0; i < S.nAchados; i++) naoVistos &= !!(S.achados[i].motivo & FA_MOT_NAO_VI);
    if (naoVistos && S.nAchados > 1) {
      char dur[32];
      int limite = S.limEfetivo > 1 ? S.limEfetivo - 1 : 1;
      colecao_duracao_limite(limite, dur, sizeof dur);
      snprintf(sub, sizeof sub, i18n("%d opções de até %s que você ainda não viu."), S.nAchados, dur);
    }
  }
  if (S.regrasAchados & (SR_F_FILME_ATE_105 | SR_F_SEM_TERROR)) {
    char dur[32] = "";
    if (S.regrasAchados & SR_F_FILME_ATE_105) colecao_duracao_limite(105, dur, sizeof dur);
    snprintf(regras, sizeof regras, "%s%s%s%s%s", i18n("Regras ativas"),
      dur[0] ? " · ≤ " : "", dur,
      S.regrasAchados & SR_F_SEM_TERROR ? " · " : "",
      S.regrasAchados & SR_F_SEM_TERROR ? i18n(FT_SENSE_REGRA_SEM_TERROR) : "");
  }
  int ativo = S.focoIdx >= 0 ? S.focoIdx : S.ultimoPoster;
  const CatItem *c = ativo >= 0 && ativo < S.nAchados ? farolacha_item(&S.achados[ativo], S.rev) : NULL;
  sense_palco(palco, pedido, NULL, NULL, a);
  if (c) {
    float raio = NV_R_ISLAND / palco.h;
    int vidro = ajustes_vidro();
    // Cada capa tem a sua luz: a do foco sobe enquanto a anterior apaga.
    for (int i = 0; i < S.nAchados; i++) {
      float luz = foco_vivo_k(S.achados, i, i == ativo, (float)NV_MOTION_VEIL_K);
      const CatItem *dono = luz > 0.01f ? farolacha_item(&S.achados[i], S.rev) : NULL;
      if (dono) colecao_atmosfera(palco, dono->poster, a * luz);
    }
    gfx_luz_canto(palco, raio, palco.w * .74f, palco.h * .96f, 290,
                  GFX_TOK_RGB(NV_C_SENSE_MAGENTA), (vidro ? .15f : .07f) * a);
    gfx_luz_canto(palco, raio, palco.w, palco.h * .86f, 270,
                  GFX_TOK_RGB(NV_C_SENSE_CYAN), (vidro ? .17f : .08f) * a);
  }
  colecao_titulos(x, y, regras[0] ? w * .69f : w, titulo, sub, a);
  if (regras[0]) colecao_direita(TXT_PAPEL_CAPTION, regras, x + w, y + 69, w * .29f, NV_C_GLASS_FG_66, a);
  float cy = palco.y + 228;
  for (int i = 0; i < S.nAchados; i++) {
    const CatItem *c = farolacha_item(&S.achados[i], S.rev);
    if (!c) break;
    GfxRect r = {x + i * 268, cy, 244, 360};
    float f = S.animCard[i];
    const char *arte = posterprov_card_addon(c->origem, c->imdb, c->tmdb, c->tipo, c->poster);
    colecao_arte(r, arte && arte[0] ? arte : c->backdrop, f, a);
    if (f < 1.0f) colecao_texto(TXT_G20M, c->titulo, r.x, cy + 370, r.w, NV_C_GLASS_FG, a * farol_repouso(f));
    if (f > 0.0f) colecao_texto(TXT_G20B, c->titulo, r.x, cy + 370, r.w, NV_C_GLASS_FG, a * f);
    colecao_texto(TXT_PAPEL_CAPTION, c->meta, r.x, cy + 408, r.w, NV_C_GLASS_FG_66, a);
    ponteiro_alvo(r.x, r.y, r.w, 432, pt_foco_acha, NULL, i, 0);
  }
  // A ficha ao lado sai com o titulo antigo e so entao entra com o novo.
  static int ficha = -1;
  static float fichaK = 1.0f;
  if (anim_dt_quadro <= 0.0f || ficha < 0 || ficha >= S.nAchados) { ficha = ativo; fichaK = 1.0f; }
  else if (ficha == ativo) fichaK = fminf(1.0f, fichaK + anim_dt_quadro / 0.16f);
  else if ((fichaK -= anim_dt_quadro / 0.08f) <= 0.0f) { ficha = ativo; fichaK = 0.0f; }
  const float aPalco = a;
  if (c && ficha != ativo) {
    c = farolacha_item(&S.achados[ficha], S.rev);
    ativo = ficha;
  }
  a = aPalco * fichaK;
  if (c) {
    float ex = x + 828, ew = w - 828, ey = cy + 67;
    char afinidade[80] = "", termina[96] = "", meta[360];
    int minutos = S.achados[ativo].minutos;
    int pct = afinidadeAchado(c, ativo);
    int pronto = 0;
#ifdef RESOLVER_TESTE
    if (farolcompara_pronto_nesta_tv)
#endif
      pronto = c->imdb[0] && farolcompara_pronto_nesta_tv(c->imdb);
    if (pct > 0) snprintf(afinidade, sizeof afinidade, i18n("%d%% afinidade"), pct);
    if (minutos > 0) {
      char fim[16];
      time_t t = time(NULL) + (time_t)minutos * 60;
      if (SENSE_TEM(ajustes_relogio_12h)) hora_tela_t(fim, sizeof fim, t);
      else {
        struct tm local;
        if (localtime_r(&t, &local)) strftime(fim, sizeof fim, "%H:%M", &local);
        else fim[0] = 0;
      }
      if (fim[0]) snprintf(termina, sizeof termina, "%s %s", i18n(FT_CMP_TERMINA), fim);
    }
    snprintf(meta, sizeof meta, "%s%s%s", c->meta, c->meta[0] && c->genero[0] ? " · " : "", c->genero);
    const char *info[] = {afinidade, termina, pronto ? i18n("Pronto nesta TV") : ""};
    const TxtEstilo estilos[] = {TXT_G20B, TXT_G18M, TXT_G18M};
    const unsigned cores[] = {NV_C_GLASS_FG, NV_C_GLASS_FG_88, NV_C_PRESSURE_OK};
    float ix = ex;
    for (int i = 0; i < 3; i++) if (info[i][0]) {
      if (ix > ex) {
        TxtLinha ponto = colecao_linha(TXT_G18M, "·", ew, NV_C_GLASS_FG_45);
        txt_desenhar_alpha(ponto, ix + 10, ey + 1, GFX_TOK_A(NV_C_GLASS_FG_45) * a);
        ix += ponto.w + 20;
      }
      TxtLinha l = colecao_linha(estilos[i], info[i], ex + ew - ix, cores[i]);
      txt_desenhar_alpha(l, ix, ey + (i > 0), GFX_TOK_A(cores[i]) * a);
      ix += l.w;
    }
    colecao_texto(TXT_PAPEL_DISPLAY, c->titulo, ex, ey + 33, ew, NV_C_GLASS_FG, a);
    colecao_texto(TXT_G18M, meta, ex, ey + 96, ew, NV_C_GLASS_FG_66, a);
    if (c->sinopse[0] && SENSE_TEM(txt_bloco_bruto)) txt_bloco_bruto(TXT_PAPEL_BODY_L, c->sinopse, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                      ex, ey + 138, ew, 32, a, 4);
    if (linha2[0]) {
      colecao_fio(ex, ey + 250, ew, 1, a);
      colecao_texto(TXT_PAPEL_CAPTION, linha2, ex, ey + 264, ew, NV_C_GLASS_FG_66, a);
    }
  }
  a = aPalco;
  y = palco.y + palco.h - 96;
  colecao_fio(x, y - 24, w, 1, a);
  const char *rot[] = {i18n("Outra seleção"), i18n(S.nAchados == 3 ? "Comparar os 3" : "Comparar os 2"),
                        i18n(FT_ACAO_VOLTAR), i18n(farolvozui_rotulo_botao())};
  const char *ic[] = {"aj_shuffle", "aj_panel-left", "aj_arrow-left", farolvozui_icone_botao()};
  int ids[] = {ACHA_FOCO_SORTEAR, ACHA_FOCO_COMPARAR, ACHA_FOCO_VOLTAR, ACHA_FOCO_VOZ};
  int vis[] = {achaPodeSortear(), S.nAchados >= 2, 1, farolvozui_disponivel()};
  unsigned capsula = ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS;
  float direita = x + w;
  for (int i = 0; i < 4; i++) if (vis[i]) {
    GfxRect r = {x, y, fminf(colecao_botao_largura(rot[i], ic[i]), w / 4 - NV_SP_BUTTONS), MODAL21_BOTAO_H};
    colecao_botao_material(r, rot[i], ic[i], S.focoIdx == ids[i], i < 2 ? capsula : 0, 1, a);
    ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco_acha, NULL, ids[i], 0);
    x += r.w + NV_SP_BUTTONS;
  }
  if (S.ordenadoPorGosto)
    colecao_direita(TXT_PAPEL_CAPTION, i18n("Ordenado pelo seu gosto neste perfil"),
                    direita, y + 18, fminf(306, direita - x), NV_C_GLASS_FG_45, a);
}

void farolachaui_desenhar(float ox, float oy, float alpha, Uint32 agora) {
  char kick[160];
  int i;
  int vozDisp = S.modoMix ? 0 : (farolvozui_disponivel() ? 1 : 0);
  int maxRes = achaMaxResultados();
  float vx = ox + ACHA_MARGEM;
  float vy = oy + (S.expandido ? ACHA_EXP_VOLTAR_Y : ACHA_VOLTAR_Y);
  const char *rotV = i18n(FT_ACAO_VOLTAR);
  const char *titTela = S.tituloOverride[0] ? S.tituloOverride : i18n(farolacha_rotulo(S.tipo));
  GfxRect rVoltar = {
    vx, vy,
    botao_largura(rotV, "aj_arrow-left", S.nAchados == 0 ? 1 : 0),
    S.nAchados == 0 ? BOTAO_H_PRIMARIO : BOTAO_H_SECUNDARIO
  };
  (void)agora;

  garantirRevisao();
  if (!S.expandido && !S.modoBusca) {
#ifdef RESOLVER_TESTE
    if (farolcompara_desenhar_achados)
#endif
      if (farolcompara_desenhar_achados(alpha)) return;
    colecao_achados(ox, oy, alpha);
    return;
  }

  if (S.kicker[0])
    snprintf(kick, sizeof kick, "%s", S.kicker);
  else
    snprintf(kick, sizeof kick, "%s › %s", i18n(FT_NOME), i18n(FT_ACHAR_O_QUE_VER));

  if (S.expandido) {
    gfx_cor((GfxRect){ ox + ACHA_MARGEM, oy + 77.0f, 8.0f, 8.0f }, 0.5f, 0.07f, 0.95f, 1.00f, 0.92f * alpha);
    txt_em(TXT_CAPTION, kick, ox + ACHA_MARGEM + 16.0f, oy + 72.0f, 1484.0f, 150, 156, 168, alpha);
    txt_em(TXT_NOV_TITULO, titTela, ox + ACHA_MARGEM, oy + 102.0f, 1680.0f, 248, 249, 252, alpha);
    if (S.nAchados > 0) {
      if (linha1[0])
        txt_em(TXT_V2_26, linha1, ox + ACHA_MARGEM, oy + 174.0f, 1500.0f, 232, 235, 242, alpha);
      if (linha2[0])
        txt_em(TXT_V2_26, linha2, ox + ACHA_MARGEM, oy + 206.0f, 1500.0f, 186, 192, 204, alpha);
    }
    if (!S.modoBusca) {
      float rx = ox + ACHA_MARGEM;
      int nc = topChipCount();
      const char *chipRot[ACHA_REF_N];
      float chipW[ACHA_REF_N];
      float sumW = 0.0f, gap = 12.0f, maxStrip = 1476.0f;
      for (i = 0; i < nc && i < ACHA_REF_N; i++) {
        chipRot[i] = i18n(S.modoMix ? MIX_ROTS[i] : REF_ROTS[i]);
        chipW[i] = botao_largura(chipRot[i], NULL, 0);
        sumW += chipW[i];
      }
      if (nc > 1 && sumW + gap * (float)(nc - 1) > maxStrip) {
        gap = 8.0f;
        if (sumW + gap * (float)(nc - 1) > maxStrip && sumW > 1.0f) {
          float avail = maxStrip - gap * (float)(nc - 1);
          float esc = avail > 0.0f ? (avail / sumW) : 1.0f;
          for (i = 0; i < nc && i < ACHA_REF_N; i++) chipW[i] *= esc;
        }
      }
      for (i = 0; i < nc && i < ACHA_REF_N; i++) {
        float rw = chipW[i];
        GfxRect rr = { rx, oy + ACHA_EXP_REF_Y, rw, 40.0f };
        int ativo = S.modoMix ? ((int)S.mixTipo == i) : (S.refAtivo == i);
        if (ativo && S.focoIdx != ACHA_FOCO_REF_BASE - i) {
          gfx_cor(rr, 0.5f, 0.071f, 0.949f, 1.0f, 0.16f * alpha);
          gfx_anel(rr, 0.5f, 1.2f, 0.071f, 0.949f, 1.0f, 0.50f * alpha);
        }
        botao_pilula(rr, chipRot[i], NULL, S.animRef[i], 0, 0, alpha);
        ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, pt_foco_acha, NULL, ACHA_FOCO_REF_BASE - i, 0);
        rx += rw + gap;
      }
    }
  } else {
    txt_em(TXT_CAPTION, kick, ox + ACHA_MARGEM, oy + 96.0f, 1500.0f, 150, 156, 168, alpha);
    txt_em(TXT_NOV_TITULO, titTela, ox + ACHA_MARGEM, oy + 128.0f,
           1680.0f, 248, 249, 252, alpha);
    if (S.nAchados > 0) {
      if (linha1[0])
        txt_em(TXT_V2_26, linha1, ox + ACHA_MARGEM, oy + 206.0f, 1500.0f, 232, 235, 242, alpha);
      if (linha2[0])
        txt_em(TXT_V2_26, linha2, ox + ACHA_MARGEM, oy + 244.0f, 1500.0f, 186, 192, 204, alpha);
    }
  }

  if (S.nAchados == 0) {
    GfxRect pr = { ox + ACHA_MARGEM, oy + (S.expandido ? ACHA_EXP_TOP : ACHA_ROW_Y), 820.0f, 160.0f };
    painel_acha(pr, 28.0f, alpha);
    gfx_cor((GfxRect){ pr.x + 32.0f, pr.y + 52.0f, 56.0f, 56.0f }, 0.31f, 1, 1, 1, 0.07f * alpha);
    gfx_icone((GfxRect){ pr.x + 48.0f, pr.y + 68.0f, 24.0f, 24.0f }, "aj_compass",
              0.95f, 0.95f, 0.94f, alpha);
    txt_em(TXT_ILHA_NOME, linha1[0] ? linha1 : i18n("Nada encontrado"),
           pr.x + 112.0f, pr.y + 64.0f, pr.w - 144.0f, 243, 242, 239, alpha);
  } else if (S.expandido) {
    int ini = (S.nAchados > ACHA_EXP_COLS && S.paginaExp == 1) ? ACHA_EXP_COLS : 0;
    int fim = ini + ACHA_EXP_COLS;
    if (fim > S.nAchados) fim = S.nAchados;
    if (S.nAchados > ACHA_EXP_COLS) {
      char pag[40];
      snprintf(pag, sizeof pag, "%d-%d / %d", ini + 1, fim, S.nAchados);
      txt_em(TXT_CAPTION, pag, ox + ACHA_MARGEM + 1500.0f, oy + ACHA_EXP_REF_Y + 8.0f,
             180.0f, 166, 174, 190, alpha);
    }
    for (i = ini; i < fim && i < maxRes; i++) {
      const CatItem *ci = NULL;
      int col = i - ini;
      float cx;
      if (S.modoMix) ci = cat_item(S.mixRes.itens[i].catIdx);
      else if (S.modoBusca && !S.buscaItens[i].noCatalogo) ci = NULL;
      else { ci = farolacha_item(&S.achados[i], S.rev); if (!ci) break; }
      cx = ox + ACHA_MARGEM + (float)col * (ACHA_EXP_W + ACHA_EXP_GAP_X);
      desenha_card(i, ci, cx, oy + ACHA_EXP_TOP, ACHA_EXP_W, ACHA_EXP_H, 0.0f, NV_TELA_H, alpha);
    }
  } else {
    for (i = 0; i < S.nAchados && i < maxRes; i++) {
      const CatItem *ci = NULL;
      float cx;
      if (S.modoBusca && !S.buscaItens[i].noCatalogo) {
        ci = NULL;
      } else {
        ci = farolacha_item(&S.achados[i], S.rev);
        if (!ci) break;
      }
      cx = ox + ACHA_MARGEM + (float)i * (ACHA_CARD_W + ACHA_CARD_GAP);
      desenha_card(i, ci, cx, oy + ACHA_ROW_Y, ACHA_CARD_W, ACHA_CARD_H, 0.0f, NV_TELA_H, alpha);
    }
  }

  {
    const char *bRot[4] = { rotV, NULL, NULL, NULL };
    const char *bIc[4] = { "aj_arrow-left", NULL, NULL, NULL };
    int bFocoId[4] = { ACHA_FOCO_VOLTAR, 0, 0, 0 };
    int bPrim[4] = { S.nAchados == 0 ? 1 : 0, 0, 0, 0 };
    float bAnim[4] = { S.animVoltar, 0.0f, 0.0f, 0.0f };
    float bW[4] = { rVoltar.w, 0.0f, 0.0f, 0.0f };
    float bH[4] = { rVoltar.h, 0.0f, 0.0f, 0.0f };
    float bSum = rVoltar.w, bGap = BOTAO_GAP;
    float maxBotW = (float)NV_TELA_W - 2.0f * ACHA_MARGEM;
    int nb = 1;

    if (S.modoMix && S.nAchados > 0) {
      bRot[nb] = i18n(FT_SENSE_MIX_SORTEAR_OUTRO);
      bIc[nb] = NULL;
      bFocoId[nb] = ACHA_FOCO_SORTEAR;
      bPrim[nb] = 0;
      bAnim[nb] = S.animSortear;
      bW[nb] = botao_largura(bRot[nb], NULL, 0);
      bH[nb] = BOTAO_H_SECUNDARIO;
      bSum += bW[nb];
      nb++;

      bRot[nb] = i18n(S.mixFixado ? FT_SENSE_OV_DESFAZER : FT_SENSE_MIX_FIXAR_HOME);
      bIc[nb] = NULL;
      bFocoId[nb] = ACHA_FOCO_FIXAR;
      bPrim[nb] = !S.mixFixado;
      bAnim[nb] = S.animFixar;
      bW[nb] = botao_largura(bRot[nb], NULL, !S.mixFixado);
      bH[nb] = BOTAO_H_SECUNDARIO;
      bSum += bW[nb];
      nb++;
    }
    if (!S.modoMix && S.expandido && S.nAchados >= 2 && nb < 4) {
      bRot[nb] = i18n(FT_SENSE_COMPARAR_TOP3);
      bIc[nb] = "aj_scale";
      bFocoId[nb] = ACHA_FOCO_COMPARAR;
      bPrim[nb] = 0;
      bAnim[nb] = S.animComparar;
      bW[nb] = botao_largura(bRot[nb], bIc[nb], 0);
      bH[nb] = BOTAO_H_SECUNDARIO;
      bSum += bW[nb];
      nb++;
    }
    if (vozDisp && nb < 4) {
      bRot[nb] = i18n(farolvozui_rotulo_botao());
      bIc[nb] = farolvozui_icone_botao();
      bFocoId[nb] = ACHA_FOCO_VOZ;
      bPrim[nb] = 0;
      bAnim[nb] = S.animVoz;
      bW[nb] = botao_largura(bRot[nb], bIc[nb], 0);
      bH[nb] = BOTAO_H_SECUNDARIO;
      bSum += bW[nb];
      nb++;
    }
    if (nb > 1 && bSum + bGap * (float)(nb - 1) > maxBotW) {
      bGap = 10.0f;
      if (bSum + bGap * (float)(nb - 1) > maxBotW && bSum > 1.0f) {
        float avail = maxBotW - bGap * (float)(nb - 1);
        float esc = avail > 0.0f ? (avail / bSum) : 1.0f;
        for (i = 0; i < nb; i++) bW[i] *= esc;
      }
    }
    {
      float nx = vx;
      for (i = 0; i < nb; i++) {
        float by = (i == 0) ? vy : (vy + (rVoltar.h - bH[i]) * 0.5f);
        GfxRect rb = { nx, by, bW[i], bH[i] };
        botao_pilula(rb, bRot[i], bIc[i], bAnim[i], bPrim[i], 0, alpha);
        ponteiro_alvo(rb.x, rb.y, rb.w, rb.h, pt_foco_acha, NULL, bFocoId[i], 0);
        nx += bW[i] + bGap;
      }
    }
  }
}

int farolachaui_pedido_bate(const CatItem *c, const FarolAchaPedido *p) {
  if (!c || !p || (!p->imdb[0] && p->tmdb <= 0 && !p->titulo[0])) return 0;
  return itemBatePedido(c, p);
}

int farolachaui_resolver_pedido(const FarolAchaPedido *p, unsigned *revisaoOut) {
  int tentativa;
  char basePed[64];
  int temBase, temId;

  if (revisaoOut) *revisaoOut = 0u;
  if (!p || (!p->imdb[0] && p->tmdb <= 0 && !p->titulo[0])) return -1;
  temId = (p->imdb[0] != '\0' || p->tmdb > 0);
  idBaseDe(p->imdb, basePed, sizeof basePed);
  temBase = basePed[0] != '\0';

  for (tentativa = 0; tentativa < 3; tentativa++) {
    unsigned r = cat_revisao();
    int nc = cat_n();
    int i, found = -1;

    if (temId) {
      if (r == p->rev && p->indice >= 0 && p->indice < nc) {
        const CatItem *cp = cat_item(p->indice);
        if (cp && itemBateComId(cp, p, basePed, temBase))
          found = p->indice;
      }
      if (found < 0) {
        for (i = 0; i < nc; i++) {
          const CatItem *c = cat_item(i);
          if (!c) continue;
          if (p->tipo[0] && c->tipo[0] && ehSerieTipo(p->tipo) != ehSerieTipo(c->tipo))
            continue;
          if (p->imdb[0] && !strcmp(c->imdb, p->imdb)) {
            found = i;
            break;
          }
          if (temBase && found < 0) {
            char baseCat[64];
            idBaseDe(c->imdb, baseCat, sizeof baseCat);
            if (baseCat[0] && !strcmp(baseCat, basePed)) found = i;
          }
          if (found < 0 && itemBateComId(c, p, basePed, temBase))
            found = i;
        }
      }
    } else {
      if (r == p->rev) {
        if (p->indice >= 0 && p->indice < nc) {
          const CatItem *cp = cat_item(p->indice);
          if (itemBateSemId(cp, p)) found = p->indice;
        }
      } else {
        int matches = 0, matchIdx = -1;
        for (i = 0; i < nc; i++) {
          const CatItem *c = cat_item(i);
          if (itemBateSemId(c, p)) {
            matchIdx = i;
            matches++;
          }
        }
        if (matches == 1) found = matchIdx;
      }
    }

    if (cat_revisao() == r) {
      if (revisaoOut) *revisaoOut = r;
      return found;
    }
  }
  return -1;
}

int farolachaui_pediu_abrir(FarolAchaPedido *pedido) {
  if (!S.pedidoTem) return 0;
  if (pedido) *pedido = S.pedido;
  S.pedidoTem = 0;
  memset(&S.pedido, 0, sizeof S.pedido);
  return 1;
}

int farolachaui_pediu_voz(void) {
  if (!S.pediuVoz) return 0;
  S.pediuVoz = 0;
  return 1;
}

int farolachaui_pediu_comparar(int *catIndices, int max) {
  int i, n, k = 0;
  if (!S.pediuComparar) return 0;
  S.pediuComparar = 0;
  if (!catIndices || max <= 0) return 0;
  n = S.nAchados < 3 ? S.nAchados : 3;
  for (i = 0; i < n && k < max; i++) {
    unsigned rev = 0;
    int idx = farolachaui_resolver_pedido(&S.cards[i], &rev);
    if (idx >= 0) {
      int dup = 0, j;
      for (j = 0; j < k; j++) if (catIndices[j] == idx) { dup = 1; break; }
      if (!dup) catIndices[k++] = idx;
    }
  }
  return k;
}

int farolachaui_consumir_escolha_ep(int *catIdxOut, char *imdbOut, size_t imdbCap,
                                    char *tipoOut, size_t tipoCap,
                                    int *tempOut, int *epOut) {
  FarolAchaPedido ped;
  unsigned rev = 0;
  int idx;
  int ept = S.pedidoEpT, epe = S.pedidoEpE;
  if (!farolachaui_pediu_abrir(&ped)) return 0;
  S.pedidoEpT = 0;
  S.pedidoEpE = 0;
  idx = farolachaui_resolver_pedido(&ped, &rev);
  if (catIdxOut) *catIdxOut = idx;
  if (imdbOut && imdbCap) snprintf(imdbOut, imdbCap, "%s", ped.imdb);
  if (tipoOut && tipoCap) snprintf(tipoOut, tipoCap, "%s", ped.tipo);
  if (tempOut) *tempOut = ept;
  if (epOut) *epOut = epe;
  return 1;
}

int farolachaui_consumir_escolha(int *catIdxOut, char *imdbOut, size_t imdbCap,
                                 char *tipoOut, size_t tipoCap) {
  return farolachaui_consumir_escolha_ep(catIdxOut, imdbOut, imdbCap,
                                         tipoOut, tipoCap, NULL, NULL);
}

int           farolachaui_n(void)          { return S.nAchados; }
int           farolachaui_foco(void)       { return S.focoIdx; }
FarolAchaTipo farolachaui_tipo(void)       { return S.tipo; }
unsigned      farolachaui_revisao(void)    { return S.rev; }
unsigned      farolachaui_semente(void)    { return S.semente; }
int           farolachaui_em_fallback(void){ return S.fallbackAtivo; }
const char   *farolachaui_l1(void)         { return linha1; }
const char   *farolachaui_l2(void)         { return linha2; }
