// Ordem do zap e vizinhos do guia, sem tocar em rede, decoder ou player.
#define main grupos_fixture_main
#define CHANNEL_VARIANTS_TEST
#include "guia_grupos.c"
#undef main
#include "guiav5.h"

static const char *bloqueado;
static int chamadas, mini;
static const char *tocando = "";
int player_aberto(void) { return mini; }
int player_mini_no_guia_ativo(void) { return mini; }
const char *player_id_canal(void) { return tocando; }
int g5ui_check_channel(const CatItem *it) { return it && it->imdb[0]; }
static FontecachePermite validar;
static FontecacheCanal recebido[3];

// guia_carregar entra na ligação por guia_canal_espera_lista, mas o teste só
// consulta: `comecar` fica em zero.
int stalker_e_id(const char *id) { return !strncmp(id, "stalker:", 8); }
int m3u_e_id(const char *id) { (void)id; return 0; }
void epg_iniciar(void) { abort(); }
PtvPlataforma ptv_plataforma(void) { abort(); }
void tex_orcamento_info(int *a, long *b, int *c, int *d) { (void)a; (void)b; (void)c; (void)d; abort(); }
int ajustes_livetv_agrupar(void) { return 0; }
int g5ui_channel_hidden(const char *id, const char *nome, const char *grupo, const char *base) {
  (void)id; (void)nome; (void)grupo; (void)base;
  return 0;
}
int g5ui_channel_allowed(const char *id, const char *nome, const char *grupo, const char *base) {
  (void)nome; (void)grupo; (void)base;
  return !bloqueado || strcmp(id, bloqueado);
}
void fontecache_vizinhos(const FontecacheCanal *foco, const FontecacheCanal *a, const FontecacheCanal *b, FontecachePermite permite) {
  validar = permite;
  chamadas++;
  recebido[0] = foco ? *foco : (FontecacheCanal){0};
  recebido[1] = a ? *a : (FontecacheCanal){0};
  recebido[2] = b ? *b : (FontecacheCanal){0};
}

int main(int argc, char **argv) {
  assert(argc == 2);
  pasta = argv[1];
  stagingZerar(); sTeto = 30000;
  const char *base = "https://addon.invalid";
  int f = sFonte(LTV_ADDON, base, "Fixture", base);
  const char *ids[] = {"alpha", "bravo", "charlie", "delta"};
  const char *tipos[] = {"tv", "", "live", "iptv"};
  for (int i = 0; i < 4; i++) {
    GCru c = {.id = ids[i], .nome = ids[i], .grupo = "Canais", .tipo = tipos[i]};
    assert(sCanalAdd(f, &c));
  }
  adotarStaging(); estado = G_PRONTO;
  assert(nCanais == 4 && nZapL == 4);
  // Reordena e filtra como se uma categoria omitisse Charlie.
  nZapL = 3; zapL[0] = 3; zapL[1] = 1; zapL[2] = 0;
  CatItem it;
  assert(guia_zap_ver("delta", 1, &it) && !strcmp(it.imdb, "bravo") && !chamadas);
  assert(guia_zap("delta", 1, &it) && chamadas == 1);
  assert(!strcmp(recebido[0].tipo, "channel") && !strcmp(recebido[0].base, base));
  assert(!strcmp(recebido[1].id, "alpha") && !strcmp(recebido[1].tipo, "tv"));
  assert(!strcmp(recebido[2].id, "delta") && !strcmp(recebido[2].tipo, "iptv"));
  assert(guia_zap("alpha", -1, &it) && chamadas == 2);
  assert(!strcmp(recebido[1].id, "delta") && !strcmp(recebido[2].id, "alpha"));
  assert(guia_zap_ponta(1, &it) && !strcmp(it.imdb, "delta"));
  assert(!strcmp(recebido[1].id, "bravo") && !recebido[2].id);
  assert(validar && validar("delta", "iptv", base));
  bloqueado = "delta";
  assert(!validar("delta", "iptv", base));
  guia_antecipar_vizinhos(1, 3, 2);
  assert(!recebido[1].id && !strcmp(recebido[2].tipo, "live"));
  canais[2].varianteGrupo = 3;
  guia_antecipar_vizinhos(1, 3, 2);
  assert(!recebido[1].id && !recebido[2].id);
  ltvF[canais[1].fonte].tipo = LTV_M3U;
  guia_antecipar_vizinhos(1, 0, 2);
  assert(!recebido[0].id && !recebido[1].id && !recebido[2].id);
  puts("guia: ordem filtrada, sentido, ponta, bloqueios, variantes e M3U ok");

  // Mesma identidade local em duas fontes que compartilham mais de 600
  // caracteres de URL. Simula a janela da grade filtrada na segunda.
  bloqueado = NULL;
  ltvF[canais[1].fonte].tipo = LTV_ADDON;
  char longaA[950], longaB[950];
  memset(longaA, 'x', sizeof longaA);
  memcpy(longaA, "https://fixture.invalid/", 24);
  longaA[948] = 'a'; longaA[949] = 0;
  memcpy(longaB, longaA, sizeof longaA); longaB[948] = 'b';
  G5Item protegido = {.kind = G5_LIVE, .id = "identico"};
  G5Rules regras = {.blocked_channel = "identico"};
  G5Lease pin = {0};
  ltv_chave_fonte(LTV_ADDON, longaB, protegido.source, sizeof protegido.source);
  g5_grant(&pin, 1, protegido.source, protegido.id, 100, 30, 1);
  assert(!g5_restricted(&regras, &pin, &protegido, 1, 129));
  assert(g5_restricted(&regras, &pin, &protegido, 1, 130));
  ltv_chave_fonte(LTV_ADDON, longaA, protegido.source, sizeof protegido.source);
  assert(g5_restricted(&regras, &pin, &protegido, 1, 101));
  puts("guia: PIN por fonte nao libera o mesmo id em origem com prefixo comum");
  canais[0].id = canais[1].id = "identico";
  canais[0].base = longaA; canais[1].base = longaB;
  canais[0].tipo = canais[1].tipo = "channel";
  variantesMontar();
  unsigned rev = guia_busca_revisao();
  assert(!guia_acionar_linha(1, rev + 1, "identico", longaB, 0));
  assert(!guia_acionar_linha(1, rev, "identico", longaA, 0));
  assert(guia_acionar_linha(1, rev, "identico", longaB, 1));
  assert(guia_item_do_canal("identico", "", longaA, &it));
  assert(guia_pediu_preview(&it) && !strcmp(guia_canal_origem(), longaB));
  assert(!strcmp(it.titulo, "bravo"));
  mini = 1; tocando = "identico";
  guia_marcar_origem_no_ar(tocando, longaB);
  assert(guia_acionar_linha(1, rev, tocando, longaB, 0));
  assert(guia_pediu_restaurar() && !guia_pediu_preview(&it));
  assert(guia_acionar_linha(0, rev, tocando, longaA, 0));
  assert(!guia_pediu_restaurar() && guia_pediu_preview(&it));
  assert(!strcmp(guia_canal_origem(), longaA) && !strcmp(it.titulo, "alpha"));
  assert(!strcmp(guia_canal_origem_no_ar(tocando), longaB));
  guia_marcar_origem_no_ar(tocando, longaA);
  assert(guia_acionar_linha(1, rev, tocando, longaB, 1));
  assert(guia_pediu_preview(&it) && !strcmp(guia_canal_origem(), longaB));
  guia_marcar_origem_no_ar(tocando, longaB);
  zapL[0] = 0; zapL[1] = 1; zapL[2] = 3;
  assert(guia_zap_ver(tocando, 1, &it) && !strcmp(it.imdb, "delta"));
  assert(!guia_item_do_canal(tocando, "", "https://removida.invalid", &it));
  // A base guardada sumiu (add-on reinstalado ou token novo na URL). O nome
  // desempata; sozinho, o id basta. A origem ainda instalada nunca é trocada.
  assert(guia_item_do_canal(tocando, "bravo", "https://removida.invalid", &it));
  assert(!strcmp(it.titulo, "bravo") && !strcmp(guia_canal_origem(), longaB));
  assert(!guia_item_do_canal(tocando, "outro", "https://removida.invalid", &it));
  assert(guia_item_do_canal("delta", "", "https://addon-antigo.invalid", &it));
  assert(!strcmp(it.imdb, "delta") && !strcmp(guia_canal_origem(), base));
  // Ids se repetem entre add-ons: um só canal com o id e outro nome é outro.
  assert(!guia_item_do_canal("delta", "outro canal", "https://addon-antigo.invalid", &it));
  assert(guia_item_do_canal("delta", "delta", "https://addon-antigo.invalid", &it));
  // O último canal guarda o nome do grupo de variantes.
  canais[3].nomeGrupo = (char *)"Delta";
  assert(guia_item_do_canal("delta", "Delta", "https://addon-antigo.invalid", &it));
  canais[3].nomeGrupo = NULL;
  canais[3].base = longaA;
  assert(!guia_item_do_canal("delta", "delta", base, &it));
  canais[3].base = base;
  // Guia ainda sem lista e base morta: espera a lista, em vez de abrir o
  // endereço que não existe. Com a base viva ou com a lista pronta, não espera.
  const char *morta = "https://addon-antigo.invalid";
  int prontos = nCanais;
  assert(!guia_canal_espera_lista("delta", "delta", morta, 0));
  nCanais = 0; estado = G_BAIXANDO;
  assert(guia_canal_espera_lista("delta", "delta", morta, 0) == 1);
  assert(!guia_canal_espera_lista("delta", "delta", base, 0));
  assert(!guia_canal_espera_lista("delta", "delta", "", 0));
  // A lista falhou ou não traz o canal: abrir pediria ao endereço morto.
  estado = G_FALHOU; assert(guia_canal_espera_lista("delta", "delta", morta, 0) == -1);
  nCanais = prontos; estado = G_BAIXANDO;
  assert(!guia_canal_espera_lista("delta", "delta", morta, 0));
  estado = G_PRONTO;
  assert(guia_canal_espera_lista("ausente", "ausente", morta, 0) == -1);
  mini = 0;
  pedirCanal(&canais[1]);
  assert(guia_item_do_canal(tocando, "", longaA, &it));
  assert(guia_pediu_canal(&it) && !strcmp(guia_canal_origem(), longaB));
  puts("guia: previa, OK e CH+ preservam origem em ids repetidos e URLs longas");
  return 0;
}
