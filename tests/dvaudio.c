#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/video_dvaudio.h"
#include "../src/dts/dts_audio_codec.h"
static int casa(const char *a, const char *b) { return !strncmp(a, b, 2); }
static const char *familia(const char *c) {
  if (!c) return "";
  if (!strcasecmp(c, "A_DTS/LOSSLESS") || !strcasecmp(c, "dts-hd ma")) return "DTS-HD MA";
  if (!strcasecmp(c, "A_DTS/EXPRESS") || !strcasecmp(c, "dts-hd")) return "DTS-HD";
  if (!strncasecmp(c, "A_DTS", 5) || !strcasecmp(c, "dts")) return "DTS";
  if (!strcasecmp(c, "A_EAC3") || !strcasecmp(c, "eac3")) return "E-AC-3";
  if (!strcasecmp(c, "A_AC3") || !strcasecmp(c, "ac3")) return "AC-3";
  if (!strcasecmp(c, "A_TRUEHD") || !strcasecmp(c, "truehd")) return "TrueHD";
  return "";
}
int main(void) {
  // Arquivo real: 1 video, 2 TrueHD Atmos en, 3 E-AC3 en (faixas de audio: 0 e 1).
  char cod[4][16] = {"A_TRUEHD", "A_EAC3"};
  char idi[4][8] = {"en", "en"};
  char rot[4][48] = {"Dolby TrueHD Atmos 7.1", "Dolby Digital Plus 7.1"};
  assert(nv_dvaudio_escolher(2, 0, cod, idi, rot, casa, 1) == 1);
  assert(nv_dvaudio_escolher(2, 1, cod, idi, rot, casa, 1) == -1);   // atual E-AC3: TrueHD nao alimenta
  // Idioma diferente: nao troca.
  strcpy(idi[1], "pt"); assert(nv_dvaudio_escolher(2, 0, cod, idi, rot, casa, 1) == -1);
  strcpy(idi[1], "en");
  // Vazio so casa com vazio.
  idi[0][0] = 0; assert(nv_dvaudio_escolher(2, 0, cod, idi, rot, casa, 1) == -1);
  idi[1][0] = 0; assert(nv_dvaudio_escolher(2, 0, cod, idi, rot, casa, 1) == 1);
  strcpy(idi[0], "en"); strcpy(idi[1], "en");
  // E-AC3 vence AC3 mesmo sem Atmos; entre dois E-AC3, o Atmos/JOC.
  { char c[4][16] = {"A_TRUEHD", "A_AC3", "A_EAC3", "A_EAC3"};
    char i[4][8] = {"en", "en", "en", "en"};
    char r[4][48] = {"TrueHD", "Dolby Digital 5.1 Atmos", "DD+ 5.1", "DD+ 7.1 JOC"};
    assert(nv_dvaudio_escolher(4, 0, c, i, r, casa, 1) == 3);
    strcpy(r[3], "DD+ 7.1"); assert(nv_dvaudio_escolher(4, 0, c, i, r, casa, 1) == 2);   // empate: primeira
    strcpy(c[2], "A_AC3"); strcpy(c[3], "A_AC3"); strcpy(c[1], "A_DTS-HD");
    assert(nv_dvaudio_escolher(4, 0, c, i, r, casa, 1) == 2);   // AC3 > DTS
  }
  // So TrueHD: sem faixa possivel.
  { char c[2][16] = {"A_TRUEHD", "A_TRUEHD"}; char i[2][8] = {"en", "en"}; char r[2][48] = {"a", "b"};
    assert(nv_dvaudio_escolher(2, 0, c, i, r, casa, 1) == -1); }
  assert(nv_dvaudio_tem_atmos("DD+ ATMOS") && nv_dvaudio_tem_atmos("x joc") && !nv_dvaudio_tem_atmos("DD+ 7.1"));
  // C9 (log real): o pipeline da TV lista UMA faixa de audio, o MKV tem duas.
  // A escolha vem so do MKV; a lista da TV nao pode limitar.
  { char c[2][16] = {"A_TRUEHD", "A_EAC3"}; char i[2][8] = {"eng", "eng"};
    char r[2][48] = {"Dolby TrueHD Atmos 7.1", "Dolby Digital Plus 7.1"};
    assert(nv_dvaudio_decidir(1, 2, 0, c, i, r, casa, 1) == 1); }


  // Uma escolha DTS no meio de uma sessao DV continua alimentando a sessao
  // (convertida ou, no modo Original+EDID, integral): ela nao volta para o
  // player nativo, onde a faixa exata se perderia. DTS Off continua fora.
  assert(nv_dts_audio_feeds("dts", 1, 0, 0));
  assert(nv_dts_audio_feeds("dts", 1, 0, NV_DTS_ROUTE_NATIVE));
  assert(!nv_dts_audio_feeds("dts", 1, 0, 1));
  // DTS nativo vencendo o DV (dts = 0): DTS nem alimenta nem substitui;
  // AC-3/E-AC-3 do mesmo idioma ainda preservam o DV.
  assert(!nv_dvaudio_alimentavel("A_DTS", 0) && nv_dvaudio_alimentavel("A_DTS", 1));
  assert(nv_dvaudio_alimentavel("dts", 1) && nv_dvaudio_alimentavel("DTS-HD MA", 1) &&
         !nv_dvaudio_alimentavel("dts", 0));
  assert(nv_dvaudio_alimentavel("A_EAC3", 0));
  { char c[3][16] = {"A_DTS", "A_DTS", "A_AC3"}; char i[3][8] = {"en", "en", "en"};
    char r[3][48] = {"DTS-HD MA", "DTS core", "DD 5.1"};
    assert(nv_dvaudio_escolher(3, 0, c, i, r, casa, 0) == 2);
    strcpy(c[2], "A_TRUEHD"); assert(nv_dvaudio_escolher(3, 0, c, i, r, casa, 0) == -1);
    assert(nv_dvaudio_escolher(3, 0, c, i, r, casa, 1) == 1); }

  // Poke fixture: TV reports generic "dts" while MKV carries A_DTS/LOSSLESS + A_AC3.
  { char c[3][16] = {"A_DTS/LOSSLESS", "A_AC3", ""};
    char i[3][8] = {"en", "eng", ""};
    char r[3][48] = {"DTS-HD MA", "AC-3 5.1", ""};
    int ch[3] = {6, 6, 0};
    int kd[3] = {0, NV_DTS_KIND_CORE, 0};
    assert(nv_dvaudio_localizar(1, 2, 0, "en", "dts", 6, c, i, ch, NULL, casa, familia) == 0);
    assert(nv_dvaudio_decidir(1, 2, 0, c, i, r, casa, 0) == 1);
    strcpy(c[0], "A_DTS");
    assert(nv_dvaudio_localizar(1, 2, 0, "en", "dts", 6, c, i, ch, NULL, casa, familia) == 0);
    assert(nv_dvaudio_decidir(1, 2, 0, c, i, r, casa, 0) == 1);
    strcpy(c[0], "A_DTS/EXPRESS");
    assert(nv_dvaudio_localizar(1, 2, 0, "en", "dts", 6, c, i, ch, NULL, casa, familia) == 0);
    // Equal-length list still uses the same DTS family check.
    assert(nv_dvaudio_localizar(2, 2, 0, "en", "dts", 6, c, i, ch, NULL, casa, familia) == 0);
    // Without compatible AC-3 (none or different language): localizar hits 0, decidir refuses.
    strcpy(i[1], "por");
    assert(nv_dvaudio_localizar(1, 2, 0, "en", "dts", 6, c, i, ch, NULL, casa, familia) == 0);
    assert(nv_dvaudio_decidir(1, 2, 0, c, i, r, casa, 0) == -1);
    // Ambiguous multiple DTS tracks of the same language: never guesses.
    strcpy(c[0], "A_DTS/LOSSLESS"); strcpy(c[1], "A_DTS"); strcpy(i[1], "eng");
    strcpy(c[2], "A_AC3"); strcpy(i[2], "eng"); ch[2] = 6;
    assert(nv_dvaudio_localizar(1, 3, 0, "en", "dts", 6, c, i, ch, NULL, casa, familia) == -1);
    // An explicit subtype is different: it identifies only the matching row.
    assert(nv_dvaudio_localizar(1, 3, 0, "en", "dts-hd ma", 6, c, i, ch, kd, casa, familia) == 0);
    assert(nv_dvaudio_localizar(1, 3, 0, "en", "dts-hd", 6, c, i, ch, kd, casa, familia) == 0);
    kd[1] = NV_DTS_KIND_HD;
    assert(nv_dvaudio_localizar(1, 3, 0, "en", "dts-hd", 6, c, i, ch, kd, casa, familia) == -1);
    kd[1] = NV_DTS_KIND_CORE;
    // Even with equal-length lists, an explicit subtype may select outside the TV index.
    strcpy(c[0], "A_DTS"); strcpy(c[1], "A_DTS/LOSSLESS"); strcpy(i[0], "en"); strcpy(i[1], "en");
    kd[0] = NV_DTS_KIND_CORE; kd[1] = 0;
    assert(nv_dvaudio_localizar(2, 2, 0, "en", "dts-hd ma", 6, c, i, ch, kd, casa, familia) == 1);
    // If the plain-looking row was not classified, it can still be the same
    // explicit subtype: no unique safe match.
    kd[0] = NV_DTS_KIND_UNKNOWN;
    assert(nv_dvaudio_localizar(2, 2, 0, "en", "dts-hd ma", 6, c, i, ch, kd, casa, familia) == -1);
    kd[0] = NV_DTS_KIND_CORE;
    // Two rows of the explicit subtype are still real ambiguity.
    strcpy(c[0], "A_DTS/LOSSLESS");
    assert(nv_dvaudio_localizar(2, 2, 0, "en", "dts-hd ma", 6, c, i, ch, kd, casa, familia) == -1);
    // Umbrella DTS-HD: equal counts do not prove the order of a reordered TV
    // list, so a lossy HD row and MA remain ambiguous without a unique match.
    strcpy(c[0], "A_DTS"); strcpy(c[1], "A_DTS/LOSSLESS");
    kd[0] = NV_DTS_KIND_HD; kd[1] = NV_DTS_KIND_MA;
    assert(nv_dvaudio_localizar(2, 2, 1, "en", "dts-hd", 6, c, i, ch, kd, casa, familia) == -1);
    assert(nv_dvaudio_localizar(1, 2, 0, "en", "dts-hd", 6, c, i, ch, kd, casa, familia) == -1);
    kd[0] = NV_DTS_KIND_CORE; kd[1] = NV_DTS_KIND_MA;
    assert(nv_dvaudio_localizar(1, 2, 0, "en", "dts-hd", 6, c, i, ch, kd, casa, familia) == 1);
    strcpy(c[1], "A_DTS"); kd[1] = NV_DTS_KIND_UNKNOWN;
    assert(nv_dvaudio_localizar(1, 2, 0, "en", "dts-hd", 6, c, i, ch, kd, casa, familia) == -1);
    kd[0] = NV_DTS_KIND_CORE; kd[1] = 0;
  }
  // DTS-HD is often stored as plain A_DTS: only frame/CodecID-probed kind may
  // satisfy an explicit subtype. Unknown kind remains fail-closed.
  { char c[3][16] = {"A_DTS", "A_DTS", "A_AC3"};
    char i[3][8] = {"en", "en", "en"};
    int ch[3] = {6, 6, 6};
    int kd[3] = {NV_DTS_KIND_CORE, NV_DTS_KIND_MA, 0};
    assert(nv_dvaudio_localizar(1, 3, 0, "en", "dts-hd ma", 6, c, i, ch, kd, casa, familia) == 1);
    kd[1] = NV_DTS_KIND_UNKNOWN;
    assert(nv_dvaudio_localizar(1, 3, 0, "en", "dts-hd ma", 6, c, i, ch, kd, casa, familia) == -1);
  }
  { NvDvAudioTrack tv = {"dts", "en", 6};
    NvDvAudioTrack mkv = {"A_DTS/LOSSLESS", "en", 6};
    assert(nv_dvaudio_par(&tv, &mkv, casa, familia));
    mkv.codec = "A_DTS/EXPRESS";
    assert(nv_dvaudio_par(&tv, &mkv, casa, familia));
  }
  puts("dvaudio ok");
  return 0;
}
