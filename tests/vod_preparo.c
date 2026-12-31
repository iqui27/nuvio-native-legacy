// Mesmo relogio e mesmas transicoes do app, sem esperar pela rede ou por 6 s reais.
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include <assert.h>

static Uint32 agora;
static Stream fonte;
static unsigned lista;
static int tocou, esperas, aberturas, avisos, nativo;
static PlrRecuperacao esperaTV;
PlrRecuperacao player_recuperacao_automatica(void) { return esperaTV; }
Uint32 SDL_GetTicks(void) { return agora; }
int stream_atual(void) { return 0; }
const Stream *stream_item(int i) { return i == 0 ? &fonte : NULL; }
unsigned stream_lista_geracao(void) { return lista; }
int tbabrir_servico(const Stream *s) { (void)s; return nativo; }
int video_fonte_tocou(void) { return tocou; }
void player_voltar_a_esperar(void) { esperas++; }
void player_definir_fonte(const char *url) {
  assert(!strcmp(url, "https://fixture.invalid/filme"));
  aberturas++;
}
const char *i18n(const char *texto) { return texto; }
void player_toast(const char *texto, unsigned ms) {
  assert(texto && *texto && ms > 0);
  avisos++;
}
void player_toast_ex(const char *t, unsigned ms, const char *ic, int tom) { (void)ic; (void)tom; player_toast(t, ms); }
void player_definir_tentativa(int n, int total) { (void)n; (void)total; }
void fontefalha_sessao_liberar(FonteFalhaSessao *s) { assert(!s); }

static void iniciar(void) {
  limparFonteVOD();
  fonteVODAutomatica = 1;
  fonteVODTentativas = 1;
  fonteVODDesde = agora = 100;
  lista++;
  nativo = -1;
  tocou = esperas = aberturas = avisos = 0;
  strcpy(fonte.url, "https://fixture.invalid/filme");
  fonte.emCache = 1;
}

static void aguardarEReabrir(const char *erro) {
  assert(iniciarPreparoVOD(0, erro));
  assert(esperas == 1 && avisos == 1 && !aberturas);
  agora += 5999;
  assert(aguardarPreparoVOD() && !aberturas);
  agora++;
  assert(aguardarPreparoVOD() && aberturas == 1);
  assert(fonteVODDesde == agora && fonteVODTentativas == 1);
}

void player_inicio_motivo(PlayMotivo m) { (void)m; }
int main(void) {
  iniciar();
  esperaTV = (PlrRecuperacao){ .tocou = 1, .ativa = 1 };
  assert(iniciarPreparoVOD(0, "HTTP 404"));
  assert(esperas == 1 && !avisos);
  esperaTV = (PlrRecuperacao){0};
  iniciar();
  aguardarEReabrir("40404 server error:40404");
  tocou = 1;
  agora += 6000;
  assert(!aguardarPreparoVOD() && aberturas == 1);

  iniciar();
  agora = UINT32_MAX - 3000;  // a espera atravessa a volta do relogio
  aguardarEReabrir("HTTP 404");
  assert(!iniciarPreparoVOD(0, "HTTP 404"));  // segunda falha segue ao failover
  agora += 6000;
  assert(!aguardarPreparoVOD() && aberturas == 1 && avisos == 1);

  iniciar();
  assert(iniciarPreparoVOD(0, "2005 player error"));
  agora += 3000;
  limparFonteVOD();
  agora += 3000;
  assert(!aguardarPreparoVOD() && !aberturas);

  iniciar();
  assert(iniciarPreparoVOD(0, "HTTP 404"));
  lista++;
  agora += 6000;
  assert(!aguardarPreparoVOD() && !aberturas);

  iniciar();
  assert(!iniciarPreparoVOD(0, "40403 server error:40403"));
  fonteFalhaManual = 0;
  assert(!iniciarPreparoVOD(0, "HTTP 404"));
  fonteFalhaManual = -1;
  nativo = 0;
  assert(!iniciarPreparoVOD(0, "HTTP 404"));
  nativo = -1;
  tocou = 1;
  assert(!iniciarPreparoVOD(0, "HTTP 404"));
  tocou = 0;
  fonte.emCache = 0;
  assert(!iniciarPreparoVOD(0, "HTTP 404"));
  assert(!esperas && !avisos && !aberturas);
  puts("vod_preparo: OK");
}
