// Idade real da lista reaproveitada: nao reinicia validade de URL assinada.
#include "streams.h"
#include "selospacote.h"
#include <assert.h>
int fontefalha_addon_ao_vivo(const char *key) { (void)key; return 0; }
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static Uint32 relogio;
Uint32 SDL_GetTicks(void) { return relogio; }
int debrid_ativo(void) { return 0; }
#include "debrid.h"
#include "audioext.h"
#include "addonmodo.h"
void debrid_dica_fonte(const char *hash, int indice, const char *arquivo, const char *fontes) {
  (void)hash; (void)indice; (void)arquivo; (void)fontes;
}
int ajustes_audio_externo(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
void audioext_alvo(const char *alvo) { (void)alvo; }
int audioext_serie_procura(const char *alvo, AudioExtIdent *id) { (void)alvo; (void)id; return 0; }
void audioext_serie_achou(const char *url, const char *cab, const char *nome) { (void)url; (void)cab; (void)nome; }
AddonModo addonmodo_get(uint64_t id) { (void)id; return AM_AUTO; }
int addonmodo_permite(uint64_t id, int direto, int debrid, int p2p) {
  (void)id; (void)direto; (void)debrid; (void)p2p; return 1;
}
// list cache check (streams.c cacheLoteConferir): no service answers here
int debrid_servico_disponivel(int q) { (void)q; return 0; }
void debrid_contexto_capturar(DebridContexto *c) { (void)c; }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
int debrid_cache_lote(int q, const char (*h)[48], int n, signed char *r, unsigned t) {
  (void)q; (void)h; (void)t; for (int i = 0; i < n; i++) r[i] = -1; return -1;
}
int p2p_ativo(void) { return 0; }
// This fixture tests signed-link age, with the optional badge package off.
// The production list now invokes these boundaries before publishing it.
int selospacote_ativo(void) { return -1; }
unsigned selospacote_versao(void) { return 1; }
int selospacote_casar(const char *const *p, int n, unsigned short *o, int m) {
  (void)p; (void)n; (void)o; (void)m; return 0;
}
// Idem selosAgendar/selosCalcular desde o #402: o pacote desligado os faz
// voltar cedo, mas os simbolos continuam no link do teste.
void selospacote_colorido(int c) { (void)c; }
int selospacote_embutidos_ok(void) { return 0; }
const SeloFiltro *selospacote_filtro(unsigned short id) { (void)id; return NULL; }
int ajustes_selos_coloridos(void) { return 0; }
int main(void) {
  Stream s = {0};
  strcpy(s.url, "https://video.invalid/assinado.mp4");
  assert(stream_idade_ms() == UINT32_MAX);
  stream_definir_alvo("tt1:2:3");
  relogio = 10000;
  stream_definir_lista_idade(&s, 1, 7000);
  assert(stream_n() == 1 && stream_lista_do_alvo("tt1:2:3"));
  assert(stream_idade_ms() == 7000);
  relogio += 5000;
  assert(stream_idade_ms() == 12000);
  stream_definir_lista(&s, 1);
  assert(stream_idade_ms() == 0);
  relogio = 10000;
  stream_definir_lista_idade(&s, 1, 10000);
  assert(stream_idade_ms() == 10000);  // timestamp original zero e valido
  relogio = UINT32_MAX - 5;
  stream_definir_lista_idade(&s, 1, 12);
  relogio = 4;
  assert(stream_idade_ms() == 22);
  relogio = 0;
  stream_definir_lista(&s, 1);
  assert(stream_idade_ms() == 0);
  stream_definir_lista(NULL, 0);
  puts("streams idade: PASS (idade original, lista nova, zero, wrap Uint32)");
  return 0;
}
