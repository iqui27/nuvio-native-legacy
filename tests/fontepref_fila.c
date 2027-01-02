// Memória automática, falhas no disco e fila reais. Somente rede e
// configuração seguem os dublês do worker.
#define NV_TEST_PREF_REAL
#define main worker_original
#include "fontefalha_worker.c"
#undef main
#include "dados.h"

void audioext_alvo(const char *id) { (void)id; }
static const char *alvo = "tt3100001:1:2";

static void conferir(const FonteFalhaConfig *c, int esperado, int servico) {
  int lembrada = fontepref_escolher(alvo);
  stream_preferir(lembrada);
  FonteFalhaSessao *s = fontefalha_sessao_nova(c, disponiveis, lembrada);
  assert(s);
  unsigned ger = stream_lista_geracao();
  int indice, rota, antes = nHttp + nPedidos;
  assert(stream_falha_previa_parcial(s, ger, &indice, &rota, NULL));
  assert(nHttp + nPedidos == antes && !fontefalha_tentativas(s));
  fprintf(stderr, "fontepref fila: memória=%d primeira=%d esperada=%d\n", lembrada, indice, esperado);
  assert(indice == esperado && rota == servico && lembrada == esperado);
  char url[4096];
  assert(verificar(s, ger, &indice, &rota, url) == FONTEFALHA_PROXIMA);
  assert(indice == esperado && rota == servico && fontefalha_tentativas(s) == 1);
  fontefalha_sessao_liberar(s);
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  resetar();
  primeiraTeste = 1; // Primeira da lista, com preferência habilitada.
  FonteFalhaConfig c = cfg(0, 1, 2);
  Stream v[3];
  v[0] = fonte(&c, 0, "", 0);
  strcpy(v[0].url, "https://example.invalid/y.mp4");
  strcpy(v[0].bingeGroup, "grupoY");
  v[1] = fonte(&c, 0, "", 0);
  v[1].altura = 2160;
  strcpy(v[1].rotulo, "2160p");
  strcpy(v[1].bingeGroup, "grupoX");
  v[2] = v[1];
  strcpy(v[1].url, "https://example.invalid/x1.mp4");
  strcpy(v[2].url, "https://example.invalid/x2.mp4");
  stream_definir_alvo(alvo);
  stream_definir_lista(v, 3);
  assert(fontepref_auto_guardar("tt3100001:1:1", &v[1]));
  conferir(&c, 1, FONTEFALHA_DIRETA);
  stream_vod_falhou(1);
  assert(stream_automatico_excluida(1));
  conferir(&c, 2, FONTEFALHA_DIRETA);
  // Outro clique: a lista muda, a falha da URL X1 permanece. X2 ainda
  // casa com o grupo escolhido. Y de 1080p só venceria sem preferência.
  stream_definir_lista(v, 3);
  fontesmortas_iniciar();
  assert(!stream_automatico_excluida(1) && stream_vod_falhou_ha(1) >= 0);
  assert(stream_vod_falhou_ha(2) < 0);
  conferir(&c, 2, FONTEFALHA_DIRETA);
  stream_vod_tocou(1);
  conferir(&c, 1, FONTEFALHA_DIRETA);
  // Uma preferência válida por 1080p, inclusive manual, vence 4K.
  primeiraTeste = 0;
  assert(stream_automatico() == 1);
  assert(fontepref_auto_guardar(alvo, &v[0]));
  conferir(&c, 0, FONTEFALHA_DIRETA);
  assert(fontepref_guardar(alvo, &v[0]));
  assert(!fontepref_auto_guardar(alvo, &v[1]));
  conferir(&c, 0, FONTEFALHA_DIRETA);

  // A falha do hash não identifica o serviço. A rota TorBox segue
  // disponível mesmo se houve uma falha anterior pelo mesmo hash.
  alvo = "tt3100002:1:2";
  stream_definir_alvo(alvo);
  c = cfg(1, 1, 2);
  disponiveis = 1u << DEBRID_TB;
  for (int i = 1; i <= 2; i++) {
    v[i].url[0] = 0;
    snprintf(v[i].infoHash, sizeof v[i].infoHash, "hash-x%d", i);
  }
  stream_definir_lista(v, 3);
  assert(fontepref_auto_guardar(alvo, &v[1]));
  stream_vod_falhou(1);
  stream_definir_lista(v, 3);
  assert(stream_vod_falhou_ha(1) >= 0);
  conferir(&c, 1, DEBRID_TB);
  stream_definir_lista(NULL, 0);
  puts("fontepref fila: PASS (HTTP, recuperação, 1080p, manual e multi-debrid)");
  return 0;
}
