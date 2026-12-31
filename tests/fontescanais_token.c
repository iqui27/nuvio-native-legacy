// Folha de canais: token renovado na mesma conta mantem a escolha; outro dono limpa.
#define NV_TEST_FONTE_PROPRIA 1
#include "../src/fontescanais.c"
#include <assert.h>

static uint64_t base = 7, sessao = 7;
uint64_t perfis_sessao_geracao(void) { return sessao; }
int perfis_sessao_atual(uint64_t g) { return g == sessao; }
int perfis_sessao_travar(uint64_t g) { return g == sessao; }
int perfis_sessao_tentar(uint64_t g) { return g == sessao; }
void perfis_sessao_destravar(void) {}
int contapend_lista_pendente(const char *id) { (void)id; return 0; }
int perfis_fonte_atual(uint64_t g) { return g >= base && g <= sessao; }
int perfis_fonte_travar(uint64_t g) { return perfis_fonte_atual(g); }
uint64_t perfis_fonte_base(void) { return base; }

int main(void) {
  FonteCanal c[2];
  char id[64] = "";
  memset(c, 0, sizeof c);
  snprintf(c[0].id, sizeof c[0].id, "canal-a");
  snprintf(c[1].id, sizeof c[1].id, "canal-b");

  fontescanais_iniciar("Jogo");
  sessao++;                                   // token renovado durante a busca
  fontescanais_publicar(c, 2, 0);
  assert(fontescanais_estado()->ativo && fontescanais_estado()->n == 2);
  sessao++;                                   // e de novo com a lista na tela
  assert(fontescanais_escolher(1, 0));
  sessao++;                                   // e entre o OK e a abertura
  assert(fontescanais_consumir(id, sizeof id) && !strcmp(id, "canal-b"));

  assert(fontescanais_escolher(0, 0));
  base = ++sessao;                            // outra conta ou outro perfil
  assert(!fontescanais_consumir(id, sizeof id) && !fontescanais_estado()->ativo);

  fontescanais_iniciar("Jogo");
  fontescanais_publicar(c, 2, 0);
  base = ++sessao;
  assert(!fontescanais_escolher(0, 0));
  fontescanais_publicar(c, 2, 0);
  assert(!fontescanais_estado()->ativo);
  puts("fontescanais_token: ok");
  return 0;
}
