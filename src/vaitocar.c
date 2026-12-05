#include "vaitocar.h"
// Puro: so le. A lista de fontes ja esta em memoria (streams.c) e as marcas no
// cache de episodios do intro.c — os dois abastecidos pelos caminhos que ja
// existiam para o player. Nada de rede, nada de GL.
#include <stdio.h>
#include <string.h>
#include "intro.h"
#include "ajustes.h"
#include "idioma.h"
#include "badges.h"
#include "plrui.h"
#include "fonteantecipa.h"

// O AUDIO como quem assiste nomeia: o codec que o addon cita e, quando o texto
// diz, os canais. O que nao estiver no texto fica de fora — sem chute.
static void audioDo(const Stream *s, char *dst, size_t n) {
  static const struct { const char *bit, *rot; } T[] = {
    { "a-atmos", "Atmos" }, { "a-atmos-dv", "Atmos" },
    { "a-truehd", "TrueHD" }, { "a-truehd-dv", "TrueHD" },
    { "a-dtshdma", "DTS-HD MA" }, { "a-dtshd", "DTS-HD" },
    { "a-dtsx", "DTS:X" }, { "a-dts", "DTS" },
    { "a-ddp", "EAC3" }, { "a-dd-dv", "EAC3" }, { "a-dd", "AC3" },
  };
  uint64_t b = s->badges;
  int atmos = s->dolbyAtmos || (b & (badges_bit("a-atmos") | badges_bit("a-atmos-dv")));
  int thd = (b & (badges_bit("a-truehd") | badges_bit("a-truehd-dv"))) != 0;
  dst[0] = 0;
  if (atmos && thd) {
    snprintf(dst, n, "Atmos TrueHD");
  } else {
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) {
      if (b & badges_bit(T[i].bit)) {
        if (!strcmp(T[i].bit, "a-dd-dv") && !(b & badges_bit("a-ddp")) &&
            (stream_texto_tem(s, "ac3") || stream_texto_tem(s, "ac-3") || stream_texto_tem(s, "dd5.1") || stream_texto_tem(s, "dd2.0")) &&
            !stream_texto_tem(s, "ddp") && !stream_texto_tem(s, "dd+") && !stream_texto_tem(s, "eac3") && !stream_texto_tem(s, "e-ac-3"))
          snprintf(dst, n, "AC3");
        else
          snprintf(dst, n, "%s", T[i].rot);
        break;
      }
    }
    if (!dst[0] && atmos) snprintf(dst, n, "Atmos");
    else if (!dst[0] && (stream_texto_tem(s, "aac") || stream_texto_tem(s, "qaac"))) snprintf(dst, n, "AAC");
  }
  if (!dst[0]) return;
  if ((b & badges_bit("c-71")) || stream_texto_tem(s, "7.1")) strncat(dst, " 7.1", n - strlen(dst) - 1);
  else if ((b & badges_bit("c-51")) || stream_texto_tem(s, "5.1")) strncat(dst, " 5.1", n - strlen(dst) - 1);
}

// IDIOMA como a pessoa le: "Português" quando ha faixa em PT (dublado ou dual),
// "Legendado" quando so ha legenda; "· legenda PT" so se o addon cita PT-BR
// alem da faixa. Vazio = sem dado.
static void idiomasDo(const Stream *s, char *dst, size_t n) {
  const char *id = stream_idioma(s);
  dst[0] = 0;
  if (!id) return;
  if (!strcmp(id, "Legendado")) { snprintf(dst, n, "%s", i18n("Legendado")); return; }
  snprintf(dst, n, "%s", i18n("Português"));
  if (stream_texto_tem(s, "legendado") || stream_texto_tem(s, "legenda"))
    strncat(dst, i18n(" · legenda PT"), n - strlen(dst) - 1);
}

static void tamanhoDo(const Stream *s, char *dst, size_t n) {
  unsigned long long mb = s->tamanhoBytes ? s->tamanhoBytes >> 20 : s->tamanhoMB > 0 ? (unsigned long long)s->tamanhoMB : 0;
  dst[0] = 0;
  if (!mb) return;
  if (mb >= 1024) { snprintf(dst, n, "%.1f GB", mb / 1024.0); plrui_decimal(dst); }
  else snprintf(dst, n, "%llu MB", mb);
}

void vt_descrever(const Stream *s, VaiTocar *vt) {
  static const struct { const char *bit, *rot; } TIPO[] = {
    { "q-remux", "Remux" }, { "q-bluray", "BluRay" }, { "q-webdl", "WEB-DL" }, { "q-webrip", "WEB-Rip" },
  };
  // Zera so os campos que esta funcao preenche: temporada/episodio e a faixa 2
  // pertencem ao chamador (vt_montar os grava ANTES de chamar).
  memset(vt->tipo, 0, sizeof vt->tipo); memset(vt->res, 0, sizeof vt->res);
  memset(vt->hdr, 0, sizeof vt->hdr); memset(vt->audio, 0, sizeof vt->audio);
  memset(vt->idiomas, 0, sizeof vt->idiomas); memset(vt->tamanho, 0, sizeof vt->tamanho);
  memset(vt->provedor, 0, sizeof vt->provedor);
  vt->cache = 0; vt->estado = 0; vt->tem = 1;
  for (size_t i = 0; i < sizeof TIPO / sizeof TIPO[0]; i++)
    if (s->badges & badges_bit(TIPO[i].bit)) { snprintf(vt->tipo, sizeof vt->tipo, "%s", TIPO[i].rot); break; }
  if (s->altura >= 2000 || (s->badges & badges_bit("r-4k"))) snprintf(vt->res, sizeof vt->res, "4K");
  else if (s->altura >= 1000 || (s->badges & badges_bit("r-1080"))) snprintf(vt->res, sizeof vt->res, "1080p");
  else if (s->altura >= 700 || (s->badges & badges_bit("r-720"))) snprintf(vt->res, sizeof vt->res, "720p");
  // HDR: o Dolby Vision antes (o que a TV liga primeiro). Vazio = SDR.
  if (s->dolbyVision || (s->badges & (badges_bit("v-dv") | badges_bit("a-atmos-dv") |
                                   badges_bit("a-truehd-dv") | badges_bit("a-dd-dv")))) snprintf(vt->hdr, sizeof vt->hdr, "Dolby Vision");
  else if (s->badges & badges_bit("v-hdr10plus")) snprintf(vt->hdr, sizeof vt->hdr, "HDR10+");
  else if (s->badges & badges_bit("v-hdr10")) snprintf(vt->hdr, sizeof vt->hdr, "HDR10");
  else if (s->badges & (badges_bit("v-hdr") | badges_bit("v-hlg")))
    snprintf(vt->hdr, sizeof vt->hdr, "HDR");
  audioDo(s, vt->audio, sizeof vt->audio);
  idiomasDo(s, vt->idiomas, sizeof vt->idiomas);
  tamanhoDo(s, vt->tamanho, sizeof vt->tamanho);
  vt->cache = s->emCache && !s->cacheNegado && (!s->foraCache || s->cacheNativo) && !s->urlP2P && !s->naoVideo;
  vt->estado = s->naoVideo ? FA_RUIM : s->conferencia ? s->conferencia : vt->cache ? FA_OK : FA_NADA;
  snprintf(vt->provedor, sizeof vt->provedor, "%s", s->provedor);
}

int vt_montar(VaiTocar *vt, const char *imdb, int temporada, int episodio) {
  memset(vt, 0, sizeof *vt);
  vt->temporada = temporada; vt->episodio = episodio;
  // Sem a lista do MESMO alvo desta pagina, nao ha o que descrever.
  char alvo[64];
  if (!imdb || !imdb[0]) return 0;
  if (temporada > 0 && episodio > 0) snprintf(alvo, sizeof alvo, "%s:%d:%d", imdb, temporada, episodio);
  else snprintf(alvo, sizeof alvo, "%s", imdb);
  if (!stream_lista_do_alvo(alvo)) return 0;
  int i = stream_play_candidata();
  // Keep the last failed choice visible when no playable candidate remains.
  if (i < 0) for (int j = 0; j < stream_n(); j++)
    if (stream_fonte_estado(j) == FA_RUIM) { i = j; break; }
  const Stream *s = i >= 0 ? stream_item(i) : NULL;
  if (!s) return 0;
  vt_descrever(s, vt);
  vt->estado = stream_fonte_estado(i);
  vt->pularOn = vt_pular_ligado();
  if (vt->pularOn) {
    vt->marcas = vt_marcas_episodio(imdb, temporada, episodio);
    if (vt->marcas) intro_marcas(imdb, temporada, episodio, &vt->origem);
  }
  return 1;
}

void vt_chip_texto(const VaiTocar *vt, char *dst, size_t n) {
  const char *parts[] = {vt->res, vt->hdr, vt->audio, vt->idiomas, vt->tamanho};
  if (!n) return;
  dst[0] = 0;
  for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) if (parts[i][0]) {
    size_t used = strlen(dst);
    snprintf(dst + used, n - used, "%s%s", used ? " · " : "", parts[i]);
  }
}
void vt_estado_cor(int estado, float *r, float *g, float *b) {
  if (estado == FA_OK) { *r=.40f; *g=.86f; *b=.56f; }
  else if (estado == FA_RUIM) { *r=1.0f; *g=.45f; *b=.42f; }
  else if (estado == FA_CONFERINDO) { *r=.96f; *g=.72f; *b=.32f; }
  else { *r=.60f; *g=.61f; *b=.63f; }
}

int vt_pular_ligado(void) {
  return ajustes_pular_abertura() || ajustes_pular_resumo() || ajustes_pular_creditos();
}

int vt_marcas_episodio(const char *imdb, int temporada, int episodio) {
  int origem;
  if (!imdb || !imdb[0]) return 0;
  return intro_marcas(imdb, temporada, episodio, &origem);
}

void vt_nome_amigavel(const VaiTocar *vt, char *dst, size_t n) {
  char res[40];
  snprintf(res, sizeof res, "%s%s%s", vt->res, vt->res[0] && vt->hdr[0] ? " " : "", vt->hdr);
  snprintf(dst, n, "%s%s%s%s%s", vt->tipo, vt->tipo[0] && res[0] ? " · " : "", res,
           (vt->tipo[0] || res[0]) && vt->audio[0] ? " · " : "", vt->audio);
  if (!dst[0]) snprintf(dst, n, "%s", vt->provedor);
}

const char *vt_origem_rotulo(int origem) {
  static char misto[256];
  switch (origem) {
    case VT_O_THEINTRODB: return i18n("marcas do TheIntroDB");
    case VT_O_ANISKIP:    return i18n("marcas do AniSkip");
    case VT_O_CAPITULOS:  return i18n("capítulos do arquivo");
    case VT_O_CAPITULOS | VT_O_THEINTRODB: return i18n("capítulos do arquivo + TheIntroDB");
  }
  misto[0] = 0;
  const char *nomes[] = { i18n("marcas do TheIntroDB"), i18n("marcas do AniSkip"), i18n("capítulos do arquivo") };
  for (int i = 0; i < 3; i++) if (origem & (1 << i))
    snprintf(misto + strlen(misto), sizeof misto - strlen(misto), "%s%s", misto[0] ? " + " : "", nomes[i]);
  return misto;
}
