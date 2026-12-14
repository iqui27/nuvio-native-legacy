// T41b usa o mesmo modelo, teclado e stubs do gate da Trava. Só a sala,
// o relógio e as chamadas de desenho observadas são específicos desta prova.
#define TESTE_TRAVAUI
#define main testesTravaBase
#define ajustes_vidro vidroBase
#define gfx_cor corBase
#define txt_linha_corta textoBase
#define ponteiro_alvo alvoBase
#include "trava.c"
#undef ponteiro_alvo
#undef txt_linha_corta
#undef gfx_cor
#undef ajustes_vidro
#undef main
#include "juntos.h"
#include "juntosui.h"
#include <math.h>
#include <time.h>

static JsMotor sala;
static int naSala, vidro, relogios, folha, foco, tituloVisto, progresso, pedido, avisoPin;
static int nBotoes, pedidos, saidas, prazoExibido, licencaLiberada;
static float veu;
int gfx_vidro_sem_aro;
int juntos_no_player(void) { return naSala; }
const JsMotor *juntos_motor(void) { return naSala ? &sala : NULL; }
int ajustes_vidro(void) { return vidro; }
void juntosui_desenhar_relogio(float direita, float y, float a) {
  assert(direita == 1332 && y == 344 && a == 1);
  relogios++;
}
void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float blur, unsigned cor) {
  (void)r; (void)raio; (void)dx; (void)dy; (void)blur; (void)cor;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (r.w == 1920 && r.h == 1080) veu = ca;
  if (r.x == 540 && r.y == 296 && r.w == 840 && r.h == 496) folha++;
  if (r.x == 588 && r.y == 548 && r.h == 60 && raio == .5f && cr > .9f) foco++;
  corBase(r, raio, cr, cg, cb, ca);
}
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float max) {
  if (!strcmp(s, "Ruptura travada com Bruno")) tituloVisto++;
  if (!strcmp(s, "Você alcançou o E3. O E4 espera por vocês.")) progresso++;
  if (!strcmp(s, "Pedir licença a Bruno")) pedido++;
  if (!strcmp(s, "Assistir mesmo assim · PIN de Bruno")) avisoPin++;
  if (strstr(s, "10 min")) prazoExibido++;
  if (!strcmp(s, "Licença concedida · você pode assistir agora.")) licencaLiberada++;
  TxtLinha l = textoBase(estilo, s, r, g, b, a, max);
  if (l.w > txt_largura(estilo, s)) l.w = txt_largura(estilo, s);
  return l;
}
void txt_desenhar_rect(TxtLinha l, GfxRect r, float cr, float cg, float cb, float a) {
  (void)l; (void)cr; (void)cg; (void)cb; (void)a;
  assert(r.x >= 588 && r.x + r.w <= 1332 && r.y >= 296 && r.y + r.h <= 792);
}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) {
  if (x == 588 && h == 60) {
    assert(y == 548 + 68 * nBotoes && b == nBotoes && fo);
    nBotoes++;
  }
  alvoBase(x, y, w, h, fo, at, a, b);
}
void travarede_pedir_licenca(const char *id, int t, int e) {
  assert(t == 2 && e == 4 && trava_licenca_pedir(id, t, e));
  pedidos++;
}
void travarede_sair(const char *id) {
  assert(trava_sair(id));
  saidas++;
}
static void abrir(int juntos) {
  naSala = juntos;
  assert(travaui_abrir_espera(0, 2, 4));
  naSala = 0;  // app.c sai da sala antes do primeiro desenho da folha.
  relogios = folha = foco = tituloVisto = progresso = pedido = avisoPin = nBotoes = 0;
  travaui_atualizar(.016f, 10);
  travaui_desenhar(10);
}

static void testarTravasMistas(void) {
  int idx, t, e;
  trava_definir_conta("mista");
  assert(trava_aplicar_servidor(
    "{\"rev\":1,\"travas\":["
    "{\"id\":\"casa\",\"serie\":\"tt11280740\",\"pin\":1,\"membros\":["
    "{\"pessoa\":\"nuvio:mista\",\"estado\":1,\"t\":2,\"e\":3},"
    "{\"pessoa\":\"nuvio:mista:2\",\"estado\":1,\"t\":2,\"e\":2}]},"
    "{\"id\":\"amigo\",\"serie\":\"tt11280740\",\"pin\":0,\"membros\":["
    "{\"pessoa\":\"nuvio:mista\",\"estado\":1,\"t\":2,\"e\":3},"
    "{\"pessoa\":\"nuvio:amigo\",\"estado\":1,\"t\":2,\"e\":2}]}]}", 1));
  assert(trava_da_serie("tt11280740", 1, NULL, 0) == 2);
  abrir(1);
  fixo = (long long)time(NULL) - 601;
  trava_relogio(relogioFixo);
  tecla(SDLK_RETURN);
  trava_relogio(NULL);
  assert(trava_por_id("amigo")->nLic == 1);
  tecla(SDLK_RETURN);
  assert(!travaui_pediu_reproduzir_fora(&idx, &t, &e));
  assert(travaui_segura("tt11280740", 0, 2, 4, NULL, NULL) && travaui_pin_ativo());
  tecla(SDLK_ESCAPE);
  // A autorização do amigo também vale apenas para a trava dele.
  assert(trava_licenca_responder("amigo", "nuvio:mista", "T2E4", 1));
  tecla(SDLK_RETURN);
  assert(travaui_pin_ativo());
  tecla('2'); tecla('2'); tecla('2'); tecla('2');
  travaui_atualizar(.016f, 40);
  assert(travaui_pediu_reproduzir_fora(&idx, &t, &e) && idx == 0 && t == 2 && e == 4);

  trava_invalidar_autorizacoes();
  // A licença do amigo basta se a trava da casa não segura este episódio.
  assert(trava_definir_pausada("casa", 1));
  for (int pausada = 1; pausada >= 0; pausada--) {
    if (!pausada) {
      assert(trava_definir_pausada("casa", 0));
      assert(trava_passo("tt11280740", 2, 2, 3, 0));
    }
    assert(trava_licenca_pedir("amigo", 2, 4));
    assert(trava_licenca_responder("amigo", "nuvio:mista", "T2E4", 1));
    licencaLiberada = 0;
    abrir(1);
    tecla(SDLK_RETURN);
    assert(!travaui_pin_ativo() && travaui_pediu_reproduzir_fora(&idx, &t, &e));
    assert(licencaLiberada && idx == 0 && t == 2 && e == 4);
    trava_invalidar_autorizacoes();
  }
  puts("Trava da casa pausada ou em dia: licença do amigo libera T2E4.");
  assert(trava_apagar("casa"));
  assert(trava_licenca_pedir("amigo", 2, 4));
  assert(trava_licenca_ativa(trava_por_id("amigo"), "nuvio:mista", 2, 4, fixo + 601) == 1);
  abrir(0);
  tecla(SDLK_RETURN);
  assert(!travaui_pin_ativo() && travaui_pediu_reproduzir_fora(&idx, &t, &e));
  puts("Travas mistas: PIN da casa exigido após 601 s e após licença do amigo. Só amigo mantém prazo.");
}

int main(void) {
  assert(getenv("NUVIO_DADOS"));
  dados_iniciar(getenv("NUVIO_DADOS"));
  TravaPerfil perfis[] = {{.indice=1, .primario=1, .nome="Rafa"},
                          {.indice=2, .temPin=1, .nome="Bruno"}};
  int ids[] = {1, 2};
  strcpy(stubItens[0].imdb, "tt11280740");
  strcpy(stubItens[0].titulo, "Ruptura");
  strcpy(stubItens[0].tipo, "series");
  trava_definir_conta("t41b");
  trava_definir_perfis(perfis, 2, 1);
  int ix = trava_criar("tt11280740", "Ruptura", "", TRAVA_SEPARADOS, 1, ids, 2);
  assert(ix >= 0);
  trava_passo("tt11280740", 1, 2, 3, 0);
  trava_passo("tt11280740", 2, 2, 2, 0);
  for (vidro = 0; vidro <= 1; vidro++) {
    strcpy(sala.sala.ep, "tt11280740:2:4");
    abrir(1);
    assert(folha && foco && relogios == 1 && nBotoes == 3);
    assert(tituloVisto && progresso && pedido && avisoPin);
    assert(fabsf(veu - (vidro ? .45f : .42f)) < .002f);
    tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    assert(travaui_pin_ativo());
    tecla(SDLK_ESCAPE);
    assert(!travaui_pin_ativo() && travaui_aberta());
    tecla(SDLK_ESCAPE);
    assert(!travaui_aberta());
    for (int outraSala = 0; outraSala <= 1; outraSala++) {
      if (outraSala) strcpy(sala.sala.ep, "tt11280740:2:5");
      abrir(outraSala);
      assert(!folha && !relogios && !nBotoes && !pedido);
      assert(veu == (vidro ? .72f : .60f));
      tecla(SDLK_DOWN); tecla(SDLK_RETURN);
      assert(travaui_pin_ativo());
      tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);
    }
  }
  strcpy(sala.sala.ep, "tt11280740:2:4");
  vidro = 1;
  abrir(1);
  trava_definir_perfis(perfis, 2, 2);
  tecla(SDLK_RETURN);
  assert(!pedidos && !travaui_aberta());
  trava_definir_perfis(perfis, 2, 1);
  abrir(1);
  trava_relogio(relogioFixo);
  tecla(SDLK_UP); tecla(SDLK_RETURN);
  trava_relogio(NULL);
  tecla(SDLK_ESCAPE);
  trava_carregar();
  const Trava *tv = trava_i(ix);
  assert(tv && tv->pin && tv->nLic == 1 && tv->lic[0].criado == fixo);
  assert(trava_licenca_ativa(tv, "nuvio:t41b", 2, 4, fixo + 601) == -1);
  Trava semPin = *tv;
  semPin.pin = 0;
  assert(trava_licenca_ativa(&semPin, "nuvio:t41b", 2, 4, fixo + 600) == -1);
  assert(trava_licenca_ativa(&semPin, "nuvio:t41b", 2, 4, fixo + 601) == 1);
  abrir(1);
  assert(!prazoExibido);
  tecla(SDLK_RETURN);
  assert(pedidos == 1 && travaui_aberta() && !travaui_pin_ativo());
  assert(travaui_segura("tt11280740", 0, 2, 4, NULL, NULL));
  int idx, t, e;
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  tecla('1'); tecla('1'); tecla('1'); tecla('1');
  travaui_atualizar(.016f, 20);
  assert(travaui_pin_ativo() && !travaui_pediu_reproduzir_fora(&idx, &t, &e));
  tecla('2'); tecla('2'); tecla('2'); tecla('2');
  travaui_atualizar(.016f, 30);
  assert(!travaui_aberta() && travaui_pediu_reproduzir_fora(&idx, &t, &e));
  assert(idx == 0 && t == 2 && e == 4);
  trava_invalidar_autorizacoes();
  abrir(1);
  assert(trava_licenca_responder(trava_i(ix)->id, "nuvio:t41b", "T2E4", 1));
  tecla(SDLK_RETURN);
  assert(!travaui_aberta() && travaui_pediu_reproduzir_fora(&idx, &t, &e));
  assert(idx == 0 && t == 2 && e == 4 && pedidos == 1);
  assert(!travaui_pediu_reproduzir_fora(&idx, &t, &e));
  trava_invalidar_autorizacoes();
  abrir(1);
  assert(trava_criar("tt11280740", "Ruptura", "", TRAVA_SEPARADOS, 1, ids, 2) >= 0);
  tecla(SDLK_RETURN);
  assert(!travaui_aberta() && !travaui_pediu_reproduzir_fora(&idx, &t, &e));
  abrir(1);
  assert(!folha && !relogios);
  tecla(SDLK_ESCAPE);
  trava_apagar(trava_i(1)->id);
  abrir(1);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  assert(saidas == 1 && !travaui_aberta());
  assert(!travaui_segura("tt11280740", 0, 2, 4, NULL, NULL));
  testarTravasMistas();
  puts("P-23 T41b e espera convencional, vidro e sólido: ok");
  return 0;
}
