// Shared parser fixtures: both server shapes, sidecars, extraction and item identity.
#include "jellyfin.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void testarEmbyBib(void) {
  const char *body = "{\"Type\":\"Episode\",\"ProviderIds\":{\"Imdb\":\"tt1234567\",\"Tmdb\":\"42\"},\"ParentIndexNumber\":2,\"IndexNumber\":3,\"MediaSources\":[{\"Id\":\"mediasource_1001\",\"MediaStreams\":[{\"Type\":\"Audio\",\"Index\":1},{\"Type\":\"Subtitle\",\"Index\":2,\"Codec\":\"subrip\",\"Language\":\"por\",\"DisplayTitle\":\"Portuguese\"},{\"Type\":\"Subtitle\",\"Index\":5,\"Codec\":\"ass\",\"IsExternal\":true,\"Language\":\"eng\",\"Path\":\"/private/Show.en.ass\"},{\"Type\":\"Subtitle\",\"Index\":6,\"Codec\":\"srt\",\"IsExternal\":true,\"Path\":\"/private/Show.srt\"},{\"Type\":\"Subtitle\",\"Index\":7,\"Codec\":\"pgssub\"}]}]}";
  Legenda *subs = calloc(LEG_MAX, sizeof *subs); assert(subs);
  for (int kind = 0; kind < 2; kind++) {
    JfConta c = {0}; char id[64]; c.tipo = kind;
    strcpy(c.base, "http://fixture.invalid/media"); strcpy(c.token, "fixture-secret");
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", body, strlen(body), subs, LEG_MAX) == 3);
    assert(strstr(subs[0].url, "/Videos/1001/mediasource_1001/Subtitles/2/Stream.srt"));
    assert(strstr(subs[1].url, "/Subtitles/5/Stream.ass"));
    assert(strstr(subs[2].url, "/Subtitles/6/Stream.srt"));
    assert(!strcmp(subs[1].arquivo, "Show.en.ass") && !strstr(subs[1].arquivo, "/private"));
    assert(strstr(subs[0].url, kind ? "/emby/Videos" : "/media/Videos"));
    assert(jf_ler_legendas(&c, "1001", "other-version", body, strlen(body), subs, LEG_MAX) == 0);
    assert(jf_legenda_id(body, strlen(body), id, sizeof id) && !strcmp(id, "tt1234567:2:3"));
    const char *tmdb = "{\"Type\":\"Movie\",\"ProviderIds\":{\"Tmdb\":\"42\"}}";
    assert(jf_legenda_id(tmdb, strlen(tmdb), id, sizeof id) && !strcmp(id, "tmdb:42"));
  }
  // Mixed-case codecs and sidecar preservation when embedded subtitles exceed LEG_MAX.
  {
    JfConta c = {0};
    c.tipo = JF_TIPO_EMBY;
    strcpy(c.base, "http://fixture.invalid/media");
    strcpy(c.token, "fixture-secret");
    size_t cap = 16384;
    char *big = malloc(cap);
    assert(big);
    int off = snprintf(big, cap, "{\"MediaSources\":[{\"Id\":\"mediasource_1001\",\"MediaStreams\":[");
    for (int i = 0; i < 40; i++) {
      off += snprintf(big + off, cap - (size_t)off,
                      "%s{\"Type\":\"Subtitle\",\"Index\":%d,\"Codec\":\"%s\",\"IsExternal\":false,\"Language\":\"eng\"}",
                      i ? "," : "", 2 + i, i == 0 ? "SubRip" : i == 1 ? "VTT" : "subrip");
    }
    off += snprintf(big + off, cap - (size_t)off,
                    ",{\"Type\":\"Subtitle\",\"Index\":42,\"Codec\":\"SRT\",\"IsExternal\":true,\"Language\":\"por\",\"Path\":\"/private/folder/Movie.pt.srt\"}"
                    ",{\"Type\":\"Subtitle\",\"Index\":43,\"Codec\":\"ASS\",\"IsExternal\":true,\"Language\":\"eng\",\"Path\":\"C:\\\\media\\\\Movie.en.ass\"}"
                    "]}]}");
    assert(off > 0 && (size_t)off < cap);
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", big, (size_t)off, subs, LEG_MAX) == LEG_MAX);
    assert(strstr(subs[LEG_MAX - 2].url, "/emby/Videos/1001/mediasource_1001/Subtitles/42/Stream.srt"));
    assert(!strcmp(subs[LEG_MAX - 2].arquivo, "Movie.pt.srt"));
    assert(strstr(subs[LEG_MAX - 1].url, "/emby/Videos/1001/mediasource_1001/Subtitles/43/Stream.ass"));
    assert(!strcmp(subs[LEG_MAX - 1].arquivo, "Movie.en.ass"));
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", big, (size_t)off, NULL, LEG_MAX) == 0);
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", big, (size_t)off, subs, 0) == 0);
    free(big);
  }
  // External sidecars > LEG_MAX: safe cap at LEG_MAX, zero OOB/underflow.
  {
    JfConta c = {0};
    c.tipo = JF_TIPO_EMBY;
    strcpy(c.base, "http://fixture.invalid/media");
    strcpy(c.token, "fixture-secret");
    size_t cap = 16384;
    char *big = malloc(cap);
    assert(big);
    int off = snprintf(big, cap,
                       "{\"MediaSources\":[{\"Id\":\"mediasource_1001\",\"MediaStreams\":["
                       "{\"Type\":\"Subtitle\",\"Index\":2,\"Codec\":\"srt\",\"IsExternal\":false,\"Language\":\"eng\"},"
                       "{\"Type\":\"Subtitle\",\"Index\":3,\"Codec\":\"srt\",\"IsExternal\":false,\"Language\":\"por\"}");
    for (int i = 0; i < 40; i++) {
      off += snprintf(big + off, cap - (size_t)off,
                      ",{\"Type\":\"Subtitle\",\"Index\":%d,\"Codec\":\"srt\",\"IsExternal\":true,\"Language\":\"eng\",\"Path\":\"/private/folder/Ext_%02d.srt\"}",
                      10 + i, i);
    }
    off += snprintf(big + off, cap - (size_t)off, "]}]}");
    assert(off > 0 && (size_t)off < cap);
    memset(subs, 0, sizeof(Legenda) * LEG_MAX);
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", big, (size_t)off, subs, LEG_MAX) == LEG_MAX);
    assert(!strcmp(subs[0].arquivo, "Ext_00.srt") && strstr(subs[0].url, "/Subtitles/10/Stream.srt"));
    assert(!strcmp(subs[LEG_MAX - 1].arquivo, "Ext_35.srt") && strstr(subs[LEG_MAX - 1].url, "/Subtitles/45/Stream.srt"));
    for (int i = 0; i < LEG_MAX; i++) assert(!strncmp(subs[i].arquivo, "Ext_", 4));
    free(big);

    // Unbalanced / truncated JSON slices must stop safely at upper bounds.
    const char *full = "{\"MediaSources\":[{\"Id\":\"mediasource_1001\",\"MediaStreams\":[{\"Type\":\"Subtitle\",\"Index\":2,\"Codec\":\"srt\"}]}]}";
    size_t fullLen = strlen(full);
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", full, fullLen - 2, subs, LEG_MAX) == 0);
    const char *unbalSource = "{\"MediaSources\":[{\"Id\":\"mediasource_1001\"],\"Tail\":{\"Id\":\"mediasource_1001\",\"MediaStreams\":[{\"Type\":\"Subtitle\",\"Index\":2,\"Codec\":\"srt\"}]}}";
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", unbalSource, strlen(unbalSource), subs, LEG_MAX) == 0);
    const char *unbalStreams = "{\"MediaSources\":[{\"Id\":\"mediasource_1001\",\"MediaStreams\":[{\"Type\":\"Subtitle\",\"Index\":2,\"Codec\":\"srt\"}},\"Tail\":[]]]}";
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", unbalStreams, strlen(unbalStreams), subs, LEG_MAX) == 0);
    const char *unbalElem = "{\"MediaSources\":[{\"Id\":\"mediasource_1001\",\"MediaStreams\":[{\"Type\":\"Subtitle\",\"Index\":2,\"Codec\":\"srt\"],\"Tail\":{\"Type\":\"Subtitle\",\"Index\":9,\"Codec\":\"srt\"}}]}";
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", unbalElem, strlen(unbalElem), subs, LEG_MAX) == 0);
    const char *truncStr = "{\"MediaSources\":[{\"Id\":\"mediasource_1001\",\"MediaStreams\":[{\"Type\":\"Subtitle\",\"Index\":2,\"Codec\":\"srt";
    assert(jf_ler_legendas(&c, "1001", "mediasource_1001", truncStr, strlen(truncStr), subs, LEG_MAX) == 0);
  }
  free(subs);
}
