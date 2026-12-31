// Mesmo alvo, conta, lista e permissoes. A unica mudanca e a rede padrao.
#define SDL_MAIN_HANDLED
#define stream_lista_do_alvo listaDaFicha
#include "../src/app.c"
#include <assert.h>

static const CatItem filme = { .imdb = "tt1234567", .tipo = "movie" };
static int cancelamentos;
void streamfit_rede(uint64_t r) { (void)r; }
void fontefalha_config(FonteFalhaConfig *c) { memset(c, 0, sizeof *c); }
void fontefalha_sessao_liberar(FonteFalhaSessao *s) { assert(!s); }
void debrid_contexto_capturar(DebridContexto *c) { memset(c, 0, sizeof *c); }
int debrid_servico_disponivel(int i) { return i == 0; }
unsigned fonteregra_versao(void) { return 0; }
uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t g) { return g == 1; }
int perfis_sessao_travar(uint64_t g) { return perfis_sessao_atual(g); }
void perfis_sessao_destravar(void) {}
int perfis_ativo(void) { return 1; }
const char *sessao_usuario(void) { return ""; }
const char *ling_audio(void) { return "pt"; }
const char *ajustes_qualidade(void) { return "4K"; }
int ajustes_fonte_precarregar(void) { return 1; }
int ajustes_fonte_preparar(void) { return 1; }
int ajustes_fonte_ocultar(int i) { (void)i; return 0; }
#define AJUSTE(nome) int ajustes_##nome(void) { return 0; }
AJUSTE(fonte_manual) AJUSTE(fonte_primeira) AJUSTE(fonte_escopo)
AJUSTE(fonte_regex_modo) AJUSTE(fonte_usar_outros) AJUSTE(fonte_ordem_uso)
AJUSTE(fonte_prioridade) AJUSTE(fonte_hdr) AJUSTE(dolby_vision)
AJUSTE(dv_mkv) AJUSTE(dolby_atmos) AJUSTE(tamanho_min_gb)
AJUSTE(tamanho_max_gb) AJUSTE(buffer_preset) AJUSTE(cache_seek_mb)
AJUSTE(fonte_conferir_varias) AJUSTE(fonte_tocar_conferindo) AJUSTE(fonte_idioma_audio)
#undef AJUSTE

Uint32 SDL_GetTicks(void) { return 100; }
int player_aberto(void) { return 0; }
int player_mini_ativo(void) { return 0; }
int player_quer_sair(void) { return 0; }
const char *player_id_canal(void) { return ""; }
int player_indice(void) { return 0; }
void player_episodio_atual(int *t, int *e) { *t = *e = 0; }
void player_precarregar_cancelar(unsigned token) { assert(token == 42); cancelamentos++; }
int detail_aberto(void) { return 1; }
int detail_indice(void) { return 0; }
int detail_ep_foco(int *t, int *e) { player_episodio_atual(t, e); return 0; }
const CatItem *cat_item(int i) { (void)i; return &filme; }
int cat_id_stream(int i, int t, int e, char *dst, unsigned n) {
  (void)i; (void)t; (void)e; snprintf(dst, n, "%s", filme.imdb); return 1;
}
int listaDaFicha(const char *id) { return !strcmp(id, filme.imdb); }

int main(void) {
  redemarca_observar(1, 1);
  uint64_t config = stream_preparo_config_atual();
  preparoContexto(&preparo.contexto);
  preparo.tem = 1; preparo.token = 42;
  strcpy(preparo.alvo, filme.imdb);
  preparo.lista = stream_lista_geracao();
  preparoEspera = 1; aguardandoFonte = 2;
  redemarca_observar(1, 1);
  preparoVigiar();
  assert(preparo.tem && !cancelamentos && aguardandoFonte == 2);
  assert(config == stream_preparo_config_atual());
  redemarca_observar(2, 1);
  assert(ajustes_fonte_precarregar() && config != stream_preparo_config_atual());
  assert(!preparoContextoAtual(&preparo.contexto));
  preparoVigiar();
  assert(!preparo.tem && !preparoEspera && aguardandoFonte == 1 && cancelamentos == 1);
  config = stream_preparo_config_atual();
  redemarca_observar(1, 1);
  assert(config == stream_preparo_config_atual());
  redemarca_observar(3, 0);
  assert(config != stream_preparo_config_atual());
  puts("PASS ficha e Next invalidam preparo entre redes permitidas e conservam Play");
}
