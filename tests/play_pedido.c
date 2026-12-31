// Exercita o estado real do Continuar antes e depois da chegada dos episódios.
#define SDL_MAIN_HANDLED
#define NV_TEST_FONTE_PROPRIA
#include "../src/app.c"
#include <assert.h>
static CatItem ficha = { .imdb = "tt1234567", .tipo = "series" };
static unsigned cicloTeste = 17;
static uint64_t geracaoTeste = 10, baseTeste = 10;
static int perfilTeste = 1, slotTeste = 4, pediuTeste;

int detail_aberto(void) { return cicloTeste != 0; }
unsigned detail_ciclo(void) { return cicloTeste; }
int detail_indice(void) { return slotTeste; }
const CatItem *cat_item(int i) { return i == slotTeste && i >= 0 ? &ficha : NULL; }
int perfis_ativo(void) { return perfilTeste; }
uint64_t perfis_sessao_geracao(void) { return geracaoTeste; }
int perfis_sessao_atual(uint64_t g) { return geracaoTeste == g; }
int perfis_fonte_atual(uint64_t g) { return g >= baseTeste && g <= perfis_sessao_geracao(); }
int perfis_fonte_travar(uint64_t g) { return perfis_fonte_atual(g); }
uint64_t perfis_fonte_base(void) { return baseTeste; }
void detail_pedir_reproduzir(void) { pediuTeste++; }

static void aguardar(int modo) {
  cwCancelar();
  cwRetomar = 1;
  cwEspera = modo;
  cwEsperaItem = ficha;
  cwEsperaDesde = 100;
  cwTocarT = 2; cwTocarE = 4;
  cwVincular(cwCapturar(&ficha, 100, 1));
  assert(cwPedidoValido());
}
static void descartar(void) {
  int retomar = 0;
  Uint32 quando = 550;
  assert(!cwConsumir(1, &retomar, &quando));
  assert(!cwPedido.ativo && !retomar && !cwRetomar && !cwEspera && !cwTocarE && !cwTocarT);
  assert(cwRewatch == -1 && !cwEsperaItem.imdb[0] && !cwEsperaDesde && quando == 550);
}
int main(void) {
  Uint32 quando = 550;
  int retomar = 0;

  aguardar(1);
  assert(!cwConsumir(0, &retomar, &quando) && cwPedido.ativo);
  slotTeste++;  // O índice mudou mas é a mesma obra no mesmo ciclo.
  assert(cwPedidoValido());
  cwEspera = 0;
  cwTocarE = 5;
  cwPedirEpisodio();
  assert(pediuTeste == 1 && cwConsumir(1, &retomar, &quando));
  assert(retomar == 1 && quando == 100 && cwTocarE == 5 && !cwPedido.ativo);

  aguardar(2); cicloTeste++; descartar();
  aguardar(2); perfilTeste++; descartar();
  aguardar(2); baseTeste = ++geracaoTeste; descartar();   // outro dono
  // O token renovou na mesma conta: o OK dado no cartao continua valendo.
  aguardar(0); geracaoTeste++;
  assert(cwPedidoValido() && cwConsumir(1, &retomar, &quando) && retomar == 1 && quando == 100);
  retomar = 0; quando = 550;
  aguardar(2); strcpy(ficha.imdb, "tt7654321"); descartar();
  aguardar(2); strcpy(ficha.tipo, "movie"); descartar();
  strcpy(ficha.tipo, "series");
  aguardar(2); strcpy(cwEsperaItem.imdb, "outro"); descartar();
  aguardar(2); descartar();  // Play externo durante a espera não herda o cartão.
  aguardar(0); cwTocarE++; descartar();
  aguardar(0); cicloTeste = 0; descartar(); cicloTeste = 22;
  aguardar(0); slotTeste = -1; descartar(); slotTeste = 1;
  aguardar(0); strcpy(ficha.imdb, "tt7654321:2:4");
  assert(cwPedidoValido());
  cwCancelar();
  // A ilha de estreia oferece "Assistir". Reusar link não decide Retomar.
  cwRetomar = 1;
  cwVincular(cwCapturar(&ficha, 400, 0));
  quando = 500;
  assert(cwConsumir(1, &retomar, &quando) && cwRetomar && !retomar && quando == 400);
  // O relógio de SDL também pode dar a volta entre o OK e o Play.
  cwTocarT = 2; cwTocarE = 4;
  cwVincular(cwCapturar(&ficha, UINT32_MAX-40, 1));
  quando = 100;
  assert(cwConsumir(1, &retomar, &quando) && retomar && quando == UINT32_MAX-40);
  puts("play_pedido: título, episódio, ciclo, sessão, perfil, relógio e intenção OK");
  return 0;
}
