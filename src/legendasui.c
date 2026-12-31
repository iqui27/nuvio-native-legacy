// Subtitle selector and second subtitle drawing. See legendasui.h.
#include "legendasui.h"
#include "legfontes.h"
#include "legenda2.h"
#include "legenda.h"
#include "faixas.h"
#include "idioma.h"
#include "linguas.h"
#include "player.h"
#include "plrui.h"
#include "plrilha.h"
#include "nv_tokens.h"
#include "text.h"
#include "ajustes.h"
#include "rede.h"
#include "escala.h"
#include "catalogo.h"
#include "legauto.h"
#include "ialegtrad_base.h"
#include "ialegtrad.h"
#include "video.h"
#include "tbburn.h"
#include "ponteiro.h"
#include "ctxmenu.h"
#include "anim.h"
#include "focovivo.h"
#include "plracao.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "bidi.h"
#include "layout.h"
#include "folhaplr.h"
#include "streams.h"
#include <math.h>

// --- identity -------------------------------------------------------------------
// FNV-1a 64 over the fields that identify a candidate within one media session.
// The addon URL takes part (it is what tells two files of the same provider
// apart) but only as hash input: the result is opaque and never reversible to
// the URL, so it can be logged/handed to AutoSync safely.
static unsigned long long fnv(unsigned long long h, const char *s) {
  for (; s && *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; }
  h ^= 0x1f; h *= 1099511628211ULL;   // field separator
  return h;
}
static void hexId(char tipo, unsigned long long h, char out[24]) {
  snprintf(out, 24, "%c%016llx", tipo, h);
}
void legendasui_id_embutida(const VideoFaixa *f, char out[24]) {
  char n[16];
  // The TV's track number: stable for one media session, unlike the list
  // index (tracks can be re-listed after the MKV probe) and unlike the
  // language (the LG reports "(null)" until the probe fills it).
  snprintf(n, sizeof n, "%d", f ? f->numero : -1);
  hexId('e', fnv(14695981039346656037ULL, n), out);
}
void legendasui_id_addon(const Legenda *l, char out[24]) {
  unsigned long long h = 14695981039346656037ULL;
  h = fnv(h, l ? l->provedor : "");
  h = fnv(h, l ? l->url : "");
  hexId('a', h, out);
}

// Format only when it is actually known: the Matroska CodecID, or the file
// extension in the release name / URL path. Never guessed from the provider.
static void formatoDaExtensao(const char *s, char out[8]) {
  const char *fim, *p;
  char ext[8];
  size_t n, i;
  out[0] = 0;
  if (!s || !*s) return;
  fim = s + strcspn(s, "?#");
  for (p = fim; p > s && p[-1] != '.' && p[-1] != '/'; p--) {}
  if (p == s || p[-1] != '.') return;
  n = (size_t)(fim - p);
  if (n == 0 || n >= sizeof ext) return;
  for (i = 0; i < n; i++) ext[i] = (char)tolower((unsigned char)p[i]);
  ext[n] = 0;
  if (!strcmp(ext, "srt")) snprintf(out, 8, "SRT");
  else if (!strcmp(ext, "vtt")) snprintf(out, 8, "VTT");
  else if (!strcmp(ext, "ass") || !strcmp(ext, "ssa")) snprintf(out, 8, "ASS");
}
static void formatoDoCodec(const char *c, char out[8]) {
  out[0] = 0;
  if (!c || !*c) return;
  if (!strncmp(c, "S_TEXT/ASS", 10) || !strncmp(c, "S_TEXT/SSA", 10)) snprintf(out, 8, "ASS");
  else if (!strncmp(c, "S_TEXT/UTF8", 11)) snprintf(out, 8, "SRT");
  else if (!strncmp(c, "S_TEXT/WEBVTT", 13)) snprintf(out, 8, "VTT");
  else if (!strncmp(c, "S_HDMV/PGS", 10)) snprintf(out, 8, "PGS");
  else if (!strncmp(c, "S_VOBSUB", 8)) snprintf(out, 8, "VobSub");
}

int legendasui_montar(const VideoFaixa *const *emb, int nEmb,
                      const Legenda *add, int nAdd, LegUiCand *out, int max) {
  int n = 0, passo, i;
  // Dialogue tracks first, then signs/forced ones (the order faixas.c uses).
  for (passo = 0; passo < 2; passo++)
    for (i = 0; i < nEmb && n < max; i++) {
      const VideoFaixa *f = emb[i];
      LegUiCand *c;
      if (!f || (f->letreiro ? 1 : 0) != passo) continue;
      c = &out[n++];
      memset(c, 0, sizeof *c);
      legendasui_id_embutida(f, c->id);
      c->embutida = 1; c->indice = i; c->letreiro = f->letreiro;
      // #287: the kind from the track; a forced/signs flag without kind (a
      // platform that only knows the flag) reads as signs, as before.
      c->tipo = f->tipoLeg ? f->tipoLeg : f->letreiro ? LING_LEG_LETREIROS : LING_LEG_COMUM;
      snprintf(c->idioma, sizeof c->idioma, "%s", f->idioma);
      snprintf(c->rotulo, sizeof c->rotulo, "%s", f->rotulo);
      snprintf(c->nome, sizeof c->nome, "%s", f->nome);
      snprintf(c->codec, sizeof c->codec, "%s", f->codec);
      formatoDoCodec(f->codec, c->formato);
    }
  for (i = 0; i < nAdd && n < max; i++) {
    LegUiCand *c = &out[n++];
    memset(c, 0, sizeof *c);
    c->leg = add[i];
    legendasui_id_addon(&add[i], c->id);
    c->indice = i;
    if (ling_nome_sdh(add[i].arquivo) || ling_nome_sdh(add[i].rotulo)) c->tipo = LING_LEG_SDH;
    snprintf(c->idioma, sizeof c->idioma, "%s", add[i].idioma);
    snprintf(c->rotulo, sizeof c->rotulo, "%s", add[i].rotulo);
    snprintf(c->origem, sizeof c->origem, "%s", add[i].provedor);
    snprintf(c->arquivo, sizeof c->arquivo, "%s", add[i].arquivo);
    formatoDaExtensao(add[i].arquivo, c->formato);
    if (!c->formato[0]) formatoDaExtensao(add[i].url, c->formato);
  }
  // #287: a plain embedded track next to a forced one of the same language is
  // the full one. Saying so is what tells "Embutida" from "Embutida" apart.
  { int a, b;
    for (a = 0; a < n; a++) {
      if (!out[a].embutida || out[a].tipo != LING_LEG_COMUM) continue;
      for (b = 0; b < n; b++)
        if (out[b].embutida && (out[b].tipo == LING_LEG_FORCADA || out[b].tipo == LING_LEG_LETREIROS) &&
            out[a].idioma[0] && ling_casa(out[b].idioma, out[a].idioma) && ling_casa(out[a].idioma, out[b].idioma))
          out[a].completaPar = 1;
    }
  }
  return n;
}

const char *legendasui_tipo_rotulo(const LegUiCand *c) {
  if (!c) return NULL;
  if (!c->embutida) {
    const char *r = c->tipo == LING_LEG_SDH ? ling_tipo_legenda_rotulo(c->tipo) : NULL;
    return r ? i18n(r) : NULL;
  }
  if (c->tipo == LING_LEG_COMUM) return c->completaPar ? i18n("Legenda completa") : NULL;
  { const char *r = ling_tipo_legenda_rotulo(c->tipo); return r ? i18n(r) : NULL; }
}

int legendasui_cand_secundaria_ok(const LegUiCand *c) {
  return c && !c->embutida && strcmp(c->formato, "ASS") != 0;
}

// --- the live snapshot -------------------------------------------------------------
static LegUiCand cand[LEGUI_MAX_CAND];
static int nCand;

static int nEmbVivo(void) { int n = video_n_legenda(); return n > NV_FAIXA_MAX ? NV_FAIXA_MAX : n < 0 ? 0 : n; }
// montarLinhas roda todo quadro. A lista so e copiada e remontada quando muda:
// a versao da lista dos addons (addons_legendas_versao), o canal ao vivo ou as
// faixas embutidas (impressao dos campos que legendasui_montar le). Antes, cada
// quadro copiava ate LEG_MAX legendas (256 x 1,5 KB) e remontava tudo, como a
// aba de fontes e a de audio faziam antes de ler so o que mudou.
static Legenda capturaAdd[LEG_MAX];
static int capOk, capCanal, candSujo = 1, gruposSujos = 1;
static uint64_t capVersao;
static uint64_t capEmb;
static uint64_t capHash(uint64_t h, const char *s) { while (s && *s) h = (h ^ (unsigned char)*s++) * 1099511628211ull; return h * 1099511628211ull; }
static void capturar(void) {
  const VideoFaixa *emb[NV_FAIXA_MAX];
  int nE = nEmbVivo(), nA = 0, i, canal = player_id_canal()[0] != 0;
  uint64_t versao = canal ? 0 : addons_legendas_versao();
  uint64_t h = 1469598103934665603ull ^ (uint64_t)nE;
  for (i = 0; i < nE; i++) {
    const VideoFaixa *f = emb[i] = video_legenda(i);
#ifdef NV_TB_QUEIMA
    // Burned in (tbburn.h): every burnable ASS track is out of Main/Second.
    if (video_tpk_leg_oculta(i)) emb[i] = f = NULL;
#endif
    if (!f) { h = (h ^ 0xffu) * 1099511628211ull; continue; }
    h = (h ^ (uint64_t)(f->letreiro ? 1 : 0) ^ ((uint64_t)f->tipoLeg << 1) ^ ((uint64_t)(unsigned)f->numero << 8)) * 1099511628211ull;
    h = capHash(h, f->idioma); h = capHash(h, f->rotulo); h = capHash(h, f->nome); h = capHash(h, f->codec);
  }
  if (capOk && versao == capVersao && canal == capCanal && h == capEmb) return;
  // Live channels have no addon subtitles (faixas.c, tests/faixas_canal).
  if (!canal) nA = addons_legendas_copiar(capturaAdd, LEG_MAX, NULL, NULL);
#ifdef NV_PLAYER_DEBUG
  if (!canal && getenv("NUVIO_TESTE_LEGENDAS")) {   // exemplo para as capturas
    static const char *const X[9][3] = { { "eng", "OpenSubtitles", "Severance.S01E04.2160p.ATVP.WEB-DL.DV.HDR10.DDP5.1.Atmos.srt" }, { "eng", "OpenSubtitles", "Severance.S01E04.SDH.1080p.WEB.srt" }, { "eng", "SubDL", "Severance.S01E04.720p.HDTV.srt" }, { "por", "OpenSubtitles", "Severance.S01E04.WEB-DL.pt-BR.srt" }, { "por", "SubDL", "Severance.1x04.The.You.You.Are.srt" }, { "spa", "SubDL", "Severance.S01E04.LATAM.srt" }, { "spa", "OpenSubtitles", "Severance.S01E04.Castellano.srt" }, { "fre", "OpenSubtitles", "Severance.S01E04.VOSTFR.srt" }, { "ger", "SubDL", "Severance.S01E04.German.srt" } };
    for (nA = 0; nA < 9; nA++) { Legenda *l = &capturaAdd[nA]; memset(l, 0, sizeof *l); snprintf(l->idioma, sizeof l->idioma, "%s", X[nA][0]); snprintf(l->provedor, sizeof l->provedor, "%s", X[nA][1]); snprintf(l->arquivo, sizeof l->arquivo, "%s", X[nA][2]); snprintf(l->rotulo, sizeof l->rotulo, "%s", X[nA][0]); snprintf(l->url, sizeof l->url, "https://exemplo.invalid/%d.srt", nA); l->addonIndice = nA % 2; }
  }
#endif
  nCand = legendasui_montar(emb, nE, capturaAdd, nA, cand, LEGUI_MAX_CAND);
  capOk = 1; capVersao = versao; capCanal = canal; capEmb = h;
  candSujo = gruposSujos = 1;
}

static void idPrimario(char out[24]) {
  const char *x = faixas_legenda_externa_id();
  int i;
  out[0] = 0;
  if (x && x[0]) { snprintf(out, 24, "%s", x); return; }
  i = faixas_legenda_ativa();
  if (i >= 0 && i < nEmbVivo()) legendasui_id_embutida(video_legenda(i), out);
}

const char *legendasui_slot_identidade(int slot) {
  static char p[24];
  if (slot == 1) return legenda2_estado() == LEG2_ATIVA ? legenda2_identidade() : "";
  idPrimario(p);
  return p;
}

static const LegendasSyncProvider *sync;
static LegendasSyncProvider syncCopia;
void legendasui_definir_sync(const LegendasSyncProvider *p) {
  if (p) { syncCopia = *p; sync = &syncCopia; } else sync = NULL;
}

#ifndef NV_ADDONS_LEGENDAS_BUSCA_EXTERN
__attribute__((weak)) void addons_legendas_reiniciar(void) {}
__attribute__((weak)) int  addons_legendas_prontas(void) { return 1; }
#endif
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
__attribute__((weak)) const char *faixas_audio_resumo(void) { return ""; }
#endif
static const LegendasBuscaProvider *buscaProv;
static LegendasBuscaProvider buscaCopia;
static int buscaManualAtiva;
static uint64_t buscaManualVersao;
static Uint32 buscaManualEm;
void legendasui_definir_busca(const LegendasBuscaProvider *p) {
  if (p) { buscaCopia = *p; buscaProv = &buscaCopia; } else buscaProv = NULL;
}
static int buscaOnlineVisivel(void) { return !player_id_canal()[0]; }
static int buscaEmCurso(void) {
  if (!buscaOnlineVisivel()) return 0;
  if (buscaProv && buscaProv->buscando) return buscaProv->buscando(buscaProv->u) != 0;
  if (!buscaManualAtiva) return 0;
  if (addons_legendas_prontas() || (Uint32)(SDL_GetTicks() - buscaManualEm) >= 20000u) {
    buscaManualAtiva = 0;
    return 0;
  }
  return 1;
}
static void iniciarBuscaManual(void) {
  if (!buscaOnlineVisivel() || buscaEmCurso()) return;
  capOk = 0;
  if (buscaProv && buscaProv->buscar) {
    buscaProv->buscar(buscaProv->u);
    return;
  }
  buscaManualAtiva = 1;
  buscaManualVersao = addons_legendas_versao();
  buscaManualEm = SDL_GetTicks();
  addons_legendas_reiniciar();
}

// --- rows --------------------------------------------------------------------------
// LR_IDIOMA (06/11, dono): um GRUPO de idioma. OK abre as fontes daquele
// idioma (a lista "ver"), nunca escolhe uma direto.
// LR_IDIOMA slot 1 (06/11, dono): the SECOND subtitle's language in the
// Recommended view; it replaced the "Combinacao atual" pair row. OK opens its
// sources for the second, with Off on top.
// LR_QUEIMAR (owner 13/11): "Burn in", a row under Off (TorBox Pro only) that
// opens its list like a language row: LR_QSEG (On | Off) on top, then one
// LR_QFAIXA per burnable (embedded ASS) track of the file (`n` = its index).
// LR_MANTER_TEMP (2.1): keeps a temporary subtitle on.
typedef enum { LR_CAND, LR_NENHUMA, LR_MAIS, LR_SYNC, LR_ALVO, LR_ATRASO, LR_IDIOMA,
               LR_QUEIMAR, LR_QSEG, LR_QFAIXA, LR_MANTER_TEMP, LR_BUSCAR,
               LR_SEGUNDA, LR_ESTILO, LR_AUDIO, LR_TRAD, LR_TBASE } LuiTipo;

static const char *(*tradResumo)(void);
static void (*tradAbrir)(void);
static void (*tradAgendar)(void);
static void (*tradCancelar)(void);
void legendasui_definir_traducao(const char *(*resumo)(void), void (*abrir)(void), void (*agendar)(void), void (*cancelar)(void)) {
  tradResumo = resumo;
  tradAbrir = abrir;
  tradAgendar = agendar;
  tradCancelar = cancelar;
}
typedef struct {
  LuiTipo tipo;
  int slot, cand;
  char chave[96];
  char idioma[16];   // LR_IDIOMA: um codigo do grupo ("" = desconhecido)
  int n;             // LR_IDIOMA: quantas fontes
} LuiLinha;
#define LUI_MAX_LINHAS (LEGUI_MAX_CAND + 9)
static LuiLinha linhas[LUI_MAX_LINHAS];
static int nLinhasV;

static int mais, alvo, aberto;
static int menu, menuFoco, okPendente, okLongo;
static void abrirIdioma(const LuiLinha *l);
static Uint32 okDesde;
static char menuVolta[96], verIdioma[16];
static LuiLinha okLinha;
static LegUiCand okCand;
static LegUiCand menuCand; // snapshot: late addon responses cannot change the action
static int menuTipo, menuRecomendada;
static float menuT, menuFocoA[3];   // molas do dropdown (abertura e foco por linha)
static void abrirMenu(void);
static int menuTiraSecundaria(void);
// Language drilldown returns to the row that opened it.
static int ver, verQ;   // verQ: the drilldown is the Burn in list
static char verGrupo[96];
static char focoChave[96];
static int foco, rolagem, syncAcao;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueLegendas;
static float toqueLegendasOffset;
static int toqueLegendasRolar(const PonteiroRolagem *e) {
  if (!aberto || faixas_estilo_topo()) return 0;
  return toquerol_evento(&toqueLegendas, e);
}
#endif
static void rolagemZerar(void) {
  rolagem = 0;
#ifdef NV_TOUCH_UI
  toqueLegendasOffset = 0; toquerol_limpar(&toqueLegendas);
#endif
}
static char aviso[128];
static Uint32 avisoAte;

static const char *prefLinha(int slot) {
  const char *p = slot ? ling_legenda2() : ling_legenda();
  if (!p || !strcasecmp(p, "none")) return "";
  return p;
}

// Translated language name. Also part of the row key: the UI language cannot
// change while the player panel is open, so the key stays stable.
static const char *nomeIdioma(const char *cod) { return cod && cod[0] ? i18n(ling_nome(cod)) : "?"; }
static void linhaFixa(LuiTipo t, int slot, const char *chave) {
  if (nLinhasV >= LUI_MAX_LINHAS) return;
  linhas[nLinhasV].tipo = t; linhas[nLinhasV].slot = slot;
  linhas[nLinhasV].cand = -1;
  snprintf(linhas[nLinhasV].chave, sizeof linhas[nLinhasV].chave, "%s", chave);
  nLinhasV++;
}

static const char *estadoSync(int slot) {
  if (slot && legenda2_traduzida()) return NULL;
  const char *s = sync && sync->estado ? sync->estado(slot, sync->u) : NULL;
  return s && s[0] ? s : NULL;
}

// Reuse the automatic language/type and release rules, without changing the
// playback startup decision. The secondary action only considers drawable files.
static int recomendada(const char *pref, int secundaria) {
  const char *emb[LEGUI_MAX_CAND];
  int tipos[LEGUI_MAX_CAND], mapa[LEGUI_MAX_CAND], ne = 0, i, r;
  Legenda *add;
  int na = 0;
  if (!pref || !*pref || !strcasecmp(pref, "none") || !strcmp(pref, "forced")) return -1;
  if (!secundaria) {
    int fmts[LEGUI_MAX_CAND];
    for (i = 0; i < nCand; i++) if (cand[i].embutida) {
      emb[ne] = cand[i].idioma; tipos[ne] = cand[i].tipo; fmts[ne] = ling_formato_legenda(cand[i].codec); mapa[ne++] = i;
    }
    r = ling_legenda_auto_fmt2(pref, "", 0, ajustes_legenda_evitar_sdh(), emb, tipos, fmts, ne, 1, NULL, 0, 1);
    if (r >= 0) return mapa[r];
  }
  add = malloc(sizeof *add * LEG_MAX);
  if (!add) return -1;
  for (i = 0; i < nCand && na < LEG_MAX; i++)
    if (!cand[i].embutida && (!secundaria || legendasui_cand_secundaria_ok(&cand[i])) &&
        (!ajustes_legenda_evitar_sdh() || (cand[i].tipo != LING_LEG_SDH &&
         !ling_nome_sdh(cand[i].leg.arquivo) && !ling_nome_sdh(cand[i].leg.rotulo)))) {
      add[na] = cand[i].leg; mapa[na++] = i;
    }
  r = legauto_escolher(add, na, pref, legauto_midia(video_url_atual()), NULL, 0, 0);
  free(add);
  return r >= 0 ? mapa[r] : -1;
}

// montarLinhas roda TODO QUADRO (legendasui_corpo) e pedia a mesma decisao
// duas vezes — malloc de LEG_MAX legendas + ling/legauto — sempre com o
// mesmo resultado. Cache por assinatura dos candidatos (e das entradas que
// entram na decisao: preferencias, idiomas, tipos e a fonte atual).
static uint64_t recHashStr(uint64_t h, const char *s) { while (*s) h = h * 33u + (unsigned char)*s++; return h; }
static uint64_t candAssin;   // the candidates' part, recomputed only after capturar rebuilt them
static uint64_t recAssinatura(void) {
  uint64_t h = 5381u;
  int i;
  h = recHashStr(h, prefLinha(0)); h = recHashStr(h, prefLinha(1));
  h = recHashStr(h, legauto_midia(video_url_atual()));
  h = h * 33u + (uint64_t)(ajustes_legenda_evitar_sdh() ? 1 : 0);
  if (candSujo) {
    uint64_t c = (uint64_t)nCand;
    for (i = 0; i < nCand; i++) {
      c = c * 33u + (uint64_t)(cand[i].embutida ? 1 : 0) * 3u + (uint64_t)(cand[i].tipo + 1);
      c = recHashStr(c, cand[i].idioma); c = recHashStr(c, cand[i].id);
      if (!cand[i].embutida) {
        c = recHashStr(c, cand[i].leg.url); c = recHashStr(c, cand[i].leg.arquivo);
        c = recHashStr(c, cand[i].formato);
      }
    }
    candAssin = c; candSujo = 0;
  }
  return h * 33u + candAssin;
}

static int temIdioma(int slot) {
  const char *p = prefLinha(slot);
  return p[0] && strcmp(p, "forced") && strcmp(p, "*");
}


// A linha Traduzir lista as faixas de ingles que podem ser a base (#1538):
// embutidas primeiro, depois as dos addons, so quando a traducao ainda nao
// esta ativa. OK escolhe a faixa e abre a folha de traducao num toque so.
static int baseTraducaoOferecivel(void) {
  int disp;
  if (!tradAgendar || legenda2_traduzida() || player_id_canal()[0]) return 0;
  disp = ialegtrad_disponibilidade();
  return disp == IALEGTRAD_SEM_FAIXA || disp == IALEGTRAD_DISPONIVEL;
}

int legendasui_base_traducao_oferecida(void) {
  int idx[6];
  capturar();
  return baseTraducaoOferecivel() && ialegtrad_base_listar(cand, nCand, idx, 6) > 0;
}

static void linhasBaseTraducao(const char *prefixo) {
  int idx[6], n, i;
  if (!baseTraducaoOferecivel()) return;
  n = ialegtrad_base_listar(cand, nCand, idx, 6);
  for (i = 0; i < n; i++) {
    char k[96];
    snprintf(k, sizeof k, "%s%s", prefixo, cand[idx[i]].id);
    linhaFixa(LR_TBASE, 0, k);
    linhas[nLinhasV - 1].cand = idx[i];
  }
}

static void linhaCandidata(int i, int slot, const char *chave) {
  linhaFixa(LR_CAND, slot, chave);
  linhas[nLinhasV - 1].cand = i;
}

// --- grupos de idioma (06/11, dono) ------------------------------------------------
// A CHAVE do grupo e o nome do idioma (ling_nome): "en", "eng" e "en-US" sao o
// mesmo grupo; "pt" e "pt-BR" sao dois. Sem etiqueta, "und"/"mis"/"zxx" =
// Desconhecido ("").
static const char *chaveIdioma(const char *cod) {
  if (!cod || !cod[0] || !strcasecmp(cod, "und") || !strcasecmp(cod, "mis") || !strcasecmp(cod, "zxx")) return "";
  return i18n(ling_nome(cod));
}
static int mesmoGrupo(const char *a, const char *b) { return !strcmp(chaveIdioma(a), chaveIdioma(b)); }
static const char *nomeGrupo(const char *cod) {
  return chaveIdioma(cod)[0] ? nomeIdioma(cod) : i18n("Desconhecido");
}

typedef struct { char cod[16]; int n, nAdd, ordem, topo; uint64_t topoAssin; } LuiGrupo;
static LuiGrupo grupos[LEGUI_MAX_CAND];
static int nGruposV;
// Ordem da lista inteira: preferidos (na ordem), idiomas dos addons (mais
// resultados primeiro), Desconhecido, os outros so embutidos (pelo nome).
static int rankGrupo(const LuiGrupo *g) {
  if (!chaveIdioma(g->cod)[0]) return 3;
  for (int slot = 0; slot < 2; slot++)
    if (temIdioma(slot) && mesmoGrupo(g->cod, prefLinha(slot))) return slot;
  return g->nAdd ? 2 : 4;
}
static int cmpGrupo(const void *a, const void *b) {
  const LuiGrupo *x = a, *y = b;
  int rx = rankGrupo(x), ry = rankGrupo(y), c;
  if (rx != ry) return rx - ry;
  if (rx == 2 && x->nAdd != y->nAdd) return y->nAdd - x->nAdd;
  c = strcasecmp(nomeGrupo(x->cod), nomeGrupo(y->cod));
  return c ? c : x->ordem - y->ordem;
}
// Os grupos dependem dos candidatos, das duas preferencias (rankGrupo) e do
// idioma da interface (nomeGrupo ordena pelo nome traduzido): refeitos so
// quando um deles muda.
static void agrupar(void) {
  static char p0[64], p1[64];
  static const char *lingua;
  const char *desc = i18n("Desconhecido");
  int i, g;
  if (!gruposSujos && desc == lingua && !strcmp(p0, prefLinha(0)) && !strcmp(p1, prefLinha(1))) return;
  gruposSujos = 0; lingua = desc;
  snprintf(p0, sizeof p0, "%s", prefLinha(0)); snprintf(p1, sizeof p1, "%s", prefLinha(1));
  nGruposV = 0;
  for (i = 0; i < nCand; i++) {
    for (g = 0; g < nGruposV; g++) if (mesmoGrupo(grupos[g].cod, cand[i].idioma)) break;
    if (g == nGruposV) {
      memset(&grupos[g], 0, sizeof grupos[g]);
      snprintf(grupos[g].cod, sizeof grupos[g].cod, "%s", cand[i].idioma);
      grupos[g].ordem = nGruposV++;
    }
    grupos[g].n++;
    if (!cand[i].embutida) grupos[g].nAdd++;
  }
  qsort(grupos, (size_t)nGruposV, sizeof *grupos, cmpGrupo);
}
// #1306: filtra a folha Todas, sem descartar candidatos da busca ou da faixa ativa.
static int idiomaEmTodas(const char *cod) {
  if (ajustes_legendas_todas() || (!temIdioma(0) && !temIdioma(1))) return 1;
  if (!chaveIdioma(cod)[0]) return 0;
  for (int slot = 0; slot < 2; slot++)
    if (temIdioma(slot) && ling_casa(cod, prefLinha(slot))) return 1;
  return 0;
}
static void linhaIdiomaCod(const char *cod, int n, const char *prefixo, int slot) {
  char k[96];
  snprintf(k, sizeof k, "%sg|%s", prefixo, chaveIdioma(cod));
  linhaFixa(LR_IDIOMA, slot, k);
  snprintf(linhas[nLinhasV - 1].idioma, sizeof linhas[nLinhasV - 1].idioma, "%s", cod ? cod : "");
  linhas[nLinhasV - 1].n = n;
}
static void linhaIdioma(const LuiGrupo *g, const char *prefixo, int slot) { linhaIdiomaCod(g->cod, g->n, prefixo, slot); }
static LuiGrupo *grupoDe(const char *cod) {
  for (int g = 0; g < nGruposV; g++) if (mesmoGrupo(grupos[g].cod, cod)) return &grupos[g];
  return NULL;
}
static int cmpAddonOrdem(const void *a, const void *b) {
  const LegUiCand *x = &cand[*(const int *)a], *y = &cand[*(const int *)b];
  if (x->leg.addonIndice != y->leg.addonIndice) return x->leg.addonIndice - y->leg.addonIndice;
  return *(const int *)a - *(const int *)b;
}
// A fonte do topo de um idioma: a mesma regra da escolha automatica
// (embutida antes, ASS > texto > imagem; entre addons, legauto). Calculada so
// quando os candidatos ou o idioma mudam (montarLinhas roda todo quadro).
static int topoDoIdioma(const char *cod, int secundaria) {
  uint64_t h = recHashStr(recAssinatura(), chaveIdioma(cod)) * 33u + (uint64_t)(secundaria ? 1 : 0);
  // A folha da TV percorre varios idiomas por quadro. Um cache unico faria
  // a recomendacao de cada grupo expulsar a do anterior e copiar os addons.
  LuiGrupo *g = grupoDe(cod);
  if (g && g->topoAssin == h && h) return g->topo;
  int r = chaveIdioma(cod)[0] ? recomendada(cod, secundaria) : -1;
  if (r >= 0 && !mesmoGrupo(cand[r].idioma, cod)) r = -1;
  if (g) { g->topoAssin = h; g->topo = r; }
  return r;
}

// --- MAIN AND SECOND (06/11, dono) -------------------------------------------------
// The second subtitle never shows the main's language: under "Use as: Second"
// those rows are hidden, and picking a main in the second's language turns
// the second off (one subtitle). A Signs & Songs main (an embedded signs
// track) is the exception: libass draws the signs and the second, in the
// dialogue spot, may be any language, the main's included. "Unknown" is no
// language: it never matches anything.
static char secIdioma[16], secIdiomaId[24];
static int mesmoIdiomaConhecido(const char *a, const char *b) { return chaveIdioma(a)[0] && chaveIdioma(b)[0] && mesmoGrupo(a, b); }
// Only an ASS signs track: libass places the signs, so the bottom is free. A
// forced/signs SRT is drawn at the bottom itself and keeps the normal rules.
static int letreirosCand(const LegUiCand *c) {
  return c && c->embutida && c->tipo == LING_LEG_LETREIROS && !strcmp(c->formato, "ASS");
}
int legendasui_principal_letreiros(void) {
  const char *x = faixas_legenda_externa_id();
  int i = faixas_legenda_ativa();
  const VideoFaixa *f;
  char fmt[8];
  if (x && x[0]) return 0;
  f = i >= 0 && i < nEmbVivo() ? video_legenda(i) : NULL;
  if (!f) return 0;
  formatoDoCodec(f->codec, fmt);
  // Same kind rule as legendasui_montar (#287).
  return !strcmp(fmt, "ASS") &&
         (f->tipoLeg ? f->tipoLeg : f->letreiro ? LING_LEG_LETREIROS : LING_LEG_COMUM) == LING_LEG_LETREIROS;
}
// Language of what each slot plays ("" = nothing or unknown). Uses the
// snapshot of the last montarLinhas; the second falls back to the language
// remembered when the selector chose it (its add-on may have left the list).
static const char *idiomaPrincipal(void) {
  char p[24];
  int i;
  idPrimario(p);
  if (!p[0]) return "";
  for (i = 0; i < nCand; i++) if (!strcmp(cand[i].id, p)) return cand[i].idioma;
  return "";
}
static const char *idiomaSegunda(void) {
  const char *s = legenda2_identidade();
  int i;
  if (!s[0]) return "";
  // A traducao do piloto e pt-BR. Seu id nao existe na lista dos addons.
  if (legenda2_traduzida()) return "por";
  for (i = 0; i < nCand; i++) if (!strcmp(cand[i].id, s)) return cand[i].idioma;
  return !strcmp(secIdiomaId, s) ? secIdioma : "";
}
static int bloqueadoNaSegunda(const char *idioma) {
  return !legendasui_principal_letreiros() && mesmoIdiomaConhecido(idiomaPrincipal(), idioma);
}

// TorBox burn-in (tbburn.h, owner 13/11): the "Burn in" row and its list.
// Shown only with plan Pro, a key and a burnable track in a file that is on
// TorBox (or not looked up yet).
static int video_tpk_queimada_ou(void) {
#ifdef NV_TB_QUEIMA
  return video_tpk_queimada();
#else
  return -1;
#endif
}
static int queimarVisivel(void) {
#ifdef NV_TB_QUEIMA
  return tbburn_linha_visivel() || video_tpk_queimada() >= 0;
#else
  return 0;
#endif
}
#ifdef NV_TB_QUEIMA
static int queimaNaLista(int i) {
  const VideoFaixa *f = video_legenda(i);
  return f && video_tpk_leg_queimavel(i) && idiomaEmTodas(f->idioma);
}
#endif
static int queimarLigado(void) {
#ifdef NV_TB_QUEIMA
  return video_tpk_queimada() >= 0;
#else
  return 0;
#endif
}
static void queimarLigar(int on) {
#ifdef NV_TB_QUEIMA
  if (on != queimarLigado()) video_tpk_queimar_ligar(on);
#else
  (void)on;
#endif
}
static void queimarFaixa(int i) {
#ifdef NV_TB_QUEIMA
  if (video_tpk_queimada() != i) video_tpk_queimar_faixa(i);
#else
  (void)i;
#endif
}
#ifdef NV_TB_QUEIMA
static void linhaQueimarFaixa(int i, const char *chave) {
  if (nLinhasV >= LUI_MAX_LINHAS) return;
  linhaFixa(LR_QFAIXA, 0, chave);
  linhas[nLinhasV - 1].n = i;
}
#endif

static void montarLinhas(void) {
  char prim[24];
  const char *sec = legenda2_identidade();
  int i, g;
  capturar();
  agrupar();
  idPrimario(prim);
  nLinhasV = 0;
  if (ver && verQ) {
    // The Burn in list: On | Off, then the file's burnable tracks.
    linhaFixa(LR_QSEG, 0, "q|seg");
#ifdef NV_TB_QUEIMA
    for (i = 0; i < nEmbVivo(); i++)
      if (mais ? queimaNaLista(i) : video_tpk_leg_queimavel(i)) {
        char k[24];
        snprintf(k, sizeof k, "q|%d", i);
        linhaQueimarFaixa(i, k);
      }
#endif
  } else if (ver) {
    // As FONTES de um idioma: Usar como, Atraso, e entao a de topo (a escolha
    // automatica, sem marca nenhuma), as embutidas e as dos addons na ordem
    // dos addons instalados. So a que toca leva a marca (dono, 06/11).
    // From Recommended the row decided the slot (main language rows: main;
    // the second's row: second, with Off on top): no "Usar como" (dono, 06/11).
    int topo = topoDoIdioma(verIdioma, alvo), ordem[LEGUI_MAX_CAND], n = 0;
    if (mais) linhaFixa(LR_ALVO, alvo, "v|alvo");
    else if (alvo) linhaFixa(LR_NENHUMA, 1, "v|-");
    if (!alvo || !legenda2_traduzida()) linhaFixa(LR_ATRASO, alvo, "v|atraso");
    if (topo >= 0) ordem[n++] = topo;
    for (i = 0; i < nCand; i++)
      if (i != topo && cand[i].embutida && mesmoGrupo(cand[i].idioma, verIdioma)) ordem[n++] = i;
    { int a0 = n;
      for (i = 0; i < nCand; i++)
        if (i != topo && !cand[i].embutida && mesmoGrupo(cand[i].idioma, verIdioma)) ordem[n++] = i;
      qsort(ordem + a0, (size_t)(n - a0), sizeof *ordem, cmpAddonOrdem); }
    for (i = 0; i < n && nLinhasV < LUI_MAX_LINHAS; i++) {
      char k[96];
      snprintf(k, sizeof k, "v|%s", cand[ordem[i]].id);
      linhaCandidata(ordem[i], alvo, k);
    }
  } else if (!mais) {
    // F11-10 (P4a / X0Nkd.png): 3 secoes limpas na folha 640 px —
    // Recomendadas (Desligado + faixas), Sincronia (Atraso, Sincronia automatica)
    // e Mais (Segunda legenda >, Buscar legendas online >, Todas as legendas >,
    // Estilo das legendas >, Audio >).
    const LuiGrupo *gp = temIdioma(0) ? grupoDe(prefLinha(0)) : NULL;
    const LuiGrupo *gs = prefLinha(1)[0] ? grupoDe(prefLinha(1)) : NULL;
    const LuiGrupo *ga = NULL, *g2 = NULL;
    const char *si = sec[0] ? idiomaSegunda() : "";
    int adicionados = 0;
    if (sec[0]) g2 = grupoDe(si);
    linhaFixa(LR_NENHUMA, 0, "p|-");
    if (queimarVisivel()) linhaFixa(LR_QUEIMAR, 0, "queimar");
    if (faixas_legenda_temporaria_ativa()) linhaFixa(LR_MANTER_TEMP, 0, "temp|manter");
    if (gp && chaveIdioma(gp->cod)[0]) { linhaIdioma(gp, "", 0); adicionados++; }
    // The second's own row already stands for its language: no twin row.
    if (gs && gs != gp && chaveIdioma(gs->cod)[0] && !(sec[0] && mesmoGrupo(gs->cod, si))) {
      linhaIdioma(gs, "", 0); adicionados++;
    }
    if (!temIdioma(0)) {
      for (g = 0; g < nGruposV && adicionados < 2; g++) {
        if (!chaveIdioma(grupos[g].cod)[0]) continue;
        if (sec[0] && mesmoGrupo(grupos[g].cod, si)) continue;
        linhaIdioma(&grupos[g], "", 0);
        adicionados++;
      }
    }
    // A legenda ATIVA fora das recomendadas tambem tem linha propria.
    for (i = 0; i < nCand; i++) if (prim[0] && !strcmp(prim, cand[i].id)) ga = grupoDe(cand[i].idioma);
    if (ga && ga != gp && ga != gs) {
      int ja = 0;
      for (i = 0; i < nLinhasV; i++)
        if (linhas[i].tipo == LR_IDIOMA && linhas[i].slot == 0 && mesmoGrupo(linhas[i].idioma, ga->cod)) { ja = 1; break; }
      if (!ja) linhaIdioma(ga, "", 0);
    }
    if (sec[0]) linhaIdiomaCod(g2 ? g2->cod : si, g2 ? g2->n : 0, "s|", 1);
    // Secao 2: Sincronia (Atraso + Sincronia automatica)
    linhaFixa(LR_ATRASO, 0, "p|atraso");
    linhaFixa(LR_SYNC, 0, "sync|p");
    if (estadoSync(1)) linhaFixa(LR_SYNC, 1, "sync|s");
    // Secao 3: Mais (Segunda legenda >, Buscar online >, Todas >, Estilo >, Audio >)
    linhaFixa(LR_SEGUNDA, 1, "segunda");
    if (tradResumo && tradResumo()) { linhaFixa(LR_TRAD, 0, "traducao"); linhasBaseTraducao("tb|"); }
    if (buscaOnlineVisivel()) linhaFixa(LR_BUSCAR, 0, "buscar");
    linhaFixa(LR_MAIS, 0, "mais");
    linhaFixa(LR_ESTILO, 0, "estilo");
    linhaFixa(LR_AUDIO, 0, "audio");
  } else {
    // Todas as legendas: Usar como, Atraso, Desligada, Sincronizacao e um
    // grupo por idioma, na ordem de rankGrupo.
    linhaFixa(LR_ALVO, alvo, "m|alvo");
    if (!alvo || !legenda2_traduzida()) linhaFixa(LR_ATRASO, alvo, "m|atraso");
    linhaFixa(LR_NENHUMA, alvo, "m|-");
    if (!alvo && tradResumo && tradResumo()) { linhaFixa(LR_TRAD, 0, "m|traducao"); linhasBaseTraducao("m|tb|"); }
    if (!alvo && queimarVisivel()) linhaFixa(LR_QUEIMAR, 0, "m|queimar");
    if (!alvo && faixas_legenda_temporaria_ativa()) linhaFixa(LR_MANTER_TEMP, 0, "temp|manter");
    if (estadoSync(alvo)) linhaFixa(LR_SYNC, alvo, alvo ? "m|sync|s" : "m|sync|p");
    // Usar como: Segunda — the main's language is not offered (except with a
    // Signs & Songs main); the rows mark what the chosen slot plays.
    for (g = 0; g < nGruposV && nLinhasV < LUI_MAX_LINHAS; g++)
      if (alvo ? !bloqueadoNaSegunda(grupos[g].cod) : idiomaEmTodas(grupos[g].cod))
        linhaIdioma(&grupos[g], "m|", alvo);
    if (buscaOnlineVisivel()) linhaFixa(LR_BUSCAR, 0, "m|online");
  }
  // FOCUS BY IDENTITY: find the row with the remembered key; if it vanished
  // (a list was replaced), stay at the same position and adopt that row.
  // #681: the key is a hash of provider+URL, and two addons CAN return the
  // same file (same URL, dup rows). Picking the FIRST match pulled the focus
  // back one row on every key press, so the last row was unreachable. Keep
  // the match nearest the previous position instead.
  { int best = -1;
    for (i = 0; i < nLinhasV; i++)
      if (!strcmp(linhas[i].chave, focoChave) && (best < 0 || abs(i - foco) < abs(best - foco))) best = i;
    i = best; }
  if (i >= 0) foco = i;
  else {
    if (foco >= nLinhasV) foco = nLinhasV - 1;
    if (foco < 0) foco = 0;
    if (nLinhasV) snprintf(focoChave, sizeof focoChave, "%s", linhas[foco].chave);
  }
}

static void focar(int i) {
  if (i < 0 || i >= nLinhasV) return;
  foco = i; syncAcao = 0;
  snprintf(focoChave, sizeof focoChave, "%s", linhas[i].chave);
}

static void avisar(const char *s) {
  snprintf(aviso, sizeof aviso, "%s", s);
  avisoAte = SDL_GetTicks() + 2600u;
}

void legendasui_abrir(void) {
  char prim[24];
  int i, escolha = -1;
  aberto = 1; mais = ajustes_legendas_todas(); ver = 0; verQ = 0; menu = okPendente = okLongo = 0; alvo = 0; rolagemZerar(); aviso[0] = 0;
  focoChave[0] = 0; foco = 0;
  montarLinhas();
  // F11-10 (X0Nkd.png): manter ativo (check magenta) != focado (anel branco 2 px) ao abrir.
  idPrimario(prim);
  { const char *idAtivo = NULL;
    for (i = 0; i < nCand; i++) if (prim[0] && !strcmp(cand[i].id, prim)) idAtivo = cand[i].idioma;
    if (!mais) {
      // 1. Primeiro idioma recomendado que NAO e o ativo (ex.: Ingles ativo -> foca Portugues).
      for (i = 0; i < nLinhasV; i++)
        if (linhas[i].tipo == LR_IDIOMA && linhas[i].slot == 0 &&
            !(idAtivo && mesmoGrupo(linhas[i].idioma, idAtivo))) { escolha = i; break; }
      // 2. Se nao houver outro idioma, se houver primaria ativa foca Desligado (nao ativo);
      //    se Desligado estiver ativo (0 faixas), foca Atraso/Buscar (nao ativo).
      if (escolha < 0 && prim[0]) {
        for (i = 0; i < nLinhasV; i++)
          if (linhas[i].tipo == LR_NENHUMA && linhas[i].slot == 0) { escolha = i; break; }
      }
      if (escolha < 0) {
        for (i = 0; i < nLinhasV; i++)
          if (linhas[i].tipo == LR_BUSCAR || linhas[i].tipo == LR_ATRASO) { escolha = i; break; }
      }
    } else {
      for (i = 0; i < nLinhasV; i++)
        if (linhas[i].tipo == LR_IDIOMA && linhas[i].slot == 0 && idAtivo && mesmoGrupo(linhas[i].idioma, idAtivo)) {
          escolha = i; break;
        }
      if (escolha < 0 && !prim[0])
        for (i = 0; i < nLinhasV; i++) if (linhas[i].tipo == LR_NENHUMA && linhas[i].slot == 0) { escolha = i; break; }
    } }
  focar(escolha >= 0 && escolha < nLinhasV ? escolha : 0);
}

static void ltvAbrir(int modo);
void legendasui_abrir_segunda(void) {
  if (tradCancelar) tradCancelar();
  if (player_osd_novo() && layout_tv_ativo()) { ltvAbrir(2); return; }
  legendasui_abrir();
  mais = 1; alvo = 1; rolagemZerar(); focoChave[0] = 0; foco = 0;
  montarLinhas(); focar(0);
}
const char *legendasui_sync_texto(void) { const char *s = estadoSync(0); return s ? s : ""; }

int legendasui_mais(void) { return aberto && mais; }
int legendasui_versoes(void) { return aberto && ver; }

void legendasui_reiniciar(void) {
  legenda2_reiniciar();
  aberto = menu = okPendente = okLongo = 0;
  mais = 0; ver = 0; verQ = 0; alvo = 0; focoChave[0] = 0; foco = 0; rolagemZerar(); aviso[0] = 0;
  buscaManualAtiva = 0; buscaManualVersao = 0; buscaManualEm = 0;
  secIdioma[0] = secIdiomaId[0] = 0;
}

// --- choosing ----------------------------------------------------------------------
// Re-resolves an embedded candidate against the LIVE track list by identity:
// the snapshot index may have shifted if tracks were re-listed meanwhile.
static int embutidaViva(const LegUiCand *c) {
  int i, n = nEmbVivo();
  char id[24];
  for (i = 0; i < n; i++) {
    legendasui_id_embutida(video_legenda(i), id);
    if (!strcmp(id, c->id)) return i;
  }
  return -1;
}

// OK SEGURADO (#370). O firmware da TV entrega a tecla segurada como KEYDOWNs
// SEPARADOS, cada um com repeat=0 (ver app.c, alternarSalvos): sem esta guarda
// cada um deles recarregava a MESMA legenda (download, SubRip, libass e o plano
// do AutoSync desde o zero) — no log do #370, 9 recargas em 2,3 s. O relogio
// anda a cada toque, entao uma segurada inteira e UMA escolha; soltar e apertar
// de novo (retentar a mesma legenda) passa.
#define LU_REPETE_MS 600u
static int repeticao(int slot, const LegUiCand *c) {
  static char ultId[24]; static int ultSlot = -1; static Uint32 ultMs;
  Uint32 agora = SDL_GetTicks();
  int igual = ultSlot == slot && !strcmp(ultId, c->id) && (Sint32)(agora - ultMs) < (Sint32)LU_REPETE_MS && (Sint32)(agora - ultMs) >= 0;
  ultSlot = slot; ultMs = agora;
  snprintf(ultId, sizeof ultId, "%s", c->id);
  return igual;
}

static void escolher(int slot, const LegUiCand *c) {
  char prim[24];
  if (c && repeticao(slot, c)) return;
  if (slot == 0) {
    // Mexer na faixa principal — outra escolha ou Desligada — desfaz um
    // pedido de traducao ainda aguardando as falas (#1538): a base dele
    // deixou de valer. O OK na propria base reagenda logo depois.
    if (tradCancelar) tradCancelar();
    const char *s = legenda2_identidade();
    // A main in the second's language makes it one subtitle: the second goes
    // (dono, 06/11). Not for a Signs & Songs main: signs + dialogue below.
    int tira = c && s[0] && !letreirosCand(c) && (!strcmp(s, c->id) || mesmoIdiomaConhecido(idiomaSegunda(), c->idioma));
    if (!c) { faixas_escolher_embutida(-1); return; }
    if (c->embutida) { int i = embutidaViva(c); if (i >= 0) faixas_escolher_embutida(i); else tira = 0; }
    else faixas_escolher_externa(&c->leg);
    if (tira) legenda2_desligar();
    return;
  }
  if (!c) { legenda2_desligar(); return; }
  if (bloqueadoNaSegunda(c->idioma)) { avisar(i18n("Já é a principal")); return; }
  if (c->embutida) { avisar(i18n("Embutida como secundária: indisponível")); return; }
  if (!legendasui_cand_secundaria_ok(c)) { avisar(i18n("ASS como secundária: indisponível")); return; }
  if (!(rede_pedido_capacidades() & REDE_CAP_CORPO)) {
    avisar(i18n("Secundária indisponível nesta plataforma"));
    return;
  }
  idPrimario(prim);
  if (!strcmp(prim, c->id)) { avisar(i18n("Já é a principal")); return; }
  snprintf(secIdioma, sizeof secIdioma, "%s", c->idioma);
  snprintf(secIdiomaId, sizeof secIdiomaId, "%s", c->id);
  legenda2_escolher(c->id, c->leg.url, legenda_idioma(c->idioma, c->leg.arquivo), c->origem);
}

// "Desligada" in Recommended turns both off (dono, 06/11); elsewhere its slot.
static void desligar(const LuiLinha *l) {
  escolher(l->slot, NULL);
  if (l->slot == 0 && !strcmp(l->chave, "p|-")) escolher(1, NULL);
}

static int ativoNoSlot(int slot, const LegUiCand *c) {
  char prim[24];
  if (!c) return 0;
  if (slot) return !strcmp(legenda2_identidade(), c->id);
  idPrimario(prim);
  return !strcmp(prim, c->id);
}

// ATRASO EM REGUA (pedido de usuario, 05/10): era um botao de 0,25 s por
// toque. Agora cada toque anda 0,1 s e SEGURAR a seta anda 0,5 s por
// repeticao; limite compartilhado com a barra de estilo.
#define LU_ATRASO_MAX LEGUI_ATRASO_MAX
static void mudarAtraso(int passo) {
  if (alvo == 0) {
    VideoLegendaEstilo *e = player_leg_estilo();
    e->atrasoMs += passo;
    if (e->atrasoMs > LU_ATRASO_MAX) e->atrasoMs = LU_ATRASO_MAX;
    if (e->atrasoMs < -LU_ATRASO_MAX) e->atrasoMs = -LU_ATRASO_MAX;
    player_leg_estilo_mudou();
  } else if (!legenda2_traduzida()) {
    int v = legenda2_offset_manual() + passo;
    legenda2_definir_offset_manual(v > LU_ATRASO_MAX ? LU_ATRASO_MAX : v < -LU_ATRASO_MAX ? -LU_ATRASO_MAX : v);
  }
}

static void ajustarRolagem(int vis) {
  if (vis < 1) return;
  rolagem = plrRolaTopo(rolagem, foco, nLinhasV, vis);
}

static int nAcoes(int slot, const char **rot, int max) {
  int n = sync && sync->acoes ? sync->acoes(slot, rot, max, sync->u) : 0;
  return n < 0 ? 0 : n > max ? max : n;
}

static int temMenu(const LuiLinha *l) {
  return l && (l->tipo == LR_CAND || l->tipo == LR_NENHUMA);
}

static void abrirMenu(void) {
  const LuiLinha *l = nLinhasV ? &linhas[foco] : NULL;
  if (!temMenu(l)) return;
  menu = 1; menuFoco = 0; menuTipo = l->tipo;
  menuT = 0.0f; menuFocoA[0] = menuFocoA[1] = menuFocoA[2] = 0.0f;
  menuRecomendada = !mais && !ver;
  memset(&menuCand, 0, sizeof menuCand);
  if (okPendente) {
    menuTipo = okLinha.tipo; menuCand = okCand;
  } else if (l->cand >= 0) menuCand = cand[l->cand];
  snprintf(menuVolta, sizeof menuVolta, "%s", l->chave);
}

// As fontes do idioma da linha; Voltar devolve a esta mesma linha. Foco na
// que toca, senao na de topo (logo depois de Usar como / Atraso).
static void abrirQueimar(const LuiLinha *l) {
  int k;
  snprintf(verGrupo, sizeof verGrupo, "%s", l->chave);
  ver = 1; verQ = 1; rolagemZerar(); focoChave[0] = 0; foco = 0;
  montarLinhas();
  for (k = 0; k < nLinhasV; k++) if (linhas[k].tipo == LR_QFAIXA && linhas[k].n == video_tpk_queimada_ou()) break;
  focar(k < nLinhasV ? k : 0);
}
static void abrirIdioma(const LuiLinha *l) {
  LuiLinha g = *l;   // `l` aponta para linhas[], que montarLinhas reescreve
  int k;
  snprintf(verGrupo, sizeof verGrupo, "%s", g.chave);
  snprintf(verIdioma, sizeof verIdioma, "%s", g.idioma);
  // From Recommended the row's slot decides (no "Usar como" there); in Todas
  // as legendas the "Usar como" choice stays.
  ver = 1; verQ = 0; if (!mais) alvo = g.slot; rolagemZerar(); focoChave[0] = 0; foco = 0;
  montarLinhas();
  for (k = 0; k < nLinhasV; k++) if (linhas[k].tipo == LR_CAND && ativoNoSlot(alvo, &cand[linhas[k].cand])) break;
  if (k == nLinhasV) for (k = 0; k < nLinhasV; k++) if (linhas[k].tipo == LR_CAND) break;
  focar(k < nLinhasV ? k : 0);
}

void legendasui_atualizar(float dt) {
  // Molas do dropdown, por quadro (faixas_atualizar): abertura e foco por linha.
  menuT = anim_mola(menuT, menu ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  for (int i = 0; i < 3; i++) menuFocoA[i] = anim_mola(menuFocoA[i], menu && i == menuFoco ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (aberto && !menu && okPendente && !okLongo && okLinha.tipo != LR_IDIOMA && SDL_GetTicks() - okDesde >= NV_HOLD_MS) {
    okLongo = 1;
    abrirMenu();
  }
  if (buscaManualAtiva && (addons_legendas_prontas() || addons_legendas_versao() != buscaManualVersao)) {
    capOk = 0;
    if (addons_legendas_prontas()) buscaManualAtiva = 0;
  }
}

static void menuEscolher(void) {
  int acao = menuFoco;
  if (acao == 1 && menuTiraSecundaria()) { menu = 0; escolher(1, NULL); return; }
  menu = 0;
  if (acao == 2) {
    if (!menuCand.id[0] || ver) return;
    snprintf(verGrupo, sizeof verGrupo, "%s", menuVolta);
    snprintf(verIdioma, sizeof verIdioma, "%s", menuCand.idioma);
    ver = 1; alvo = 0; rolagem = foco = 0; focoChave[0] = 0;
    montarLinhas(); focar(nLinhasV > 3 ? 3 : 0);
  } else if (menuTipo == LR_NENHUMA) {
    escolher(acao, NULL);
  } else if (menuCand.id[0]) {
    // On a recommendation the secondary action picks the best drawable file
    // of that language. In the full list it uses the exact selected file.
    int i = acao == 1 && menuRecomendada ? recomendada(menuCand.idioma, 1) : -1;
    escolher(acao, i >= 0 ? &cand[i] : &menuCand);
  }
}

static int ltvLigada(void);
static int ltvEvento(const SDL_Event *e);
static float ltvAltura(void);
static void ltvCorpo(GfxRect c, float a);
int legendasui_evento(const SDL_Event *e) {
  if (ltvLigada() && (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP)) return ltvEvento(e);
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo() && toquerol_navegacao(e)) {
    rolagem = (int)(toqueLegendasOffset / 92.0f);
    toquerol_limpar(&toqueLegendas);
  }
#endif
  SDL_Keycode k;
  LuiLinha *l;
  int ok;
  if (!aberto || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return LEGUI_NADA;
  montarLinhas();
  k = e->key.keysym.sym;
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  l = nLinhasV ? &linhas[foco] : NULL;
  if (ok && e->type == SDL_KEYUP) {
    int pendente = okPendente;
    legendasui_atualizar(0.0f);
    okPendente = 0;
    if (okLongo) { okLongo = 0; return LEGUI_TRATADO; }
    if (!pendente) return LEGUI_TRATADO;
    if (!menu) {
      // Apply the identity captured on keydown, even if addons arrived meanwhile.
      if (okLinha.tipo == LR_CAND) escolher(okLinha.slot, &okCand);
      else if (okLinha.tipo == LR_NENHUMA) desligar(&okLinha);
      // Grupo de idioma no SOLTAR: a TV entrega o OK segurado como varios
      // KEYDOWN; abrir no primeiro faria os seguintes cairem numa fonte.
      else if (okLinha.tipo == LR_IDIOMA) abrirIdioma(&okLinha);
      return LEGUI_TRATADO;
    }
  } else if (e->type == SDL_KEYUP) return LEGUI_NADA;
  else if (ok && (temMenu(l) || menu || (l && l->tipo == LR_IDIOMA))) {
    if (!okPendente) {
      okPendente = 1; okDesde = SDL_GetTicks(); okLongo = 0;
      if (l) { okLinha = *l; memset(&okCand, 0, sizeof okCand);
        if (l->cand >= 0) okCand = cand[l->cand]; }
    }
    if (!menu) legendasui_atualizar(0.0f);
    return LEGUI_TRATADO;
  } else { okPendente = okLongo = 0; }
  if (menu) {
    if (k == SDLK_LEFT || k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) menu = 0;
    else if (k == SDLK_UP && menuFoco > 0) menuFoco--;
    else if (k == SDLK_DOWN && menuFoco < (menuCand.id[0] && !ver ? 2 : 1)) menuFoco++;
    else if (ok) menuEscolher();
    return LEGUI_TRATADO;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    if (ver) { ver = 0; verQ = 0; rolagemZerar(); snprintf(focoChave, sizeof focoChave, "%s", verGrupo); montarLinhas(); return LEGUI_TRATADO; }
    if (mais && !ajustes_legendas_todas()) {
      int eraSeg = alvo == 1;
      mais = 0; alvo = 0;
      snprintf(focoChave, sizeof focoChave, "%s", eraSeg ? "segunda" : "mais");
      rolagemZerar(); montarLinhas();
      return LEGUI_TRATADO;
    }
    aberto = 0;
    return LEGUI_FECHAR;
  }
  if (k == SDLK_UP)   { if (foco > 0) focar(foco - 1); return LEGUI_TRATADO; }
  if (k == SDLK_DOWN) { if (foco < nLinhasV - 1) focar(foco + 1); return LEGUI_TRATADO; }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (l && l->tipo == LR_ALVO) { alvo = d > 0; return LEGUI_TRATADO; }
    if (l && l->tipo == LR_ATRASO) { mudarAtraso((e->key.repeat ? 500 : 100) * d); return LEGUI_TRATADO; }
    if (l && l->tipo == LR_QSEG) { queimarLigar(d < 0); return LEGUI_TRATADO; }
    if (l && l->tipo == LR_SYNC) {
      const char *rot[4];
      int n = nAcoes(l->slot, rot, 4);
      if (n > 0 && syncAcao + d >= 0 && syncAcao + d < n) { syncAcao += d; return LEGUI_TRATADO; }
    }
    if (d > 0) return LEGUI_ESTILO;
    return LEGUI_TRATADO;
  }
  if (ok) {
    if (!l) return LEGUI_TRATADO;
    switch (l->tipo) {
      case LR_MAIS:
        mais = 1; alvo = 0; rolagemZerar(); focoChave[0] = 0; foco = 0;
        montarLinhas(); focar(nLinhasV > 3 ? 3 : 0);
        break;
      case LR_TRAD:
        if (tradAbrir && !e->key.repeat) tradAbrir();
        break;
      case LR_SEGUNDA:
        if (tradCancelar) tradCancelar();
        mais = 1; alvo = 1; rolagemZerar(); focoChave[0] = 0; foco = 0;
        montarLinhas(); focar(nLinhasV > 3 ? 3 : 0);
        break;
      case LR_ESTILO:
        if (tradCancelar) tradCancelar();
        return LEGUI_ESTILO;
      case LR_AUDIO:
        return LEGUI_AUDIO;
      case LR_NENHUMA: desligar(l); break;
      case LR_QUEIMAR: abrirQueimar(l); break;
      case LR_QSEG: queimarLigar(!queimarLigado()); break;
      case LR_QFAIXA: queimarFaixa(l->n); break;
      case LR_IDIOMA: abrirIdioma(l); break;
      case LR_MANTER_TEMP:
        faixas_legenda_temporaria_manter();
        montarLinhas();
        break;
      case LR_BUSCAR:
        iniciarBuscaManual();
        montarLinhas();
        break;
      case LR_CAND: escolher(l->slot, l->cand >= 0 ? &cand[l->cand] : NULL); break;
      case LR_TBASE:
        escolher(0, l->cand >= 0 ? &cand[l->cand] : NULL);
        if (tradAgendar) tradAgendar();
        break;
      case LR_ALVO: alvo = !alvo; break;
      case LR_ATRASO: break;
      case LR_SYNC: {
        const char *rot[4];
        int n = nAcoes(l->slot, rot, 4);
        if (n > 0 && sync && sync->executar) sync->executar(l->slot, syncAcao < n ? syncAcao : 0, sync->u);
        break; }
    }
    return LEGUI_TRATADO;
  }
  return LEGUI_NADA;
}

// --- drawing the panel ---------------------------------------------------------------
#define LU_PAD_X   18.0f
#define LU_PAD_Y   22.0f
#define LU_TIT_H   42.0f   // heading only: the title already sits in the header by the clock
#define LU_LN_H    88.0f
#define LU_LN_VAO   4.0f
#define LU_PE_H    47.0f
// PONTEIRO (#99). A linha sob o cursor ganha o foco pela mesma focar() das
// setas (idempotente: a linha ja focada nao zera a acao da sincronia); o OK do
// clique segue por legendasui_evento. O que o OK nao faz e ESQUERDA/DIREITA
// faz vira clique proprio: os segmentos Principal/Secundaria do "Usar como",
// os discos < > da acao da sincronia, a regua do Atraso (metade esquerda
// adianta, direita atrasa: o passo de 0,1 s da seta) e a aba "Estilo".
// `pont` = a ilha esta assentada neste quadro (alvos so entao).
static int pont;
static int ponteiroAqui(int i) {
  return aberto && !menu && !faixas_estilo_topo() && i >= 0 && i < nLinhasV;
}
static void ponteiroLinha(int i, int b) {
  (void)b;
  if (!ponteiroAqui(i) || i == foco) return;
  okPendente = okLongo = 0;
  focar(i);
}
static void ponteiroAlvoSeg(int i, int seg) {
  if (!ponteiroAqui(i) || linhas[i].tipo != LR_ALVO) return;
  ponteiroLinha(i, 0);
  alvo = seg ? 1 : 0;
}
static void ponteiroQSeg(int i, int seg) {
  if (!ponteiroAqui(i) || linhas[i].tipo != LR_QSEG) return;
  ponteiroLinha(i, 0);
  queimarLigar(seg == 0);
}
static void ponteiroSyncPasso(int i, int d) {
  const char *rot[4];
  int n;
  if (!ponteiroAqui(i) || linhas[i].tipo != LR_SYNC) return;
  ponteiroLinha(i, 0);
  n = nAcoes(linhas[i].slot, rot, 4);
  if (syncAcao + d >= 0 && syncAcao + d < n) syncAcao += d;
}
// `cx` = o meio da regua na tela real (a do ponteiro).
static void ponteiroAtraso(int i, int cx) {
  if (!ponteiroAqui(i) || linhas[i].tipo != LR_ATRASO) return;
  ponteiroLinha(i, 0);
  mudarAtraso(ponteiro_x() < (float)cx ? -100 : 100);
}

static int luModoP4a(void) { return !mais && !ver && !telefoneui_ativo(); }
// P4a: inset de 32 px, 12 px depois do cabecalho de 64 e 4 px entre itens.
#define LU_P4A_PAD    32.0f
#define LU_P4A_TOPO   12.0f
#define LU_SEC_H      37.0f
#define LU_P4A_TRK_H  78.0f
#define LU_P4A_ROW_H  55.0f
static int luSecaoDe(LuiTipo t) {
  if (t == LR_ATRASO || t == LR_SYNC) return 1;
  if (t == LR_TRAD || t == LR_TBASE || t == LR_SEGUNDA || t == LR_BUSCAR || t == LR_MAIS || t == LR_ESTILO || t == LR_AUDIO) return 2;
  return 0;
}
static float luAlturaLinhaP4a(const LuiLinha *l) {
  if (!l) return LU_P4A_ROW_H;
  if (l->tipo == LR_IDIOMA || l->tipo == LR_CAND || l->tipo == LR_TBASE) return LU_P4A_TRK_H;
  return LU_P4A_ROW_H;
}
static int luInicioSecao(int i) {
  return i == 0 || luSecaoDe(linhas[i].tipo) != luSecaoDe(linhas[i - 1].tipo);
}

static float luLimiteFolha(void) { return NV_VTELA_H - 2.0f * 31.0f - 64.0f; }

// A linha ativa continua inteira quando a escala ou faixas extras exigem rolagem.
static float luAlturaP4a(int *inicio) {
  float h = LU_P4A_TOPO + LU_P4A_PAD - LU_LN_VAO;
  float limite = luLimiteFolha();
  int i, ini = 0;
  for (i = 0; i < nLinhasV; i++) {
    if (luInicioSecao(i)) h += LU_SEC_H + LU_LN_VAO;
    h += luAlturaLinhaP4a(&linhas[i]) + LU_LN_VAO;
    if (inicio && i == (foco + 1 < nLinhasV ? foco + 1 : foco)) {   // a vizinha de baixo tambem aparece
      float vis = h;
      while (ini < foco && vis > limite) {
        if (luInicioSecao(ini)) vis -= LU_SEC_H + LU_LN_VAO;
        vis -= luAlturaLinhaP4a(&linhas[ini++]) + LU_LN_VAO;
      }
    }
  }
  if (inicio) *inicio = ini;
  return h < limite ? h : limite;
}
static void luDesenharSecao(float x, float y, float w, const char *titulo, float a) {
  TxtLinha t = txt_linha_corta(TXT_VOD_16M, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 32.0f);
  txt_desenhar_alpha(t, x + 16.0f, y + 5.0f + (LU_SEC_H - (float)t.h) * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
}
static void luLinhaFoco(GfxRect lr, float raioPx, float a) {
  if (a <= 0.002f) return;
  plrui_linha_foco_aro(lr, raioPx, a);
  gfx_anel(lr, raioPx / (lr.h > 1.0f ? lr.h : 1.0f), (float)NV_BORDER_FLOW00_FIELD,
           GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
}

int legendasui_teste_foco(int *alvoOut, int *syncOut) {
  if (alvoOut) *alvoOut = alvo;
  if (syncOut) *syncOut = syncAcao;
  return aberto ? foco : -1;
}

static int luVis(void) {
  int n = (int)((NV_VTELA_H - 48.0f - 40.0f - 60.0f - 183.0f + 4.0f) / (LU_LN_H + LU_LN_VAO));
  return n > 7 ? 7 : n < 2 ? 2 : n;
}

float legendasui_altura(void) {
  int n;
  if (ltvLigada()) return ltvAltura();
  montarLinhas();
  if (luModoP4a()) return luAlturaP4a(NULL);
  n = nLinhasV < luVis() ? nLinhasV : luVis();
  return LU_PAD_Y + LU_TIT_H + 14.0f + n * LU_LN_H + (n > 0 ? (n - 1) * LU_LN_VAO : 0.0f) +
         14.0f + LU_PE_H + LU_PAD_Y;
}

// Linha branca + tinta no desenho (0..255), com o azul um ponto abaixo.
static void txtTom(TxtLinha l, float x, float y, float c, float a) {
  txt_desenhar_tom(l, x, y, c / 255.0f, c / 255.0f, (c - 2.0f) / 255.0f, a);
}
static TxtLinha brancaCorta(TxtEstilo e, const char *t, float w) { return txt_linha_corta(e, t, 255, 255, 255, 255, w); }

static void rosto(GfxRect r, const char *idioma, const char *icone, float f, float a) {
  if (ajustes_vidro()) gfx_cor(r, 16.0f / r.h, 1, 1, 1, anim_mistura(0.07f, 0.12f, f) * a);
  else gfx_cor(r, 16.0f / r.h, anim_mistura(0.125f, 0.22f, f), anim_mistura(0.129f, 0.227f, f),
               anim_mistura(0.153f, 0.259f, f), a);
  if (icone) {
    gfx_icone((GfxRect){ r.x + 15.0f, r.y + 15.0f, 22.0f, 22.0f }, icone, 1, 1, 1, anim_mistura(0.7f, 1.0f, f) * a);
  } else if (idioma && idioma[0]) {
    // "PT-BR", "PT", "EN": a familia, e nao as 2 primeiras letras do codigo ("por" virava "PO").
    const char *c = ling_selo(idioma);
    float k = anim_mistura(178.0f, 255.0f, f) / 255.0f;
    TxtLinha l = txt_linha(strlen(c) > 3 ? TXT_ILHA_APOIO : TXT_G16B, c, 255, 255, 255, 255);
    txt_desenhar_tom(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + (r.h - (float)l.h) * 0.5f, k, k, k, a);
  }
}

// Slot marker pill at the right edge; returns its width.
static float pilulaSlot(int slot, int temp, float xDir, float yc, float f, float a) {
  const char *rot = slot ? "Secundária" : (temp ? "Temporária" : "Principal");
  TxtLinha t = txt_linha(TXT_ILHA_APOIO, i18n(rot), 243, 242, 239, 255);
  float w = (float)t.w + 24.0f, h = (float)t.h + 10.0f;
  GfxRect r = { xDir - w, yc - h * 0.5f, w, h };
  gfx_cor(r, 0.5f, 1, 1, 1, (slot ? 0.06f : 0.10f) * a);
  txt_desenhar_alpha(t, r.x + 12.0f, yc - (float)t.h * 0.5f, a * anim_mistura(150.0f, 230.0f, f) / 255.0f);
  return w;
}

#define LU_SEP "  \xc2\xb7  "
static void juntar(char *dst, size_t n, const char *parte) {
  size_t l = strlen(dst);
  if (!parte || !parte[0] || l + 1 >= n) return;
  snprintf(dst + l, n - l, "%s%s", l ? " \xc2\xb7 " : "", parte);
}

// ROW TITLE (#511). The track name ("Full", "Signs & Songs", an add-on's
// file label) is what tells two tracks of one language apart; the language
// alone made them identical. Names that say nothing fall back to the language:
// empty, the language itself, a codec id, the kind already shown below.
static int nomeInutil(const LegUiCand *c, const char *nome) {
  static const char *const lixo[] = { "srt", "ass", "ssa", "vtt", "pgs", "subrip", "webvtt", "utf-8",
    "utf8", "vobsub", "hdmv_pgs_subtitle", "dvd_subtitle", "mov_text", "subtitle", "subtitles", "sub", NULL };
  const char *t = legendasui_tipo_rotulo(c);
  int i;
  if (!nome[0] || !strcasecmp(nome, c->idioma) || !strcasecmp(nome, nomeIdioma(c->idioma))) return 1;
  if (ling_do_nome(nome) && !strchr(nome, ' ')) return 1;          // a lone language word
  if (!strncmp(nome, "S_", 2) || !strcasecmp(nome, c->formato) || (t && !strcasecmp(nome, t))) return 1;
  for (i = 0; lixo[i]; i++) if (!strcasecmp(nome, lixo[i])) return 1;
  if (!strncasecmp(nome, "track ", 6) && !nome[6 + strspn(nome + 6, "0123456789")]) return 1;
  return 0;
}
// Copies `src` into `out` (<= 40 bytes + index), cutting on a UTF-8 boundary with "…".
static void corteLimpo(char *out, size_t sz, const char *src) {
  size_t n = strlen(src), max = 40;
  if (max >= sz) max = sz - 1;
  if (n > max) {
    n = max - 3;
    while (n && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
    snprintf(out, sz, "%.*s\xe2\x80\xa6", (int)n, src);
  } else snprintf(out, sz, "%s", src);
}
// Title of candidate `i` among `cs[0..n)`: its name, else its language; equal
// titles of one language get " (k)". Returns 1 when the title is a name.
int legendasui_titulo(const LegUiCand *cs, int n, int i, char *out, size_t sz) {
  const LegUiCand *c = &cs[i];
  const char *nome = c->embutida ? (c->nome[0] ? c->nome : strstr(c->rotulo, LU_SEP)) : (c->arquivo[0] ? c->arquivo : c->rotulo);
  int j, dup = 0, pos = 0, nomeado;
  char outro[96];
  if (c->embutida && !c->nome[0] && nome) nome += strlen(LU_SEP);
  nomeado = nome && !nomeInutil(c, nome);
  corteLimpo(out, sz, nomeado ? nome : c->idioma[0] ? nomeIdioma(c->idioma) : c->rotulo);
  for (j = 0; j < n; j++) {
    const char *on = cs[j].embutida ? (cs[j].nome[0] ? cs[j].nome : strstr(cs[j].rotulo, LU_SEP)) : (cs[j].arquivo[0] ? cs[j].arquivo : cs[j].rotulo);
    if (j == i || cs[j].embutida != c->embutida || cs[j].tipo != c->tipo || !ling_casa(cs[j].idioma, c->idioma) || !ling_casa(c->idioma, cs[j].idioma)) continue;
    if (cs[j].embutida && !cs[j].nome[0] && on) on += strlen(LU_SEP);
    corteLimpo(outro, sizeof outro, on && !nomeInutil(&cs[j], on) ? on : nomeIdioma(cs[j].idioma));
    if (strcmp(outro, out)) continue;
    dup = 1;
    if (j < i) pos++;
  }
  if (dup) { size_t l = strlen(out); snprintf(out + l, sz - l, " (%d)", pos + 1); }
  return nomeado;
}

// State of the second subtitle for the row that holds the active selection.
static const char *estadoSecundaria(void) {
  switch (legenda2_estado()) {
    case LEG2_CARREGANDO:    return i18n("Carregando…");
    case LEG2_FALHOU:        return i18n("Não carregou");
    case LEG2_NAO_SUPORTADA: return i18n("ASS como secundária: indisponível");
    default:                 return NULL;
  }
}


const char *legendasui_segunda_texto(void) {
  const char *s = estadoSecundaria(), *id = idiomaSegunda();
  if (s) return s;
  if (legenda2_estado() != LEG2_ATIVA) return i18n("Desligada");
  return id && id[0] ? nomeIdioma(id) : i18n("Ligada");
}
void legendasui_sync_agir(void) {
  const char *rot[4];
  if (nAcoes(0, rot, 4) > 0 && sync && sync->executar) sync->executar(0, 0, sync->u);
}
static void textoLinha(const LuiLinha *l, char *nome, size_t tn, char *sub, size_t ts,
                       const char **idioma, const char **icone, int *ativo, int *apagada) {
  const LegUiCand *c = l->cand >= 0 ? &cand[l->cand] : NULL;
  nome[0] = sub[0] = 0; *idioma = NULL; *icone = NULL; *ativo = 0; *apagada = 0;
  switch (l->tipo) {
    case LR_NENHUMA:
      // The Off on top of the second's sources (Recommended) reads "Desligada".
      snprintf(nome, tn, "%s", i18n(l->slot && !(ver && !mais) ? "Sem segunda legenda" : "Desligada"));
      snprintf(sub, ts, "%s", i18n("Sem legenda"));
      *icone = "pl_eye-off";
      *ativo = l->slot ? !legenda2_identidade()[0] : !legendasui_slot_identidade(0)[0];
      break;
    case LR_MANTER_TEMP:
      snprintf(nome, tn, "%s", i18n("Manter ligada"));
      snprintf(sub, ts, "%s", i18n("Legenda temporária"));
      *icone = "pl_check";
      break;
    case LR_QUEIMAR: {
      int q = video_tpk_queimada_ou();
      const VideoFaixa *f = q >= 0 ? video_legenda(q) : NULL;
      snprintf(nome, tn, "%s", i18n("Queimar na imagem"));
      snprintf(sub, ts, "%s", f ? f->rotulo : i18n("Desligado"));
      *icone = "pl_captions";
      break; }
    case LR_QSEG:
      snprintf(nome, tn, "%s", i18n("Queimar na imagem"));
      snprintf(sub, ts, "TorBox Pro");
      *icone = "pl_captions";
      break;
    case LR_QFAIXA: {
      const VideoFaixa *f = video_legenda(l->n);
      snprintf(nome, tn, "%s", f ? f->rotulo : "?");
      snprintf(sub, ts, "%s", f && f->nome[0] ? f->nome : "ASS");
      *idioma = f ? f->idioma : NULL;
      *ativo = video_tpk_queimada_ou() == l->n;
      break; }
    case LR_IDIOMA: {
      // O idioma; embaixo, o titulo da que toca quando ela e deste idioma.
      int k;
      snprintf(nome, tn, "%s", nomeGrupo(l->idioma));
      if (chaveIdioma(l->idioma)[0]) *idioma = l->idioma; else *icone = "pl_captions";
      if (l->slot) {
        // The row of the slot "Usar como" points at: the SECOND's check
        // (before 06/11 it showed the main's, so Swedish as second had none).
        const char *s = legenda2_identidade();
        if (!s[0] || !mesmoGrupo(idiomaSegunda(), l->idioma)) break;
        for (k = 0; k < nCand; k++)
          if (!strcmp(cand[k].id, s)) {
            char t[96];
            legendasui_titulo(cand, nCand, k, t, sizeof t);
            juntar(sub, ts, t);
            juntar(sub, ts, cand[k].origem);
            break;
          }
        *ativo = legenda2_estado() == LEG2_ATIVA;
        if (!*ativo && estadoSecundaria()) { sub[0] = 0; juntar(sub, ts, estadoSecundaria()); }
        break;
      }
      for (k = 0; k < nCand; k++)
        if (mesmoGrupo(cand[k].idioma, l->idioma) && ativoNoSlot(0, &cand[k])) {
          // F11-10: "Principal · SRT · origem"; um titulo proprio ocupa o lugar do papel.
          char t[96];
          juntar(sub, ts, legendasui_titulo(cand, nCand, k, t, sizeof t) ? t : i18n("Principal"));
          juntar(sub, ts, !strcmp(cand[k].formato, "PGS") ? i18n("Imagem (PGS)") : cand[k].formato);
          juntar(sub, ts, cand[k].embutida ? i18n("Embutida") : cand[k].origem);
          *ativo = 1;
          break;
        }
      break; }
    case LR_MAIS:
      snprintf(nome, tn, "%s", i18n("Todas as legendas"));
      snprintf(sub, ts, "%s", i18n("Todas as legendas, com detalhes"));
      *icone = "aj_list-video";
      break;
    case LR_TRAD: {
      const char *s = tradResumo ? tradResumo() : NULL;
      snprintf(nome, tn, "%s", i18n("Traduzir para português"));
      snprintf(sub, ts, "%s", s ? s : "");
      *icone = "aj_sparkles";
      break; }
    case LR_SEGUNDA: {
      const char *si = legenda2_identidade()[0] ? idiomaSegunda() : "";
      snprintf(nome, tn, "%s", i18n("Segunda legenda"));
      snprintf(sub, ts, "%s", si[0] ? nomeIdioma(si) : i18n("Desligada"));
      *icone = "pl_layers";
      break; }
    case LR_ESTILO:
      snprintf(nome, tn, "%s", i18n("Estilo das legendas"));
      *icone = "aj_type";
      break;
    case LR_AUDIO:
      snprintf(nome, tn, "%s", i18n("Áudio"));
      snprintf(sub, ts, "%s", faixas_audio_resumo());
      *icone = "pl_audio-lines";
      break;
    case LR_BUSCAR: {
      int emCurso = buscaEmCurso();
      snprintf(nome, tn, "%s", i18n(emCurso ? "Buscando legendas…" : "Buscar legendas online"));
      snprintf(sub, ts, "%s", i18n(emCurso ? "A lista atualiza aqui automaticamente"
                                           : "Procurar nos add-ons instalados"));
      *icone = "aj_search";
      *apagada = emCurso;
      break; }
    case LR_SYNC: {
      // Title + the provider's state below; the chosen action is drawn
      // between < > on the right when the row has focus (desenharLinha).
      const char *s = estadoSync(l->slot);
      snprintf(nome, tn, "%s", i18n("Sincronia automática"));
      snprintf(sub, ts, "%s", s ? s : i18n("Desligado"));
      *icone = "aj_wand";
      break; }
    case LR_ALVO:
      snprintf(nome, tn, "%s", i18n("Usar como"));
      *icone = "pl_captions";
      break;
    case LR_ATRASO: {
      int v = l->slot ? legenda2_offset_manual() : player_leg_estilo()->atrasoMs;
      snprintf(nome, tn, "%s", i18n("Atraso"));
      if (!v) snprintf(sub, ts, "0 s");
      else { snprintf(sub, ts, "%+.2f s", v / 1000.0f); plrui_decimal(sub); }
      *icone = "aj_clock";
      break; }
    case LR_TBASE:
    case LR_CAND:
      if (!c) break;
      *idioma = c->idioma;
      *ativo = ativoNoSlot(l->slot, c) && (l->slot == 0 || legenda2_estado() == LEG2_ATIVA);
      { int nomeado = legendasui_titulo(cand, nCand, l->cand, nome, tn);
        if (nomeado) juntar(sub, ts, nomeIdioma(c->idioma));   // language is secondary
        if (!c->embutida && strcmp(c->rotulo, c->arquivo) && !nomeInutil(c, c->rotulo)) juntar(sub, ts, c->rotulo);
        if (!mais && !ver) {
          juntar(sub, ts, c->embutida ? i18n("Embutida") : c->origem);
          if (!strcmp(c->formato, "PGS")) juntar(sub, ts, i18n("Imagem (PGS)"));
          juntar(sub, ts, legendasui_tipo_rotulo(c));
        } else {
        const char *marca = c->embutida ? faixas_legenda_marca(c->indice) : NULL;
        juntar(sub, ts, c->embutida ? i18n("Embutida") : c->origem);
        juntar(sub, ts, !strcmp(c->formato, "PGS") ? i18n("Imagem (PGS)") : c->formato);
        { const char *t = legendasui_tipo_rotulo(c);
          if (t && !strstr(nome, t)) juntar(sub, ts, t); }
        juntar(sub, ts, c->arquivo);
        if (l->slot == 0 && marca) juntar(sub, ts, marca);
        }
      }
      if (l->slot == 1 && (ativoNoSlot(0, c) || bloqueadoNaSegunda(c->idioma))) {
        sub[0] = 0; juntar(sub, ts, i18n("Já é a principal")); *apagada = 1;
      } else if (l->slot == 1 && !legendasui_cand_secundaria_ok(c)) {
        sub[0] = 0;
        juntar(sub, ts, c->embutida ? i18n("Embutida como secundária: indisponível")
                                    : i18n("ASS como secundária: indisponível"));
        *apagada = 1;
      } else if (l->slot == 1 && ativoNoSlot(1, c) && estadoSecundaria()) {
        char b[160];
        snprintf(b, sizeof b, "%s", estadoSecundaria());
        sub[0] = 0; juntar(sub, ts, b);
      }
      break;
  }
}

static void ponteiroMenuAbrir(int i, int b);
// F11-10 (X0Nkd.png): linha compacta limpa na folha P4a 640 px.
static void desenharLinhaP4a(const LuiLinha *l, int idx, int sel, float f, float x, float y, float w, float h, float a) {
  char nome[96], sub[256];
  const char *idioma, *icone;
  int ativo, apagada;
  float dir = x + w - 16.0f, yc = y + h * 0.5f, aL = a;
  GfxRect lr = { x, y, w, h };
  textoLinha(l, nome, sizeof nome, sub, sizeof sub, &idioma, &icone, &ativo, &apagada);
  if (l->tipo == LR_NENHUMA) { snprintf(nome, sizeof nome, "%s", i18n("Desligado")); icone = "pl_captions-off"; }
  else if (l->tipo == LR_ATRASO) icone = "aj_timer";
  else if (l->tipo == LR_SYNC) icone = "pl_audio-waveform";
  else if (l->tipo == LR_SEGUNDA) icone = "pl_layers-2";
  else if (l->tipo == LR_MAIS) icone = "aj_list";
  if (apagada) aL = a * 0.55f;
  if (f > 0.002f) {
    float raio = NV_R_CARD / h;
    gfx_cor(lr, raio, GFX_TOK_RGB(NV_C_GLASS_FG_38), GFX_TOK_A(NV_C_GLASS_FG_38) * a * f);
    gfx_anel(lr, raio, NV_BORDER_FLOW00_FIELD, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a * f);
  }
  if (pont) ponteiro_alvo(x, y, w, h, ponteiroLinha, NULL, idx, 0);
  { const char *ic = icone ? icone : "pl_captions";
    gfx_icone((GfxRect){ x + 16.0f, yc - 12.0f, 24.0f, 24.0f }, ic,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), anim_mistura(0.72f, 1.0f, f) * aL); }
  if (ativo && (l->tipo == LR_IDIOMA || l->tipo == LR_CAND || l->tipo == LR_TBASE || l->tipo == LR_NENHUMA)) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_icone((GfxRect){ dir - 22.0f, yc - 11.0f, 22.0f, 22.0f }, "pl_check", ar, ag, ab, a);
    dir -= 22.0f + 10.0f;
  }
  if (l->tipo == LR_TRAD || l->tipo == LR_SEGUNDA || l->tipo == LR_BUSCAR || l->tipo == LR_MAIS ||
      l->tipo == LR_ESTILO || l->tipo == LR_AUDIO || l->tipo == LR_QUEIMAR) {
    gfx_icone((GfxRect){ dir - 22.0f, yc - 11.0f, 22.0f, 22.0f }, "pl_chevron-right",
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), anim_mistura(0.55f, 0.95f, f) * aL);
    dir -= 22.0f + 16.0f;
    if (l->tipo == LR_MAIS) {
      char nb[16];
      snprintf(nb, sizeof nb, "%d", nCand);
      TxtLinha ln = txt_linha(TXT_VOD_21R, nb, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(ln, dir - (float)ln.w, yc - (float)ln.h * 0.5f, aL * anim_mistura(0.62f, 0.92f, f));
      dir -= (float)ln.w + 12.0f;
    } else if ((l->tipo == LR_TRAD || l->tipo == LR_SEGUNDA || l->tipo == LR_AUDIO) && sub[0]) {
      TxtLinha lv = txt_linha_corta(TXT_VOD_21R, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 190.0f);
      txt_desenhar_alpha(lv, dir - (float)lv.w, yc - (float)lv.h * 0.5f, aL * anim_mistura(0.62f, 0.92f, f));
      dir -= (float)lv.w + 12.0f;
    }
  } else if (l->tipo == LR_ATRASO) {
    // As setas acendem com o foco e o valor recua para abrir lugar a elas.
    gfx_icone((GfxRect){ dir - 18.0f, yc - 9.0f, 18.0f, 18.0f }, "pl_chevron-right",
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.90f * a * f);
    dir -= 24.0f * f;
    { TxtLinha lv = txt_linha(TXT_VOD_21R, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(lv, dir - (float)lv.w, yc - (float)lv.h * 0.5f, aL * anim_mistura(0.62f, 0.92f, f));
      dir -= (float)lv.w + 6.0f; }
    gfx_icone((GfxRect){ dir - 18.0f, yc - 9.0f, 18.0f, 18.0f }, "pl_chevron-left",
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.90f * a * f);
    if (sel) dir -= 26.0f;
    if (pont) ponteiro_alvo(dir - 20.0f, y, x + w - dir + 20.0f, h, ponteiroLinha, ponteiroAtraso, idx,
                            (int)((dir + 40.0f) * gfx_escala()));
  } else if (l->tipo == LR_SYNC) {
    // A acao do foco e o estado em repouso ocupam o mesmo canto: um da lugar ao outro.
    const char *rot[4];
    int n = nAcoes(l->slot, rot, 4), k = syncAcao < n ? syncAcao : 0;
    float fa = n > 0 ? anim_clamp((f - 0.35f) / 0.65f, 0.0f, 1.0f) : 0.0f, fr = n > 0 ? 1.0f - anim_clamp(f / 0.65f, 0.0f, 1.0f) : 1.0f;
    float wa = 0.0f, wr = 0.0f;
    if (fa > 0.002f || (sel && n > 0)) {
      TxtLinha lv = txt_linha(TXT_G16B, rot[k], GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(lv, dir - (float)lv.w, yc - (float)lv.h * 0.5f, aL * fa);
      wa = (float)lv.w + 12.0f;
    }
    if (sub[0] && (fr > 0.002f || !sel)) {
      TxtLinha lv = txt_linha_corta(TXT_VOD_21R, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 220.0f);
      txt_desenhar_alpha(lv, dir - (float)lv.w, yc - (float)lv.h * 0.5f, aL * anim_mistura(0.62f, 0.92f, f) * fr);
      wr = (float)lv.w + 12.0f;
    }
    dir -= sel && n > 0 ? wa : wr;
  }
  { float tx = x + 56.0f, tw = dir - tx;
    float c = anim_mistura(243.0f, 255.0f, f), cs = anim_mistura(168.0f, 255.0f, f);
    int duasLinhas = (l->tipo == LR_IDIOMA || l->tipo == LR_CAND || l->tipo == LR_TBASE);
    if (duasLinhas && !sub[0] && l->tipo == LR_IDIOMA) {
      int topo = topoDoIdioma(l->idioma, l->slot);
      if (topo >= 0 && topo < nCand) {
        juntar(sub, sizeof sub, cand[topo].embutida ? i18n("Embutida") : cand[topo].origem);
        if (cand[topo].formato[0]) juntar(sub, sizeof sub, cand[topo].formato);
      }
    }
    { TxtLinha ln = brancaCorta(TXT_VOD_22M, nome, tw), lf = f > 0.002f ? brancaCorta(TXT_VOD_22B, nome, tw) : ln;
      if (duasLinhas && sub[0]) {
        TxtLinha ls = brancaCorta(TXT_VOD_16M, sub, tw);
        float th = (float)ln.h + 4.0f + (float)ls.h, ty = y + (h - th) * 0.5f;
        plrTextoMorfa(ln, lf, f, tx, ty + (float)ln.h * 0.5f, c / 255.0f, c / 255.0f, (c - 2.0f) / 255.0f, aL);
        txtTom(ls, tx, ty + (float)ln.h + 4.0f, cs, aL);
      } else {
        plrTextoMorfa(ln, lf, f, tx, yc, c / 255.0f, c / 255.0f, (c - 2.0f) / 255.0f, aL);
      } } }
}

static void desenharLinha(const LuiLinha *l, int idx, int sel, float f, float x, float y, float w, float a) {
  char nome[96], sub[256];
  const char *idioma, *icone;
  int ativo, apagada;
  float dir = x + w - 22.0f, aL = a;
  GfxRect lr = { x, y, w, LU_LN_H };
  textoLinha(l, nome, sizeof nome, sub, sizeof sub, &idioma, &icone, &ativo, &apagada);
  if (apagada) aL = a * 0.55f;
  luLinhaFoco(lr, 16.0f, a * f);
  if (pont) ponteiro_alvo(x, y, w, LU_LN_H, ponteiroLinha, NULL, idx, 0);
  rosto((GfxRect){ x + 22.0f, y + (LU_LN_H - 52.0f) * 0.5f, 52.0f, 52.0f }, idioma, icone, f, aL);
  if (ativo) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_icone((GfxRect){ dir - 28.0f, y + (LU_LN_H - 28.0f) * 0.5f, 28.0f, 28.0f }, "pl_check", ar, ag, ab, a);
    dir -= 28.0f + 12.0f;
  }
  if (l->tipo == LR_ALVO) {
    const char *rot[2] = { "Principal", "Secundária" };
    int cont[2] = { -1, -1 };
    float sw = plrui_seg(rot, cont, 2, alvo, sel, -1.0f, 0, a);
    plrui_seg(rot, cont, 2, alvo, sel, dir - sw, y + (LU_LN_H - 54.0f) * 0.5f, a);
    if (pont) {   // o primeiro segmento mede o que mede o segmentado de um so
      float w0 = plrui_seg(rot, cont, 1, alvo, sel, -1.0f, 0, a);
      ponteiro_alvo(dir - sw, y + (LU_LN_H - 54.0f) * 0.5f, w0, 54.0f, ponteiroLinha, ponteiroAlvoSeg, idx, 0);
      ponteiro_alvo(dir - sw + w0, y + (LU_LN_H - 54.0f) * 0.5f, sw - w0, 54.0f, ponteiroLinha, ponteiroAlvoSeg, idx, 1);
    }
    dir -= sw + 12.0f;
  } else if (l->tipo == LR_QSEG) {
    const char *rot[2] = { "Ligado", "Desligado" };
    int cont[2] = { -1, -1 }, e = queimarLigado() ? 0 : 1;
    float sw = plrui_seg(rot, cont, 2, (float)e, sel, -1.0f, 0, a);
    plrui_seg(rot, cont, 2, (float)e, sel, dir - sw, y + (LU_LN_H - 54.0f) * 0.5f, a);
    if (pont) {
      float w0 = plrui_seg(rot, cont, 1, (float)e, sel, -1.0f, 0, a);
      ponteiro_alvo(dir - sw, y + (LU_LN_H - 54.0f) * 0.5f, w0, 54.0f, ponteiroLinha, ponteiroQSeg, idx, 0);
      ponteiro_alvo(dir - sw + w0, y + (LU_LN_H - 54.0f) * 0.5f, sw - w0, 54.0f, ponteiroLinha, ponteiroQSeg, idx, 1);
    }
    dir -= sw + 12.0f;
  } else if (!mais && !ver && (l->tipo == LR_CAND || l->tipo == LR_NENHUMA)) {
    // (No pill on the AutoSync row: only the primary syncs, and the title
    // needs the width next to the < action > discs.)
    // In "Mais opções" the slot is the "Usar como" row at the top: no pill per
    // row, so the details (release name) get the width.
    if (ativo) dir -= pilulaSlot(l->slot, l->slot == 0 && faixas_legenda_temporaria_ativa(), dir, y + LU_LN_H * 0.5f, f, aL) + 12.0f;
  }
  // GRUPO DE IDIOMA: quantas fontes e o chevron (OK abre as fontes).
  if (l->tipo == LR_IDIOMA) {
    char nb[16];
    TxtLinha t;
    gfx_icone((GfxRect){ dir - 24.0f, y + (LU_LN_H - 24.0f) * 0.5f, 24.0f, 24.0f }, "pl_chevron-right", 1, 1, 1, anim_mistura(0.5f, 0.9f, f) * aL);
    dir -= 24.0f + 10.0f;
    snprintf(nb, sizeof nb, "%d", l->n);
    t = txt_linha(TXT_G16B, nb, 243, 242, 239, 255);
    dir -= (float)t.w;
    txt_desenhar_alpha(t, dir, y + (LU_LN_H - (float)t.h) * 0.5f, aL * anim_mistura(150.0f, 230.0f, f) / 255.0f);
    dir -= 14.0f;
  }
  // O chevron diz "tem mais atras deste OK" (o das Ajustes): a linha com acoes
  // (segure OK) e "Todas as legendas". Mesmo icone do resto do app.
  else if ((!mais && !ver && (temMenu(l) || l->tipo == LR_MAIS)) || l->tipo == LR_QUEIMAR ||
           l->tipo == LR_TRAD || (l->tipo == LR_BUSCAR && !buscaEmCurso())) {
    gfx_icone((GfxRect){ dir - 24.0f, y + (LU_LN_H - 24.0f) * 0.5f, 24.0f, 24.0f }, "pl_chevron-right", 1, 1, 1, anim_mistura(0.5f, 0.9f, f) * aL);
    if (pont && l->tipo != LR_TRAD && l->tipo != LR_MAIS && l->tipo != LR_BUSCAR) ponteiro_alvo(dir - 40.0f, y, 40.0f, LU_LN_H, ponteiroLinha, ponteiroMenuAbrir, idx, 0);
    dir -= 24.0f + 10.0f;
  }
  if (l->tipo == LR_SYNC && f > 0.002f) {
    float dirRep = dir, aCheio = a;
    a *= f;
    // The chosen action between < > discs; a disc dims with nothing beyond it.
    const char *rot[4];
    int n = nAcoes(l->slot, rot, 4);
    if (n == 1) {
      // R4: a unica acao (Desfazer) e um botao, nao um seletor com setas.
      TxtLinha t = txt_linha(TXT_G16B, rot[0], 243, 242, 239, 255);
      float cy = y + LU_LN_H * 0.5f, bw = (float)t.w + 28.0f;
      dir -= bw;
      gfx_cor((GfxRect){ dir, cy - 15.0f, bw, 30.0f }, 0.5f, 1, 1, 1, 0.10f * a);
      txt_desenhar_alpha(t, dir + 14.0f, cy - (float)t.h * 0.5f, a);
      dir -= 12.0f;
    } else if (n > 1) {
      int k = syncAcao < n ? syncAcao : 0;
      TxtLinha t = txt_linha(TXT_G16B, rot[k], 243, 242, 239, 255);
      float cy = y + LU_LN_H * 0.5f, dw = 30.0f, ad = k < n - 1 ? 1.0f : 0.3f, ae = k > 0 ? 1.0f : 0.3f;
      dir -= dw; gfx_cor((GfxRect){ dir, cy - 15.0f, dw, 30.0f }, 0.5f, 1, 1, 1, 0.10f * ad * a);
      gfx_icone((GfxRect){ dir + 6.0f, cy - 9.0f, 18.0f, 18.0f }, "pl_chevron-right", 1, 1, 1, ad * a);
      if (pont) ponteiro_alvo(dir - 6.0f, cy - 21.0f, dw + 12.0f, 42.0f, ponteiroLinha, ponteiroSyncPasso, idx, 1);
      dir -= 10.0f + (float)t.w;
      txt_desenhar_alpha(t, dir, cy - (float)t.h * 0.5f, a);
      dir -= 10.0f + dw; gfx_cor((GfxRect){ dir, cy - 15.0f, dw, 30.0f }, 0.5f, 1, 1, 1, 0.10f * ae * a);
      gfx_icone((GfxRect){ dir + 6.0f, cy - 9.0f, 18.0f, 18.0f }, "pl_chevron-left", 1, 1, 1, ae * a);
      if (pont) ponteiro_alvo(dir - 6.0f, cy - 21.0f, dw + 12.0f, 42.0f, ponteiroLinha, ponteiroSyncPasso, idx, -1);
      dir -= 12.0f;
    }
    a = aCheio;
    if (!sel) dir = dirRep;
  }
  if (l->tipo == LR_ATRASO) {
    // Regua: trilho de -60 a +60 s, marca no zero, preenchido do zero ate o
    // valor na cor de destaque; o botao so aparece com a linha em foco.
    int v = l->slot ? legenda2_offset_manual() : player_leg_estilo()->atrasoMs;
    float tw = 260.0f, tx = dir - tw - 6.0f, cy = y + LU_LN_H * 0.5f;
    float k = (float)v / (float)LU_ATRASO_MAX, px, ar, ag, ab, al = anim_mistura(0.55f, 1.0f, f) * a;
    k = k < -1.0f ? -1.0f : k > 1.0f ? 1.0f : k;
    px = tx + tw * 0.5f + k * tw * 0.5f;
    ajustes_acento_marca(&ar, &ag, &ab);
    gfx_cor((GfxRect){ tx, cy - 3.0f, tw, 6.0f }, 0.5f, 1, 1, 1, 0.14f * al);
    if (v) gfx_cor((GfxRect){ v > 0 ? tx + tw * 0.5f : px, cy - 3.0f, fabsf(px - (tx + tw * 0.5f)), 6.0f }, 0.5f, ar, ag, ab, al);
    gfx_cor((GfxRect){ tx + tw * 0.5f - 1.0f, cy - 9.0f, 2.0f, 18.0f }, 0, 1, 1, 1, 0.38f * al);
    { float rb = anim_mistura(6.0f, 9.0f, f), rf = rb + 3.0f;   // o botao cresce no lugar
      gfx_cor((GfxRect){ px - rf, cy - rf, rf * 2.0f, rf * 2.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_ISLAND), a * f);
      gfx_cor((GfxRect){ px - rb, cy - rb, rb * 2.0f, rb * 2.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), al); }
    if (pont) ponteiro_alvo(tx - 12.0f, y, tw + 24.0f, LU_LN_H, ponteiroLinha, ponteiroAtraso, idx,
                            (int)((tx + tw * 0.5f) * gfx_escala()));
    dir = tx - 18.0f;
  }
  { float tx = x + 22.0f + 52.0f + 18.0f, tw = dir - tx;
    int cs = 122;
    TxtLinha ln = brancaCorta(TXT_ILHA_FORTE, nome, tw);
    TxtLinha ls = txt_linha_corta(TXT_ILHA_GENERO, sub, cs, cs, cs - 2, 255, tw);
    float th = (float)ln.h + (sub[0] ? 5.0f + (float)ls.h : 0.0f), ty = y + (LU_LN_H - th) * 0.5f;
    txtTom(ln, tx, ty, anim_mistura(219.0f, 255.0f, f), aL);
    if (sub[0]) txt_desenhar_alpha(ls, tx, ty + (float)ln.h + 5.0f, aL); }
}

static void ponteiroMenu(int i, int b) { (void)b; if (menu) menuFoco = i; }
static void ponteiroMenuEscolher(int i, int b) { (void)b; if (menu) { menuFoco = i; menuEscolher(); } }
static void ponteiroMenuAbrir(int i, int b) { (void)b; if (ponteiroAqui(i)) { focar(i); abrirMenu(); } }

// O DROPDOWN do segure OK: a ilha e as linhas do menu do cartaz (ctxmenu.c),
// ancorado ABAIXO da linha focada. Sem lugar embaixo, abre acima dela.
#define LU_MENU_PAD 14.0f
static const CtxLinha menuLin[3] = {
  { "Usar como principal", "pl_captions" },
  { "Usar como segunda legenda (junto)", "pl_layers" },
  { "Ver todas deste idioma", "aj_list-video" },
};
// With a second subtitle on, the "second" action on its own row (or on the
// "Combinacao atual" pair) turns it off: once both were together the menu had
// no way back out except scrolling to the "Sem segunda legenda" row.
static int menuTiraSecundaria(void) {
  const char *sec = legenda2_identidade();
  int i;
  if (!sec[0] || menuTipo == LR_NENHUMA) return 0;
  if (!strcmp(menuCand.id, sec)) return 1;
  i = menuRecomendada && menuCand.id[0] ? recomendada(menuCand.idioma, 1) : -1;
  return i >= 0 && !strcmp(cand[i].id, sec);
}
static const char *menuRot(int i) {
  return i18n(i == 1 && menuTiraSecundaria() ? "Sem segunda legenda" : menuLin[i].rot);
}
static const char *menuIcone(int i) { return i == 1 && menuTiraSecundaria() ? "pl_eye-off" : menuLin[i].icone; }
static GfxRect menuGeo(GfxRect c) {
  CtxLinha l[3];
  float ry = c.y + LU_PAD_Y + LU_TIT_H + 14.0f + (foco - rolagem) * (LU_LN_H + LU_LN_VAO);
  float w = 0.0f, h = LU_MENU_PAD * 2.0f + 3 * ctx_menu_passo() - 4.0f, y;
  for (int i = 0; i < 3; i++) { l[i].rot = menuRot(i); l[i].icone = menuIcone(i); }
  w = ctx_menu_largura(l, 3);
  y = ry + LU_LN_H + 6.0f;
  if (y + h > NV_VTELA_H - 24.0f) y = ry - 6.0f - h;
  return (GfxRect){ c.x + c.w - LU_PAD_X - 8.0f - w, y, w, h };
}

static void desenharMenu(GfxRect c, float a) {
  GfxRect m = menuGeo(c);
  m.y += (1.0f - menuT) * -10.0f;
  a *= menuT;
  gfx_cor(m, 32.0f / m.h, .071f, .075f, .086f, a);   // as linhas de baixo nao aparecem por tras
  ctx_menu_ilha(m, 32.0f, a);
  if (menuT > 0.9f) ponteiro_camada();
  for (int i = 0; i < 3; i++) {
    GfxRect r = { m.x + LU_MENU_PAD, m.y + LU_MENU_PAD + i * ctx_menu_passo(), m.w - LU_MENU_PAD * 2.0f, 60.0f };
    int disponivel = i != 2 || (menuCand.id[0] && !ver);
    ctx_menu_linha(r, menuRot(i), menuIcone(i), menuFocoA[i], disponivel ? a : a * 0.35f, -1.0f);
    if (disponivel && menuT > 0.9f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroMenu, ponteiroMenuEscolher, i, 0);
  }
}

#include "legendasui_tv.inc"
void legendasui_corpo(GfxRect c, float a) {
  if (ltv.modo && player_osd_novo() && layout_tv_ativo()) { ltvCorpo(c, a); return; }
  float x0 = c.x + LU_PAD_X, w = c.w - LU_PAD_X * 2.0f, y = c.y + LU_PAD_Y;
  int vis = luVis(), fim, i;
  montarLinhas();
  pont = !menu && a > 0.99f && ponteiro_ativo();
  if (luModoP4a()) {
    // F11-10 (X0Nkd.png): sem cabecalho/abas legadas [Faixas | Estilo];
    // 3 secoes limpas (Recomendadas, Sincronia, Mais) diretamente abaixo do cabecalho da Ilha.
    static const char *const SEC_TIT[3] = { "Recomendadas", "Sincronia", "Mais" };
    static PlrRola rola;
    int inicio, rolando;
    float rol, desce = 0.0f, total = 0.0f, fimY = c.y + luAlturaP4a(&inicio) - LU_P4A_PAD;
    x0 = c.x + LU_P4A_PAD;
    w = c.w - LU_P4A_PAD * 2.0f;
    y = c.y + LU_P4A_TOPO;
    // As secoes sao uma coluna so: rola em px, com a linha de cima como alvo.
    for (i = 0; i < nLinhasV; i++) {
      float bloco = (luInicioSecao(i) ? LU_SEC_H + LU_LN_VAO : 0.0f) + luAlturaLinhaP4a(&linhas[i]) + LU_LN_VAO;
      if (i < inicio) desce += bloco;
      total += bloco;
    }
    total -= LU_LN_VAO;
    rol = plrRola(&rola, desce);
    rolando = rol != desce;
    GfxRecorteAnt recRol = {0};
    if (rolando) { recRol = plrRecorte((GfxRect){ x0, y, w, fimY - y }); pont = 0; }
    y -= rol;
    for (i = 0; i < nLinhasV; i++) {
      int titulo = luInicioSecao(i);
      float lh = luAlturaLinhaP4a(&linhas[i]), bloco = (titulo ? LU_SEC_H + LU_LN_VAO : 0.0f) + lh;
      // Nunca recortar o texto da proxima acao na borda inferior. A
      // barra indica que a lista continua mesmo durante a transicao.
      if (y + bloco > fimY + 0.5f) break;
      if (rolando ? y + bloco < c.y + LU_P4A_TOPO : i < inicio) { y += bloco + LU_LN_VAO; continue; }
      if (titulo) {
        luDesenharSecao(x0, y, w, i18n(SEC_TIT[luSecaoDe(linhas[i].tipo)]), a);
        y += LU_SEC_H + LU_LN_VAO;
      }
      desenharLinhaP4a(&linhas[i], i, i == foco, foco_vivo(&foco, i, i == foco), x0, y, w, lh, a);
      y += lh + LU_LN_VAO;
    }
    if (rolando) gfx_recorte_voltar(recRol);
    float topo = c.y + LU_P4A_TOPO, janela = fimY - topo;
    if (janela > 0 && total > janela + .5f) {
      float x = c.x + c.w - 18.0f, marca = fmaxf(40.0f, janela * janela / total);
      float pos = (janela - marca) * anim_clamp(rol / (total - janela), 0.0f, 1.0f);
      gfx_cor((GfxRect){ x, topo, 4, janela }, 2 / janela, 1, 1, 1, .08f * a);
      gfx_cor((GfxRect){ x, topo + pos, 4, marca }, 2 / marca, 1, 1, 1, .38f * a);
    }
    if (aviso[0] && (Sint32)(avisoAte - SDL_GetTicks()) > 0) {
      TxtLinha l = txt_linha_corta(TXT_ILHA_APOIO, aviso, 255, 214, 120, 255, w - 20.0f);
      txt_desenhar_alpha(l, x0 + 10.0f, y + 6.0f, a);
    }
    if (menu) {
      gfx_sem_recorte(); desenharMenu(c, a);
      gfx_recorte(c.x, c.y, c.w, c.h);
    }
    return;
  }
  { TxtLinha t = txt_linha(TXT_ILHA_PERGUNTA, ver && verQ ? i18n("Queimar na imagem") : ver ? nomeIdioma(verIdioma) : i18n("Todas as legendas"), 243, 242, 239, 255);
    txt_desenhar_alpha(t, x0 + 10.0f, y, a); }
  y += LU_TIT_H + 14.0f;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    if (!toquerol_livre(&toqueLegendas)) {
      ajustarRolagem(vis);
      toqueLegendasOffset = rolagem * (LU_LN_H + LU_LN_VAO);
    }
    { float passo = LU_LN_H + LU_LN_VAO;
    int n = nLinhasV < vis ? nLinhasV : vis;
    float area = n * passo - (n > 0 ? LU_LN_VAO : 0);
    GfxRect ilha;
    int ptr = pont;
    toquerol_vincular(&toqueLegendas, (GfxRect){x0, y, w, area}, gfx_escala(),
                     0, nLinhasV * passo - LU_LN_VAO - area, 1, &toqueLegendasOffset);
    if (aberto && a > 0.99f) ponteiro_rolagem(toqueLegendasRolar);
    gfx_recorte(x0, y, w, area);
    for (i = 0; i < nLinhasV; i++) {
      float ry = y + i * passo - toqueLegendasOffset;
      if (ry + LU_LN_H < y || ry > y + area) continue;
      pont = ptr && ry >= y && ry + LU_LN_H <= y + area;
      desenharLinha(&linhas[i], i, i == foco, foco_vivo(&rolagem, i, i == foco), x0, ry, w, a);
      if (ptr && !pont) ponteiro_alvo_faixa(x0, ry, w, LU_LN_H, y, y + area, ponteiroLinha, NULL, i, 0);
    }
    pont = ptr;
    if (plrilha_rect(&ilha)) gfx_recorte(ilha.x, ilha.y, ilha.w, ilha.h);
    else gfx_recorte(c.x, c.y, c.w, c.h);
    y += area + 14.0f;
    }
  } else
#endif
  {
    ajustarRolagem(vis);
    static PlrRola rola;
    float rol = plrRola(&rola, (float)rolagem), passo = LU_LN_H + LU_LN_VAO;
    fim = rolagem + vis; if (fim > nLinhasV) fim = nLinhasV;
    GfxRecorteAnt recRol = {0};
    if (rol != (float)rolagem) { recRol = plrRecorte((GfxRect){ x0, y, w, (fim - rolagem) * passo - LU_LN_VAO }); pont = 0; }
    for (i = (int)rol; i < nLinhasV && (float)i < rol + (float)vis; i++)
      desenharLinha(&linhas[i], i, i == foco, foco_vivo(&rolagem, i, i == foco), x0, y + ((float)i - rol) * passo, w, a);
    if (rol != (float)rolagem) gfx_recorte_voltar(recRol);
    y += (fim - rolagem) * LU_LN_H + (fim - rolagem > 0 ? (fim - rolagem - 1) * LU_LN_VAO : 0.0f) + 14.0f;
  }
  gfx_cor((GfxRect){ x0, y, w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * a);
  { float yc = y + 16.0f + 15.0f;
    if (aviso[0] && (Sint32)(avisoAte - SDL_GetTicks()) > 0) {
      TxtLinha l = txt_linha_corta(TXT_ILHA_APOIO, aviso, 255, 214, 120, 255, w - 20.0f);
      txt_desenhar_alpha(l, x0 + 10.0f, yc - (float)l.h * 0.5f, a);
    } }
  if (menu) {
    // The island clips its body; the side menu extends outside that rectangle.
    gfx_sem_recorte(); desenharMenu(c, a);
    gfx_recorte(c.x, c.y, c.w, c.h);
  }
}
int legendasui_pagina(void) { return (mais ? 1 : 0) | (ver ? 2 : 0) | (verQ ? 4 : 0) | alvo << 3; }
void legendasui_corpo_de(int pagina, GfxRect c, float a) {
  int m = mais, v = ver, q = verQ, al = alvo, f = foco, r = rolagem;
  char chave[sizeof focoChave];
  memcpy(chave, focoChave, sizeof chave);
  mais = pagina & 1; ver = (pagina & 2) != 0; verQ = (pagina & 4) != 0; alvo = pagina >> 3;
  legendasui_corpo(c, a);
  mais = m; ver = v; verQ = q; alvo = al; foco = f; rolagem = r;
  memcpy(focoChave, chave, sizeof chave);
  montarLinhas();
}

// --- the second subtitle on screen ---------------------------------------------------
// TOP BAND. The primary keeps the bottom (where the person's position setting
// puts it, above the controls and the next-episode card). The second subtitle
// takes the top of the picture, the convention of mpv's secondary-sid: it
// never competes with a multi-line primary, with the progress bar, with the
// skip/next-episode buttons or with the OSD, which all live at the bottom.
// What does live at the top is the clock island (and the format badges next
// to it while the OSD is up): the band moves below them while the controls
// are up and squeezes to the side of a grown island (the subtitle panel).
#define LEG2_LINHAS 4
static float bandaFim;
static float larguraSecundaria(void) { return NV_TELA_W - 120.0f; }

static void corEstilo(int i, int *r, int *g, int *b) {
  unsigned c = video_leg_cor_rgb(i);
  *r = (c >> 16) & 255; *g = (c >> 8) & 255; *b = c & 255;
}

typedef struct { TxtLinha cor, borda; } Leg2Linha;

// Arabic/Hebrew: shape + visual order of an already wrapped line (bidi.c),
// in place. Latin text is left byte-identical.
static void visualLinha(TxtFamilia fam, TxtEstilo est, char *linha) {
  char v[768];
  if (txt_bidi_legenda(fam, est, linha, v, sizeof v) > 0) memcpy(linha, v, strlen(v) + 1);
}

static int quebrar(const LegendaCue *c, const VideoLegendaEstilo *e, TxtEstilo est, int r, int g, int b, int borda, unsigned corBorda,
                   float maxW, Leg2Linha *out, int max) {
  char texto[768], *linha, *salva;
  TxtFamilia fam = legfontes_caminho(1) ? TXT_FAMILIA_IMPORTADA2 :
    ajustes_leg2_fonte_principal() && legfontes_caminho(0) ? TXT_FAMILIA_IMPORTADA1 : (TxtFamilia)e->familia;
  int enf = (c->negrito || e->negrito ? TXT_ENF_NEGRITO : 0) | (c->italico ? TXT_ENF_ITALICO : 0);
  int enfBorda = enf;
  int n = 0;
  snprintf(texto, sizeof texto, "%s", c->texto);
  for (linha = strtok_r(texto, "\n", &salva); linha && n < max; linha = strtok_r(NULL, "\n", &salva)) {
    char atual[768] = "", tent[768], *pal, *sp;
    for (pal = strtok_r(linha, " ", &sp); pal; pal = strtok_r(NULL, " ", &sp)) {
      snprintf(tent, sizeof tent, "%s%s%s", atual, atual[0] ? " " : "", pal);
      if (atual[0] && txt_linha_corta_enfase(est, tent, r, g, b, 255, 1e9f, fam, enf).w > maxW) {
        if (n >= max) break;
        visualLinha(fam, est, atual);
        out[n].cor = txt_linha_corta_enfase(est, atual, r, g, b, 255, maxW, fam, enf);
        out[n].borda = borda ? txt_linha_corta_enfase(est, atual, (corBorda >> 16) & 255, (corBorda >> 8) & 255, corBorda & 255, 255, maxW, fam, enfBorda) : (TxtLinha){0};
        n++;
        snprintf(atual, sizeof atual, "%s", pal);
      } else snprintf(atual, sizeof atual, "%s", tent);
    }
    if (atual[0] && n < max) {
      visualLinha(fam, est, atual);
      out[n].cor = txt_linha_corta_enfase(est, atual, r, g, b, 255, maxW, fam, enf);
      out[n].borda = borda ? txt_linha_corta_enfase(est, atual, (corBorda >> 16) & 255, (corBorda >> 8) & 255, corBorda & 255, 255, maxW, fam, enfBorda) : (TxtLinha){0};
      n++;
    }
  }
  return n;
}

void legendasui_banda_zerar(void) { bandaFim = 0.0f; }

// Same eight vertical offsets as baseLegendaPrincipal. The player supplies its
// actual safe bottom anchor (controls, mobile transport and next-episode card).
// Remove the primary's offset before applying the independent secondary one.
static float deslocamentoPosicao(int posicao) {
  return posicao >= 3 ? -(posicao - 3) * 48.0f : (3 - posicao) * 20.0f;
}

// Estilo proprio da segunda legenda (Ajustes): cada campo "igual a principal"
// (0 / -1) segue o estilo da principal, como era antes.
static VideoLegendaEstilo estiloSecundario(const VideoLegendaEstilo *e, TxtEstilo *est, int *r, int *g, int *b,
                                           int *fundo, int *borda) {
  VideoLegendaEstilo secundario;
  int pct;
  ajustes_leg2_estilo(e, &secundario);
  pct = secundario.tamanho;
  if (pct < TXT_LEG_PCT_MIN) pct = TXT_LEG_PCT_MIN;
  if (pct > TXT_LEG_PCT_MAX) pct = TXT_LEG_PCT_MAX;
  pct = (pct / 10) * 10;
  *est = (TxtEstilo)(TXT_LEG_50 + (pct - TXT_LEG_PCT_MIN) / 10);
  corEstilo(secundario.cor, r, g, b);
  *fundo = secundario.fundo;
  *borda = secundario.borda;
  return secundario;
}

void legendasui_desenhar_secundaria(const LegendasGeo *g) {
  LegendaCue cues[LEGENDA_SIMULTANEAS];
  Leg2Linha ln[LEG2_LINHAS];
  const VideoLegendaEstilo *principal = player_leg_estilo_efetivo();
  VideoLegendaEstilo secundario;
  const VideoLegendaEstilo *e = &secundario;
  int n, i, nl = 0, r, gg, b, fundo, borda, posicao = ajustes_leg2_posicao();
  float topo, x0 = 60.0f, x1 = 60.0f + larguraSecundaria(), alpha, bgAlpha, y, altura = 0.0f;
  float xs[LEG2_LINHAS];
  int vao;
  TxtEstilo est;
  GfxRect il;
  bandaFim = 0.0f;
  // Minimised player / window animation: the second line has nowhere honest
  // to go, and the primary still identifies the scene.
  if (!g || g->videoW < NV_TELA_W * 0.6f) return;
  if (g->lugarPrincipal) posicao = -1;           // the main's dialogue spot wins (06/11)
  if ((posicao >= 0 || g->lugarPrincipal) && g->baseY <= 0.0f) return;   // needs the real safe anchor
  n = legenda2_cues(g->pos, cues, LEGENDA_SIMULTANEAS);
  if (n <= 0) return;
  secundario = estiloSecundario(principal, &est, &r, &gg, &b, &fundo, &borda);
  alpha = leg_opacidade_alpha(e->opacidade) * g->alpha;
  bgAlpha = (float)video_leg_fundo_opacidade(e) / 100.0f * g->alpha;
  vao = video_leg_espaco(e);
  topo = 48.0f + 72.0f * (g->osd < 0 ? 0 : g->osd > 1 ? 1 : g->osd);
  if (g->videoY > topo) topo = g->videoY + 24.0f;   // letterbox: start on the picture
  if (posicao < 0 && !g->junto && !g->lugarPrincipal && plrilha_rect(&il)) {
    float s = gfx_escala_ui();
    il.x *= s; il.y *= s; il.w *= s; il.h *= s;
    if (il.y < topo + 260.0f && il.y + il.h > topo) {
      if (il.y + il.h + 16.0f < topo + 120.0f) topo = il.y + il.h + 16.0f;   // small pill: go under it
      else if (il.x + il.w * 0.5f > NV_TELA_W * 0.5f) x1 = il.x - 32.0f;
      else x0 = il.x + il.w + 32.0f;
      if (x1 - x0 < 560.0f) { x0 = 60.0f; x1 = 60.0f + larguraSecundaria(); topo = il.y + il.h + 16.0f; }
    }
  }
  for (i = 0; i < n && nl < LEG2_LINHAS; i++)
    nl += quebrar(&cues[i], e, est, r, gg, b, borda, ajustes_leg_borda_rgb(e->corBorda), x1 - x0, ln + nl, LEG2_LINHAS - nl);
  for (i = 0; i < nl; i++) altura += (float)ln[i].cor.h + (i ? (float)vao : 0.0f);
  if (g->lugarPrincipal) {
    // Signs & Songs main: the second is the dialogue, where the main's would be.
    topo = g->baseY - altura;
    if (topo < 8.0f) topo = 8.0f;
  } else if (g->junto || posicao >= 0) {
    // Stacked: the whole block ends just above the primary (2-line cues grow
    // upward, never over it) and stays inside the picture.
    if (posicao >= 0)
      topo = g->baseY - deslocamentoPosicao(principal->posicao) + deslocamentoPosicao(posicao) - altura;
    else topo = g->baseY - 10.0f - altura;
    if (topo < 8.0f) topo = 8.0f;
  }
  y = topo;
  for (i = 0; i < nl; i++) {
    const TxtLinha *l = &ln[i].cor;
    xs[i] = (x0 + x1) * 0.5f - (float)l->w * 0.5f;
  }
  // UMA caixa para o bloco inteiro: a segunda legenda tinha o mesmo defeito da
  // principal (uma caixa por linha, sobrepostas no encontro).
  if (fundo && bgAlpha > 0.0f && nl > 0) {
    float bx0 = xs[0], bx1 = xs[0] + ln[0].cor.w;
    for (i = 1; i < nl; i++) {
      if (xs[i] < bx0) bx0 = xs[i];
      if (xs[i] + ln[i].cor.w > bx1) bx1 = xs[i] + ln[i].cor.w;
    }
    gfx_cor((GfxRect){ bx0 - 18.0f, y - 6.0f, bx1 - bx0 + 36.0f, altura + 12.0f },
            .16f, 0, 0, 0, bgAlpha);
  }
  /* Owner 14/11/2026: faded as ONE picture, like the main (player.c
   * desenharBloco): the background box first, then border + text composed at 1
   * in a group drawn once with the opacity. */
  player_legenda_app_marcar();   // tpkborda: the premultiplied layer (player.c)
  { static GfxGrupo grupo;
    float m = 0.0f, a, w = 0.0f;
    for (i = 0; i < nl; i++) if ((float)ln[i].cor.w > w) w = (float)ln[i].cor.w;
    a = gfx_grupo_comecar(&grupo, (GfxRect){ (x0 + x1) * 0.5f - w * 0.5f - m, y - m, w + 2.0f * m + 6.0f, altura + 2.0f * m + 6.0f },
                          alpha) ? 1.0f : alpha;
    for (i = 0; i < nl; i++) {
      TxtLinha l = ln[i].cor;
      txt_desenhar_borda(ln[i].borda, xs[i], y, borda, a);
      txt_desenhar_alpha(l, xs[i], y, a);
      y += (float)l.h + (float)vao;
    }
    gfx_grupo_terminar(&grupo, alpha); }
  if (posicao < 0 && !g->junto && !g->lugarPrincipal) bandaFim = y;
}

// Altura do bloco da segunda legenda agora (0 = nada a mostrar). O player usa
// para abrir lugar EMBAIXO da principal no modo "Junto da principal".
float legendasui_altura_secundaria(const LegendasGeo *g) {
  LegendaCue cues[LEGENDA_SIMULTANEAS];
  Leg2Linha ln[LEG2_LINHAS];
  const VideoLegendaEstilo *principal = player_leg_estilo_efetivo();
  VideoLegendaEstilo secundario;
  const VideoLegendaEstilo *e = &secundario;
  int n, i, nl = 0, r, gg, b, fundo, borda;
  float altura = 0.0f;
  TxtEstilo est;
  if (!g || g->videoW < NV_TELA_W * 0.6f) return 0.0f;
  if (ajustes_leg2_posicao() >= 0) return 0.0f;   // manual position overrides stacking
  n = legenda2_cues(g->pos, cues, LEGENDA_SIMULTANEAS);
  if (n <= 0) return 0.0f;
  secundario = estiloSecundario(principal, &est, &r, &gg, &b, &fundo, &borda);
  for (i = 0; i < n && nl < LEG2_LINHAS; i++)
    nl += quebrar(&cues[i], e, est, r, gg, b, borda, ajustes_leg_borda_rgb(e->corBorda), larguraSecundaria(), ln + nl, LEG2_LINHAS - nl);
  for (i = 0; i < nl; i++) altura += (float)ln[i].cor.h + (i ? (float)video_leg_espaco(e) : 0.0f);
  return altura;
}

float legendasui_topo_livre(float minimo) {
  return bandaFim > 0.0f && bandaFim + 12.0f > minimo ? bandaFim + 12.0f : minimo;
}
