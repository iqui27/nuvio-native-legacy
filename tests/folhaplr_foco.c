// Fluxo 11. Executa o desenho real das folhas com relogio e primitivas de desenho observaveis.
#include "ajustes.h"
#include "anim.h"
#include "folhaplr.h"
#include "plrui.h"
#include <assert.h>
#include <stdio.h>

static Uint32 agora = 100;
static int reduzir, vidro, nLuz, nCor, sombras, superficies, escala;
static float texto, alfa, luz[2], centro[2], cor[2];
float gfx_opacidade_grupo = 1;
int ajustes_player_foco;
int ajustes_foco_branco(void) { return ajustes_player_foco == 1; }
Uint32 SDL_GetTicks(void) { return agora; }
int ajustes_animacoes_reduzidas(void) { return reduzir; }
int ajustes_vidro(void) { return vidro; }
static int perto(float a, float b) { return fabsf(a - b) < .0001f; }

TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max) {
  assert(r == 255 && g == 255 && b == 255 && a == 255);  // a chave da textura nao varia com o foco
  return (TxtLinha){ .w = 40, .h = 20 };
}
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) {
  assert(r == g && g == b); texto = r; alfa = a;
}
void gfx_icone(GfxRect p, const char *s, float r, float g, float b, float a) {
  assert(r == texto && g == texto && b == texto && a == alfa);
}
void gfx_cor(GfxRect p, float raio, float r, float g, float b, float a) {
  if (nCor < 2) cor[nCor] = r;
  nCor++;
}
float plrui_apoio(float al) { return al; }
void plrui_foco_claro(GfxRect p, float raio, float a) {
  assert(nLuz < 2); centro[nLuz] = p.x + p.w / 2; luz[nLuz++] = a;
}
void plrui_superficie(GfxRect p, float raio, float c, float a, float d, float b) { superficies++; }
void gfx_sombra_vazada(GfxRect p, float f, float x, float raio, float r, float g, float b, float a, GfxRect q) { sombras++; }
void plrui_cresce(GfxRect p, float f) { assert(!escala); escala = 1; }
void gfx_sem_transformar(void) { assert(escala); escala = 0; }

static void tinta(int discreto) {
  ajustes_player_foco = discreto ? 2 : 1;
  assert(ftv_tinta(-.1f) == 243 && ftv_tinta(1.1f) == (discreto ? 255 : PLRUI_TINTA_CLARO));
  if (!discreto) {
    assert(ftv_tinta(.35f) == 243 && ftv_tinta(.60f) == PLRUI_TINTA_CLARO);
    assert(ftv_tinta(.49f) > ftv_tinta(.5f) && ftv_tinta(.5f) > ftv_tinta(.51f));
  }
  float anterior = 0, forca = 0, botao = 0;
  for (int i = 0; i <= 100; i++) {
    float f = i / 100.f, curto, longo;
    ftv_texto(TXT_G22M, "Faixa", 0, 0, 100, 0, f, .58f, 1);
    ftv_icone("pl_check", 0, 0, 22, f, .58f, 1);
    nCor = 0; ftv_chave(0, 0, 1, f, 1);
    assert(nCor == 2 && cor[0] == texto);
    if (i) {
      assert(discreto ? texto >= anterior : texto <= anterior);
      assert(fabsf(texto - anterior) <= .05f && fabsf(cor[1] - botao) <= .05f);
      assert(alfa >= forca && alfa - forca < .003f);
    } else assert(perto(alfa, .58f) && perto(cor[1], .08f));
    anterior = texto; forca = alfa; botao = cor[1];
    ftv_viva_textos(f, &curto, &longo);
    assert(curto + longo >= .5f && fminf(curto, longo) <= .25f);
    if (i == 0 || i == 100) assert(curto == 1 - f && longo == f);
    GfxRect linha = { 28, 0, 704, 60 };
    GfxRect foto = ftv_mistura((GfxRect){ 38, 5, 89, 50 }, (GfxRect){ 42, 14, 284, 160 }, f);
    float folga = ftv_viva_texto_x(linha, f) - (foto.x + foto.w);
    assert(folga >= 17 && folga <= 24);
  }
  assert(perto(alfa, discreto ? .82f : .74f) && perto(botao, discreto ? .08f : .97f));
  for (vidro = 0; vidro <= 1; vidro++) {
    GfxRect r = { 10, 20, 240, 72 };
    nLuz = nCor = sombras = superficies = 0;
    gfx_opacidade_grupo = .8f;
    ftv_item_ini(r, .75f); ftv_cartao(r, 20, .75f, 5, 1);
    assert(discreto ? (sombras == 1 && !nLuz && gfx_opacidade_grupo < .8f) : (nLuz == 1 && luz[0] == .75f && !sombras));
    assert(vidro ? (superficies == 1 && !nCor) : (nCor == 1 && !superficies));
    ftv_item_fim(); assert(!escala && gfx_opacidade_grupo == .8f);
  }
}

static void abas(void) {
  static FtvMola grupo = { 1, 0 };
  const char *rot[] = { "T1", "T2" };
  GfxRect r = { 0, 0, 206, 60 };
  ajustes_player_foco = 1; vidro = 1; anim_dt_quadro = 1.f / 60;
  for (int q = 0; q < 3; q++) {
    anim_quadro_id++; nLuz = 0; reduzir = q == 2;
    ftv_abas(r, rot, 2, q == 0 ? 0 : 1, &grupo, 1, anim_dt_quadro, 1);
    if (!q) assert(nLuz == 1 && centro[0] == 52 && luz[0] == 1);
    if (q == 1) {
      assert(nLuz == 2 && centro[0] == 52 && centro[1] == 154);
      assert(perto(luz[0] + luz[1], 1) && luz[1] > 0 && luz[1] < .342f);
    }
    if (q == 2) assert(nLuz == 1 && centro[0] == 154 && luz[0] == 1);
  }
  // A configuracao ja vale antes do roteador, inclusive com dt zero.
  grupo = (FtvMola){ 0 }; nLuz = 0;
  ftv_abas(r, rot, 2, 0, &grupo, 1, 0, 1);
  assert(nLuz == 1 && centro[0] == 52 && luz[0] == 1);
  reduzir = 0;
}

static void quadro(Uint32 ms) { agora += ms; anim_quadro_id++; }
// O relogio treme (12, 21, 16 ms) e o quadro dura sempre 1/60 s: a lista segue o quadro,
// e desenhar a folha duas vezes nele nao anda de novo.
static void ritmo(void) {
  FtvViva l = { .fechada = 60, .aberta = 188, .vao = 4 };
  float f = 0, v = 0;
  anim_dt_quadro = 1.f / 60;
  ftv_viva_passo(&l, 1, 30, 0, 400);
  for (int q = 0; q < 30; q++) {
    quadro(q % 3 == 0 ? 12 : q % 3 == 1 ? 21 : 16);
    ftv_viva_passo(&l, 1, 30, 9, 400);
    agora += 2; ftv_viva_passo(&l, 1, 30, 9, 400); agora -= 2;
    anim_mola_exata(&f, &v, 1, 1.f / 60, NV_MOTION_GLIDE_W, 1);
    assert(fabsf(l.f[9] - f) < .0001f);
  }
}
static void lista(int politica) {
  FtvViva l = { .fechada = 60, .aberta = 188, .vao = 4 };
  FtvMola m = { 0 };
  float h;
  ftv_viva_passo(&l, 1, 30, 0, 400);
  assert(l.f[0] == 1 && !l.rol);
  quadro(16); ftv_viva_passo(&l, 1, 30, 9, 400);
  assert(l.rol > 0 && l.vrol > 0 && l.f[9] > 0 && perto(l.f[0] + l.f[9], 1));
  float anterior = l.rol;
  quadro(16); ftv_viva_passo(&l, 1, 30, 0, 400);
  assert(l.rol < anterior && l.vrol < 0 && perto(l.f[0] + l.f[9], 1));
  // Repeticao da seta. As linhas trocam a altura entre si sem aumentar a lista.
  for (int passo = 1; passo < 14; passo++) {
    for (int q = 0; q < 6; q++) {
      float soma = 0;
      quadro(16); ftv_viva_passo(&l, 1, 30, passo, 400);
      for (int j = 0; j < l.n; j++) soma += l.f[j];
      assert(fabsf(soma - 1) < .001f);
    }
  }
  ftv_foco(&m, 1, 1.f / 60); assert(m.x > 0 && m.x < .34f && m.v > 0);
  anim_politica_reduzida = politica; reduzir = !politica;
  ftv_foco(&m, 0, 0); assert(!m.x && !m.v);
  ftv_foco(&m, 1, 0); assert(m.x == 1 && !m.v);
  ftv_viva_passo(&l, 1, 30, 15, 188);
  assert(perto(ftv_viva_y(&l, 15, &h), 0) && h == 188 && !l.vrol);
  for (int i = 0; i < 30; i++) assert(l.f[i] == (i == 15) && !l.v[i]);
  ftv_viva_passo(&l, 1, 30, 29, 400);
  float y = ftv_viva_y(&l, 29, &h);
  assert(y + h == 400 && !l.vrol);
  anim_politica_reduzida = reduzir = 0;
  quadro(16); ftv_viva_passo(&l, 2, 5, 0, 400);
  assert(l.f[0] == 1 && !l.f[29] && !l.rol && !l.vrol);
}
int main(void) {
  ritmo(); lista(0); lista(1); tinta(0); tinta(1); abas();
  puts("folhaplr_foco: Claro, Discreto, Vidro, Solido, abas, listas e movimento reduzido OK");
  return 0;
}
