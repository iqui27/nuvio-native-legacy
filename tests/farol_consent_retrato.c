// Consentimento do Sense no Explorar em retrato (Devin r4905933749). Sem janela
// nem GL: o gfx e o ponteiro sao trocados por gravadores; o alvo do ponteiro
// leva a escala ativa como em ponteiro.c. Ver farol_consent_retrato.sh.
#include "farolconsentui.h"
#include "farolconsent.h"
#include "ajustes.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "text.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

float nv_layout_w = NV_TELA_BASE_W, nv_layout_h = NV_TELA_BASE_H;
static float escala = 1.0f;
static double rastro;
static int consentimento = -1, vaitocar, vaitocarGravado = -1;
// Veu (primeiro gfx_cor em 0,0) e centro do painel, em px reais da tela.
static float veuW, veuH, painelCx, painelCy;

static void anotar(float a, float b, float c, float d) {
  rastro = rastro * 1.000003 + a * 3.0 + b * 5.0 + c * 7.0 + d * 11.0 + escala * 13.0;
}

float gfx_escala(void) { return escala; }
void gfx_escala_sair(float anterior) { escala = anterior; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (r.x == 0.0f && r.y == 0.0f && veuW == 0.0f) { veuW = r.w * escala; veuH = r.h * escala; }
  anotar(r.x, r.y, r.w, r.h);
  anotar(raio, cr, cg, cb + ca);
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)nome;
  anotar(r.x, r.y, r.w, r.h);
  anotar(cr, cg, cb, ca);
}
void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a) {
  painelCx = (r.x + r.w * 0.5f) * escala;
  painelCy = (r.y + r.h * 0.5f) * escala;
  anotar(r.x, r.y, r.w, r.h);
  anotar(raio, fundo, a, 0);
}
void ajustes_acento(float *r, float *g, float *b) {
  if (r) *r = 0.2f;
  if (g) *g = 0.5f;
  if (b) *b = 1.0f;
}
float ajustes_acento_tinta(float *r, float *g, float *b) { ajustes_acento(r, g, b); return 1.0f; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int ajustes_vidro(void) { return 1; }
int ajustes_vaitocar(void) { return vaitocar; }
void ajustes_definir_vaitocar(int ligado) { vaitocarGravado = ligado; vaitocar = ligado; }
int farolconsent_definir(int estado) { consentimento = estado; return 1; }
const char *const *farolconsent_vai_junto(size_t *n) {
  static const char *const vai[] = { "Gêneros", "Ritmo", "Idioma" };
  *n = 3;
  return vai;
}
const char *i18n(const char *s) { return s; }
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)r; (void)g; (void)b; (void)leading;
  float h = 34.0f * (float)(maxLinhas < 3 ? maxLinhas : 3);
  if (alpha > 0.0f) anotar(x, y, larg, h + (float)strlen(s));
  return h;
}
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l = { 0, (int)(maxW < 240.0f ? maxW : 240.0f), 30, 0, 0 };
  anotar((float)strlen(s), maxW, 0, 0);
  return l;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { anotar(x, y, (float)l.w, alpha); }

typedef struct { float x, y, w, h; PonteiroFn focar; int id; } Alvo;
static Alvo alvos[32];
static int nAlvos;
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  (void)ativar; (void)b;
  anotar(x, y, w, h);
  assert(nAlvos < 32);
  alvos[nAlvos++] = (Alvo){ x * escala, y * escala, w * escala, h * escala, focar, a };
}

static int falhas;
static void confere(const char *o_que, int ok) {
  printf("  %-60s %s\n", o_que, ok ? "ok" : "FALHOU");
  if (!ok) falhas++;
}

static void tela(float w, float h) { nv_layout_w = w; nv_layout_h = h; }

static void desenhar(int telaReal) {
  nAlvos = 0;
  rastro = 0;
  veuW = veuH = painelCx = painelCy = 0.0f;
  if (telaReal) farolconsentui_desenhar_tela(1.0f);
  else farolconsentui_desenhar(0.0f, 0.0f, 1.0f);
  assert(escala == 1.0f);
}

static const Alvo *alvo(int id) {
  for (int i = 0; i < nAlvos; i++) if (alvos[i].id == id) return &alvos[i];
  return NULL;
}

static int naTela(int id) {
  const Alvo *a = alvo(id);
  return a && a->x >= 0.0f && a->y >= 0.0f && a->x + a->w <= nv_layout_w && a->y + a->h <= nv_layout_h;
}

static void teclaRep(SDL_Keycode k, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.repeat = (Uint8)repeat;
  farolconsentui_evento(&e);
}

static void tecla(SDL_Keycode k) { teclaRep(k, 0); }

// O toque como ponteiro.c entrega: foca o alvo sob o dedo e manda o OK.
static void tocar(int id) {
  const Alvo *a = alvo(id);
  assert(naTela(id));
  a->focar(a->id, 0);
  tecla(SDLK_RETURN);
}

static void abrirFolhaPorToque(void) {
  farolconsentui_esquecer();
  farolconsentui_abrir();
  desenhar(1);
  assert(naTela(FCUI_B_AGORA_NAO) && naTela(FCUI_B_OPCOES));
  tocar(FCUI_B_OPCOES);
  assert(farolconsentui_aberto());
  desenhar(1);
  assert(naTela(FCUI_B_SO_TV) && naTela(FCUI_B_PERMITIR) &&
         naTela(FCUI_B_VAITOCAR) && naTela(FCUI_B_AGORA_NAO));
}

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  // 1. Celular em retrato (lado curto 1080, layout.c): o desenho cru em 0,0,
  // como o Explorar fazia, deixa "Ver opções" e a Folha fora da tela.
  tela(1080.0f, 2340.0f);
  farolconsentui_abrir();
  desenhar(0);
  assert(naTela(FCUI_B_AGORA_NAO) && !naTela(FCUI_B_OPCOES));
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  desenhar(0);
  assert(alvo(FCUI_B_SO_TV) && alvo(FCUI_B_SO_TV)->x >= nv_layout_w);
  assert(!naTela(FCUI_B_SO_TV) && !naTela(FCUI_B_PERMITIR) && !naTela(FCUI_B_AGORA_NAO));

  // 2. Na tela real a grade encolhe ate caber: cada escolha responde ao toque.
  vaitocar = 0;
  abrirFolhaPorToque();
  tocar(FCUI_B_VAITOCAR);
  assert(farolconsentui_vaitocar_pendente() == 1);
  desenhar(1);
  tocar(FCUI_B_SO_TV);
  assert(consentimento == FAROL_CONSENT_SO_TV && vaitocarGravado == 1 && !farolconsentui_aberto());

  consentimento = -1;
  vaitocarGravado = -1;
  abrirFolhaPorToque();
  tocar(FCUI_B_PERMITIR);
  assert(consentimento == FAROL_CONSENT_SIM && vaitocarGravado == -1 && !farolconsentui_aberto());

  consentimento = -1;
  abrirFolhaPorToque();
  tocar(FCUI_B_AGORA_NAO);
  assert(consentimento == -1 && !farolconsentui_aberto());

  farolconsentui_esquecer();
  farolconsentui_abrir();
  desenhar(1);
  tocar(FCUI_B_AGORA_NAO);
  assert(consentimento == -1 && !farolconsentui_aberto());
  puts("  retrato 1080x2340: Pergunta e Folha na tela; Só nesta TV, Permitir, Compatibilidade e Agora não: ok");

  // 2b. O veu cobre a tela real inteira e a Pergunta centra uma vez so
  // (Astra R3: veu 607,5x1316,25 e Pergunta 354 u abaixo do centro).
  farolconsentui_esquecer();
  farolconsentui_abrir();
  desenhar(1);
  printf("  retrato Pergunta: veu %.2fx%.2f, centro %.2f,%.2f\n", veuW, veuH, painelCx, painelCy);
  confere("retrato: veu da Pergunta cobre 1080x2340", veuW == 1080.0f && veuH == 2340.0f);
  confere("retrato: Pergunta centrada em 540,1170",
          fabsf(painelCx - 540.0f) <= 1.0f && fabsf(painelCy - 1170.0f) <= 1.0f);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  desenhar(1);
  printf("  retrato Folha: veu %.2fx%.2f\n", veuW, veuH);
  confere("retrato: veu da Folha cobre 1080x2340",
          veuW == 1080.0f && veuH == 2340.0f && naTela(FCUI_B_SO_TV));

  // 2c. Back segurado (repeat) nao fecha dois niveis: Folha -> Pergunta e so.
  teclaRep(SDLK_ESCAPE, 1);
  desenhar(1);
  confere("Back repetido na Folha e ignorado", farolconsentui_aberto() && alvo(FCUI_B_SO_TV));
  farolconsentui_esquecer();
  farolconsentui_abrir();
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  tecla(SDLK_ESCAPE);
  desenhar(1);
  assert(farolconsentui_aberto() && !alvo(FCUI_B_SO_TV) && alvo(FCUI_B_OPCOES));
  teclaRep(SDLK_ESCAPE, 1);
  confere("Back repetido apos voltar a Pergunta nao fecha o modal", farolconsentui_aberto());
  teclaRep(SDLK_AC_BACK, 1);
  confere("AC_BACK repetido nao fecha o modal", farolconsentui_aberto());
  tecla(SDLK_ESCAPE);
  confere("Back novo fecha a Pergunta", !farolconsentui_aberto());
  assert(falhas == 0);
  puts("  retrato: veu 1080x2340, Pergunta centrada e Back repetido ignorado: ok");

  // 3. TV 1920x1080 e celular deitado: o mesmo desenho de sempre, chamada a
  // chamada (gfx, texto e alvos), Pergunta e Folha.
  static const float telas[][2] = { { 1920.0f, 1080.0f }, { 2340.0f, 1080.0f } };
  for (int t = 0; t < 2; t++) {
    tela(telas[t][0], telas[t][1]);
    for (int folha = 0; folha < 2; folha++) {
      double antes, depois;
      int nAntes;
      Alvo copia[32];
      farolconsentui_esquecer();
      farolconsentui_abrir();
      if (folha) { tecla(SDLK_RIGHT); tecla(SDLK_RETURN); }
      desenhar(0);
      antes = rastro;
      nAntes = nAlvos;
      memcpy(copia, alvos, sizeof copia);
      desenhar(1);
      depois = rastro;
      assert(nAntes == nAlvos && antes == depois);
      assert(veuW == telas[t][0] && veuH == telas[t][1]);
      for (int i = 0; i < nAlvos; i++)
        assert(copia[i].id == alvos[i].id && copia[i].focar == alvos[i].focar &&
               copia[i].x == alvos[i].x && copia[i].y == alvos[i].y &&
               copia[i].w == alvos[i].w && copia[i].h == alvos[i].h);
      for (int i = 0; i < nAlvos; i++) assert(naTela(alvos[i].id));
    }
  }
  puts("  TV 1920x1080 e celular deitado: desenho identico ao de sempre: ok");
  puts("farol_consent_retrato: ok");
  return 0;
}
