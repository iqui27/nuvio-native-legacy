#include "../src/streams.c"
#include <assert.h>

int main(void) {
  Stream s = {0};
  ling_local_audio("pl");
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "Polish, eng");
  lista = &s; n = 1; soDub = 1;
  assert(passaChips(0) && "Polish preference must accept Polish audio");
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "Portuguese");
  snprintf(s.legendaIdiomas, sizeof s.legendaIdiomas, "Polish");
  assert(!passaChips(0) && "Polish subtitles must not count as Polish audio");
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "pol");
  assert(passaChips(0));
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "pl-PL");
  assert(passaChips(0));
  ling_local_audio("en");
  assert(!passaChips(0));
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "English");
  assert(passaChips(0));
  ling_local_audio("pt");
  assert(!passaChips(0));
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "pt-BR");
  assert(passaChips(0));
  s.audioIdiomas[0] = s.legendaIdiomas[0] = 0;
  snprintf(s.rotulo, sizeof s.rotulo, "Dublado");
  assert(!passaChips(0) && "Unspecified dubbing is not declared audio");
  ling_local_audio("*");
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "Polish");
  assert(passaChips(0) && "All audio languages leaves the filter open");
  ling_local_audio("~"); ling_definir_original("pl");
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "Polish");
  assert(passaChips(0));
  const char *cases[] = {
    "\"title\":\"Movie.1080p.es.mkv\"",
    "\"title\":\"Movie.1080p.spa.mkv\"",
    "\"title\":\"Movie.1080p.es-ES.mkv\"",
    "\"title\":\"Movie.1080p.es.mkv\",\"audioLanguages\":[\"en\"]",
    "\"title\":\"Subtitles: Spanish\"",
    "\"subtitleLanguages\":[\"es\"]"
  };
  for (int i = 0; i < 6; i++) {
    char json[512]; Stream *v = NULL;
    snprintf(json, sizeof json, "{\"streams\":[{\"url\":\"https://example.test/v\",%s}]}", cases[i]);
    assert(stream_extrair(json, "fixture", &v) == 1);
    ling_local_audio("es"); lista = v; n = 1; soDub = 1;
    assert(passaChips(0) == (i < 3));
    free(v);
  }
  {
    Stream *v = NULL; char out[4096];
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"title\":\"Movie.1080p.Turkish.mkv\"}]}", "fixture", &v) == 1);
    assert(linhasFaixas(v) == 1);
    assert(audioInferido(v, out, sizeof out) && out[0]);
    assert(!stream_faixas_texto(v, 0, out, sizeof out));
    snprintf(v->audioIdiomas, sizeof v->audioIdiomas, "English");
    assert(!audioInferido(v, out, sizeof out));
    assert(linhasFaixas(v) == 1);
    free(v); v = NULL;
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"title\":\"Movie.1080p.Castilian.mkv\"}]}", "fixture", &v) == 1);
    assert(audioInferido(v, out, sizeof out));
    assert(strstr(out, i18n("Espanhol")));
    free(v); v = NULL;
    // #785: a language carried only by recognized release labels (audioRotulos)
    // must reach the same inferred row the filter already counted.
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"title\":\"Frozen.2013.1080p.WEB-DL.VFF.x264.mkv\"}]}", "fixture", &v) == 1);
    assert(v->audioRotulos[0] && "fixture must put VFF only in audioRotulos");
    assert(!v->audioTexto[0]);
    ling_local_audio("fr"); lista = v; n = 1; soDub = 1;
    assert(passaChips(0) && "the filter already counts label-only evidence");
    assert(linhasFaixas(v) == 1 && "the row must reserve the inferred line");
    assert(audioInferido(v, out, sizeof out) && strstr(out, i18n("Francês")));
    ling_local_audio("pt");
    assert(!passaChips(0) && "label-only French must not match pt");
    free(v); v = NULL;
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"title\":\"Movie.1080p.MULTI.mkv\"}]}", "fixture", &v) == 1);
    assert(linhasFaixas(v) == 1);
    assert(audioInferido(v, out, sizeof out) && strstr(out, i18n("Multi")));
    free(v); v = NULL;
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"title\":\"Subtitles: Spanish\"}]}", "fixture", &v) == 1);
    assert(!audioInferido(v, out, sizeof out) && linhasFaixas(v) == 1); /* subtitles only */
    free(v); v = NULL;
    // #785: declared addon languages also need a compact tag in the badge row,
    // not only the wrapped "Áudio:" detail line. The legacy semantic label
    // used by Farol/VaiTocar stays unchanged.
    Stream compacto = {0};
    snprintf(compacto.audioIdiomas, sizeof compacto.audioIdiomas, "pt-BR,English,eng,es-419");
    assert(!strcmp(idiomaSelosDa(&compacto), "PT-BR/EN/LA"));
    snprintf(compacto.audioIdiomas, sizeof compacto.audioIdiomas, "English");
    assert(!strcmp(idiomaSelosDa(&compacto), "EN"));
    assert(stream_idioma(&compacto) == NULL);
    snprintf(compacto.audioIdiomas, sizeof compacto.audioIdiomas, "und");
    assert(idiomaSelosDa(&compacto) == NULL);
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"title\":\"AIOStreams 1080p\",\"description\":\"Movie.2026.1080p.WEB-DL.x265.mkv\\n\xf0\x9f\x8c\x90 English | Portuguese\"}]}", "fixture", &v) == 1);
    assert(!strcmp(idiomaSelosDa(v), "EN/PT"));
    free(v); v = NULL;
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"title\":\"AIOStreams 2160p\",\"description\":\"11.1 GB  |   30.1 Mbps  |\\nSGF   \\n\xe2\x9a\x91 English | Spanish | German | Italian | French | Portuguese\\nSilo.S02E05.2160p.WEBMux.mkv\"}]}", "fixture", &v) == 1);
    assert(!strcmp(idiomaSelosDa(v), "EN/ES/DE+3"));
    free(v);
    // A language-only last line may be used as the visible fallback row, but
    // never as the filename key that deduplicates distinct addon sources.
    Stream semArquivo = {0};
    snprintf(semArquivo.audioIdiomas, sizeof semArquivo.audioIdiomas, "English,Portuguese");
    snprintf(semArquivo.descricao, sizeof semArquivo.descricao, "2.1 GB\nEnglish | Portuguese");
    assert(!strcmp(arquivoExibicaoDa(&semArquivo), "English | Portuguese"));
    assert(!arquivoDa(&semArquivo)[0]);
    snprintf(semArquivo.descricao, sizeof semArquivo.descricao, "2.1 GB\nMovie.2026.1080p.WEB-DL.x265.mkv");
    assert(strstr(arquivoDa(&semArquivo), ".mkv"));
    snprintf(semArquivo.descricao, sizeof semArquivo.descricao, "2.1 GB\nMovie.2026.1080p.WEB-DL.x264.m4v");
    assert(strstr(arquivoDa(&semArquivo), ".m4v"));
    assert(strstr(arquivoGuiaDa(&semArquivo), ".m4v"));
  }
  // Release labels without declared tracks: languages outside the fixed
  // filter options, subtitle scopes, generic dubs, transport text, codecs.
  static const struct { const char *pref, *campos; int esperado; const char *prov; } c[] = {
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264.mkv\"",1},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.TR.x264.mkv\"",1},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.tur.x264.mkv\"",1},
    {"tr","\"title\":\"Frozen 2013\\n\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7 1080p\"",1},
    {"tr","\"title\":\"Frozen 2013\\n1080p\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7\"",1},
    {"tr","\"description\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264.mkv\"",1},
    {"tr","\"behaviorHints\":{\"filename\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264.mkv\"}",1},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.mkv\",\"audioLanguages\":[\"en\"]",0},
    {"en","\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.mkv\",\"audioLanguages\":[\"en\"]",1},
    {"tr","\"description\":\"Audio: English | Subs: \xF0\x9F\x87\xB9\xF0\x9F\x87\xB7\"",0},
    {"tr","\"description\":\"1080p WEB-DL | Subs: 1080p\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7\"",0},
    {"tr","\"description\":\"Subtitles:\\n\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7\"",0},
    {"tr","\"description\":\"Subtitles:\\n1080p\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7\"",0},
    {"tr","\"description\":\"Subtitles: Turkish\\nFrozen.2013.1080p.WEB-DL.x264.mkv\"",0},
    {"tr","\"subtitleLanguages\":[\"tr\"],\"title\":\"Frozen.2013.1080p.WEB-DL.mkv\"",0},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.Dual.Audio.mkv\"",0},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.MULTI.mkv\"",0},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.Dubbed.mkv\"",0},
    {"tr","\"name\":\"Turkish Addon\",\"title\":\"Frozen.2013.1080p.WEB-DL.mkv\"",0},
    {"tr","\"behaviorHints\":{\"proxyHeaders\":{\"request\":{\"Accept-Language\":\"tr\"}}},\"title\":\"Frozen.2013.1080p.WEB-DL.mkv\"",0},
    {"tr","\"title\":\"https://example.test/tr/Frozen.Turkish.1080p.WEB-DL.mkv\"",0},
    {"tr","\"title\":\"Turks.and.Caicos.2014.1080p.WEB-DL.x264.mkv\"",0},
    {"tr","\"title\":\"Tron.Legacy.2010.1080p.BluRay.x264.mkv\"",0},
    {"es","\"title\":\"Movie.2010.1080p.BluRay.DTS-ES.x264.mkv\"",0},
    {"es","\"title\":\"Movie.2010.1080p.BluRay.es.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2010.1080p.BluRay.Castilian.x264.mkv\"",1},
    {"es","\"description\":\"Subtitles:\\n\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",0},
    {"tr","\"language\":\"en\",\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.mkv\"",0},
    {"*","\"title\":\"Frozen.2013.1080p.WEB-DL.mkv\"",1},
    // Generic languages: explicit audio fields win; unknown values never match.
    {"tr","\"languages\":[\"tr\"],\"title\":\"Frozen.2013.1080p.WEB-DL.mkv\"",1},
    {"tr","\"parsed\":{\"languages\":[\"Turkish\"]},\"title\":\"Frozen 2013\"",1},
    {"tr","\"languages\":[\"tr\"],\"audioLanguages\":[\"en\"]",0},
    {"en","\"languages\":[\"tr\"],\"audioLanguages\":[\"en\"]",1},
    {"tr","\"streamData\":{\"parsedFile\":{\"languages\":[\"Turkish\"]}},\"audioTracks\":[{\"language\":\"en\"}]",0},
    {"tr","\"languages\":[\"tr\"],\"description\":\"Audio: English\"",1},
    {"en","\"languages\":[\"tr\"],\"description\":\"Audio: English\"",0},
    {"tr","\"languages\":[\"und\"],\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264.mkv\"",0},
    {"tr","\"languages\":[\"Dual Audio\"]",0},
    {"tr","\"languages\":[]",0},
    {"en","\"languages\":[\"tr\"],\"subtitles\":[{\"lang\":\"en\",\"url\":\"https://example.test/s.srt\"}]",0},
    {"tr","\"subtitles\":[{\"lang\":\"tr\",\"url\":\"https://example.test/s.srt\"}],\"title\":\"Frozen 2013\"",0},
    // A bracketed language name before the technical tags.
    {"tr","\"title\":\"Frozen (2013) [Turkish] 1080p WEB-DL x264\"",1},
    {"tr","\"title\":\"Frozen.2013.[Turkish].1080p.WEB-DL.x264.mkv\"",1},
    {"tr","\"behaviorHints\":{\"filename\":\"Frozen.2013.(Turkish).1080p.BluRay.x264.mkv\"}",1},
    {"en","\"title\":\"The.English.Patient.1996.1080p.BluRay.x264.mkv\"",0},
    {"en","\"title\":\"[English Patient] 1996 1080p BluRay x264\"",0},
    {"it","\"title\":\"It.2017.1080p.BluRay.x264.mkv\"",0},
    {"it","\"title\":\"[It] 2017 1080p BluRay x264\"",0},
    {"tr","\"title\":\"[Tron] 2010 1080p BluRay x264\"",0},
    {"tr","\"title\":\"Frozen 2013 [Dubbed] 1080p WEB-DL x264\"",0},
    {"tr","\"title\":\"Frozen 2013 [Dual] 1080p WEB-DL x264\"",0},
    {"tr","\"title\":\"Frozen 2013 [Multi] 1080p WEB-DL x264\"",0},
    // Subtitle sections sharing a line with audio or the release name.
    {"tr","\"description\":\"Audio: Turkish | Subs: English\"",1},
    {"en","\"description\":\"Audio: Turkish | Subs: English\"",0},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264 | Subs: English\"",1},
    {"en","\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264 | Subs: English\"",0},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.x264 | Subs: Turkish\"",0},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.x264\\nSubtitles:\\nTurkish\"",0},
    // Provider name never counts; title survives next to a description.
    {"tr","\"title\":\"Frozen 2013\"",0,"Turkish.1080p.WEB-DL.x264"},
    {"tr","\"description\":\"Frozen.2013.1080p.WEB-DL.mkv\"",0,"\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7 IPTV"},
    {"es","\"description\":\"Frozen.2013.1080p.WEB-DL.mkv\"",0,"\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8 IPTV"},
    {"tr","\"name\":\"\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7 1080p\",\"description\":\"Frozen.2013.1080p.WEB-DL.mkv\"",1,"\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8 IPTV"},
    {"tr","\"description\":\"Frozen.2013.1080p.WEB-DL.Turkish.mkv\"",1,"\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8 IPTV"},
    {"tr","\"audioLanguages\":[\"en\"],\"description\":\"Frozen.2013.1080p.WEB-DL.Turkish.mkv\"",0,"\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7 IPTV"},
    {"en","\"audioLanguages\":[\"en\"],\"description\":\"Frozen.2013.1080p.WEB-DL.Turkish.mkv\"",1,"\xF0\x9F\x87\xB9\xF0\x9F\x87\xB7 IPTV"},
    {"tr","\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264.mkv\",\"description\":\"2.1 GB\"",1},
    {"tr","\"name\":\"Addon 1080p\",\"title\":\"Frozen.2013.1080p.WEB-DL.Turkish.x264.mkv\",\"description\":\"Frozen 2013\\n2.1 GB\"",1},
    // #722: Spanish release tags, flags, regional codes, separators, mixed tags,
    // multi-line subtitles, and anti-false-positive guards.
    {"es","\"name\":\"[AD+] Torrentio\\n4k\",\"description\":\"Tierra de Mafiosos [4K 2160p][Cap.201]\\n\xF0\x9F\x91\xA4 15 \xF0\x9F\x92\xBE 8.8 GB \xE2\x9A\x99\xEF\xB8\x8F Wolfmax4k\\n\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",1},
    {"es-es","\"name\":\"[AD+] Torrentio\\n4k\",\"description\":\"Tierra de Mafiosos [4K 2160p][Cap.201]\\n\xF0\x9F\x91\xA4 15 \xF0\x9F\x92\xBE 8.8 GB \xE2\x9A\x99\xEF\xB8\x8F Wolfmax4k\\n\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",1},
    {"es-419","\"name\":\"[AD+] Torrentio\\n4k\",\"description\":\"Tierra de Mafiosos [4K 2160p][Cap.201]\\n\xF0\x9F\x91\xA4 15 \xF0\x9F\x92\xBE 8.8 GB \xE2\x9A\x99\xEF\xB8\x8F Wolfmax4k\\n\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",1},
    {"es","\"name\":\"[AD+] Torrentio\\n4k\",\"description\":\"MobLand S02E01 I Wanna Be Your Dog REPACK 2160p AMZN WEB-DL DDP5 1 Atmos H 265-RAWR\\n\xF0\x9F\x91\xA4 6 \xF0\x9F\x92\xBE 5.32 GB \xE2\x9A\x99\xEF\xB8\x8F EXT\\n\xF0\x9F\x87\xAC\xF0\x9F\x87\xA7 / \xF0\x9F\x87\xAE\xF0\x9F\x87\xB9 / \xF0\x9F\x87\xB5\xF0\x9F\x87\xB9 / \xF0\x9F\x87\xAA\xF0\x9F\x87\xB8 / \xF0\x9F\x87\xAB\xF0\x9F\x87\xB7 / \xF0\x9F\x87\xA9\xF0\x9F\x87\xAA\"",1},
    {"es","\"title\":\"Movie 2024\\n\xF0\x9F\x87\xB2\xF0\x9F\x87\xBD 1080p\"",1},
    {"es","\"title\":\"Movie 2024\\n1080p\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",1},
    {"es","\"title\":\"Movie 2024 1080p\xF0\x9F\x92\x83\xF0\x9F\x8F\xBB\"",1},
    {"es","\"title\":\"Movie 2024 1080p\xF0\x9F\x92\x83\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Spanish.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Espa\xC3\xB1ol.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.ESPA\xC3\x91OL.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Espanol.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Castellano.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Latino.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.LATAM.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.LAT.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.ESP.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.ES-LA.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.ES-419.x264.mkv\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.ES-MX.x264.mkv\"",1},
    {"es","\"behaviorHints\":{\"filename\":\"Movie.2024.1080p.WEB-DL.Espa\xC3\xB1ol.x264.mkv\"}",1},
    {"es","\"title\":\"Movie 1080p\xC2\xB7" "ESP\xC2\xB7" "5.1\"",1},
    {"es","\"title\":\"Movie 1080p\xC2\xB7" "Espa\xC3\xB1ol\xC2\xB7" "5.1\"",1},
    {"es","\"title\":\"Movie 1080p\xE2\x80\xA2" "Castellano\xE2\x80\xA2" "5.1\"",1},
    {"es","\"description\":\"4K \xC2\xB7 Spanish \xC2\xB7 Atmos\"",1},
    {"es","\"title\":\"Movie 2024 [ES+EN] 1080p WEB-DL\"",1},
    {"es","\"title\":\"Movie 2024 [Espa\xC3\xB1ol] 1080p WEB-DL\"",1},
    {"es","\"title\":\"Tierra de Mafiosos [4K 2160p][Cap.201][ES]\"",1},
    {"es","\"description\":\"Audio: Espa\xC3\xB1ol \xC2\xB7 Ingl\xC3\xA9s\"",1},
    {"es","\"description\":\"Idioma: Castellano\"",1},
    {"es","\"description\":\"Audio: Latino\"",1},
    {"es","\"description\":\"\xF0\x9F\x8C\x90 \xF0\x9F\x92\x83\xF0\x9F\x8F\xBB\"",1},
    {"es","\"description\":\"\xF0\x9F\x8C\x90 \xF0\x9F\x92\x83\"",1},
    {"es","\"description\":\"\xF0\x9F\x8C\x90 \xF0\x9F\x87\xB2\xF0\x9F\x87\xBD\"",1},
    {"es","\"audioLanguages\":[\"Spanish (Spain)\"]",1},
    {"es","\"audioLanguages\":[\"Spanish (Latin America)\"]",1},
    {"es","\"audioLanguages\":[\"Latino\"]",1},
    {"es","\"audioLanguages\":[\"Castellano\"]",1},
    {"es","\"languages\":[\"ESPA\xC3\x91OL\"]",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Spanish.mkv\\n\xF0\x9F\x87\xAC\xF0\x9F\x87\xA7\"",1},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Dual.VFF.ES.mkv\"",1},
    {"es","\"description\":\"MobLand.S02E01.2160p.WEB-DL.Multi.Subs-GRP\\n\xF0\x9F\x91\xA4 15 \xF0\x9F\x92\xBE 8.8 GB \xE2\x9A\x99\xEF\xB8\x8F EXT\\n\xF0\x9F\x87\xAC\xF0\x9F\x87\xA7 / \xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",1},
    {"es","\"description\":\"Movie.2024.1080p.Multi.Subs\\nCastellano\"",1},
    {"es","\"description\":\"Movie.2024.1080p | Subs: English\\n\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",1},
    {"es","\"description\":\"Audio: Spanish \xC2\xB7 Subs: English\"",1},
    {"es","\"description\":\"Movie 1080p\\n\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8 Subs / \xF0\x9F\x87\xAC\xF0\x9F\x87\xA7\"",1},
    {"es","\"description\":\"Subt\xC3\xADtulos: Espa\xC3\xB1ol\"",0},
    {"es","\"description\":\"Subtitulos: \xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",0},
    {"es","\"description\":\"Audio: English \xC2\xB7 Subs: Spanish\"",0},
    {"es","\"description\":\"Movie 1080p\\n\xF0\x9F\x87\xAC\xF0\x9F\x87\xA7 Subs / \xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",0},
    {"es","\"description\":\"Subtitles:\\n\xF0\x9F\x87\xAA\xF0\x9F\x87\xB8\"",0},
    {"es","\"title\":\"Movie.2010.1080p.BluRay.DTS.ES.x264.mkv\"",0},
    {"es","\"title\":\"Escape.2024.1080p.WEB-DL.Specialists.Spaceship.x264.mkv\"",0},
    {"es","\"title\":\"Collateral.2004.1080p.WEB-DL.Latest.Platform.x264.mkv\"",0},
    {"es","\"title\":\"La.La.Land.2016.1080p.BluRay.x264.mkv\"",0},
    {"es","\"title\":\"4K \xC2\xB7 La.La.Land\"",0},
    {"en","\"title\":\"4K | The.English.Patient\"",0},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Les.Ann\xC3\xA9" "es.x264.mkv\"",0},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Dual.Audio.x264.mkv\"",0},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.MULTI.x264.mkv\"",0},
    {"es","\"title\":\"Movie.2024.1080p.WEB-DL.Dubbed.x264.mkv\"",0},
    {"es","\"name\":\"Spanish Addon\",\"title\":\"Movie.2024.1080p.WEB-DL.x264.mkv\"",0},
    {"es","\"audioLanguages\":[\"en\"],\"title\":\"Movie.2024.1080p.WEB-DL.Spanish.mkv\"",0},
    {"es","\"title\":\"https://example.test/es/Movie.Spanish.1080p.WEB-DL.mkv\"",0},
    {"es-es","\"title\":\"Movie.2024.1080p.WEB-DL.Castilian.x264.mkv\"",1},
    {"es-es","\"title\":\"Movie.2024.1080p.WEB-DL.Latino.x264.mkv\"",1},
    {"es-es","\"title\":\"Movie.2024.1080p.WEB-DL.ES-LA.x264.mkv\"",1},
    {"es-419","\"title\":\"Movie.2024.1080p.WEB-DL.Spanish.x264.mkv\"",1},
    {"es-419","\"title\":\"Movie.2024.1080p.WEB-DL.ES-ES.x264.mkv\"",1},
    {"es-419","\"title\":\"Movie.2024.1080p.WEB-DL.ES-MX.x264.mkv\"",1},
    {"es-419","\"title\":\"Movie.2024.1080p.WEB-DL.LAT.x264.mkv\"",1},
    {"es-419","\"title\":\"Movie 2024\\n\xF0\x9F\x87\xB2\xF0\x9F\x87\xBD 1080p\"",1},
    {"es-419","\"title\":\"Movie 2024 1080p\xF0\x9F\x92\x83\xF0\x9F\x8F\xBB\"",1},
  };
  int falhas = 0;
  for (unsigned i = 0; i < sizeof c / sizeof *c; i++) {
    char json[2048]; Stream *v = NULL;
    snprintf(json, sizeof json, "{\"streams\":[{\"url\":\"https://example.test/v\",%s}]}", c[i].campos);
    assert(stream_extrair(json, c[i].prov ? c[i].prov : "fixture", &v) == 1);
    ling_local_audio(c[i].pref); lista = v; n = 1; soDub = 1;
    int r = passaChips(0);
    printf("case %02u %s\n", i, r == c[i].esperado ? "ok" : "FAIL");
    falhas += r != c[i].esperado;
    free(v);
  }
  assert(!falhas);
  // Original audio and the saved-filter mask follow the same evidence.
  {
    Stream *v = NULL;
    assert(stream_extrair("{\"streams\":[{\"url\":\"https://example.test/v\",\"languages\":[\"en\"],\"audioLanguages\":[\"tr\"]}]}", "fixture", &v) == 1);
    assert(!(v->filtro.valores[FONTEFILTRO_LINGUAS] & fontefiltro_bit(FONTEFILTRO_LINGUAS, 0)) && "explicit audio wins in the filter mask");
    ling_local_audio("~"); ling_definir_original("tr"); lista = v; n = 1; soDub = 1;
    assert(passaChips(0) && "Original follows declared audio");
    ling_definir_original("en");
    assert(!passaChips(0));
    free(v);
    puts("case mask/original ok");
  }
  puts("source audio language: ok");
  return 0;
}
