// TASK-256: a escolha de variante HLS nao pode ter UB com RESOLUTION hostil
// de playlist de servidor IPTV externo — "RESOLUTION=WxH" e texto sem teto,
// e H=-2147483648 (INT_MIN) estourava "altura - alvo" (INT_MIN - 1080) antes
// de chegar no abs() — overflow de sinal sob UBSan em pxLer/pxMestreEscolher.
//
// Antes do reparo este teste ABORTAVA sob UBSan com a playlist hostil
// (proxyts.c:151/439). O reparo mede a distancia em 64 bits com saturacao
// (pxDifAltura): para escolher a variante mais proxima so importa "mais
// perto/longe", e um valor saturado e sempre o mais longe — comportamento
// identico para qualquer altura real (720/1080/2160/4320).
#include <stdio.h>
#include <string.h>
// stub minimo do ambiente do app: resolucao principal = 1080p.
int ajustes_livetv_resolucao(void) { return 2; }
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-parameter"
#include "../src/proxyts.c"
#pragma clang diagnostic pop

int main(void) {
  PxLista l;
  int falhas = 0;

  // Hostil: altura INT_MIN — red na base (aborto UBSan), sem crash no fix.
  const char *hostil = "#EXTM3U\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1000,RESOLUTION=1920x-2147483648\n"
    "v.m3u8\n";
  if (!pxLer(hostil, "http://h/", &l) || l.n != 1) { printf("hostil nao parseou\n"); falhas++; }

  // Hostil 2: altura INT_MAX — idem no outro sinal.
  const char *hostil2 = "#EXTM3U\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1000,RESOLUTION=1920x2147483647\n"
    "v.m3u8\n";
  if (!pxLer(hostil2, "http://h/", &l)) { printf("hostil2 nao parseou\n"); falhas++; }

  // Comportamento real preservado: a variante 1080 ganha de 720 e 2160
  // quando o ajuste e 1080p — e a URI certa e escolhida.
  const char *normal = "#EXTM3U\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1000,RESOLUTION=1280x720\n"
    "v720.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=2000,RESOLUTION=1920x1080\n"
    "v1080.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=4000,RESOLUTION=3840x2160\n"
    "v2160.m3u8\n";
  if (!pxLer(normal, "http://h/", &l) || !strstr(l.uri[0], "v1080")) {
    printf("variante 1080 nao escolhida: %.60s\n", l.uri[0]); falhas++;
  }
  // Numeros extremos nao destroem a ordem: 1080 continua mais perto do
  // alvo que 2160 mesmo com uma variante absurda na lista.
  const char *mista = "#EXTM3U\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=1000,RESOLUTION=1920x-2147483648\n"
    "hostil.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=2000,RESOLUTION=1920x1080\n"
    "v1080.m3u8\n";
  if (!pxLer(mista, "http://h/", &l) || !strstr(l.uri[0], "v1080")) {
    printf("mista: 1080 nao escolhida: %.60s\n", l.uri[0]); falhas++;
  }
  printf(falhas ? "proxyts_hlsdif: FALHOU (%d)\n" : "proxyts_hlsdif: PASS\n", falhas);
  return falhas;
}
