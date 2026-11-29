// NUVIO SENSE — motor de intencoes, Generative UI e acoes reversiveis (Onda 2).
// Sem armazenamento por thread; zero logs de frase, titulo, perfil, URL ou token.
#include "senseacao.h"
#include "catalogo.h"
#include "farol.h"
#include "farolconsent.h"
#include "faroltexto.h"
#include "js.h"
#include "lembrete.h"
#include "rede.h"
#include "salvosorg.h"

#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef AJ_RAPIDO_COR
#define AJ_RAPIDO_COR 9000
#endif

// Ganchos fracos para modulos de UI/conta/ajustes: mantem o motor puro em
// testes sem SDL2 nem dependencias pesadas.
extern __attribute__((weak)) size_t nv_rec_url_copiar(char *dst, size_t tam);
extern __attribute__((weak)) int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                                                      char *via, size_t nv, char *perfil, size_t np);
extern __attribute__((weak)) void trakt_http_recusada(void);
extern __attribute__((weak)) int farolconsent_estado(void);
extern __attribute__((weak)) int perfis_ativo(void);
extern __attribute__((weak)) int perfil_infantil_ativo(void);
extern __attribute__((weak)) int perfil_ajustes_travados(int idx);
extern __attribute__((weak)) int seguro_perfil_ativo(void);
extern __attribute__((weak)) const char *ajustes_tmdb_idioma(void);
extern __attribute__((weak)) int rede_saude_offline(void);
extern __attribute__((weak)) const char *app_tela_nome(void);

extern __attribute__((weak)) int salvos_tem(const char *imdb);
extern __attribute__((weak)) int salvos_definir(const CatItem *ci, int salvo);
extern __attribute__((weak)) int agenda_pode_lembrar(const char *imdb);
extern __attribute__((weak)) int agenda_lembrete(const char *imdb);
extern __attribute__((weak)) int agenda_alternar_lembrete(const char *imdb);
extern __attribute__((weak)) int agenda_n(void);
extern __attribute__((weak)) void glem_aviso_curto(const char *texto);

extern __attribute__((weak)) int ajustes_rapido_op(const char *chave);
extern __attribute__((weak)) const char *ajustes_rapido_rotulo(int op);
extern __attribute__((weak)) const char *ajustes_rapido_valor(int op);
extern __attribute__((weak)) int ajustes_rapido_ligado(int op);
extern __attribute__((weak)) int ajustes_rapido_passo(int op, int dir);
extern __attribute__((weak)) int ajustes_rapido_cor_n(void);
extern __attribute__((weak)) const char *ajustes_rapido_cor_nome(int i);
extern __attribute__((weak)) int ajustes_rapido_cor_atual(void);
extern __attribute__((weak)) int ajustes_rapido_cor_definir(int i);

extern __attribute__((weak)) int cat_n(void);
extern __attribute__((weak)) const CatItem *cat_item(int i);
extern __attribute__((weak)) int cat_indice_por_imdb(const char *imdb);
extern __attribute__((weak)) int cat_copiar_item(int indice, CatItem *saida);

extern __attribute__((weak)) int sorg_criar_categoria(const char *nome);
extern __attribute__((weak)) void sorg_excluir_categoria(int id);
extern __attribute__((weak)) int sorg_categoria_de(const char *imdb);
extern __attribute__((weak)) void sorg_mover(const char *imdb, int id);
extern __attribute__((weak)) int sorg_n_categorias(void);
extern __attribute__((weak)) int sorg_categoria_id(int i);
extern __attribute__((weak)) const char *sorg_categoria_nome_id(int id);

extern __attribute__((weak)) int farol_fileira_usuario_criar(const char *titulo, const FarolUsrItem *itens,
                                                               int n, char *chaveOut, size_t chaveCap);
extern __attribute__((weak)) int farol_fileira_usuario_remover(const char *chave);

#define SENSE_PRAZO_MS 5500u
#define SENSE_HTTP_MAX 32768u
#define SENSE_UNDO_ITEMS 8

typedef struct {
  int         ativa;
  SenseAcaoTipo tipo;
  uint64_t    geracao;
  // lista
  int         catId;
  int         nSalvos;
  struct {
    char imdb[64];
    char titulo[120];
    int  eraSalvo;
    int  prevCatId;
  } salvos[SENSE_UNDO_ITEMS];
  // lembrete
  char        lemCanal[80];
  char        lemNome[64];
  char        lemTitulo[120];
  time_t      lemIni;
  time_t      lemFim;
  char        agendaImdb[64];
  int         agendaAlternou;
  // fileira
  char        fileiraChave[32];
  // ajuste
  int         ajOp;
  int         ajPrevCor;
  int         ajPassosAplicados;
  char        ajChave[40];
} SenseUndoState;

typedef struct SenseJob SenseJob;
struct SenseJob {
  uint64_t    gen;
  int         cancelar;
  char        frase[SENSE_FRASE_MAX];
  char        url[512];
  char        aut[2048];
  char        via[128];
  char        perfil[64];
  char        idioma[16];
  char        tela[32];
  int         infantil;
  int         consentiu;
  long long   fimMs;
  unsigned    prazoMs;
  char       *corpo;
  size_t      nCorpo;
  SenseResposta preLocal;
};

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static uint64_t        geracaoAtual = 0;
static SenseEstado     estadoAtual = SENSE_EST_LIVRE;
static SenseResposta   respAtual;
static SenseJob       *jobAtual = NULL;
static pthread_t       fioAtual;
static int             fioVivo = 0;
static int             acaoExecutadaGen = 0;
static SenseUndoState  undoAtual;
static SenseTitulo     lastTitulos[SENSE_TITULOS_MAX];
static int             nLastTitulos = 0;
static char            navPendente[64];
static int             testeRedeOff = -1;
static long long     (*testeRelogioFn)(void) = NULL;

// ------------------------------------------------------------ utilitarios ----
static void copiarTxt(char *dst, size_t cap, const char *src) {
  size_t n;
  if (!dst || !cap) return;
  if (!src) { dst[0] = 0; return; }
  n = strlen(src);
  if (n >= cap) n = cap - 1;
  if (n) memcpy(dst, src, n);
  dst[n] = 0;
}

static long long agoraMs(void) {
  if (testeRelogioFn) return testeRelogioFn() * 1000LL;
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static time_t agoraSec(void) {
  if (testeRelogioFn) return (time_t)testeRelogioFn();
  return time(NULL);
}

static void dobrarAsciiMapa(const char *in, char *out, size_t cap, uint16_t *origOff) {
  size_t w = 0, i = 0;
  const unsigned char *s = (const unsigned char *)in;
  if (!out || !cap) return;
  if (!in) { out[0] = 0; if (origOff) origOff[0] = 0; return; }
  while (s[i] && w + 1 < cap) {
    size_t startI = i;
    unsigned char c = s[i++];
    if (c < 0x80) {
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = (char)tolower(c);
    } else if (c == 0xC3 && s[i]) {
      unsigned char d = s[i++];
      unsigned char ch = ' ';
      if ((d >= 0x80 && d <= 0x85) || (d >= 0xA0 && d <= 0xA5)) ch = 'a';
      else if (d == 0x87 || d == 0xA7) ch = 'c';
      else if ((d >= 0x88 && d <= 0x8B) || (d >= 0xA8 && d <= 0xAB)) ch = 'e';
      else if ((d >= 0x8C && d <= 0x8F) || (d >= 0xAC && d <= 0xAF)) ch = 'i';
      else if ((d >= 0x92 && d <= 0x96) || (d >= 0xB2 && d <= 0xB6)) ch = 'o';
      else if ((d >= 0x99 && d <= 0x9C) || (d >= 0xB9 && d <= 0xBC)) ch = 'u';
      else if (d == 0x91 || d == 0xB1) ch = 'n';
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = (char)ch;
    } else if ((c & 0xE0) == 0xC0 && s[i]) {
      i++;
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = ' ';
    } else if ((c & 0xF0) == 0xE0 && s[i] && s[i + 1]) {
      i += 2;
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = ' ';
    } else if ((c & 0xF8) == 0xF0 && s[i] && s[i + 1] && s[i + 2]) {
      i += 3;
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = ' ';
    }
  }
  out[w] = 0;
  if (origOff) origOff[w] = (uint16_t)i;
}

static void dobrarAscii(const char *in, char *out, size_t cap) {
  dobrarAsciiMapa(in, out, cap, NULL);
}

static int temSubstr(const char *hay, const char *needle) {
  return hay && needle && needle[0] && strstr(hay, needle) != NULL;
}

static void limparTextoSimples(const char *in, char *out, size_t cap) {
  size_t w = 0;
  int esp = 1;
  if (!out || !cap) return;
  if (!in) { out[0] = 0; return; }
  for (size_t i = 0; in[i] && w + 1 < cap; i++) {
    unsigned char c = (unsigned char)in[i];
    if (c < 0x20 || c == 0x7F) {
      if (!esp && w + 1 < cap) { out[w++] = ' '; esp = 1; }
    } else if (c == ' ') {
      if (!esp && w + 1 < cap) { out[w++] = ' '; esp = 1; }
    } else {
      out[w++] = (char)c;
      esp = 0;
    }
  }
  while (w > 0 && out[w - 1] == ' ') w--;
  out[w] = 0;
}

static void capitalizarInicio(char *s) {
  if (s && (unsigned char)s[0] >= 'a' && (unsigned char)s[0] <= 'z')
    s[0] = (char)(s[0] - ('a' - 'A'));
}

static int extrairAnoMeta(const char *meta, char *anoOut, size_t cap) {
  if (!anoOut || !cap) return 0;
  anoOut[0] = 0;
  if (!meta) return 0;
  for (size_t i = 0; meta[i]; i++) {
    if (isdigit((unsigned char)meta[i]) && isdigit((unsigned char)meta[i + 1]) &&
        isdigit((unsigned char)meta[i + 2]) && isdigit((unsigned char)meta[i + 3])) {
      snprintf(anoOut, cap, "%.4s", meta + i);
      return atoi(anoOut);
    }
  }
  return 0;
}

static void preencherSenseTituloDeCat(int idx, const CatItem *ci, const char *motivo, SenseTitulo *out) {
  memset(out, 0, sizeof *out);
  out->catIndice = idx;
  if (!ci) return;
  copiarTxt(out->imdb, sizeof out->imdb, ci->imdb);
  copiarTxt(out->tipo, sizeof out->tipo, ci->tipo[0] ? ci->tipo : "movie");
  copiarTxt(out->titulo, sizeof out->titulo, ci->titulo);
  extrairAnoMeta(ci->meta, out->ano, sizeof out->ano);
  if (ci->nota > 0) snprintf(out->nota, sizeof out->nota, "%d%%", ci->nota);
  copiarTxt(out->poster, sizeof out->poster, ci->poster);
  copiarTxt(out->backdrop, sizeof out->backdrop, ci->backdrop);
  copiarTxt(out->sinopse, sizeof out->sinopse, ci->sinopse);
  if (motivo && motivo[0]) copiarTxt(out->motivo, sizeof out->motivo, motivo);
  else copiarTxt(out->motivo, sizeof out->motivo, ci->genero);
}

static int itemSeguroParaPerfil(const CatItem *ci) {
  if (!ci || !ci->imdb[0] || !ci->titulo[0]) return 0;
  if (perfil_infantil_ativo && perfil_infantil_ativo()) {
    char gen[160];
    dobrarAscii(ci->genero, gen, sizeof gen);
    if (strstr(gen, "terror") || strstr(gen, "horror") ||
        strstr(gen, "crime") || strstr(gen, "adult"))
      return 0;
    if (strstr(ci->classificacao, "16") || strstr(ci->classificacao, "18"))
      return 0;
  }
  return 1;
}

// ------------------------------------------------------ catalog matcher ------
static int tokenRelevante(const char *tok) {
  static const char *const STOP[] = {
    "a", "as", "o", "os", "um", "uma", "uns", "umas", "de", "do", "da", "dos", "das",
    "em", "no", "na", "nos", "nas", "por", "para", "pro", "pra", "com", "sem", "e", "ou",
    "que", "quero", "ver", "assistir", "filme", "filmes", "serie", "series", "algo",
    "cria", "criar", "nova", "novo", "lista", "categoria", "fileira", "prateleira",
    "home", "sobre", "fala", "fale", "me", "sobre", "esse", "esses", "essa", "essas",
    "comparar", "compara", "entre", "curto", "curtos", "bom", "boa", "hoje", "noite",
    "busca", "buscar", "procura", "procurar", "mostra", "mostrar", "lembre", "lembrete"
  };
  if (strlen(tok) < 3) return 0;
  for (size_t i = 0; i < sizeof STOP / sizeof *STOP; i++)
    if (!strcmp(tok, STOP[i])) return 0;
  return 1;
}

static const char *mapearGeneroAlias(const char *tok) {
  if (!strcmp(tok, "ficcao") || !strcmp(tok, "scifi") || !strcmp(tok, "cientifica")) return "ficcao";
  if (!strcmp(tok, "suspense") || !strcmp(tok, "thriller")) return "thriller";
  if (!strcmp(tok, "acao") || !strcmp(tok, "action")) return "action";
  if (!strcmp(tok, "comedia") || !strcmp(tok, "comedy") || !strcmp(tok, "engracado")) return "comedia";
  if (!strcmp(tok, "terror") || !strcmp(tok, "horror") || !strcmp(tok, "medo")) return "terror";
  if (!strcmp(tok, "animacao") || !strcmp(tok, "anime") || !strcmp(tok, "desenho")) return "anim";
  if (!strcmp(tok, "romance") || !strcmp(tok, "romantico")) return "romanc";
  if (!strcmp(tok, "documentario") || !strcmp(tok, "doc")) return "document";
  if (!strcmp(tok, "fantasia") || !strcmp(tok, "fantasy")) return "fantas";
  if (!strcmp(tok, "aventura") || !strcmp(tok, "adventure")) return "avent";
  return NULL;
}

static int buscarNoCatalogo(const char *consulta, int maxTitulos, int soTipoFilme,
                            int soTipoSerie, int soCurto, int permitirFallback, SenseTitulo *out) {
  char normQ[256], tokens[10][32];
  int nTok = 0, totalCat, got = 0;
  int bestIdx[SENSE_TITULOS_MAX * 2];
  int bestScore[SENSE_TITULOS_MAX * 2];
  int nBest = 0;

  if (!cat_n || !cat_item || !out || maxTitulos < 1) return 0;
  if (maxTitulos > SENSE_TITULOS_MAX) maxTitulos = SENSE_TITULOS_MAX;

  dobrarAscii(consulta, normQ, sizeof normQ);
  {
    const char *p = normQ;
    while (*p && nTok < 10) {
      while (*p && !isalnum((unsigned char)*p)) p++;
      if (!*p) break;
      size_t k = 0;
      char w[32];
      while (p[k] && isalnum((unsigned char)p[k]) && k + 1 < sizeof w) { w[k] = p[k]; k++; }
      w[k] = 0;
      p += k;
      if (tokenRelevante(w)) copiarTxt(tokens[nTok++], sizeof tokens[0], w);
    }
  }

  totalCat = cat_n();
  for (int i = 0; i < totalCat; i++) {
    const CatItem *ci = cat_item(i);
    char nt[180], ng[180], nd[140], nm[100];
    int score = 0;
    int dup = 0;

    if (!itemSeguroParaPerfil(ci)) continue;
    if (soTipoFilme && strcmp(ci->tipo, "movie") != 0) continue;
    if (soTipoSerie && strcmp(ci->tipo, "series") != 0) continue;

    for (int b = 0; b < nBest; b++) {
      const CatItem *prev = cat_item(bestIdx[b]);
      if (prev && !strcmp(prev->imdb, ci->imdb)) { dup = 1; break; }
    }
    if (dup) continue;

    dobrarAscii(ci->titulo, nt, sizeof nt);
    dobrarAscii(ci->genero, ng, sizeof ng);
    dobrarAscii(ci->direcao, nd, sizeof nd);
    dobrarAscii(ci->meta, nm, sizeof nm);

    if (nTok == 0) {
      score = 10 + (ci->nota / 10);
    } else {
      for (int t = 0; t < nTok; t++) {
        const char *gAlias = mapearGeneroAlias(tokens[t]);
        if (strstr(nt, tokens[t])) score += 30;
        if (strstr(ng, tokens[t]) || (gAlias && (strstr(ng, gAlias) ||
            (!strcmp(gAlias, "ficcao") && (strstr(ng, "sci") || strstr(ng, "ficc"))) ||
            (!strcmp(gAlias, "thriller") && (strstr(ng, "suspense") || strstr(ng, "thrill"))) ||
            (!strcmp(gAlias, "action") && (strstr(ng, "acao") || strstr(ng, "action"))) ||
            (!strcmp(gAlias, "comedia") && (strstr(ng, "comed"))) ||
            (!strcmp(gAlias, "terror") && (strstr(ng, "terror") || strstr(ng, "horror"))))))
          score += 20;
        if (strstr(nd, tokens[t])) score += 15;
      }
      if (score > 0 && ci->nota >= 70) score += 3;
    }

    if (soCurto) {
      int mins = 0;
      const char *pm = strstr(nm, "min");
      if (pm && pm > nm) {
        const char *q = pm - 1;
        while (q > nm && *q == ' ') q--;
        while (q > nm && isdigit((unsigned char)q[-1])) q--;
        mins = atoi(q);
      }
      if (mins > 0 && mins <= 105) score += 12;
      else if (mins > 130) score -= 8;
    }

    if (score <= 0) continue;

    int cap = maxTitulos;
    if (nBest < cap) {
      bestIdx[nBest] = i;
      bestScore[nBest] = score;
      nBest++;
    } else {
      int minPos = 0;
      for (int b = 1; b < nBest; b++)
        if (bestScore[b] < bestScore[minPos]) minPos = b;
      if (score > bestScore[minPos]) {
        bestIdx[minPos] = i;
        bestScore[minPos] = score;
      }
    }
  }

  for (int a = 0; a < nBest; a++) {
    for (int b = a + 1; b < nBest; b++) {
      if (bestScore[b] > bestScore[a]) {
        int ti = bestIdx[a], ts = bestScore[a];
        bestIdx[a] = bestIdx[b]; bestScore[a] = bestScore[b];
        bestIdx[b] = ti; bestScore[b] = ts;
      }
    }
  }

  // Fallback para top do catalogo caso filtro restritivo retorne vazio em busca generica
  if (permitirFallback && nBest == 0 && nTok > 0 && totalCat > 0) {
    for (int i = 0; i < totalCat && nBest < maxTitulos; i++) {
      const CatItem *ci = cat_item(i);
      if (!itemSeguroParaPerfil(ci)) continue;
      if (soTipoFilme && strcmp(ci->tipo, "movie") != 0) continue;
      if (soTipoSerie && strcmp(ci->tipo, "series") != 0) continue;
      int dup = 0;
      for (int b = 0; b < nBest; b++) {
        const CatItem *prev = cat_item(bestIdx[b]);
        if (prev && !strcmp(prev->imdb, ci->imdb)) { dup = 1; break; }
      }
      if (!dup) bestIdx[nBest++] = i;
    }
  }

  for (int k = 0; k < nBest && got < maxTitulos; k++) {
    const CatItem *ci = cat_item(bestIdx[k]);
    char mot[120];
    if (!ci) continue;
    if (ci->nota > 0 && ci->genero[0])
      snprintf(mot, sizeof mot, "%d%% · %.96s", ci->nota, ci->genero);
    else if (ci->genero[0])
      copiarTxt(mot, sizeof mot, ci->genero);
    else
      copiarTxt(mot, sizeof mot, ci->meta);
    preencherSenseTituloDeCat(bestIdx[k], ci, mot, &out[got++]);
  }
  return got;
}

static void registrarContextoTitulos(const SenseResposta *r) {
  SenseTitulo buf[SENSE_TITULOS_MAX];
  int nb = 0;
  if (!r) return;
  for (int b = 0; b < r->nBlocos && nb < SENSE_TITULOS_MAX; b++) {
    const SenseBloco *bl = &r->blocos[b];
    if (bl->tipo != SENSE_B_TITULOS && bl->tipo != SENSE_B_COMPARAR && bl->tipo != SENSE_B_FICHA)
      continue;
    for (int i = 0; i < bl->nTitulos && nb < SENSE_TITULOS_MAX; i++) {
      if (bl->titulos[i].imdb[0] && bl->titulos[i].titulo[0])
        buf[nb++] = bl->titulos[i];
    }
  }
  if (nb > 0) {
    memcpy(lastTitulos, buf, sizeof buf[0] * (size_t)nb);
    nLastTitulos = nb;
  }
}

static void adicionarSugestao(SenseResposta *r, const char *s) {
  if (!r || !s || !s[0] || r->nSugestoes >= SENSE_SUGESTOES_MAX) return;
  for (int i = 0; i < r->nSugestoes; i++)
    if (!strcmp(r->sugestoes[i], s)) return;
  copiarTxt(r->sugestoes[r->nSugestoes++], sizeof r->sugestoes[0], s);
}

static void adicionarFato(SenseBloco *b, const char *k, const char *v) {
  if (!b || !k || !v || !k[0] || !v[0] || b->nFatos >= SENSE_FATOS_MAX) return;
  copiarTxt(b->fatos[b->nFatos][0], sizeof b->fatos[0][0], k);
  copiarTxt(b->fatos[b->nFatos][1], sizeof b->fatos[0][1], v);
  b->nFatos++;
}

// ------------------------------------------------ extraidores de parametros --
static void extrairNomeApos(const char *orig, const char *norm, const uint16_t *origOff,
                            const char *const *marcas, int nMarcas, char *out,
                            size_t cap, const char *padrao) {
  const char *pBest = NULL;
  for (int i = 0; i < nMarcas; i++) {
    const char *m = strstr(norm, marcas[i]);
    if (m) {
      const char *ap = m + strlen(marcas[i]);
      if (!pBest || ap > pBest) pBest = ap;
    }
  }
  if (pBest) {
    size_t normStart = (size_t)(pBest - norm);
    char normRest[SENSE_FRASE_MAX];
    copiarTxt(normRest, sizeof normRest, pBest);
    static const char *const CAUDAS[] = {
      " na home", " nos salvos", " pra mim", " para mim", " por favor",
      " hoje", " amanha", " com esses", " com essas", " desses", " dessas"
    };
    size_t cutNormLen = strlen(normRest);
    for (size_t c = 0; c < sizeof CAUDAS / sizeof *CAUDAS; c++) {
      char *hit = strstr(normRest, CAUDAS[c]);
      if (hit && (size_t)(hit - normRest) < cutNormLen)
        cutNormLen = (size_t)(hit - normRest);
    }
    if (!strncmp(normRest, "de ", 3)) { normStart += 3; cutNormLen = cutNormLen > 3 ? cutNormLen - 3 : 0; }
    else if (!strncmp(normRest, "da ", 3)) { normStart += 3; cutNormLen = cutNormLen > 3 ? cutNormLen - 3 : 0; }
    else if (!strncmp(normRest, "do ", 3)) { normStart += 3; cutNormLen = cutNormLen > 3 ? cutNormLen - 3 : 0; }
    else if (!strncmp(normRest, "para ", 5)) { normStart += 5; cutNormLen = cutNormLen > 5 ? cutNormLen - 5 : 0; }
    else if (!strncmp(normRest, "sobre ", 6)) { normStart += 6; cutNormLen = cutNormLen > 6 ? cutNormLen - 6 : 0; }
    else if (!strncmp(normRest, "a ", 2)) { normStart += 2; cutNormLen = cutNormLen > 2 ? cutNormLen - 2 : 0; }
    else if (!strncmp(normRest, "o ", 2)) { normStart += 2; cutNormLen = cutNormLen > 2 ? cutNormLen - 2 : 0; }

    size_t oIni = origOff ? origOff[normStart] : normStart;
    size_t oFim = origOff ? origOff[normStart + cutNormLen] : strlen(orig);
    size_t oLen = oFim > oIni ? oFim - oIni : 0;
    char tmp[SENSE_FRASE_MAX];
    if (oLen >= sizeof tmp) oLen = sizeof tmp - 1;
    if (oIni < strlen(orig) && oLen > 0) {
      memcpy(tmp, orig + oIni, oLen);
      tmp[oLen] = 0;
      while (oLen > 0 && (tmp[oLen - 1] == '?' || tmp[oLen - 1] == '!' || tmp[oLen - 1] == '.' || tmp[oLen - 1] == ' '))
        tmp[--oLen] = 0;
      limparTextoSimples(tmp, out, cap);
      capitalizarInicio(out);
      if (out[0]) return;
    }
  }
  copiarTxt(out, cap, padrao);
}

static void calcularHorarioLembrete(const char *norm, time_t *iniOut, time_t *fimOut, char *hhmmOut, size_t cap) {
  time_t agora = agoraSec();
  struct tm lt;
  int minDelta = -1;
  int hora = -1, min = 0;
  int amanha = temSubstr(norm, "amanha") || temSubstr(norm, "tomorrow");

  localtime_r(&agora, &lt);

  // "daqui 30 min" / "em 15 min" / "in 20 min"
  for (const char *p = norm; *p; p++) {
    if ((!strncmp(p, "daqui ", 6) || !strncmp(p, "em ", 3) || !strncmp(p, "in ", 3)) &&
        isdigit((unsigned char)p[strcspn(p, "0123456789")])) {
      const char *q = p;
      while (*q && !isdigit((unsigned char)*q)) q++;
      int v = atoi(q);
      if (v > 0 && v <= 720) {
        if (strstr(q, "hora") || strstr(q, "hour")) minDelta = v * 60;
        else minDelta = v;
        break;
      }
    }
  }

  if (minDelta > 0) {
    time_t alvo = agora + (time_t)minDelta * 60;
    struct tm t2;
    localtime_r(&alvo, &t2);
    *iniOut = alvo;
    *fimOut = alvo + 3600;
    snprintf(hhmmOut, cap, "%02d:%02d", t2.tm_hour, t2.tm_min);
    return;
  }

  // Procura HH:MM ou HHhMM ou HHh
  for (const char *p = norm; *p; p++) {
    if (isdigit((unsigned char)*p)) {
      char *fimNum = NULL;
      long h = strtol(p, &fimNum, 10);
      if (fimNum > p && h >= 0 && h <= 23 && (*fimNum == ':' || *fimNum == 'h' || *fimNum == 'H')) {
        hora = (int)h;
        min = 0;
        if (isdigit((unsigned char)fimNum[1])) {
          min = (int)strtol(fimNum + 1, NULL, 10);
          if (min < 0 || min > 59) min = 0;
        }
        break;
      }
      if (p > norm && (p[-1] == ' ' || p[-1] == 's') && h >= 1 && h <= 23 &&
          (strstr(norm, "hora") || strstr(norm, "pm") || strstr(norm, "am") ||
           temSubstr(norm, "as ") || temSubstr(norm, "at "))) {
        hora = (int)h;
        if (strstr(norm, "pm") && hora < 12) hora += 12;
        min = 0;
        break;
      }
    }
  }

  if (hora >= 0) {
    struct tm t2 = lt;
    t2.tm_hour = hora;
    t2.tm_min = min;
    t2.tm_sec = 0;
    time_t alvo = mktime(&t2);
    if (amanha || alvo <= agora + 60) alvo += 86400;
    *iniOut = alvo;
    *fimOut = alvo + 3600;
    snprintf(hhmmOut, cap, "%02d:%02d", hora, min);
    return;
  }

  // Padrao: proxima hora cheia (+1h)
  time_t alvo = agora + 3600;
  struct tm t2;
  localtime_r(&alvo, &t2);
  *iniOut = alvo;
  *fimOut = alvo + 3600;
  snprintf(hhmmOut, cap, "%02d:%02d", t2.tm_hour, t2.tm_min);
}

static void resolverChaveAjuste(const char *norm, char *chaveOut, size_t cap,
                                char *valOut, size_t vcap, char *alvoOut, size_t acap) {
  int desligar = temSubstr(norm, "deslig") || temSubstr(norm, "desativ") ||
                 temSubstr(norm, "tirar") || temSubstr(norm, "sem ") ||
                 temSubstr(norm, "turn off") || temSubstr(norm, "disable");
  copiarTxt(valOut, vcap, desligar ? "desligar" : "ligar");
  alvoOut[0] = 0;

  if (temSubstr(norm, "atmos")) { copiarTxt(chaveOut, cap, "dolbyAtmos"); return; }
  if (temSubstr(norm, "dolby") || temSubstr(norm, "vision")) { copiarTxt(chaveOut, cap, "dolbyVision"); return; }
  if (temSubstr(norm, "hdr")) { copiarTxt(chaveOut, cap, "fonteHdrLocal"); return; }
  if (temSubstr(norm, "vidro") || temSubstr(norm, "glass")) { copiarTxt(chaveOut, cap, "vidroLocal"); return; }
  if (temSubstr(norm, "animac")) { copiarTxt(chaveOut, cap, "animacoes"); return; }
  if (temSubstr(norm, "relogio")) { copiarTxt(chaveOut, cap, "relogioTelaLocal"); return; }
  if (temSubstr(norm, "trailer")) { copiarTxt(chaveOut, cap, "trailerAuto"); return; }
  if (temSubstr(norm, "esmaec")) { copiarTxt(chaveOut, cap, "esmaecerLocal"); return; }
  if (temSubstr(norm, "manual")) { copiarTxt(chaveOut, cap, "escolherFonteManual"); return; }
  if (temSubstr(norm, "selo") && temSubstr(norm, "visto")) { copiarTxt(chaveOut, cap, "seloVistoLocal"); return; }
  if (temSubstr(norm, "qualidade") || temSubstr(norm, "4k") || temSubstr(norm, "1080")) {
    copiarTxt(chaveOut, cap, "qualidade");
    if (temSubstr(norm, "4k")) copiarTxt(valOut, vcap, "4k");
    else if (temSubstr(norm, "1080")) copiarTxt(valOut, vcap, "1080p");
    return;
  }
  if (temSubstr(norm, "cor") || temSubstr(norm, "acento") ||
      temSubstr(norm, "azul") || temSubstr(norm, "roxo") || temSubstr(norm, "verde") ||
      temSubstr(norm, "vermelh") || temSubstr(norm, "dourad")) {
    copiarTxt(chaveOut, cap, "corDestaque");
    if (temSubstr(norm, "azul")) copiarTxt(alvoOut, acap, "azul");
    else if (temSubstr(norm, "roxo")) copiarTxt(alvoOut, acap, "roxo");
    else if (temSubstr(norm, "verde")) copiarTxt(alvoOut, acap, "verde");
    else if (temSubstr(norm, "vermelh")) copiarTxt(alvoOut, acap, "vermelho");
    else if (temSubstr(norm, "dourad")) copiarTxt(alvoOut, acap, "dourado");
    return;
  }
  copiarTxt(chaveOut, cap, "dolbyVision");
}

// -------------------------------------------------- respostas locais Nuvio ---
typedef struct {
  const char *chaves[8];
  const char *titulo;
  const char *corpo;
  const char *fatos[4][2];
  const char *sug[3];
} SenseKbItem;

static const SenseKbItem SENSE_KB[] = {
  {
    { "legenda", "legendas", "subtitle", "ass", "sincron" },
    "Configurar legendas no Nuvio",
    "Ajuste idioma, estilo e sincronia em Ajustes > Idiomas e legendas. Durante o filme, aperte CIMA para trocar faixa ou ajustar atraso na hora.",
    {
      { "Caminho", "Ajustes > Idiomas e legendas" },
      { "No player", "Botao Legendas ou Seta acima" },
      { "ASS com estilo", "Motor ASS + tamanho e contorno" },
      { "Sincronia", "Atraso ou AutoSync direto no filme" }
    },
    { "Abrir Ajustes", "Ativar Dolby Vision", "Como funciona o Vai Tocar?" }
  },
  {
    { "ilha", "relogio", "central", "segurar", "ch+", "atalho" },
    "Ilha do Relogio e Segurar CH+",
    "Toque curto em CH+ ou Azul abre a Ilha do Relogio com a aba Sense. Segurar CH+ abre o Nuvio Sense ouvindo na hora, com acesso rapido para a Central de Controle.",
    {
      { "Toque curto CH+", "Abre Ilha do Relogio (aba Sense)" },
      { "Segurar CH+", "Abre Nuvio Sense ouvindo" },
      { "Trocar atalho", "Ajustes > Sobre > Segurar botao" },
      { "Dentro do Sense", "Botao para Central de Controle" }
    },
    { "Abrir Central de Controle", "Ativar Dolby Vision", "Como funciona o Vai Tocar?" }
  },
  {
    { "vai tocar", "verde", "cache", "debrid", "fonte", "stream" },
    "Vai Tocar e qualidade das fontes",
    "O Vai Tocar testa o caminho real da fonte antes do Play e o Sense age nos bastidores caso algo falhe, trocando fonte ou formato automaticamente.",
    {
      { "Ponto verde", "Em cache e compativel com esta TV" },
      { "Auto-cura Sense", "Troca fonte/som/buffer se travar" },
      { "Detalhes", "Linha tecnica unica no topo do titulo" },
      { "Diagnostico", "6 etapas dentro do player ou aqui" }
    },
    { "Diagnosticar video", "Comparar dois filmes", "Criar lista de ficcao cientifica" }
  },
  {
    { "lista", "salvos", "categoria", "lembrete", "fileira", "home" },
    "Listas, Lembretes e Fileiras por voz",
    "Peça ao Sense para criar categorias nos Salvos, marcar lembretes com horario ou montar fileiras personalizadas na Home — tudo executa na hora com Desfazer em 1 clique.",
    {
      { "Criar lista", "'Cria uma lista de ficcao cientifica'" },
      { "Lembrete", "'Me lembre as 21h de ver Duna'" },
      { "Fileira Home", "'Cria uma fileira de suspense'" },
      { "Reverter", "Botao Desfazer direto no cartao" }
    },
    { "Criar lista de ficção científica", "Me lembre às 21h de ver algo", "Criar fileira de suspense na Home" }
  },
  {
    { "addon", "trakt", "simkl", "conta", "nuvio", "sense", "ajuda" },
    "Como funciona o Nuvio Sense",
    "O Sense responde duvidas sobre o Nuvio e filmes, busca nos seus catalogos, compara titulos, diagnostica travamentos e executa acoes na sua TV com Desfazer em 1 clique.",
    {
      { "Catalogos", "Busca e recomenda por voz/texto" },
      { "Acoes locais", "Listas, lembretes, fileiras e ajustes" },
      { "Auto-cura", "Resolve fonte/som/HDR sem sair" },
      { "Privacidade", "Pode rodar 100% nesta TV" }
    },
    { "Como configurar legendas?", "Quero filmes de ficcao cientifica", "Ativar Dolby Vision" }
  }
};

// -------------------------------------------------- motor local deterministico
void senseacao_resolver_local(const char *frase, SenseResposta *out) {
  char limpa[SENSE_FRASE_MAX], norm[SENSE_FRASE_MAX];
  uint16_t origOff[SENSE_FRASE_MAX];
  int ehPerguntaNuvio = 0, ehInfoFilme = 0, ehComparar = 0, ehDiag = 0, ehAbrir = 0;
  int ehLista = 0, ehLembrete = 0, ehFileira = 0, ehAjuste = 0;
  int soFilme = 0, soSerie = 0, soCurto = 0;

  if (!out) return;
  memset(out, 0, sizeof *out);
  limparTextoSimples(frase, limpa, sizeof limpa);
  dobrarAsciiMapa(limpa, norm, sizeof norm, origOff);

  soFilme = temSubstr(norm, "filme") || temSubstr(norm, "movie");
  soSerie = temSubstr(norm, "serie") || temSubstr(norm, "temporada") || temSubstr(norm, "episodio");
  soCurto = temSubstr(norm, "curto") || temSubstr(norm, "rapido") || temSubstr(norm, "90 min") || temSubstr(norm, "hoje");

  // 1. Classifica intencao com prioridade clara (mutacoes explicitas primeiro)
  ehLista = (temSubstr(norm, "cri") || temSubstr(norm, "nov") || temSubstr(norm, "faz") || temSubstr(norm, "adicion") || temSubstr(norm, "mont")) &&
            (temSubstr(norm, "lista") || temSubstr(norm, "categoria") || temSubstr(norm, "colecao"));
  ehLembrete = temSubstr(norm, "lembr") || temSubstr(norm, "lembrete") ||
               temSubstr(norm, "avise") || temSubstr(norm, "avisar") || temSubstr(norm, "remind");
  ehFileira = temSubstr(norm, "fileira") || temSubstr(norm, "prateleira") ||
              (temSubstr(norm, "home") && (temSubstr(norm, "cri") || temSubstr(norm, "fix") || temSubstr(norm, "coloc") || temSubstr(norm, "adicion")));
  ehAjuste = ((temSubstr(norm, "ativ") || temSubstr(norm, "desativ") || temSubstr(norm, "lig") ||
               temSubstr(norm, "deslig") || temSubstr(norm, "mud") || temSubstr(norm, "troc") ||
               temSubstr(norm, "alter") || temSubstr(norm, "turn")) &&
              (temSubstr(norm, "dolby") || temSubstr(norm, "vision") || temSubstr(norm, "atmos") ||
               temSubstr(norm, "hdr") || temSubstr(norm, "vidro") || temSubstr(norm, "animac") ||
               temSubstr(norm, "relogio") || temSubstr(norm, "trailer") || temSubstr(norm, "esmaec") ||
               temSubstr(norm, "manual") || temSubstr(norm, "qualidade") || temSubstr(norm, "4k") ||
               temSubstr(norm, "cor") || temSubstr(norm, "azul") || temSubstr(norm, "roxo") ||
               temSubstr(norm, "verde") || temSubstr(norm, "selo")));

  ehComparar = temSubstr(norm, "compar") || temSubstr(norm, " versus ") || temSubstr(norm, " vs ");
  ehDiag = temSubstr(norm, "trava") || temSubstr(norm, "nao abre") || temSubstr(norm, "nao toca") ||
           temSubstr(norm, "sem som") || temSubstr(norm, "cor estranha") || temSubstr(norm, "diagnos") ||
           temSubstr(norm, "buffer") || temSubstr(norm, "tela preta");
  ehAbrir = (temSubstr(norm, "abr") || temSubstr(norm, "ir para") || temSubstr(norm, "voltar para")) &&
            (temSubstr(norm, "central") || temSubstr(norm, "ajuste") || temSubstr(norm, "explorar") ||
             temSubstr(norm, "agenda") || temSubstr(norm, "biblioteca") || temSubstr(norm, "salvos"));

  ehPerguntaNuvio = temSubstr(norm, "como configur") || temSubstr(norm, "como funcion") ||
                    temSubstr(norm, "como uso") || temSubstr(norm, "o que e") ||
                    temSubstr(norm, "o que faz") || temSubstr(norm, "para que serve") ||
                    temSubstr(norm, "vai tocar") || temSubstr(norm, "legenda") ||
                    temSubstr(norm, "debrid") || temSubstr(norm, "trakt") ||
                    temSubstr(norm, "simkl") || temSubstr(norm, "ilha") ||
                    temSubstr(norm, "central de controle") || temSubstr(norm, "addon");

  ehInfoFilme = temSubstr(norm, "fala sobre") || temSubstr(norm, "fale sobre") ||
                temSubstr(norm, "conta sobre") || temSubstr(norm, "sinopse") ||
                temSubstr(norm, "quem dirige") || temSubstr(norm, "diretor") ||
                temSubstr(norm, "elenco") || temSubstr(norm, "nota de") ||
                temSubstr(norm, "sobre o filme") || temSubstr(norm, "sobre a serie");

  if (ehLista) {
    static const char *const MARCAS[] = { "lista de ", "lista ", "categoria de ", "categoria " };
    char nome[48];
    extrairNomeApos(limpa, norm, origOff, MARCAS, 4, nome, sizeof nome, "Favoritos Sense");
    copiarTxt(out->intencao, sizeof out->intencao, "criar_lista");
    snprintf(out->fala, sizeof out->fala, "Lista '%s' pronta nos seus Salvos.", nome);

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_CRIAR_LISTA;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, "Nova categoria em Salvos");
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, nome);
    copiarTxt(ba->acaoChave, sizeof ba->acaoChave, nome);

    if ((temSubstr(norm, "esses") || temSubstr(norm, "essas")) && nLastTitulos > 0) {
      for (int i = 0; i < nLastTitulos && ba->nTitulos < SENSE_TITULOS_MAX; i++)
        ba->titulos[ba->nTitulos++] = lastTitulos[i];
    } else {
      ba->nTitulos = buscarNoCatalogo(nome, 4, soFilme, soSerie, 0, 1, ba->titulos);
      if (ba->nTitulos == 0 && nLastTitulos > 0) {
        for (int i = 0; i < nLastTitulos && ba->nTitulos < 4; i++)
          ba->titulos[ba->nTitulos++] = lastTitulos[i];
      }
    }

    if (ba->nTitulos > 0 && out->nBlocos < SENSE_BLOCOS_MAX) {
      SenseBloco *bt = &out->blocos[out->nBlocos++];
      bt->tipo = SENSE_B_TITULOS;
      snprintf(bt->cabecalho, sizeof bt->cabecalho, "Titulos incluidos em %s", nome);
      bt->nTitulos = ba->nTitulos;
      memcpy(bt->titulos, ba->titulos, sizeof bt->titulos[0] * (size_t)ba->nTitulos);
    }
    adicionarSugestao(out, FT_SENSE_OV_SUG3);
    adicionarSugestao(out, FT_SENSE_OV_SUG2);
    return;
  }

  if (ehLembrete) {
    static const char *const MARCAS[] = {
      "de assistir ", "de ver ", "assistir ", "ver ", "sobre ", "lembrete de ", "lembrar de "
    };
    char assunto[80], hhmm[16];
    time_t ini = 0, fim = 0;
    extrairNomeApos(limpa, norm, origOff, MARCAS, 7, assunto, sizeof assunto, "Hora do filme");
    // Remove horarios soltos do nome ("21h", "as 21h", "21:00")
    {
      char *h = strstr(assunto, "21h");
      if (!h) h = strstr(assunto, "às ");
      if (!h) h = strstr(assunto, "as ");
      if (h && h > assunto) {
        *h = 0;
        limparTextoSimples(assunto, assunto, sizeof assunto);
      }
    }
    if (!assunto[0] || !strcmp(assunto, "Algo")) copiarTxt(assunto, sizeof assunto, "Sessao de hoje");
    calcularHorarioLembrete(norm, &ini, &fim, hhmm, sizeof hhmm);

    copiarTxt(out->intencao, sizeof out->intencao, "criar_lembrete");
    snprintf(out->fala, sizeof out->fala, "Lembrete marcado para %s: %s.", hhmm, assunto);

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_CRIAR_LEMBRETE;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, "Lembrete agendado");
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, assunto);
    copiarTxt(ba->acaoValor, sizeof ba->acaoValor, hhmm);
    snprintf(ba->acaoChave, sizeof ba->acaoChave, "%lld", (long long)ini);

    SenseBloco *bf = &out->blocos[out->nBlocos++];
    bf->tipo = SENSE_B_FICHA;
    copiarTxt(bf->cabecalho, sizeof bf->cabecalho, "Detalhes do aviso");
    adicionarFato(bf, "Programa", assunto);
    adicionarFato(bf, "Horario", hhmm);
    adicionarFato(bf, "Cartao", "Aparece na tela na hora");

    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG4);
    return;
  }

  if (ehFileira) {
    static const char *const MARCAS[] = {
      "fileira de ", "fileira com ", "fileira ", "prateleira de ", "home de "
    };
    char nome[64];
    extrairNomeApos(limpa, norm, origOff, MARCAS, 5, nome, sizeof nome, "Selecao Sense");
    copiarTxt(out->intencao, sizeof out->intencao, "criar_fileira");
    snprintf(out->fala, sizeof out->fala, "Fileira '%s' publicada na sua Home.", nome);

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_CRIAR_FILEIRA;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, "Fileira na Home");
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, nome);
    copiarTxt(ba->acaoChave, sizeof ba->acaoChave, nome);

    if ((temSubstr(norm, "esses") || temSubstr(norm, "essas")) && nLastTitulos > 0) {
      for (int i = 0; i < nLastTitulos && ba->nTitulos < SENSE_TITULOS_MAX; i++)
        ba->titulos[ba->nTitulos++] = lastTitulos[i];
    } else {
      ba->nTitulos = buscarNoCatalogo(nome, SENSE_TITULOS_MAX, soFilme, soSerie, soCurto, 1, ba->titulos);
    }

    if (ba->nTitulos > 0 && out->nBlocos < SENSE_BLOCOS_MAX) {
      SenseBloco *bt = &out->blocos[out->nBlocos++];
      bt->tipo = SENSE_B_TITULOS;
      snprintf(bt->cabecalho, sizeof bt->cabecalho, "Titulos na fileira: %s", nome);
      bt->nTitulos = ba->nTitulos;
      memcpy(bt->titulos, ba->titulos, sizeof bt->titulos[0] * (size_t)ba->nTitulos);
    }
    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG5);
    return;
  }

  if (ehAjuste) {
    char chave[40], val[24], alvo[32];
    resolverChaveAjuste(norm, chave, sizeof chave, val, sizeof val, alvo, sizeof alvo);
    copiarTxt(out->intencao, sizeof out->intencao, "mudar_ajuste");
    copiarTxt(out->fala, sizeof out->fala, "Preferencia aplicada nesta TV.");

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_MUDAR_AJUSTE;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, "Ajuste alterado");
    copiarTxt(ba->acaoChave, sizeof ba->acaoChave, chave);
    copiarTxt(ba->acaoValor, sizeof ba->acaoValor, val);
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, alvo);

    adicionarSugestao(out, FT_SENSE_OV_SUG4);
    adicionarSugestao(out, "Abrir Central de controle");
    return;
  }

  if (ehDiag) {
    copiarTxt(out->intencao, sizeof out->intencao, "diagnosticar");
    copiarTxt(out->fala, sizeof out->fala, "Posso abrir o diagnostico completo ou testar outra fonte agora.");

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_DIAGNOSTICAR;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, "Diagnostico do Nuvio Sense");
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, "diagnostico");
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, "Verifica rede, cache, addons e abre reparo em 6 etapas.");

    SenseBloco *bt = &out->blocos[out->nBlocos++];
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, "O que o Sense corrige automaticamente");
    copiarTxt(bt->corpo, sizeof bt->corpo,
              "Durante o player, o Sense troca fontes com falha, ajusta o audio, amplia o buffer e evita formatos sem suporte na sua TV antes de interromper o filme.");

    adicionarSugestao(out, FT_SENSE_OV_SUG4);
    adicionarSugestao(out, FT_SENSE_OV_SUG5);
    return;
  }

  if (ehAbrir) {
    const char *alvo = "central";
    const char *rot = "Central de controle";
    if (temSubstr(norm, "ajuste") || temSubstr(norm, "config")) { alvo = "ajustes"; rot = "Ajustes"; }
    else if (temSubstr(norm, "explorar")) { alvo = "explorar"; rot = "Explorar"; }
    else if (temSubstr(norm, "agenda")) { alvo = "agenda"; rot = "Agenda"; }
    else if (temSubstr(norm, "biblio") || temSubstr(norm, "salvos")) { alvo = "biblioteca"; rot = "Biblioteca"; }

    copiarTxt(out->intencao, sizeof out->intencao, "abrir_central");
    snprintf(out->fala, sizeof out->fala, "Abrindo %s.", rot);
    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_ABRIR_TELA;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, "Atalho rapido");
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, alvo);
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, rot);
    return;
  }

  if (ehComparar) {
    copiarTxt(out->intencao, sizeof out->intencao, "comparar");
    copiarTxt(out->fala, sizeof out->fala, "Comparacao lado a lado pelo seu catalogo.");
    SenseBloco *bc = &out->blocos[out->nBlocos++];
    bc->tipo = SENSE_B_COMPARAR;
    copiarTxt(bc->cabecalho, sizeof bc->cabecalho, "Comparar opcoes");
    bc->nTitulos = buscarNoCatalogo(limpa, 3, soFilme, soSerie, 0, 1, bc->titulos);
    if (bc->nTitulos < 2 && nLastTitulos >= 2) {
      bc->nTitulos = 0;
      for (int i = 0; i < nLastTitulos && i < 3; i++)
        bc->titulos[bc->nTitulos++] = lastTitulos[i];
    }
    if (bc->nTitulos >= 2) {
      char t0[160], t1[160];
      copiarTxt(t0, sizeof t0, bc->titulos[0].titulo);
      copiarTxt(t1, sizeof t1, bc->titulos[1].titulo);
      snprintf(bc->corpo, sizeof bc->corpo,
               "%.120s contra %.120s: veja nota, genero e resumo para decidir.",
               t0, t1);
    } else {
      copiarTxt(bc->corpo, sizeof bc->corpo, "Busque antes dois titulos ou informe os nomes para comparar.");
    }
    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG3);
    return;
  }

  if (ehInfoFilme) {
    SenseTitulo tit[2];
    int achou = buscarNoCatalogo(limpa, 2, soFilme, soSerie, 0, 0, tit);
    copiarTxt(out->intencao, sizeof out->intencao, "responder_titulo");
    if (achou > 0) {
      snprintf(out->fala, sizeof out->fala, "%s%s%s.", tit[0].titulo,
               tit[0].ano[0] ? " · " : "", tit[0].ano);
      SenseBloco *bf = &out->blocos[out->nBlocos++];
      bf->tipo = SENSE_B_FICHA;
      copiarTxt(bf->cabecalho, sizeof bf->cabecalho, tit[0].titulo);
      copiarTxt(bf->corpo, sizeof bf->corpo, tit[0].sinopse[0] ? tit[0].sinopse : "Titulo disponivel no seu catalogo.");
      bf->titulos[0] = tit[0];
      bf->nTitulos = 1;
      adicionarFato(bf, "Tipo", !strcmp(tit[0].tipo, "series") ? "Serie" : "Filme");
      if (tit[0].ano[0]) adicionarFato(bf, "Ano", tit[0].ano);
      if (tit[0].nota[0]) adicionarFato(bf, "Nota", tit[0].nota);
      if (tit[0].catIndice >= 0 && cat_item) {
        const CatItem *ci = cat_item(tit[0].catIndice);
        if (ci && ci->direcao[0]) adicionarFato(bf, "Direcao", ci->direcao);
        if (ci && ci->genero[0]) adicionarFato(bf, "Genero", ci->genero);
      }

      SenseBloco *bt = &out->blocos[out->nBlocos++];
      bt->tipo = SENSE_B_TITULOS;
      copiarTxt(bt->cabecalho, sizeof bt->cabecalho, "Abrir agora");
      bt->titulos[0] = tit[0];
      bt->nTitulos = 1;

      adicionarSugestao(out, "Comparar com outro filme");
      adicionarSugestao(out, FT_SENSE_OV_SUG1);
      return;
    }
    copiarTxt(out->fala, sizeof out->fala, "Titulo nao encontrado no catalogo atual.");
    SenseBloco *bt = &out->blocos[out->nBlocos++];
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, "Titulo nao encontrado no catalogo atual");
    copiarTxt(bt->corpo, sizeof bt->corpo,
              "Esse nome nao apareceu no catalogo carregado agora. Tente pelo titulo original ou busque por genero.");
    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG2);
    return;
  }

  if (ehPerguntaNuvio) {
    const SenseKbItem *melhor = &SENSE_KB[sizeof SENSE_KB / sizeof *SENSE_KB - 1];
    int melhorPts = -1;
    for (size_t k = 0; k < sizeof SENSE_KB / sizeof *SENSE_KB; k++) {
      int pts = 0;
      for (int w = 0; w < 8 && SENSE_KB[k].chaves[w]; w++)
        if (temSubstr(norm, SENSE_KB[k].chaves[w])) pts++;
      if (pts > melhorPts) { melhorPts = pts; melhor = &SENSE_KB[k]; }
    }
    copiarTxt(out->intencao, sizeof out->intencao, "responder_nuvio");
    copiarTxt(out->fala, sizeof out->fala, melhor->titulo);

    SenseBloco *bt = &out->blocos[out->nBlocos++];
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, melhor->titulo);
    copiarTxt(bt->corpo, sizeof bt->corpo, melhor->corpo);

    SenseBloco *bf = &out->blocos[out->nBlocos++];
    bf->tipo = SENSE_B_FICHA;
    copiarTxt(bf->cabecalho, sizeof bf->cabecalho, "Resumo pratico");
    for (int f = 0; f < 4 && melhor->fatos[f][0]; f++)
      adicionarFato(bf, melhor->fatos[f][0], melhor->fatos[f][1]);

    for (int s = 0; s < 3 && melhor->sug[s]; s++)
      adicionarSugestao(out, melhor->sug[s]);
    return;
  }

  // Fallback padrao: busca inteligente no catalogo
  copiarTxt(out->intencao, sizeof out->intencao, "buscar");
  SenseBloco *bt = &out->blocos[out->nBlocos++];
  bt->tipo = SENSE_B_TITULOS;
  copiarTxt(bt->cabecalho, sizeof bt->cabecalho, "Sugestoes no seu catalogo");
  bt->nTitulos = buscarNoCatalogo(limpa, SENSE_TITULOS_MAX, soFilme, soSerie, soCurto, 1, bt->titulos);
  if (bt->nTitulos > 0) {
    snprintf(out->fala, sizeof out->fala, "%d opcoes encontradas para \"%s\".", bt->nTitulos, limpa);
    adicionarSugestao(out, "Criar lista com esses");
    adicionarSugestao(out, "Criar fileira na Home com esses");
    adicionarSugestao(out, "Comparar opcoes");
  } else {
    out->nBlocos = 1;
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, "Catalogo ainda carregando");
    copiarTxt(bt->corpo, sizeof bt->corpo,
              "Nao achei correspondencia exata ainda. Tente pedir um genero (acao, suspense, ficcao) ou pergunte algo sobre o Nuvio.");
    copiarTxt(out->fala, sizeof out->fala, "Nenhum titulo correspondente no catalogo agora.");
    adicionarSugestao(out, FT_SENSE_OV_SUG4);
    adicionarSugestao(out, FT_SENSE_OV_SUG5);
  }
}

// -------------------------------------------------- JSON response parser -----
static void enriquecerTituloDoCatalogo(SenseTitulo *st) {
  if (!st || !cat_indice_por_imdb || !cat_copiar_item) return;
  if (st->imdb[0]) {
    int idx = cat_indice_por_imdb(st->imdb);
    if (idx >= 0) {
      CatItem ci;
      if (cat_copiar_item(idx, &ci)) {
        st->catIndice = idx;
        if (!st->poster[0]) copiarTxt(st->poster, sizeof st->poster, ci.poster);
        if (!st->backdrop[0]) copiarTxt(st->backdrop, sizeof st->backdrop, ci.backdrop);
        if (!st->sinopse[0]) copiarTxt(st->sinopse, sizeof st->sinopse, ci.sinopse);
        return;
      }
    }
  }
  st->catIndice = -1;
}

static void lerArrayItens(const char *obj, const char *fimObj, SenseTitulo *dst, int *nOut, int max) {
  const char *arr = js_array(obj, fimObj, "itens");
  *nOut = 0;
  if (!arr) return;
  while (arr && *nOut < max) {
    const char *f = js_fim(arr);
    if (!f) break;
    SenseTitulo *t = &dst[*nOut];
    memset(t, 0, sizeof *t);
    t->catIndice = -1;
    js_texto(arr, f, "imdb", t->imdb, sizeof t->imdb);
    if (!t->imdb[0]) {
      long tm = (long)js_num(arr, f, "tmdb", 0);
      if (tm > 0) snprintf(t->imdb, sizeof t->imdb, "tmdb:%ld", tm);
    }
    js_texto(arr, f, "tipo", t->tipo, sizeof t->tipo);
    if (!t->tipo[0]) copiarTxt(t->tipo, sizeof t->tipo, "movie");
    js_texto(arr, f, "titulo", t->titulo, sizeof t->titulo);
    int ano = (int)js_num(arr, f, "ano", 0);
    if (ano > 1900 && ano < 2100) snprintf(t->ano, sizeof t->ano, "%d", ano);
    int nota = (int)js_num(arr, f, "nota", 0);
    if (nota > 0) snprintf(t->nota, sizeof t->nota, "%d%%", nota);
    js_texto(arr, f, "poster", t->poster, sizeof t->poster);
    js_texto(arr, f, "sinopse", t->sinopse, sizeof t->sinopse);
    enriquecerTituloDoCatalogo(t);
    if (t->titulo[0]) (*nOut)++;
    arr = js_prox(f);
  }
}

int senseacao_parsear_resposta(const char *json, size_t len, SenseResposta *out) {
  const char *fim, *b, *s;
  char tit[120], sub[160];
  (void)len;
  if (!json || !out) return 0;
  memset(out, 0, sizeof *out);
  fim = js_fim(json);
  if (!fim) return 0;

  if (!js_texto(json, fim, "intencao", out->intencao, sizeof out->intencao)) return 0;
  tit[0] = 0; sub[0] = 0;
  js_texto(json, fim, "titulo", tit, sizeof tit);
  js_texto(json, fim, "subtitulo", sub, sizeof sub);
  if (tit[0] && sub[0]) snprintf(out->fala, sizeof out->fala, "%.110s — %.150s", tit, sub);
  else copiarTxt(out->fala, sizeof out->fala, tit[0] ? tit : sub);

  b = js_array(json, fim, "blocos");
  while (b && out->nBlocos < SENSE_BLOCOS_MAX) {
    const char *bf = js_fim(b);
    char tipo[24] = "";
    SenseBloco *bl = &out->blocos[out->nBlocos];
    if (!bf) break;
    memset(bl, 0, sizeof *bl);
    if (js_texto(b, bf, "tipo", tipo, sizeof tipo)) {
      if (!strcmp(tipo, "texto")) {
        bl->tipo = SENSE_B_TEXTO;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "corpo", bl->corpo, sizeof bl->corpo);
        if (bl->corpo[0]) out->nBlocos++;
      } else if (!strcmp(tipo, "ficha")) {
        bl->tipo = SENSE_B_FICHA;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "sinopse", bl->corpo, sizeof bl->corpo);
        int ano = (int)js_num(b, bf, "ano", 0);
        if (ano > 1900) {
          char ys[12];
          snprintf(ys, sizeof ys, "%d", ano);
          adicionarFato(bl, "Ano", ys);
        }
        const char *fa = js_array(b, bf, "fatos");
        while (fa && bl->nFatos < SENSE_FATOS_MAX) {
          const char *ff = js_fim(fa);
          char fk[48] = "", fv[96] = "";
          if (!ff) break;
          if (js_texto(fa, ff, "k", fk, sizeof fk) && js_texto(fa, ff, "v", fv, sizeof fv))
            adicionarFato(bl, fk, fv);
          fa = js_prox(ff);
        }
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, 2);
        if (bl->cabecalho[0] || bl->nFatos > 0 || bl->corpo[0]) out->nBlocos++;
      } else if (!strcmp(tipo, "titulos")) {
        bl->tipo = SENSE_B_TITULOS;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "motivo", bl->corpo, sizeof bl->corpo);
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, SENSE_TITULOS_MAX);
        if (bl->nTitulos > 0) out->nBlocos++;
      } else if (!strcmp(tipo, "comparar")) {
        bl->tipo = SENSE_B_COMPARAR;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "veredito", bl->corpo, sizeof bl->corpo);
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, 3);
        if (bl->nTitulos >= 2) out->nBlocos++;
      } else if (!strcmp(tipo, "acao")) {
        char subtipo[24] = "";
        bl->tipo = SENSE_B_ACAO;
        js_texto(b, bf, "subtipo", subtipo, sizeof subtipo);
        if (!strcmp(subtipo, "lista")) bl->acaoTipo = SENSE_AC_CRIAR_LISTA;
        else if (!strcmp(subtipo, "lembrete")) bl->acaoTipo = SENSE_AC_CRIAR_LEMBRETE;
        else if (!strcmp(subtipo, "fileira")) bl->acaoTipo = SENSE_AC_CRIAR_FILEIRA;
        else if (!strcmp(subtipo, "ajuste")) bl->acaoTipo = SENSE_AC_MUDAR_AJUSTE;
        else if (!strcmp(subtipo, "diagnostico")) bl->acaoTipo = SENSE_AC_DIAGNOSTICAR;
        else if (!strcmp(subtipo, "central")) bl->acaoTipo = SENSE_AC_ABRIR_TELA;

        js_texto(b, bf, "nome", bl->acaoAlvo, sizeof bl->acaoAlvo);
        if (!strcmp(subtipo, "lembrete")) {
          js_texto(b, bf, "assunto", bl->acaoAlvo, sizeof bl->acaoAlvo);
          js_texto(b, bf, "horario", bl->acaoValor, sizeof bl->acaoValor);
        } else if (!strcmp(subtipo, "ajuste")) {
          js_texto(b, bf, "chave_ajuste", bl->acaoChave, sizeof bl->acaoChave);
          js_texto(b, bf, "valor", bl->acaoValor, sizeof bl->acaoValor);
        } else {
          js_texto(b, bf, "nome", bl->acaoChave, sizeof bl->acaoChave);
        }
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, SENSE_TITULOS_MAX);
        if (bl->acaoTipo != SENSE_AC_NENHUMA) out->nBlocos++;
      }
    }
    b = js_prox(bf);
  }

  s = js_array(json, fim, "sugestoes");
  while (s && out->nSugestoes < SENSE_SUGESTOES_MAX) {
    const char *sf = js_fim(s);
    char txt[80] = "";
    if (!sf) break;
    if (js_cadeia(s, txt, sizeof txt) && txt[0]) adicionarSugestao(out, txt);
    s = js_prox(sf);
  }

  return out->nBlocos > 0;
}

// -------------------------------------------- execucao imediata + Desfazer ----
static int blocoTravadoParaMutacao(SenseAcaoTipo t) {
  int p = perfis_ativo ? perfis_ativo() : 1;
  int trav = (perfil_ajustes_travados && perfil_ajustes_travados(p)) ? 1 : 0;
  int kids = (perfil_infantil_ativo && perfil_infantil_ativo()) ? 1 : 0;
  int seg = (seguro_perfil_ativo && seguro_perfil_ativo()) ? 1 : 0;
  if (t == SENSE_AC_MUDAR_AJUSTE) return trav || kids;
  if (t == SENSE_AC_CRIAR_FILEIRA || t == SENSE_AC_CRIAR_LISTA) return trav || seg;
  return 0;
}

int senseacao_executar_acao(SenseResposta *resp) {
  SenseBloco *ba = NULL;
  if (!resp) return 0;
  for (int i = 0; i < resp->nBlocos; i++) {
    if (resp->blocos[i].tipo == SENSE_B_ACAO) { ba = &resp->blocos[i]; break; }
  }
  if (!ba || ba->acaoTipo == SENSE_AC_NENHUMA || ba->acaoExecutada || ba->acaoBloqueada)
    return 0;

  if (blocoTravadoParaMutacao(ba->acaoTipo)) {
    ba->acaoBloqueada = 1;
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, FT_SENSE_OV_BLOQUEADO);
    return 0;
  }

  if (ba->acaoTipo == SENSE_AC_DIAGNOSTICAR) {
    copiarTxt(navPendente, sizeof navPendente, "diagnostico");
    ba->acaoExecutada = 1;
    return 1;
  }
  if (ba->acaoTipo == SENSE_AC_ABRIR_TELA) {
    copiarTxt(navPendente, sizeof navPendente, ba->acaoAlvo[0] ? ba->acaoAlvo : "central");
    ba->acaoExecutada = 1;
    return 1;
  }

  memset(&undoAtual, 0, sizeof undoAtual);
  undoAtual.geracao = resp->geracao;
  undoAtual.tipo = ba->acaoTipo;

  if (ba->acaoTipo == SENSE_AC_CRIAR_LISTA) {
    const char *nome = ba->acaoAlvo[0] ? ba->acaoAlvo : "Sense";
    int existeAntes = 0;
    if (sorg_n_categorias && sorg_categoria_id && sorg_categoria_nome_id) {
      int nc = sorg_n_categorias();
      for (int i = 0; i < nc; i++) {
        int id = sorg_categoria_id(i);
        const char *nm = sorg_categoria_nome_id(id);
        if (nm && !strcasecmp(nm, nome)) { existeAntes = id; break; }
      }
    }
    int cid = sorg_criar_categoria ? sorg_criar_categoria(nome) : 0;
    if (cid <= 0) return 0;

    undoAtual.ativa = 1;
    undoAtual.catId = existeAntes ? 0 : cid;

    // Adiciona titulos do bloco (ou do contexto recente) a lista criada
    SenseTitulo cands[SENSE_UNDO_ITEMS];
    int nC = 0;
    for (int i = 0; i < ba->nTitulos && nC < SENSE_UNDO_ITEMS; i++)
      cands[nC++] = ba->titulos[i];
    if (nC == 0) {
      for (int b = 0; b < resp->nBlocos && nC < SENSE_UNDO_ITEMS; b++) {
        if (resp->blocos[b].tipo == SENSE_B_TITULOS)
          for (int i = 0; i < resp->blocos[b].nTitulos && nC < SENSE_UNDO_ITEMS; i++)
            cands[nC++] = resp->blocos[b].titulos[i];
      }
    }

    int addCount = 0;
    for (int i = 0; i < nC && undoAtual.nSalvos < SENSE_UNDO_ITEMS; i++) {
      CatItem ci;
      int idx = (cands[i].catIndice >= 0) ? cands[i].catIndice
        : (cat_indice_por_imdb && cands[i].imdb[0] ? cat_indice_por_imdb(cands[i].imdb) : -1);
      memset(&ci, 0, sizeof ci);
      if (idx >= 0 && cat_copiar_item && cat_copiar_item(idx, &ci)) {
        // usa item completo do catalogo
      } else if (cands[i].imdb[0] && cands[i].titulo[0]) {
        copiarTxt(ci.imdb, sizeof ci.imdb, cands[i].imdb);
        copiarTxt(ci.tipo, sizeof ci.tipo, cands[i].tipo[0] ? cands[i].tipo : "movie");
        copiarTxt(ci.titulo, sizeof ci.titulo, cands[i].titulo);
        copiarTxt(ci.poster, sizeof ci.poster, cands[i].poster);
      } else {
        continue;
      }

      int eraS = salvos_tem ? salvos_tem(ci.imdb) : 0;
      int prevCat = sorg_categoria_de ? sorg_categoria_de(ci.imdb) : 0;
      if (salvos_definir) salvos_definir(&ci, 1);
      if (sorg_mover) sorg_mover(ci.imdb, cid);
      copiarTxt(undoAtual.salvos[undoAtual.nSalvos].imdb,
                sizeof undoAtual.salvos[0].imdb, ci.imdb);
      copiarTxt(undoAtual.salvos[undoAtual.nSalvos].titulo,
                sizeof undoAtual.salvos[0].titulo, ci.titulo);
      undoAtual.salvos[undoAtual.nSalvos].eraSalvo = eraS;
      undoAtual.salvos[undoAtual.nSalvos].prevCatId = prevCat;
      undoAtual.nSalvos++;
      addCount++;
    }

    ba->acaoExecutada = 1;
    snprintf(ba->acaoResumo, sizeof ba->acaoResumo,
             addCount > 0 ? "Categoria '%s' ativa com %d titulos." : "Categoria '%s' criada em Salvos.",
             nome, addCount);
    resp->temUndo = 1;
    resp->undoDisponivel = 1;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  if (ba->acaoTipo == SENSE_AC_CRIAR_LEMBRETE) {
    const char *titulo = ba->acaoAlvo[0] ? ba->acaoAlvo : "Sessao Sense";
    char hhmm[16];
    time_t ini = 0, fim = 0;
    if (ba->acaoChave[0] && isdigit((unsigned char)ba->acaoChave[0])) {
      ini = (time_t)strtoll(ba->acaoChave, NULL, 10);
      fim = ini + 3600;
      copiarTxt(hhmm, sizeof hhmm, ba->acaoValor[0] ? ba->acaoValor : "21:00");
    } else {
      char normH[64];
      dobrarAscii(ba->acaoValor, normH, sizeof normH);
      calcularHorarioLembrete(normH, &ini, &fim, hhmm, sizeof hhmm);
    }

    copiarTxt(undoAtual.lemCanal, sizeof undoAtual.lemCanal, "sense_usr");
    copiarTxt(undoAtual.lemNome, sizeof undoAtual.lemNome, "Nuvio Sense");
    copiarTxt(undoAtual.lemTitulo, sizeof undoAtual.lemTitulo, titulo);
    undoAtual.lemIni = ini;
    undoAtual.lemFim = fim;

    int ok = lembrete_alternar("sense_usr", "Nuvio Sense", titulo, "", ini, fim);
    if (ok < 0) return 0;
    // Se ja existia identico e alternou para desligado, alterna mais uma vez para ligar
    if (ok == 0) {
      ok = lembrete_alternar("sense_usr", "Nuvio Sense", titulo, "", ini, fim);
      if (ok != 1) return 0;
    }

    if (ba->nTitulos > 0 && ba->titulos[0].imdb[0] &&
        agenda_pode_lembrar && agenda_lembrete && agenda_alternar_lembrete &&
        agenda_pode_lembrar(ba->titulos[0].imdb) && !agenda_lembrete(ba->titulos[0].imdb)) {
      if (agenda_alternar_lembrete(ba->titulos[0].imdb)) {
        copiarTxt(undoAtual.agendaImdb, sizeof undoAtual.agendaImdb, ba->titulos[0].imdb);
        undoAtual.agendaAlternou = 1;
      }
    }

    undoAtual.ativa = 1;
    ba->acaoExecutada = 1;
    snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "Lembrete '%.90s' marcado para %.12s.", titulo, hhmm);
    if (glem_aviso_curto) glem_aviso_curto(ba->acaoResumo);

    resp->temUndo = 1;
    resp->undoDisponivel = 1;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  if (ba->acaoTipo == SENSE_AC_CRIAR_FILEIRA) {
    const char *nome = ba->acaoAlvo[0] ? ba->acaoAlvo : "Selecao Sense";
    FarolUsrItem items[FAROL_USR_FIL_ITENS];
    int ni = 0;
    memset(items, 0, sizeof items);

    for (int i = 0; i < ba->nTitulos && ni < FAROL_USR_FIL_ITENS; i++) {
      if (!ba->titulos[i].imdb[0] || !ba->titulos[i].titulo[0]) continue;
      copiarTxt(items[ni].imdb, sizeof items[0].imdb, ba->titulos[i].imdb);
      copiarTxt(items[ni].tipo, sizeof items[0].tipo, ba->titulos[i].tipo[0] ? ba->titulos[i].tipo : "movie");
      copiarTxt(items[ni].titulo, sizeof items[0].titulo, ba->titulos[i].titulo);
      copiarTxt(items[ni].poster, sizeof items[0].poster, ba->titulos[i].poster);
      copiarTxt(items[ni].backdrop, sizeof items[0].backdrop, ba->titulos[i].backdrop);
      ni++;
    }
    if (ni < 4) {
      SenseTitulo extra[FAROL_USR_FIL_ITENS];
      int ne = buscarNoCatalogo(nome, FAROL_USR_FIL_ITENS, 0, 0, 0, 1, extra);
      for (int i = 0; i < ne && ni < FAROL_USR_FIL_ITENS; i++) {
        int dup = 0;
        for (int k = 0; k < ni; k++)
          if (!strcmp(items[k].imdb, extra[i].imdb)) { dup = 1; break; }
        if (dup) continue;
        copiarTxt(items[ni].imdb, sizeof items[0].imdb, extra[i].imdb);
        copiarTxt(items[ni].tipo, sizeof items[0].tipo, extra[i].tipo);
        copiarTxt(items[ni].titulo, sizeof items[0].titulo, extra[i].titulo);
        copiarTxt(items[ni].poster, sizeof items[0].poster, extra[i].poster);
        copiarTxt(items[ni].backdrop, sizeof items[0].backdrop, extra[i].backdrop);
        ni++;
      }
    }

    if (ni < 1 || !farol_fileira_usuario_criar) return 0;
    char chave[32] = "";
    if (!farol_fileira_usuario_criar(nome, items, ni, chave, sizeof chave)) return 0;

    undoAtual.ativa = 1;
    copiarTxt(undoAtual.fileiraChave, sizeof undoAtual.fileiraChave, chave);
    ba->acaoExecutada = 1;
    copiarTxt(ba->acaoUndoId, sizeof ba->acaoUndoId, chave);
    snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "Fileira '%.90s' fixada na Home (%d titulos).", nome, ni);
    resp->temUndo = 1;
    resp->undoDisponivel = 1;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  if (ba->acaoTipo == SENSE_AC_MUDAR_AJUSTE) {
    const char *chave = ba->acaoChave[0] ? ba->acaoChave : "dolbyVision";
    if (!ajustes_rapido_op) return 0;
    int op = ajustes_rapido_op(chave);
    if (op < 0) return 0;

    undoAtual.ajOp = op;
    copiarTxt(undoAtual.ajChave, sizeof undoAtual.ajChave, chave);

    if (op == AJ_RAPIDO_COR) {
      int prev = ajustes_rapido_cor_atual ? ajustes_rapido_cor_atual() : 0;
      int nc = ajustes_rapido_cor_n ? ajustes_rapido_cor_n() : 0;
      int alvoIdx = (prev + 1 < nc) ? prev + 1 : 0;
      if (ba->acaoAlvo[0] && ajustes_rapido_cor_nome && nc > 0) {
        char normA[32];
        dobrarAscii(ba->acaoAlvo, normA, sizeof normA);
        for (int i = 0; i < nc; i++) {
          char ncNom[48];
          dobrarAscii(ajustes_rapido_cor_nome(i), ncNom, sizeof ncNom);
          if (strstr(ncNom, normA)) { alvoIdx = i; break; }
        }
      }
      if (!ajustes_rapido_cor_definir || !ajustes_rapido_cor_definir(alvoIdx)) return 0;
      undoAtual.ativa = 1;
      undoAtual.ajPrevCor = prev;
      ba->acaoExecutada = 1;
      snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "Cor alterada para %s.",
               ajustes_rapido_cor_nome ? ajustes_rapido_cor_nome(alvoIdx) : "nova cor");
    } else {
      const char *rot = ajustes_rapido_rotulo ? ajustes_rapido_rotulo(op) : chave;
      int lig = ajustes_rapido_ligado ? ajustes_rapido_ligado(op) : -1;
      int querDesligar = temSubstr(ba->acaoValor, "deslig");
      int passos = 0;
      if (lig >= 0) {
        int desejado = querDesligar ? 0 : 1;
        if (lig != desejado && ajustes_rapido_passo && ajustes_rapido_passo(op, 1))
          passos = 1;
      } else if (ajustes_rapido_passo) {
        if (ajustes_rapido_passo(op, 1)) passos = 1;
      }
      if (passos > 0) {
        undoAtual.ativa = 1;
        undoAtual.ajPassosAplicados = passos;
      }
      ba->acaoExecutada = 1;
      const char *valNow = ajustes_rapido_valor ? ajustes_rapido_valor(op) : "";
      snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "%s: %s.", rot ? rot : chave, valNow ? valNow : "atualizado");
      resp->temUndo = passos > 0;
      resp->undoDisponivel = passos > 0;
      resp->undoDesfeito = 0;
      copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
      return 1;
    }

    resp->temUndo = undoAtual.ativa;
    resp->undoDisponivel = undoAtual.ativa;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  return 0;
}

int senseacao_desfazer(void) {
  int rev = 0;
  SenseUndoState u;

  pthread_mutex_lock(&trava);
  if (!undoAtual.ativa) { pthread_mutex_unlock(&trava); return 0; }
  u = undoAtual;
  undoAtual.ativa = 0;
  pthread_mutex_unlock(&trava);

  if (u.tipo == SENSE_AC_CRIAR_LISTA) {
    for (int i = 0; i < u.nSalvos; i++) {
      if (sorg_mover) sorg_mover(u.salvos[i].imdb, u.salvos[i].prevCatId);
      if (!u.salvos[i].eraSalvo && salvos_definir) {
        CatItem ci;
        memset(&ci, 0, sizeof ci);
        copiarTxt(ci.imdb, sizeof ci.imdb, u.salvos[i].imdb);
        copiarTxt(ci.titulo, sizeof ci.titulo, u.salvos[i].titulo);
        salvos_definir(&ci, 0);
      }
    }
    if (u.catId > 0 && sorg_excluir_categoria) sorg_excluir_categoria(u.catId);
    rev = 1;
  } else if (u.tipo == SENSE_AC_CRIAR_LEMBRETE) {
    if (lembrete_achar(u.lemCanal, u.lemIni, u.lemTitulo) >= 0)
      lembrete_alternar(u.lemCanal, u.lemNome, u.lemTitulo, "", u.lemIni, u.lemFim);
    if (u.agendaAlternou && u.agendaImdb[0] && agenda_alternar_lembrete &&
        agenda_lembrete && agenda_lembrete(u.agendaImdb))
      agenda_alternar_lembrete(u.agendaImdb);
    rev = 1;
  } else if (u.tipo == SENSE_AC_CRIAR_FILEIRA) {
    if (u.fileiraChave[0] && farol_fileira_usuario_remover)
      rev = farol_fileira_usuario_remover(u.fileiraChave);
  } else if (u.tipo == SENSE_AC_MUDAR_AJUSTE) {
    if (u.ajOp == AJ_RAPIDO_COR) {
      if (ajustes_rapido_cor_definir && u.ajPrevCor >= 0)
        rev = ajustes_rapido_cor_definir(u.ajPrevCor);
    } else if (u.ajPassosAplicados > 0 && ajustes_rapido_passo) {
      for (int k = 0; k < u.ajPassosAplicados; k++)
        ajustes_rapido_passo(u.ajOp, -1);
      rev = 1;
    }
  }

  if (rev) {
    pthread_mutex_lock(&trava);
    respAtual.undoDesfeito = 1;
    respAtual.undoDisponivel = 0;
    for (int i = 0; i < respAtual.nBlocos; i++) {
      if (respAtual.blocos[i].tipo == SENSE_B_ACAO) {
        respAtual.blocos[i].acaoDesfeita = 1;
        copiarTxt(respAtual.blocos[i].acaoResumo, sizeof respAtual.blocos[i].acaoResumo,
                  "Alteracao revertida nesta TV.");
      }
    }
    pthread_mutex_unlock(&trava);
  }
  return rev;
}

// -------------------------------------------------- worker HTTP + lifecycle --
static int jobCancelado(SenseJob *j) {
  int sim;
  pthread_mutex_lock(&trava);
  sim = j->cancelar || j->gen != geracaoAtual;
  pthread_mutex_unlock(&trava);
  return sim;
}

static int jobParar(void *u) {
  SenseJob *j = (SenseJob *)u;
  return jobCancelado(j) || agoraMs() >= j->fimMs;
}

static void limparJob(SenseJob *j) {
  if (!j) return;
  if (j->corpo) { memset(j->corpo, 0, j->nCorpo); free(j->corpo); }
  memset(j->aut, 0, sizeof j->aut);
  memset(j->via, 0, sizeof j->via);
  memset(j->perfil, 0, sizeof j->perfil);
  free(j);
}

static void *executarAssistente(void *u) {
  SenseJob *j = (SenseJob *)u;
  const char *cab[5];
  int nc = 0, http = 0, cancelado = 0, okServ = 0;
  char *respCorpo = NULL;
  size_t respLen = 0;
  SenseResposta parsed;

  if (jobCancelado(j)) cancelado = 1;

  if (!cancelado && j->url[0] && j->consentiu && !j->infantil) {
    char aut[2048] = "", via[128] = "", prof[64] = "";
    int temAuth = 0;
    if (recomenda_cabecalhos) {
      RedePararEstado prev = rede_parar_trocar(jobParar, j);
      temAuth = recomenda_cabecalhos(cab, aut, sizeof aut, via, sizeof via, prof, sizeof prof);
      rede_parar_trocar(prev.parar, prev.usuario);
    }
    if (!jobCancelado(j) && temAuth) {
      long long rest = j->fimMs - agoraMs();
      if (rest > 200) {
        if (aut[0]) cab[nc++] = aut;
        if (via[0]) cab[nc++] = via;
        if (prof[0]) cab[nc++] = prof;
        cab[nc++] = "Content-Type: application/json";
        cab[nc] = NULL;

        RedePedido req;
        RedeResposta res;
        memset(&req, 0, sizeof req);
        memset(&res, 0, sizeof res);
        req.metodo = "POST";
        req.url = j->url;
        req.cabecalhos = cab;
        req.corpo = j->corpo;
        req.n_corpo = j->nCorpo;
        req.prazo_ms = (unsigned)rest;
        req.max_bytes = SENSE_HTTP_MAX;
        req.max_cabecalhos = 8192;
        req.parar = jobParar;
        req.parar_usuario = j;

        rede_pedir(&req, &res);
        http = res.status;
        if (!jobCancelado(j) && res.erro == REDE_OK && http == 200 && res.corpo && res.n_corpo > 0) {
          respCorpo = res.corpo;
          respLen = res.n_corpo;
          res.corpo = NULL;
        }
        rede_resposta_limpar(&res);
      }
    }
  }

  if (!cancelado && respCorpo && senseacao_parsear_resposta(respCorpo, respLen, &parsed)) {
    parsed.usouServidor = 1;
    okServ = 1;
  }
  free(respCorpo);

  if (!cancelado && http == 401 && trakt_http_recusada) trakt_http_recusada();

  pthread_mutex_lock(&trava);
  if (jobAtual == j) jobAtual = NULL;
  if (j->gen == geracaoAtual && !j->cancelar) {
    respAtual = okServ ? parsed : j->preLocal;
    respAtual.geracao = j->gen;
    estadoAtual = SENSE_EST_PRONTO;
  }
  pthread_mutex_unlock(&trava);

  limparJob(j);
  return NULL;
}

static size_t jsonEscapar(const char *s, char *dst, size_t cap) {
  size_t w = 0;
  if (!dst || cap < 3) return 0;
  dst[w++] = '"';
  if (s) {
    for (size_t i = 0; s[i] && w + 8 < cap; i++) {
      unsigned char c = (unsigned char)s[i];
      if (c == '"' || c == '\\') { dst[w++] = '\\'; dst[w++] = (char)c; }
      else if (c < 0x20) { dst[w++] = ' '; }
      else dst[w++] = (char)c;
    }
  }
  dst[w++] = '"';
  dst[w] = 0;
  return w;
}

void senseacao_iniciar(void) {
  pthread_mutex_lock(&trava);
  estadoAtual = SENSE_EST_LIVRE;
  memset(&respAtual, 0, sizeof respAtual);
  memset(&undoAtual, 0, sizeof undoAtual);
  navPendente[0] = 0;
  acaoExecutadaGen = 0;
  pthread_mutex_unlock(&trava);
}

void senseacao_encerrar(void) {
  pthread_t t;
  int juntar = 0;

  pthread_mutex_lock(&trava);
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  estadoAtual = SENSE_EST_LIVRE;
  juntar = fioVivo;
  t = fioAtual;
  fioVivo = 0;
  pthread_mutex_unlock(&trava);

  if (juntar) pthread_join(t, NULL);
}

void senseacao_cancelar(void) {
  pthread_mutex_lock(&trava);
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  estadoAtual = SENSE_EST_LIVRE;
  pthread_mutex_unlock(&trava);
}

void senseacao_limpar(void) {
  senseacao_cancelar();
  pthread_mutex_lock(&trava);
  memset(&respAtual, 0, sizeof respAtual);
  navPendente[0] = 0;
  pthread_mutex_unlock(&trava);
}

uint64_t senseacao_pedir(const char *frase) {
  char limpa[SENSE_FRASE_MAX];
  int off, inf, seg, cons;
  char baseUrl[440] = "", escFrase[520], escIdioma[32], escTela[48];
  char corpoJson[1024];
  SenseResposta preLocal;
  uint64_t gen;

  limparTextoSimples(frase, limpa, sizeof limpa);
  if (!limpa[0]) return 0;

  senseacao_resolver_local(limpa, &preLocal);

  off = (testeRedeOff >= 0) ? testeRedeOff : (rede_saude_offline ? rede_saude_offline() : 0);
  inf = (perfil_infantil_ativo && perfil_infantil_ativo()) ? 1 : 0;
  seg = (seguro_perfil_ativo && seguro_perfil_ativo()) ? 1 : 0;
  cons = (farolconsent_estado && farolconsent_estado() == FAROL_CONSENT_SIM) ? 1 : 0;

  if (!off && cons && !inf && !seg && nv_rec_url_copiar) {
    nv_rec_url_copiar(baseUrl, sizeof baseUrl);
    size_t nb = strlen(baseUrl);
    while (nb > 0 && baseUrl[nb - 1] == '/') baseUrl[--nb] = 0;
  }

  // Sem rede / sem consentimento / infantil: entrega na hora sem spawn de fio
  if (!baseUrl[0]) {
    pthread_mutex_lock(&trava);
    geracaoAtual++;
    if (jobAtual) jobAtual->cancelar = 1;
    gen = geracaoAtual;
    respAtual = preLocal;
    respAtual.geracao = gen;
    estadoAtual = SENSE_EST_PRONTO;
    acaoExecutadaGen = 0;
    pthread_mutex_unlock(&trava);
    return gen;
  }

  const char *idi = (ajustes_tmdb_idioma && ajustes_tmdb_idioma()) ? ajustes_tmdb_idioma() : "pt-BR";
  const char *tel = (app_tela_nome && app_tela_nome()) ? app_tela_nome() : "home";
  jsonEscapar(limpa, escFrase, sizeof escFrase);
  jsonEscapar(idi, escIdioma, sizeof escIdioma);
  jsonEscapar(tel, escTela, sizeof escTela);
  int cw = snprintf(corpoJson, sizeof corpoJson,
                    "{\"frase\":%s,\"idioma\":%s,\"tela\":%s,\"infantil\":%s,\"privado\":%s,\"consentiu\":%s}",
                    escFrase, escIdioma, escTela,
                    inf ? "true" : "false", seg ? "true" : "false", cons ? "true" : "false");
  if (cw <= 0 || (size_t)cw >= sizeof corpoJson) return 0;

  SenseJob *j = calloc(1, sizeof *j);
  if (!j) return 0;
  j->corpo = malloc((size_t)cw + 1);
  if (!j->corpo) { free(j); return 0; }
  memcpy(j->corpo, corpoJson, (size_t)cw + 1);
  j->nCorpo = (size_t)cw;
  copiarTxt(j->frase, sizeof j->frase, limpa);
  snprintf(j->url, sizeof j->url, "%s/v1/farol/assistente", baseUrl);
  j->infantil = inf;
  j->consentiu = cons;
  j->prazoMs = SENSE_PRAZO_MS;
  j->fimMs = agoraMs() + (long long)j->prazoMs;
  j->preLocal = preLocal;

  pthread_t oldT;
  int joinOld = 0;
  pthread_mutex_lock(&trava);
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  gen = geracaoAtual;
  j->gen = gen;
  jobAtual = j;
  estadoAtual = SENSE_EST_PENSANDO;
  acaoExecutadaGen = 0;
  if (fioVivo) { oldT = fioAtual; joinOld = 1; fioVivo = 0; }
  pthread_mutex_unlock(&trava);

  if (joinOld) pthread_join(oldT, NULL);

  pthread_attr_t attr;
  int attrOk = pthread_attr_init(&attr) == 0;
  if (attrOk) pthread_attr_setstacksize(&attr, 512u * 1024u);
  if (pthread_create(&fioAtual, attrOk ? &attr : NULL, executarAssistente, j) != 0) {
    if (attrOk) pthread_attr_destroy(&attr);
    pthread_mutex_lock(&trava);
    if (jobAtual == j) jobAtual = NULL;
    if (gen == geracaoAtual) {
      respAtual = preLocal;
      respAtual.geracao = gen;
      estadoAtual = SENSE_EST_PRONTO;
    }
    pthread_mutex_unlock(&trava);
    limparJob(j);
    return gen;
  }
  if (attrOk) pthread_attr_destroy(&attr);

  pthread_mutex_lock(&trava);
  fioVivo = 1;
  pthread_mutex_unlock(&trava);
  return gen;
}

SenseEstado senseacao_estado(SenseResposta *out) {
  SenseEstado st;
  SenseResposta tmp;
  int executar = 0;

  pthread_mutex_lock(&trava);
  st = estadoAtual;
  if (st == SENSE_EST_PRONTO) {
    tmp = respAtual;
    if (!acaoExecutadaGen) {
      acaoExecutadaGen = 1;
      executar = 1;
    }
  }
  pthread_mutex_unlock(&trava);

  if (executar) {
    senseacao_executar_acao(&tmp);
    registrarContextoTitulos(&tmp);
    pthread_mutex_lock(&trava);
    if (respAtual.geracao == tmp.geracao) respAtual = tmp;
    else tmp = respAtual;
    pthread_mutex_unlock(&trava);
  }

  if (out) {
    if (st == SENSE_EST_PRONTO) *out = tmp;
    else memset(out, 0, sizeof *out);
  }
  return st;
}

int senseacao_consumir_navegacao(char *destinoOut, size_t cap) {
  int ok = 0;
  if (destinoOut && cap) destinoOut[0] = 0;
  pthread_mutex_lock(&trava);
  if (navPendente[0]) {
    if (destinoOut && cap) copiarTxt(destinoOut, cap, navPendente);
    navPendente[0] = 0;
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int senseacao_titulos_ctx(SenseTitulo *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nLastTitulos && n < max; i++) out[n++] = lastTitulos[i];
  pthread_mutex_unlock(&trava);
  return n;
}

void senseacao_teste_rede_desligada(int off) { testeRedeOff = off; }
void senseacao_teste_relogio(long long (*fn)(void)) { testeRelogioFn = fn; }
