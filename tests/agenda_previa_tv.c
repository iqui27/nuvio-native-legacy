// Lista da Agenda na TV: com a seta presa, a previa a esquerda fica na serie em
// que o foco estava e so troca quando ele para. Sem renderer, TV, disco ou rede.
#include "../src/agendaui.c"
#include <assert.h>

float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float ajustes_rail_largura_fixa(void) { return 0.0f; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int agenda_versao(void) { return 0; }
int agenda_dias(const char *data) { (void)data; return -1; }
static AgItem itens[12];
int agenda_n(void) { return 12; }
const AgItem *agenda_lista(int i) { return i >= 0 && i < 12 ? &itens[i] : NULL; }

static void quadros(int n) { while (n--) agendaui_atualizar(0.016f, 0); }

int main(void) {
  for (int i = 0; i < 12; i++) snprintf(itens[i].imdb, sizeof itens[i].imdb, "tt%d", i);
  layout_tela_definir(1920, 1080);
  layout_modo_definir(0);
  versaoVista = 0; vistaMes = 0; foco = 0;
  quadros(30);
  assert(!strcmp(arteCur.imdb, "tt0") && arteT == 1.0f);
  // Um toque so: troca na hora, com a anterior por baixo.
  foco = 1; quadros(1);
  assert(!strcmp(arteCur.imdb, "tt1") && !strcmp(arteAnt.imdb, "tt0") && arteT < 1.0f);
  quadros(30);
  // Seta presa (uma linha a cada 5 quadros): nenhum quadro sem previa, nem
  // fusao recomecada, ate o foco parar.
  foco = 2; quadros(1);
  while (foco < 11) {
    char antes[sizeof arteCur.imdb];
    snprintf(antes, sizeof antes, "%s", arteCur.imdb);
    foco++;
    for (int q = 0; q < 5; q++) {
      quadros(1);
      assert(arteCur.imdb[0] && !strcmp(arteCur.imdb, antes));
    }
  }
  quadros(12);
  assert(!strcmp(arteCur.imdb, "tt11") && !strcmp(arteAnt.imdb, "tt2"));
  quadros(30);
  assert(arteT == 1.0f);
  puts("agenda_previa_tv: OK");
  return 0;
}

// Escala da tela (gfx.c): neste teste a interface fica em 100%.
float gfx_escala_tela_txt(void) { return 1.0f; }
float gfx_escala(void) { return 1.0f; }
void gfx_escala_sair(float anterior) { (void)anterior; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
