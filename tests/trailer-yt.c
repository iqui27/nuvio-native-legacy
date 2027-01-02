// Unit tests for src/traileryt.c pure validation and response parsing
// (Vetro trailer-resolver HTTP contract: /health and /trailer).
#include "traileryt.h"
#include <stdio.h>
#include <string.h>

static int falhas;
static void confere(const char *nome, int ok) {
  printf("%s %s\n", ok ? "ok " : "FALHOU", nome);
  if (!ok) falhas++;
}

int main(void) {
  char ver[32], url[512];
  int tipo = 0, rateLim = 0;
  long expMs = 0, retryMs = 0;

  // --- YouTube ID validation
  confere("valid 11-char YT ID", traileryt_id_valido("dQw4w9WgXcQ") == 1);
  confere("valid YT ID with dash and underscore", traileryt_id_valido("aB3_dE6-gH9") == 1);
  confere("reject short YT ID", traileryt_id_valido("abc123") == 0);
  confere("reject long YT ID", traileryt_id_valido("dQw4w9WgXcQ1") == 0);
  confere("reject query injection in YT ID", traileryt_id_valido("dQw4w&a=123") == 0);
  confere("reject slash in YT ID", traileryt_id_valido("dQw4w/WgXcQ") == 0);
  confere("reject NULL YT ID", traileryt_id_valido(NULL) == 0);

  // --- Base URL validation (local/private HTTP only)
  confere("accept loopback IPv4", traileryt_base_valida("http://127.0.0.1:8102") == 1);
  confere("accept localhost", traileryt_base_valida("http://localhost:8102") == 1);
  confere("accept IPv6 loopback", traileryt_base_valida("http://[::1]:8102") == 1);
  confere("accept 192.168 LAN IP", traileryt_base_valida("http://192.168.1.42:8102") == 1);
  confere("accept 10.x LAN IP", traileryt_base_valida("http://10.0.0.5:8102") == 1);
  confere("accept 172.16-31 LAN IP", traileryt_base_valida("http://172.20.1.9:8102") == 1);
  confere("reject 172.32 public IP", traileryt_base_valida("http://172.32.0.1:8102") == 0);
  confere("reject public IP", traileryt_base_valida("http://8.8.8.8:8102") == 0);
  confere("reject external hostname", traileryt_base_valida("http://example.com:8102") == 0);
  confere("reject https scheme", traileryt_base_valida("https://127.0.0.1:8102") == 0);
  confere("reject trailing path", traileryt_base_valida("http://127.0.0.1:8102/x") == 0);
  confere("reject missing port", traileryt_base_valida("http://127.0.0.1") == 0);
  confere("reject port 0", traileryt_base_valida("http://127.0.0.1:0") == 0);
  confere("reject port > 65535", traileryt_base_valida("http://127.0.0.1:70000") == 0);
  confere("reject userinfo", traileryt_base_valida("http://u@127.0.0.1:8102") == 0);

  // --- Quality cap mapping
  confere("quality 0 -> 1080", traileryt_qualidade_teto(0) == 1080);
  confere("quality 1080 -> 1080", traileryt_qualidade_teto(1080) == 1080);
  confere("quality 720 -> 720", traileryt_qualidade_teto(720) == 720);
  confere("quality 480 -> 480", traileryt_qualidade_teto(480) == 480);

  // --- /health parsing
  confere("health ok:true with version",
          traileryt_ler_saude("{\"ok\":true,\"version\":\"0.1.4\",\"port\":8102}", ver, sizeof ver) == 1 &&
          !strcmp(ver, "0.1.4"));
  confere("health ok:false rejected",
          traileryt_ler_saude("{\"ok\":false,\"error\":\"local tv only\"}", ver, sizeof ver) == 0);
  confere("health malformed rejected",
          traileryt_ler_saude("not json", ver, sizeof ver) == 0);

  // --- /trailer parsing: DASH, HLS, MP4
  confere("parse DASH response",
          traileryt_ler_resposta(
            "{\"ok\":true,\"ytId\":\"dQw4w9WgXcQ\",\"client\":\"VISIONOS\",\"streamType\":\"dash\","
            "\"url\":\"http://127.0.0.1:8102/mpd?token=abcdef123456\",\"durationSec\":145,"
            "\"subtitles\":[],\"expiresInMs\":3600000}",
            "http://127.0.0.1:8102", url, sizeof url, &tipo, &expMs, &rateLim, &retryMs) == 1 &&
          !strcmp(url, "http://127.0.0.1:8102/mpd?token=abcdef123456") &&
          tipo == TRYT_TIPO_DASH && expMs == 3600000 && !rateLim);

  confere("parse HLS response on Tizen 9 LAN IP",
          traileryt_ler_resposta(
            "{\"ok\":true,\"streamType\":\"hls\","
            "\"url\":\"http://192.168.1.50:8102/hls?token=998877665544\",\"expiresInMs\":1800000}",
            "http://192.168.1.50:8102", url, sizeof url, &tipo, &expMs, &rateLim, &retryMs) == 1 &&
          !strcmp(url, "http://192.168.1.50:8102/hls?token=998877665544") &&
          tipo == TRYT_TIPO_HLS && expMs == 1800000);

  confere("parse progressive MP4 response",
          traileryt_ler_resposta(
            "{\"ok\":true,\"streamType\":\"mp4\","
            "\"url\":\"http://127.0.0.1:8102/stream?token=112233445566&track=v\",\"expiresInMs\":900000}",
            "http://127.0.0.1:8102", url, sizeof url, &tipo, &expMs, &rateLim, &retryMs) == 1 &&
          tipo == TRYT_TIPO_MP4 && expMs == 900000);

  // --- Security: reject URLs outside the probed local resolver origin
  confere("reject cross-origin URL",
          traileryt_ler_resposta(
            "{\"ok\":true,\"streamType\":\"mp4\",\"url\":\"https://evil.example/video.mp4\"}",
            "http://127.0.0.1:8102", url, sizeof url, &tipo, &expMs, &rateLim, &retryMs) == 0);
  confere("reject prefix-spoofed host URL",
          traileryt_ler_resposta(
            "{\"ok\":true,\"streamType\":\"mp4\",\"url\":\"http://127.0.0.1:8102.evil/x\"}",
            "http://127.0.0.1:8102", url, sizeof url, &tipo, &expMs, &rateLim, &retryMs) == 0);

  // --- Error & rate-limit handling
  confere("parse rate_limited payload",
          traileryt_ler_resposta(
            "{\"ok\":false,\"fallback\":true,\"reason\":\"rate_limited\",\"retryable\":true,\"retryAfterMs\":45000}",
            "http://127.0.0.1:8102", url, sizeof url, &tipo, &expMs, &rateLim, &retryMs) == 0 &&
          rateLim == 1 && retryMs == 45000);

  confere("parse non-rate-limit failure",
          traileryt_ler_resposta(
            "{\"ok\":false,\"fallback\":true,\"reason\":\"extraction_failed\",\"retryable\":false}",
            "http://127.0.0.1:8102", url, sizeof url, &tipo, &expMs, &rateLim, &retryMs) == 0 &&
          rateLim == 0 && retryMs == 0);

  puts(falhas ? "trailer-yt: FALHOU" : "trailer-yt: tudo ok");
  return falhas ? 1 : 0;
}
