// FLUXO 02 · LOTE 1 (hero [spec] + More + overlays): comportamento, sem janela.
//
// Linkado com o app inteiro (src/*.c menos main.c, o mesmo build de
// tests/farol_shot.sh), chama as FUNCOES DE PRODUCAO de teclado:
//   - det_mover: a linha do hero e os paineis nao circulam (sem wrap);
//   - det_ok_soltar: OK longo (NV_HOLD_MS = 700) so vale no primario, e abre
//     Fontes; nas outras acoes o OK longo nao faz nada;
//   - det_trailer_busca: ESQ/DIR andam 10 s e param em 0 e na duracao;
//   - detmais: ordem das linhas da prancha, molas k22/k26, foco na 1a linha,
//     Cima/Baixo sem wrap, OK so no KEYUP de um OK descido ali, Voltar fecha;
//   - a reacao de hoje (BExHu): foco em Loved, ESQ/DIR sem wrap, KEYUP sem
//     armar nao grava, OK grava a nota e fecha, Voltar fecha sem gravar;
//   - a confirmacao de Start over (vcR3S): foco em Start over, sem wrap, OK
//     escolhe uma vez, Voltar cancela;
//   - o trailer em tela cheia (ZnzeM): OK pausa e mostra a moldura, OK de
//     novo continua, ESQ/DIR sao consumidas, Voltar fecha.
// O que so existe com uma pagina aberta (Cima -> ilha do relogio, OK longo no
// primario -> Fontes, linhas do More no hero [spec]) e conferido na fonte de
// detail.c: o desenho dessas decisoes ja esta nos PNGs do harness.
//
//   bash tests/fluxo02_lote1.sh
#include "detrotulo.h"
#include "detmais.h"
#include "dethero.h"
#include "gfx.h"
#include "rewatchui.h"
#include "trailer.h"
#include "reacao.h"
#include "layout.h"
#include "ajustes.h"
#include "dados.h"
#include "idioma.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

static SDL_Event tecla(int tipo, SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.keysym.sym = k;
  return e;
}
static int mais(int tipo, SDL_Keycode k) { SDL_Event e = tecla(tipo, k); return detmais_evento(&e); }
static int nota(int tipo, SDL_Keycode k) { SDL_Event e = tecla(tipo, k); return dethero_nota_evento(&e); }
static void conf(int tipo, SDL_Keycode k) { SDL_Event e = tecla(tipo, k); rewatchui_confirmar_evento(&e); }
static int trailer(SDL_Keycode k) { SDL_Event e = tecla(SDL_KEYDOWN, k); return trailer_evento(&e); }

static void puras(void) {
  printf("detrotulo.h\n");
  CONF(det_mover(0, 6, -1) == 0, "ESQ no primeiro fica no primeiro (sem wrap)");
  CONF(det_mover(5, 6, 1) == 5, "DIR no ultimo fica no ultimo (sem wrap)");
  CONF(det_mover(2, 6, 1) == 3 && det_mover(2, 6, -1) == 1, "DIR/ESQ andam um");
  CONF(det_mover(0, 0, 1) == 0, "linha vazia nao anda");
  CONF(NV_HOLD_MS == 700, "NV_HOLD_MS = 700 ms");
  CONF(det_ok_soltar(1, NV_HOLD_MS - 1, NV_HOLD_MS) == DET_OK_AGIR, "primario: OK curto age");
  CONF(det_ok_soltar(1, NV_HOLD_MS, NV_HOLD_MS) == DET_OK_FONTES, "primario: OK de 700 ms abre Fontes");
  CONF(det_ok_soltar(0, NV_HOLD_MS, NV_HOLD_MS) == DET_OK_NADA, "outra acao: OK longo nao faz nada");
  CONF(det_ok_soltar(0, 120, NV_HOLD_MS) == DET_OK_AGIR, "outra acao: OK curto age");
  CONF(det_trailer_busca(48.0, 144.0, 1, 10.0) == 58.0, "DIR busca +10 s");
  CONF(det_trailer_busca(48.0, 144.0, -1, 10.0) == 38.0, "ESQ busca -10 s");
  CONF(det_trailer_busca(4.0, 144.0, -1, 10.0) == 0.0, "ESQ para em 0:00");
  CONF(det_trailer_busca(140.0, 144.0, 1, 10.0) == 144.0, "DIR para no fim");
  CONF(det_trailer_busca(30.0, 0.0, 1, 10.0) == 30.0, "sem duracao nao busca");
}

static void ilhaMais(void) {
  int disp[DMAIS_N], i;
  printf("detmais (YZKiZ, F77sU)\n");
  CONF(DMAIS_FONTES == 0 && DMAIS_LISTA == 1 && DMAIS_INICIO == 2 && DMAIS_REWATCH == 3 &&
       DMAIS_VISTO == 5 && DMAIS_SINOPSE == 7 && DMAIS_EXPLORAR == 8 && DMAIS_RECOMENDAR == 9 &&
       DMAIS_ARTE == 10 && DMAIS_ESTILO == 11, "ordem das linhas = prancha");
  CONF(DMAIS_MOLA_SUPERFICIE == 22.0f && DMAIS_MOLA_CONTEUDO == 26.0f, "molas k22 (superficie) e k26 (conteudo)");
  memset(disp, 0, sizeof disp);
  detmais_abrir(disp);
  CONF(!detmais_aberto(), "sem linha disponivel nao abre");
  for (i = 0; i <= DMAIS_ESTILO; i++) disp[i] = 1;
  disp[DMAIS_REWATCH_FIM] = disp[DMAIS_VISTO_SAI] = 0;
  detmais_abrir(disp);
  CONF(detmais_aberto() && detmais_n() == 10, "10 linhas (Rewatch e Mark as watched, sem os pares)");
  CONF(detmais_acao(detmais_foco()) == DMAIS_FONTES, "foco na 1a linha: Sources");
  mais(SDL_KEYDOWN, SDLK_UP);
  CONF(detmais_foco() == 0, "Cima na 1a linha fica (sem wrap)");
  for (i = 0; i < 15; i++) mais(SDL_KEYDOWN, SDLK_DOWN);
  CONF(detmais_foco() == 9 && detmais_acao(9) == DMAIS_ESTILO, "Baixo para na ultima (sem wrap)");
  CONF(mais(SDL_KEYUP, SDLK_RETURN) == -1 && detmais_aberto(), "KEYUP sem OK descido ali nao escolhe");
  mais(SDL_KEYDOWN, SDLK_UP); mais(SDL_KEYDOWN, SDLK_UP); mais(SDL_KEYDOWN, SDLK_UP); mais(SDL_KEYDOWN, SDLK_UP);
  CONF(detmais_acao(detmais_foco()) == DMAIS_SINOPSE, "4x Cima chega em Read synopsis");
  CONF(mais(SDL_KEYDOWN, SDLK_RETURN) == -1, "OK descido ainda nao age");
  CONF(mais(SDL_KEYUP, SDLK_RETURN) == DMAIS_SINOPSE && !detmais_aberto(), "OK solto escolhe e fecha");
  disp[DMAIS_REWATCH] = 0; disp[DMAIS_REWATCH_FIM] = 1;
  disp[DMAIS_VISTO] = 0; disp[DMAIS_VISTO_SAI] = 1;
  detmais_abrir(disp);
  CONF(detmais_acao(3) == DMAIS_REWATCH_FIM && detmais_acao(4) == DMAIS_VISTO_SAI,
       "End rewatch e Unmark no lugar dos pares");
  mais(SDL_KEYDOWN, SDLK_ESCAPE);
  CONF(!detmais_aberto(), "Voltar fecha");
  detmais_zerar();
}

static void reacaoHoje(void) {
  const char *chave = "tt9900001:2:2";
  GfxRect anc = { 627, 797, 64, 64 };
  int i;
  printf("reacao de hoje (BExHu)\n");
  reacao_nota_definir(chave, 0);
  dethero_nota_abrir(chave, "tt9900001", anc);
  CONF(dethero_nota_aberta() && dethero_nota_foco() == DETHERO_NOTA_AMEI, "abre com foco em Loved");
  nota(SDL_KEYDOWN, SDLK_LEFT);
  CONF(dethero_nota_foco() == DETHERO_NOTA_AMEI, "ESQ em Loved fica (sem wrap)");
  for (i = 0; i < 6; i++) nota(SDL_KEYDOWN, SDLK_RIGHT);
  CONF(dethero_nota_foco() == DETHERO_NOTA_SINO, "DIR para no sino (sem wrap)");
  nota(SDL_KEYDOWN, SDLK_LEFT); nota(SDL_KEYDOWN, SDLK_LEFT);
  CONF(dethero_nota_foco() == DETHERO_NOTA_CURTI, "ESQ volta a Liked");
  CONF(nota(SDL_KEYUP, SDLK_RETURN) == 0 && dethero_nota_aberta() && reacao_nota(chave) == 0,
       "KEYUP do OK que abriu nao grava");
  nota(SDL_KEYDOWN, SDLK_ESCAPE);
  CONF(!dethero_nota_aberta() && reacao_nota(chave) == 0, "Voltar fecha sem gravar");
  dethero_nota_abrir(chave, "tt9900001", anc);
  nota(SDL_KEYDOWN, SDLK_RETURN);
  CONF(nota(SDL_KEYUP, SDLK_RETURN) == 1 && !dethero_nota_aberta(), "OK em Loved grava e fecha");
  CONF(reacao_nota(chave) == dethero_nota_valor(DETHERO_NOTA_AMEI), "nota gravada = a de Loved");
  reacao_nota_definir(chave, 0);
}

static void recomecar(void) {
  printf("confirmacao Start over (vcR3S)\n");
  rewatchui_confirmar_abrir("tt9900001", "S2:E2 \xc2\xb7 The Afterhours", "22min", 2, 2);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_foco() == RWC_BOTAO_RECOMECAR, "foco em Start over");
  conf(SDL_KEYDOWN, SDLK_LEFT);
  CONF(rewatchui_confirmar_foco() == RWC_BOTAO_RECOMECAR, "ESQ em Start over fica (sem wrap)");
  conf(SDL_KEYDOWN, SDLK_RIGHT); conf(SDL_KEYDOWN, SDLK_RIGHT);
  CONF(rewatchui_confirmar_foco() == RWC_BOTAO_RETOMAR, "DIR para em Resume (sem wrap)");
  conf(SDL_KEYUP, SDLK_RETURN);
  CONF(rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_NADA, "KEYUP sem OK descido nao escolhe");
  conf(SDL_KEYDOWN, SDLK_RETURN); conf(SDL_KEYUP, SDLK_RETURN);
  CONF(!rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_RETOMAR, "OK em Resume retoma");
  CONF(rewatchui_confirmar_pedido() == RWC_NADA, "a escolha sai uma vez so");
  rewatchui_confirmar_abrir("tt9900001", "S2:E2", "22min", 2, 2);
  conf(SDL_KEYDOWN, SDLK_RETURN); conf(SDL_KEYUP, SDLK_RETURN);
  CONF(rewatchui_confirmar_pedido() == RWC_RECOMECAR, "OK em Start over recomeca");
  rewatchui_confirmar_abrir("tt9900001", "S2:E2", "22min", 2, 2);
  conf(SDL_KEYDOWN, SDLK_ESCAPE);
  CONF(!rewatchui_confirmar_aberta() && rewatchui_confirmar_pedido() == RWC_NADA, "Voltar cancela");
}

static void trailerCheio(void) {
  printf("trailer em tela cheia (ZnzeM)\n");
  trailer_teste_falso(1);
  trailer_abrir("tests/fluxo02-trailer-falso.mp4", (GfxRect){ 0, 0, 1920, 1080 }, 1, 1);
  CONF(trailer_aberto(), "abre em tela cheia");
  CONF(!trailer_pausado() && !trailer_osd_visivel(), "tocando, sem moldura (sem foco visivel)");
  CONF(trailer(SDLK_RETURN) && trailer_pausado() && trailer_osd_visivel(), "OK pausa e mostra a moldura");
  CONF(trailer(SDLK_RETURN) && !trailer_pausado(), "OK de novo continua");
  CONF(trailer(SDLK_LEFT) && trailer(SDLK_RIGHT) && trailer_aberto(), "ESQ/DIR sao da busca (nao saem)");
  CONF(trailer(SDLK_ESCAPE) && !trailer_aberto() && !trailer_osd_visivel(), "Voltar fecha");
  trailer_teste_falso(-1);
}

// A ESCALA DE TEXTO (Ajustes > Aparencia, 85% a 130%): o detalhe desenha o
// hero na camada dela. A coluna se ancora na base da tela ativa: em px reais a
// linha de acoes, a sinopse e os alvos de toque ficam dentro de 1032 e de 1920.
static void escalas(void) {
  static const float S[] = { 0.85f, 0.90f, 1.00f, 1.10f, 1.20f, 1.30f };
  DetHeroDados d;
  DetHeroSaida o;
  char msg[160];
  int i, b, ok;
  printf("escala de texto (hero [spec] e reacao de hoje)\n");
  memset(&d, 0, sizeof d);
  d.primario = "";
  for (b = 0; b < DET_HERO_N; b++) d.tem[b] = 1;
  for (i = 0; i < (int)(sizeof S / sizeof *S); i++) {
    float s = S[i], ant, base = 0, dir = 0;
    gfx_escala_txt_definir(s);
    ant = gfx_escala_txt_entrar();
    dethero_medir(&d, &o);
    for (b = 0; b < DET_HERO_N; b++) {
      if (o.botao[b].y + o.botao[b].h > base) base = o.botao[b].y + o.botao[b].h;
      if (o.botao[b].x + o.botao[b].w > dir) dir = o.botao[b].x + o.botao[b].w;
    }
    ok = base * s <= 1032.0f && dir * s <= 1920.0f && dethero_piso() * s <= 1032.0f &&
         o.botao[DET_HERO_CONTINUAR].y * s >= 540.0f;
    snprintf(msg, sizeof msg, "%.0f%%: acoes ate y %.0f, sinopse ate y %.0f (px reais, <= 1032)",
             s * 100.0f, base * s, dethero_piso() * s);
    CONF(ok, msg);
    if (s == 1.0f) CONF(o.botao[DET_HERO_CONTINUAR].y == 797.0f, "100%: acoes em y 797 (srj7l)");
    gfx_escala_sair(ant);
  }
  gfx_escala_txt_definir(1.0f);
}

// Decisoes que so rodam com a pagina aberta: conferidas na fonte de producao.
static char *ler(const char *caminho) {
  FILE *f = fopen(caminho, "rb");
  long n;
  char *s;
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  s = malloc((size_t)n + 1);
  if (s && fread(s, 1, (size_t)n, f) != (size_t)n) { free(s); s = NULL; }
  if (s) s[n] = 0;
  fclose(f);
  return s;
}
static void fonte(void) {
  char *d = ler("src/detail.c"), *t = ler("src/trailer.c");
  printf("fonte (detail.c, trailer.c)\n");
  CONF(d && t, "fontes lidas");
  if (!d || !t) { free(d); free(t); return; }
  CONF(strstr(d, "if (k == SDLK_UP) { if (!e->key.repeat && detail_relogio_navegavel()) pediuRelogio = 1; return; }\n"
                 "    if (k == SDLK_RIGHT) { botao = det_mover(botao, nBotoes(), 1); return; }") != NULL,
       "hero [spec]: Cima foca a ilha do relogio; DIR sem wrap");
  CONF(strstr(d, "det_ok_soltar(1, dur, NV_HOLD_MS) == DET_OK_FONTES : dur >= NV_HOLD_MS)\n          pedFontes = 1;") != NULL,
       "hero [spec]: OK longo no primario abre Fontes");
  CONF(strstr(d, "if (det_ok_soltar(0, dur, NV_HOLD_MS) == DET_OK_AGIR) heroSpecAgir(acao);") != NULL,
       "hero [spec]: OK longo nas outras acoes nao age");
  CONF(strstr(d, "d[DMAIS_FONTES] = cm != NULL;\n    d[DMAIS_LISTA] = ctx_listas_disponivel(idx);\n    d[DMAIS_TRAILER] = 0;\n"
                 "    d[DMAIS_NOTA] = 0;\n    d[DMAIS_ESTILO] = 0;") != NULL,
       "More no hero [spec]: Sources e Add to a list entram; Trailer, Rate e Page style saem");
  CONF(strstr(d, "d[DMAIS_REWATCH] = rw && !rewatch_ativa(ci->imdb);") != NULL &&
       strstr(d, "d[DMAIS_REWATCH_FIM] = rw && rewatch_ativa(ci->imdb);") != NULL,
       "Rewatch / End rewatch: serie com IMDb, paridade com o C");
  CONF(strstr(t, "#define TRAILER_SALTO_SEG 10.0") != NULL &&
       strstr(t, "det_trailer_busca(pos, dur, k == SDLK_RIGHT ? 1 : -1, TRAILER_SALTO_SEG)") != NULL,
       "trailer: ESQ/DIR buscam 10 s pela det_trailer_busca");
  free(d); free(t);
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  if (!dir || !dir[0]) return 2;
  dados_iniciar(dir);
  ajustes_dir(dir);
  puras();
  ilhaMais();
  reacaoHoje();
  recomecar();
  trailerCheio();
  escalas();
  fonte();
  printf("fluxo02_lote1: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
