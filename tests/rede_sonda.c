// HTTP500 nao e uma URL de filme; Range ignorado nao baixa o filme inteiro.
// Servidor/CDN local em rede_sonda.sh. Nenhuma credencial/rede externa.
#include "rede.h"
#include "streams.h"
#include "../src/fontevolta.c"
#include <assert.h>
#include "stub_perfisessao.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static char memoriaDisco[1 << 16];
static int memoriaTem;
static char *lerMem(const char *n) { (void)n; return memoriaTem ? strdup(memoriaDisco) : NULL; }
static int gravarMem(const char *n, const char *c) {
  (void)n; snprintf(memoriaDisco, sizeof memoriaDisco, "%s", c); memoriaTem = 1; return 1;
}
static int apagarMem(const char *n) { (void)n; memoriaTem = 0; memoriaDisco[0] = 0; return 1; }
static int esperarConferencia(void) {
  int e = FV_CONFERINDO;
  for (int i = 0; i < 4000 && (e = fontevolta_conferencia()) == FV_CONFERINDO; i++) usleep(10000);
  return e;
}

int main(int argc, char **argv) {
  char url[200], fim[4096];
  const char *cab[] = { "Referer: https://media.example/", "User-Agent: Nuvio-test", NULL };
  char pequeno[100];
  int http;
  assert(argc == 2);
  // O 302 tem corpo de 512 B. A espera por dados do 206 supera os 2 s do
  // vigia, mas cabe no prazo de 5 s da sonda. O corpo final ainda nao comecou.
  snprintf(url, sizeof url, "%s/redirect-lento", argv[1]);
  assert(rede_url_final_cab(url, 5, NULL, fim, sizeof fim, &http) && http == 206 && strstr(fim, "/partial-late"));
  // Com 7 B reais e o restante parado, o vigia ainda deve cortar antes do prazo.
  snprintf(url, sizeof url, "%s/partial-stalled", argv[1]);
  assert(!rede_url_final_cab(url, 5, NULL, fim, sizeof fim, &http) && http == 206 && !fim[0]);
  assert(rede_url_final_curl() == 42);
  snprintf(url, sizeof url, "%s/erro500", argv[1]);
  assert(!rede_url_final(url, 2, fim, sizeof fim));
  assert(!fim[0]);
  assert(!stream_url_serve(url, "Referer: https://media.example/"));
  assert(!rede_url_final_cab(url, 2, cab, fim, sizeof fim, &http) && http == 500 && !fim[0]);
  snprintf(url, sizeof url, "%s/referer", argv[1]);
  assert(!rede_url_final_cab(url, 2, NULL, fim, sizeof fim, &http) && http == 403 && !fim[0]);
  assert(rede_url_final_cab(url, 2, cab, fim, sizeof fim, &http) && http == 200 && !strcmp(fim, url));
  assert(stream_url_serve(url, "Referer: https://media.example/\nUser-Agent: Nuvio-test"));
  snprintf(url, sizeof url, "%s/ref-redirect", argv[1]);
  assert(rede_url_final_cab(url, 2, cab, fim, sizeof fim, &http) && http == 200 && strstr(fim, "/referer"));
  { char mime[64]; long corpo = 7;
    // O tipo e o tamanho do corpo vem da mesma sonda (2.0.2, naovideo.h).
    snprintf(url, sizeof url, "%s/html", argv[1]);
    assert(rede_url_final_tipo(url, 2, NULL, fim, sizeof fim, &http, mime, sizeof mime, &corpo));
    assert(!strcmp(mime, "text/html") && corpo == -1 && !stream_url_serve(url, NULL));
    snprintf(url, sizeof url, "%s/json", argv[1]);
    assert(rede_url_final_tipo(url, 2, NULL, fim, sizeof fim, &http, mime, sizeof mime, &corpo));
    assert(!strcmp(mime, "application/json") && corpo == 7 && !stream_url_serve(url, NULL));
    snprintf(url, sizeof url, "%s/video", argv[1]);
    assert(rede_url_final_tipo(url, 2, NULL, fim, sizeof fim, &http, mime, sizeof mime, &corpo));
    assert(!strcmp(mime, "video/mp4") && corpo == 64 && stream_url_serve(url, NULL));
    snprintf(url, sizeof url, "%s/nzb", argv[1]);
    assert(rede_url_final_tipo(url, 2, NULL, fim, sizeof fim, &http, mime, sizeof mime, &corpo));
    assert(!strcmp(mime, "application/x-nzb") && !stream_url_serve(url, NULL)); }
  snprintf(url, sizeof url, "%s/partial", argv[1]);
  assert(rede_url_final_cab(url, 2, NULL, fim, sizeof fim, &http) && http == 206);
  snprintf(url, sizeof url, "%s/redirect", argv[1]);
  assert(rede_url_final(url, 2, fim, sizeof fim) && strstr(fim, "/media"));
  snprintf(url, sizeof url, "%s/long", argv[1]);
  strcpy(pequeno, "stale");
  assert(!rede_url_final_cab(url, 2, NULL, pequeno, sizeof pequeno, &http) && http == 200 && !pequeno[0]);
  assert(rede_url_final_cab(url, 2, NULL, fim, sizeof fim, &http) && strlen(fim) > 2000);
  snprintf(url, sizeof url, "%s/large", argv[1]);
  assert(rede_url_final_cab(url, 2, NULL, fim, sizeof fim, &http) && http == 200);
  snprintf(url, sizeof url, "%s/truncated", argv[1]);
  assert(!rede_url_final_cab(url, 2, NULL, fim, sizeof fim, &http) && http == 200 && !fim[0]);
  snprintf(url, sizeof url, "%s/delay", argv[1]);
  assert(!rede_url_final_cab(url, 1, NULL, fim, sizeof fim, &http) && !http && !fim[0]);
  strcpy(fim, "stale"); http = 999;
  assert(!rede_url_final_cab(NULL, 2, NULL, fim, sizeof fim, &http) && !http && !fim[0]);
  assert(!rede_url_final_cab(url, 2, NULL, NULL, 0, &http) && !http);

  // Salva Usenet bridge com resposta local video/mp4 em 6s: sonda padrao 5s recua;
  // apos reload sem vazar nzbUrl, fontevolta_conferir_fonte usa 25s e aprova.
  { char delay6[256];
    const char *motivo = NULL;
    Stream us = {0}, recarregado = {0};
    FontevoltaSinais g = { .carregando = 1, .desdeMs = 1000 };
    snprintf(delay6, sizeof delay6, "%s/delay6-mp4", argv[1]);
    snprintf(us.url, sizeof us.url, "%s", delay6);
    snprintf(us.nzbUrl, sizeof us.nzbUrl, "https://index.invalido/private.nzb?token=x");
    us.usenet = 1;
    us.usenetPonte = STREAM_USENET_NZBDAV;
    fontevolta_definir_arquivo(lerMem, gravarMem, apagarMem);
    fontevolta_configurar(1, 3600u);
    fontevolta_guardar("tt-usenet-6s", "conta-a", 1, &us, 0, 1000u);
    assert(memoriaTem && !strstr(memoriaDisco, "private.nzb"));
    nEnt = 0; carregado = 0;
    assert(fontevolta_pegar("tt-usenet-6s", "conta-a", 1, 2000u, &recarregado));
    assert(recarregado.usenet == 1 && recarregado.usenetPonte == STREAM_USENET_NZBDAV);
    assert(stream_usenet_sonda_s(&recarregado) == 25 && !recarregado.nzbUrl[0]);

    fontevolta_conferir(recarregado.url, recarregado.cabecalhos);
    g.conferencia = esperarConferencia();
    assert(g.conferencia == FV_FALHOU);
    assert(fontevolta_decidir(&g, &motivo) == FV_RECUAR);

    fontevolta_conferir_fonte(&recarregado);
    g.conferencia = esperarConferencia();
    assert(g.conferencia == FV_OK);
    g.pronto = 1; g.carregando = 0;
    assert(fontevolta_decidir(&g, &motivo) == FV_ABRIU);
    fontevolta_esquecer_tudo();
    fontevolta_configurar(0, 0);
  }
  puts("rede_sonda: HTTP500/403, Referer200/206, redirect, URL longa, Range ignorado, truncamento e prazo ok");
  return 0;
}
