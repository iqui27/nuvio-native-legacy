// DICAS DO CONTROLE (pranchas D01 a D04 do Fluxo 09).
//
// NA TV e uma tela opaca, no mesmo molde do guia das novidades: a esquerda o
// titulo da dica, a frase, a lista das quatro e as acoes; a direita, o palco com
// o controle DA PLATAFORMA e a parte do app que a tecla abre. Cada dica conta a
// sequencia:
//   1. a tecla acende; a de toque faz a prensa (encolhe + onda) e a de segurar
//      mostra o ANEL enchendo pelo tempo do gesto;
//   2. a previa aparece do jeito que aparece no app (Salvos desliza da direita).
// A previa e desenhada (guiapecas.c), nao e o componente aberto por cima da Home:
// a dica nao mexe no estado do app.
//
// Avanca sozinha ate a primeira tecla. Cima e Baixo trocam de dica, Esquerda e
// Direita andam nas acoes, Voltar termina. Terminar grava a marca.
//
// NO CELULAR a dica continua abrindo o componente DE VERDADE pela mesma funcao
// do gesto (spainel_abrir, spot_abrir, ctx_abrir, menu_abrir), com a legenda ao
// lado; deslizar troca e Concluir termina.
//
// Com animacoes reduzidas nada desliza nem pulsa: cada dica e um quadro parado.
// Sem blur e sem FBO proprio (TV fraca).
#include "dicascontrole.h"
#include "ajustes.h"
#include "anim.h"
#include "catalogo.h"
#include "ctxmenu.h"
#include "dados.h"
#include "gfx.h"
#include "guiapecas.h"
#include "tex_cache.h"
#include "home.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "modal21.h"
#include "movimento.h"
#include "plrcurva.h"
#include "nv_tokens.h"
#include "papel_texto.h"
#include "ponteiro.h"
#include "salvospainel.h"
#include "spotlight.h"
#include "telefoneui.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// O QUE CADA DICA ABRE. A ordem e a verificada em docs/dicas-controle-205.md.
enum { COMP_SALVOS, COMP_SPOT, COMP_CTX, COMP_MENU };
static int compDaDica(int modo, int pagina) {
  // So o toque abre componente de verdade; na TV a previa e desenhada.
  static const int t[] = { COMP_SALVOS, COMP_SPOT, COMP_CTX, COMP_MENU };
  return modo == DICAS_TOQUE ? t[pagina] : -1;
}
static int ehSegurar(int modo, int pagina) {
  if (modo == DICAS_TOQUE) return pagina == 1 || pagina == 2;
  return pagina == 2 || pagina == 3;
}

#ifndef NV_VERSAO
#define NV_VERSAO "dev"
#endif
#define OCIOSO_S 1.5f // Home quieta e desenhada antes de abrir sozinho

static int aberto, pagina, modoTeste = -1, secoTeste, compAberto = -1, automatico;
static float entrada, espera, tempo, ocioso, trocaMs = 160.0f, troca = 1.0f;
static int compPedido; // ja mandou abrir o componente nesta dica
// TV: a tela opaca, a acao em foco (0 = Próxima dica, 1 = Pronto), se alguem ja
// mexeu (o avanco automatico para) e a previa da dica anterior saindo.
static Modal21P5 telaP5;
static int focoAcao, manual, saiPag;
static float previaA, saiA, previaV, saiV;   // previa que chega e a que sai, com a velocidade de cada mola
static AnimBorda ponta;                      // cima/baixo sem mais dica: a linha acesa cede e volta
static float arteA; static int arteOk;   // a foto do palco acende quando chega, em vez de estalar
static float textoMs = MODAL21_TROCA_MS, textoK = 1.0f;   // relogio da troca do texto e o alfa que ele tinha

int dicascontrole_modo(void) {
  if (modoTeste >= 0) return modoTeste;
  if (telefoneui_ativo()) return DICAS_TOQUE;
#if defined(NV_WEBOS)
  return DICAS_TV_LG;
#elif defined(NV_TPK) || defined(NV_TPK40) || defined(__EMSCRIPTEN__)
  return DICAS_TV_SAM;
#else
  return DICAS_TV_GTV;
#endif
}
void dicascontrole_teste_modo(int modo) { modoTeste = modo; }
void dicascontrole_teste_seco(int seco) { secoTeste = seco; }
int dicascontrole_aberto(void) { return aberto; }
int dicascontrole_visivel(void) { return entrada > .002f || aberto || telaP5.estado != M21_FECHADO; }
int dicascontrole_ocupado(void) { return dicascontrole_visivel() || espera > 0; }
int dicascontrole_pagina(void) { return pagina; }
float dicascontrole_troca_alfa(void) { return troca; }

// TEMPOS DE CADA DICA (segundos). Toque: 5,4; segurar: 6,0.
#define T_PRENSA   1.05f  // tecla encolhe (toque) / anel comeca (segurar)
#define T_ONDA     1.15f  // a onda sai da tecla
#define T_ANELFIM  1.95f  // so segurar: anel cheio = fim do gesto
#define T_ABRE_T   2.10f  // toque: o componente abre
#define T_ABRE_S   2.35f  // segurar: idem
#define T_LEGENDA  2.75f  // a legenda esmaece
#define T_FECHA_T  5.00f  // toque: o componente fecha
#define T_FECHA_S  5.40f  // segurar: idem
#define DUR_T      5.40f  // toque: proxima dica
#define DUR_S      6.00f  // segurar: proxima dica

static float tAbre(int m, int p) { return ehSegurar(m, p) ? T_ABRE_S : T_ABRE_T; }
static float tFecha(int m, int p) { return ehSegurar(m, p) ? T_FECHA_S : T_FECHA_T; }
static float duracao(int m, int p) { return ehSegurar(m, p) ? DUR_S : DUR_T; }

// AS MESMAS FUNCOES DAS TECLAS DE VERDADE (app.c/menu.c/home.c chamam estas
// mesmas). Abrir e fechar por aqui deixa o app exatamente como estava.
static void compAbrir(int comp) {
  if (secoTeste) return;
  switch (comp) {
    case COMP_SALVOS: {
      float ix, iy, iw, ih;
      if (!spainel_aberto()) {
        if (ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih))
          spainel_abrir_de(ix, iy, iw, ih);
        else spainel_abrir();
      }
      spainel_ir_aba(0);
      break;
    }
    // Demo: abre sem o teclado nativo (spot_abrir chamaria o IME no Android).
    case COMP_SPOT: if (!spot_aberto()) spot_abrir_demo(); break;
    case COMP_CTX: {
      if (ctx_aberto()) break;
      HomeItem it;
      int i = home_item_focado(&it) ? it.indice : (cat_n() > 0 ? 0 : -1);
      if (i >= 0) ctx_abrir(i);
      break;
    }
    case COMP_MENU: if (!menu_aberto()) menu_abrir(); break;
  }
}
static void compFechar(int comp) {
  if (secoTeste) return;
  switch (comp) {
    case COMP_SALVOS: if (spainel_aberto()) spainel_fechar(); break;
    case COMP_SPOT: if (spot_aberto()) spot_fechar(); break;
    case COMP_CTX: if (ctx_aberto()) {
        SDL_Event e = {0};
        e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_AC_BACK; ctx_evento(&e);
      }
      break;
    case COMP_MENU: if (menu_aberto()) menu_fechar(); break;
  }
}
void dicascontrole_abrir(void) {
  aberto = 1; automatico = 0; pagina = 0;
  entrada = 0; tempo = 0; espera = 0;
  trocaMs = 160.0f; troca = 1.0f;
  compAberto = -1; compPedido = 0;
  focoAcao = 0; manual = 0; saiPag = -1; previaA = 0; saiA = 0; previaV = saiV = 0; textoMs = MODAL21_TROCA_MS;
  arteA = 0; arteOk = 0;
  if (dicascontrole_modo() != DICAS_TOQUE) {
    GfxRect orig = { 0 };
    if (!ilha_rect(&orig.x, &orig.y, &orig.w, &orig.h) || orig.w < 10.0f)
      orig = modal21_p5_origem_padrao();
    memset(&telaP5, 0, sizeof telaP5);
    modal21_p5_abrir(&telaP5, MODAL21_FORMA_TELA, orig, orig.h * .5f,
                     (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 1, 0,
                     ajustes_animacoes_reduzidas());
    entrada = telaP5.alfaConteudo;
  }
}
// Marker holds the app version that last showed the tips (per device).
static int jaVisto(void) {
  char *v = dados_ler(DICASCONTROLE_ARQUIVO);
  char atual[64];
  snprintf(atual, sizeof atual, "%s\n", NV_VERSAO);
  int igual = v && !strcmp(v, atual);
  free(v);
  return igual;
}
void dicascontrole_depois_novidades(void) {}
// Called every frame with "Home idle, nothing else open"; opens once per
// install/version after the screen stayed quiet for OCIOSO_S. The marker is
// read once per idle entry (-1 = ainda nao conferido), nao a cada quadro.
void dicascontrole_home_livre(int livre, float dt) {
  static int visto = -1;
  if (!livre || dicascontrole_ocupado()) { ocioso = 0; visto = -1; return; }
  if (visto < 0) visto = jaVisto();
  if (visto) return;
  ocioso += dt;
  if (ocioso >= OCIOSO_S) { ocioso = 0; dicascontrole_abrir(); automatico = 1; }
}
static void concluir(int a, int b) {
  (void)a; (void)b;
  if (!aberto) return;
  if (compAberto >= 0) { compFechar(compAberto); compAberto = -1; }
  aberto = 0; automatico = 0; trocaMs = 160.0f; troca = 1.0f;
  if (telaP5.estado != M21_FECHADO) modal21_p5_fechar(&telaP5);
  {
    char v[64];
    snprintf(v, sizeof v, "%s\n", NV_VERSAO);
    dados_gravar(DICASCONTROLE_ARQUIVO, v);
  }
  ponteiro_cancelar_toque();
}
static void ir(int p, int b) {
  (void)b;
  if (!aberto || p < 0 || p > 3 || p == pagina) return;
  if (compAberto >= 0) { compFechar(compAberto); compAberto = -1; }
  saiPag = pagina; saiA = previaA; saiV = previaV; previaA = 0; previaV = 0;
  { float s; modal21_troca(textoMs, &s, &textoK); }
  textoMs = 0.0f;
  pagina = p;
  focoAcao = p == 3;
  if (ajustes_animacoes_reduzidas()) {
    trocaMs = 160.0f;
    troca = 1.0f;
  } else {
    if (troca >= 1.0f) trocaMs = 0.0f;
    troca = modal21_crossfade(trocaMs, 160.0f, 0);
  }
  tempo = 0; compPedido = 0;
}
static void ptProximo(int a, int b) {
  (void)a; (void)b;
  manual = 1;
  ir((pagina + 1) % 4, 0);
}
static void ptIrTV(int p, int b) { manual = 1; ir(p, b); }
static void ptFocoAcao(int i, int b) { (void)b; focoAcao = i; }
static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE; }
static int ehVoltar(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
         e->key.keysym.scancode == NV_SCANCODE_BACK;
}
static void eventoTV(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  manual = 1;
  if (ehVoltar(e)) concluir(0, 0);
  else if (k == SDLK_UP) { if (pagina > 0) ir(pagina - 1, 0); else anim_borda_bater(&ponta, -1); }
  else if (k == SDLK_DOWN) { if (pagina < 3) ir(pagina + 1, 0); else anim_borda_bater(&ponta, 1); }
  else if (k == SDLK_RIGHT) { if (focoAcao == 1) modal21_botao_borda(1); focoAcao = 1; }
  else if (k == SDLK_LEFT) {
    if (focoAcao == 1 && pagina < 3) focoAcao = 0;
    else if (pagina > 0) ir(pagina - 1, 0);
    else modal21_botao_borda(-1);
  }
  else if (ehOk(k) && modal21_p5_pode_ativar(&telaP5)) {
    if (focoAcao == 0 && pagina < 3) ir(pagina + 1, 0); else concluir(0, 0);
  }
}
void dicascontrole_evento(const SDL_Event *e) {
  if (!aberto || !e || e->type != SDL_KEYDOWN || e->key.repeat) return;
  SDL_Keycode k = e->key.keysym.sym;
  if (dicascontrole_modo() != DICAS_TOQUE) { eventoTV(e); return; }
  if (automatico) { concluir(0, 0); return; } // any key closes, none reaches Home
  if (k == SDLK_LEFT) ir(pagina - 1, 0);
  else if (k == SDLK_RIGHT) ir(pagina + 1, 0);
  else if (ehOk(k) || ehVoltar(e)) concluir(0, 0);
}
void dicascontrole_atualizar(float dt, Uint32 agora) {
  (void)agora;
  if (espera > 0) {
    espera -= dt;
    if (espera <= 0) dicascontrole_abrir();
  }
  int red = ajustes_animacoes_reduzidas();
  int m = dicascontrole_modo();
  if (telaP5.estado != M21_FECHADO) {
    modal21_p5_atualizar(&telaP5, dt);
    entrada = telaP5.estado == M21_FECHADO ? 0.0f : telaP5.alfaConteudo;
  } else entrada = red ? passoFadeReduzido(entrada, (float)aberto, dt) : anim_rampa(entrada, (float)aberto, dt, aberto ? 320 : 180);
  if (arteOk && arteA < 1.0f)
    arteA = dt <= 0.0f ? 1.0f : red ? passoFadeReduzido(arteA, 1.0f, dt) : anim_rampa(arteA, 1.0f, dt, 240.0f);
  if (textoMs < MODAL21_TROCA_MS) textoMs += modal21_troca_passo(dt, red);
  if (red) {
    troca = 1.0f;
    trocaMs = 160.0f;
  } else if (troca < 1.0f) {
    trocaMs += (dt > 0.0f ? dt * 1000.0f : 0.0f);
    troca = modal21_crossfade(trocaMs, 160.0f, 0);
  }
  if (!aberto) return;
  tempo += dt;
  float abre = tAbre(m, pagina);
  if (m != DICAS_TOQUE) {
    anim_borda_passo(&ponta, dt, red);
    saiA = red ? passoFadeReduzido(saiA, 0.0f, dt) : mov_mola_assenta(&saiV, saiA, 0.0f, dt, MOV_SAIR);
    previaA = red ? passoFadeReduzido(previaA, 1.0f, dt) : mov_mola_assenta(&previaV, previaA, tempo >= abre, dt, MOV_FOLHA);
    if (!manual && tempo >= duracao(m, pagina)) {
      if (pagina == 3) concluir(0, 0);
      else ir(pagina + 1, 0);
    }
    return;
  }
  if (!compPedido && tempo >= abre) {
    compPedido = 1;
    compAberto = compDaDica(m, pagina);
    compAbrir(compAberto);
  }
  if (compAberto >= 0 && tempo >= tFecha(m, pagina)) {
    compFechar(compAberto);
    compAberto = -1;
  }
  if (tempo >= duracao(m, pagina)) {
    if (pagina == 3) concluir(0, 0);
    else ir(pagina + 1, 0);
  }
}

const char *dicascontrole_tecla(int p) {
  int m = dicascontrole_modo();
  if (m == DICAS_TOQUE) {
    static const char *const toque[] = { "Relógio na tela", "Buscar", "Segure para opções", "Barra lateral" };
    return toque[p];
  }
  if (p == 0) return "CH+";
  if (p == 1) return "CH-";
  return p == 2 ? "Segurar CH+" : "Segure OK";
}
static const char *titulo(int p) {
  static const char *const toque[] = { "Painel de Salvos", "Spotlight", "Segure para opções", "Barra lateral" };
  return toque[p];
}
static const char *frase(int p) {
  static const char *const toque[] = {
    "Toque no relógio para abrir Salvos e Avisos.",
    "Segure Buscar no menu para abrir o Spotlight.",
    "Toque e segure um cartaz para abrir o menu.",
    "Deslize da borda esquerda para abrir o menu."
  };
  return toque[p];
}

// ---- desenho ---------------------------------------------------------------

static void texto(const char *s, TxtEstilo estilo, float x, float y, float w, float a) {
  TxtLinha l = txt_linha_corta(estilo, i18n(s), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w);
  txt_desenhar_alpha(l, x + (w - l.w) * .5f, y, a);
}
static void superficieCard(GfxRect r, float raioPx, int modalForte, float a) {
  int vid = ajustes_vidro();
  unsigned fill = vid ? (modalForte ? NV_C_GLASS_MODAL : NV_C_GLASS_INFO)
                      : (modalForte ? NV_C_ISLAND_SOLID_FILL_MODAL : NV_C_SOLID_INFO);
  unsigned rim = vid ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_cor(r, raio, GFX_TOK_RGB(fill), GFX_TOK_A(fill) * a);
  gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(rim), GFX_TOK_A(rim) * a);
}

static struct { char rot[16]; int on; } tlog[8];
static int tlogN = -1;       // >=0: teste esta gravando as teclas desenhadas
// Teste: grava as teclas desenhadas no proximo quadro (rotulo + acesa).
void dicascontrole_teste_gravar(int ligar) { tlogN = ligar ? 0 : -1; }
int dicascontrole_teste_teclas(const char **rot, int *on, int max) {
  int n = tlogN < max ? tlogN : max;
  for (int i = 0; i < n; i++) { rot[i] = tlog[i].rot; on[i] = tlog[i].on; }
  return n;
}
// A ONDA do toque: dois aneis crescendo e sumindo (barato, sem blur).
static void onda(GfxRect r, float p, float a) {
  if (p <= 0 || p >= 1) return;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  for (int i = 0; i < 2; i++) {
    float pi = p - i * .18f;
    if (pi <= 0 || pi >= 1) continue;
    float cresce = 8 + pi * 44;
    GfxRect o = {r.x - cresce, r.y - cresce, r.w + 2 * cresce, r.h + 2 * cresce};
    gfx_anel(o, .45f, 2.5f, ar, ag, ab, (1 - pi) * .5f * a);
  }
}
// O ANEL DO SEGURAR: 14 pontos em volta da tecla, acesos na proporcao p.
static void anelSegurar(GfxRect r, float p, float a) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  float cx = r.x + r.w * .5f, cy = r.y + r.h * .5f;
  float rx = r.w * .5f + 17, ry = r.h * .5f + 17;
  for (int i = 0; i < 14; i++) {
    float fi = (float)i / 14;
    float ang = -1.5708f + fi * 6.2832f;
    GfxRect d = {cx + cosf(ang) * rx - 5, cy + sinf(ang) * ry - 5, 10, 10};
    int aceso = fi <= p;
    gfx_cor(d, .5f, aceso ? ar : 1, aceso ? ag : 1, aceso ? ab : 1,
            (aceso ? .95f : .18f) * a);
  }
}

// ---- TV: a tela opaca das pranchas D01 a D03 ---------------------------------

#define PALCO_X 756.0f
#define PALCO_Y 216.0f
enum { TK_CHMAIS, TK_CHMENOS, TK_OK };
static int teclaDaDica(int p) { return p == 1 ? TK_CHMENOS : p == 3 ? TK_OK : TK_CHMAIS; }

static void quad(float x, float y, float w, float h, float raio, unsigned tok, float a) {
  gfx_cor((GfxRect){ x, y, w, h }, raio / fmaxf(1.0f, h), GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void disco(float cx, float cy, float d, unsigned tok, float a) {
  quad(cx - d * .5f, cy - d * .5f, d, d, d * .5f, tok, a);
}
static void aro(float x, float y, float w, float h, float raio, float a) {
  gfx_anel((GfxRect){ x, y, w, h }, raio / fmaxf(1.0f, h), 1.0f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT),
           GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a);
}
static void rotulo(TxtEstilo e, const char *s, float cx, float cy, unsigned tok, float a) {
  TxtLinha l = txt_linha_bruta(e, s, GFX_TOK_BYTES(tok), 255);
  txt_desenhar_alpha(l, cx - l.w * .5f, cy - l.h * .5f, a);
}
// Botao do controle em repouso: um tom acima do corpo, com o filete.
static void botaoCtl(float x, float y, float w, float h, const char *ic, float a) {
  float raio = fminf(w, h) * .5f;
  quad(x, y, w, h, raio, NV_C_GLASS_CHIP, .4f * a);
  aro(x, y, w, h, raio, .6f * a);
  if (ic) gfx_icone((GfxRect){ x + w * .5f - 7, y + h * .5f - 7, 14, 14 }, ic, GFX_TOK_RGB(NV_C_GLASS_FG), .66f * a);
}
static void anotar(const char *s, int on) {
  if (tlogN < 0 || tlogN >= 8) return;
  snprintf(tlog[tlogN].rot, sizeof tlog[0].rot, "%s", s);
  tlog[tlogN++].on = on;
}
// O brilho da tecla da dica: dois discos claros, a onda do toque ou o anel que
// enche enquanto a tecla de segurar esta apertada.
typedef struct { float prensa, gesto; int segurar; } Gesto;
static void brilho(float cx, float cy, Gesto g, float a) {
  disco(cx, cy, 94, NV_C_GLASS_FG, .06f * a);
  disco(cx, cy, 72, NV_C_GLASS_FG, .15f * a);
  if (g.segurar) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    if (g.gesto > .002f) gfx_arco((GfxRect){ cx - 47, cy - 47, 94, 94 }, 4, 0, g.gesto, ar, ag, ab, a);
  } else onda((GfxRect){ cx - 36, cy - 36, 72, 72 }, g.gesto, .8f * a);
}
// Metade de um par +/−: acesa e clara, com a base reta encostada na outra.
static void metade(float x, float y, float w, float h, int cima, const char *rot, const char *log,
                   int on, Gesto g, float a) {
  float cy = y + h * .5f;
  anotar(log, on);
  if (on) {
    float raio = w * .5f, e = g.prensa * 2.5f;
    brilho(x + w * .5f, cima ? y + 27 : y + h - 27, g, a);
    GfxRecorteAnt r = gfx_recorte_dentro(x - 1, y - 1, w + 2, h + 2);
    quad(x + e, cima ? y + e : y - raio, w - 2 * e, h + raio - e, raio, NV_C_GLASS_FG, a);
    gfx_recorte_voltar(r);
  }
  rotulo(on ? TXT_VOD_16S : TXT_VOD_16M, rot, x + w * .5f, cy, on ? NV_C_GLASS_TINTA : NV_C_GLASS_FG,
         on ? a : .5f * a);
}
static void par(float x, float y, float w, float h, const char *mais, const char *menos, int tk, Gesto g, float a) {
  quad(x, y, w, h, w * .5f, NV_C_GLASS_CHIP, .4f * a);
  aro(x, y, w, h, w * .5f, .6f * a);
  if (tk < 0) {   // volume: so os sinais
    rotulo(TXT_VOD_18S, mais, x + w * .5f, y + 27, NV_C_GLASS_FG, .5f * a);
    rotulo(TXT_VOD_18S, menos, x + w * .5f, y + h - 24, NV_C_GLASS_FG, .5f * a);
    return;
  }
  // A apagada antes: o brilho da acesa passa por cima dela. Na troca de dica uma
  // tecla apaga enquanto a outra acende, cada uma no seu lugar.
  float fm = modal21_foco(&saiPag, TK_CHMAIS, tk == TK_CHMAIS), fn = modal21_foco(&saiPag, TK_CHMENOS, tk == TK_CHMENOS);
  if (fm < 0.998f) metade(x, y, w, h * .5f, 1, mais, "CH+", 0, g, a);
  if (fn < 0.998f) metade(x, y + h * .5f, w, h * .5f, 0, menos, "CH-", 0, g, a);
  if (fm > 0.002f) metade(x, y, w, h * .5f, 1, mais, "CH+", 1, g, a * fm);
  if (fn > 0.002f) metade(x, y + h * .5f, w, h * .5f, 0, menos, "CH-", 1, g, a * fn);
}
static void rodaDesenhar(float cx, float cy, float d, float miolo, int oval, int on, Gesto g, float a) {
  disco(cx, cy, d, NV_C_GLASS_BG, .42f * a);
  aro(cx - d * .5f, cy - d * .5f, d, d, d * .5f, .5f * a);
  anotar("OK", on);
  if (on) brilho(cx, cy, g, a);
  if (oval && !on) quad(cx - 11, cy - 28, 22, 56, 11, NV_C_HOME21_C_2C3649, a);
  else disco(cx, cy, miolo - 2 * g.prensa * on * 2.5f, on ? NV_C_GLASS_FG : NV_C_HOME21_C_2C3649, a);
  if (on) rotulo(TXT_VOD_16S, "OK", cx, cy, NV_C_GLASS_TINTA, a);
}
static void roda(float cx, float cy, float d, float miolo, int oval, int on, Gesto g, float a) {
  float f = modal21_foco(&saiPag, TK_OK, on);
  if (f < 0.998f) rodaDesenhar(cx, cy, d, miolo, oval, 0, g, a);
  if (f > 0.002f) rodaDesenhar(cx, cy, d, miolo, oval, 1, g, a * f);
}
static void corpo(float x, float y, float w, float h, float raio, unsigned topo, unsigned base, float a) {
  const float pos[] = { 0, 1 };
  const unsigned c[] = { (topo & ~255u) | (unsigned)(255 * a + .5f), (base & ~255u) | (unsigned)(255 * a + .5f) };
  gfx_sombra_caixa((GfxRect){ x, y, w, h }, raio, 0, 18, 44,
                   (NV_C_FLOW00_SHADOW & ~255u) | (unsigned)(150 * a + .5f));
  gfx_degrade((GfxRect){ x, y, w, h }, raio, 0, 2, pos, c);
  aro(x, y, w, h, raio, 1.3f * a);
}
static void controle(int modo, float ox, float oy, int tk, Gesto g, float a) {
  if (modo == DICAS_TV_LG) {          // Magic Remote (D02)
    corpo(ox + 80, oy + 78, 186, 536, 84, NV_C_HOME21_C_292E38, NV_C_SOLID_LOBBY_BG, a);
    disco(ox + 126, oy + 116, 16, NV_C_PRESSURE_CRIT, .5f * a);
    disco(ox + 220, oy + 116, 16, NV_C_GLASS_FG, .18f * a);
    roda(ox + 173, oy + 210, 120, 46, 1, tk == TK_OK, g, a);
    botaoCtl(ox + 104, oy + 292, 64, 34, "aj_arrow-left", a);
    botaoCtl(ox + 178, oy + 292, 64, 34, "aj_house", a);
    par(ox + 112, oy + 356, 48, 124, "+", "−", -1, g, a);
    static const unsigned cor[] = { NV_C_PRESSURE_CRIT, NV_C_PRESSURE_OK, NV_C_PRESSURE_WARN, NV_C_BLUE };
    for (int i = 0; i < 4; i++) disco(ox + 129 + i * 30, oy + 529, 14, cor[i], .45f * a);
    par(ox + 186, oy + 356, 48, 124, "CH+", "CH−", tk, g, a);
  } else if (modo == DICAS_TV_SAM) {  // Smart Remote SolarCell (D03)
    corpo(ox + 90, oy + 78, 164, 536, 28, NV_C_HOME21_C_24262B, NV_C_GLASS_BG, a);
    disco(ox + 121, oy + 112, 16, NV_C_PRESSURE_CRIT, .5f * a);
    disco(ox + 222, oy + 112, 16, NV_C_GLASS_FG, .18f * a);
    roda(ox + 172, oy + 202, 108, 43, 0, tk == TK_OK, g, a);
    botaoCtl(ox + 114, oy + 282, 28, 28, "aj_arrow-left", a);
    botaoCtl(ox + 158, oy + 282, 28, 28, "aj_house", a);
    botaoCtl(ox + 202, oy + 282, 28, 28, "aj_play", a);
    par(ox + 120, oy + 342, 34, 124, "+", "−", -1, g, a);
    rotulo(TXT_VOD_14S, "VOL", ox + 137, oy + 485, NV_C_GLASS_FG, .4f * a);
    rotulo(TXT_VOD_14S, "CH", ox + 206, oy + 485, NV_C_GLASS_FG, tk == TK_OK ? .4f * a : a);
    quad(ox + 110, oy + 556, 124, 26, 13, NV_C_GLASS_BG, .8f * a);
    aro(ox + 110, oy + 556, 124, 26, 13, .8f * a);
    for (int i = 0; i < 5; i++) quad(ox + 131 + i * 20.5f, oy + 560, 1, 18, 0, NV_C_GLASS_HIGHLIGHT, a);
    par(ox + 188, oy + 342, 36, 124, "+", "−", tk, g, a);
  } else {                            // Google TV (D01)
    corpo(ox + 84, oy + 78, 178, 536, 74, NV_C_HOME21_C_292E38, NV_C_SOLID_LOBBY_BG, a);
    disco(ox + 128, oy + 116, 16, NV_C_GLASS_FG, .18f * a);
    disco(ox + 218, oy + 116, 16, NV_C_GLASS_FG, .18f * a);
    roda(ox + 173, oy + 211, 118, 46, 0, tk == TK_OK, g, a);
    botaoCtl(ox + 112, oy + 292, 32, 32, "aj_arrow-left", a);
    botaoCtl(ox + 157, oy + 292, 32, 32, "aj_house", a);
    botaoCtl(ox + 202, oy + 292, 32, 32, "aj_mic", a);
    par(ox + 116, oy + 356, 46, 124, "+", "−", -1, g, a);
    botaoCtl(ox + 116, oy + 510, 52, 22, NULL, a);
    botaoCtl(ox + 178, oy + 510, 52, 22, NULL, a);
    botaoCtl(ox + 159, oy + 552, 28, 28, NULL, a);
    par(ox + 184, oy + 356, 46, 124, "CH+", "CH−", tk, g, a);
  }
}

static const char *acaoTV(int modo, int p) {
  static const char *const gtv[] = { "Aperte Canal +", "Aperte Canal −", "Segure Canal +", "Segure OK em um cartaz" };
  static const char *const ch[] = { "Aperte CH+", "Aperte CH−", "Segure CH+", "Segure OK em um cartaz" };
  return modo == DICAS_TV_GTV ? gtv[p] : ch[p];
}
static const char *const DESTINO[4] = { "Salvos e Avisos", "Spotlight", "Painel da ilha", "Ações do título" };

// O que a tecla abre, do jeito que abre: Salvos desliza da direita; o Spotlight
// e as acoes sobem no meio; o painel cresce para baixo a partir do relogio.
static void previa(int p, float k, float a) {
  float e = k, x = PALCO_X, y = PALCO_Y;   // `k` ja vem da mola: passa um pouco de 1 so na posicao
  if (k <= .002f) return;
  if (p) a *= fminf(e, 1.0f);
  if (p == 0) gpc_salvos(x + 605 + (1 - e) * 489, y + 24, a);
  else if (p == 1) gpc_spotlight(x + 520, y + 76 + (1 - e) * NV_MOTION_ENTER_DY, a);
  else if (p == 2) gpc_atalhos(x + 582, y + 24 - (1 - e) * NV_MOTION_ENTER_DY, a);
  else gpc_acoes(x + 520, y + 96 + (1 - e) * NV_MOTION_ENTER_DY, a);
}

static float botaoTV(const char *rot, float base, float x, float y, int foco, PonteiroFn ok, int i, float a) {
  float w = fmaxf(base, modal21_botao_largura(rot, NULL) - 2 * MODAL21_BOTAO_PAD_X + 24.0f);
  modal21_botao((GfxRect){ x, y, w, MODAL21_BOTAO_H }, rot, NULL, foco, MODAL21_BTN_NORMAL, a);
  if (aberto) ponteiro_alvo(x, y, w, MODAL21_BOTAO_H, ptFocoAcao, ok, i, 0);
  return w;
}

static void desenharTV(int modo, float prensa, float gesto, float a) {
  static const char *const nome[] = { "Google TV", "LG", "Samsung" };
  static const char *const ctl[] = { "Controle Google TV", "LG Magic Remote", "Samsung SolarCell" };
  static const char *const frases[] = {
    "Abre Salvos e Avisos à direita sem sair do que você está vendo.",
    "Abre o Spotlight, a busca que funciona em qualquer tela.",
    "A ilha vira um painel de ajustes rápidos, com os atalhos que você escolhe.",
    "Mostra as opções do título sem abrir a página dele."
  };
  static const char *const modoAbre[] = { "Abre deslizando à direita", "Abre no centro da tela",
                                          "Cresce a partir do relógio", "Abre por cima da tela" };
  int vid = ajustes_vidro();
  float x = 120, w = 576, sai, entra;
  modal21_troca(textoMs, &sai, &entra);
  sai *= saiPag >= 0 ? textoK : 0.0f;

  // Topo: titulo, qual dica e o relogio, como no guia.
  {
    char dica[64], meta[128];
    snprintf(dica, sizeof dica, i18n("%d de %d"), pagina + 1, 4);
    snprintf(meta, sizeof meta, "%s %s · %s", i18n("Dica"), dica, nome[modo]);
    TxtLinha tit = txt_linha_corta(TXT_PAPEL_DISPLAY, "Dicas do controle", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 900);
    TxtLinha m = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, meta, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 480);
    txt_desenhar_alpha(tit, x, 63 - tit.h * .5f, a);
    txt_desenhar_alpha(m, x + tit.w + 24, 63 - m.h * .5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    gpc_relogio(1850, 63, a);
  }
  // O controle desta TV.
  {
    TxtLinha l = txt_linha_corta(TXT_VOD_14S, ctl[modo], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 320);
    GfxRect r = { x, 291, l.w + 56, 34 };
    gpc_cartao(r, 17, a);
    gfx_icone((GfxRect){ r.x + 16, r.y + 9, 16, 16 }, "aj_tv", GFX_TOK_RGB(NV_C_GLASS_FG), a);
    txt_desenhar_alpha(l, r.x + 40, r.y + (r.h - l.h) * .5f, a);
  }
  // Titulo e frase da dica trocam juntos (T7b).
  for (int k = 0; k < 2; k++) {
    int p = k ? pagina : saiPag;
    float y = 353, at = a * (k ? entra : sai);
    if (at <= 0.002f) continue;
    /* A quarta acao nao cabe em 50 numa linha: o titulo diz a tecla, a lista diz onde. */
    y += txt_bloco_corta(TXT_PAPEL_HERO, p == 3 ? "Segure OK" : acaoTV(modo, p), GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 57, at, 1) + 13;
    txt_bloco_corta(TXT_PAPEL_BODY_L, frases[p], GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 32,
                    at * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  }
  // As quatro dicas.
  for (int i = 0; i < 4; i++) {
    int on = i == pagina;
    float cy = 544 + i * 57.3f + (on ? ponta.x : 0.0f);
    float f = modal21_foco(&pagina, i, on), k = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), 1.0f, f);
    char num[8];
    snprintf(num, sizeof num, "%02d", i + 1);
    disco(x + 7, cy, 5 + f, NV_C_GLASS_FG, anim_mistura(.2f, 1.0f, f) * a);
    TxtLinha n = txt_linha_bruta(TXT_VOD_14S, num, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    TxtLinha d = txt_linha_corta(TXT_PAPEL_CAPTION, DESTINO[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 200);
    TxtLinha l = txt_linha_corta(f > 0.5f ? TXT_VOD_22S : TXT_VOD_22M, acaoTV(modo, i), GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                 w - 80 - d.w);
    txt_desenhar_alpha(n, x + 24, cy - n.h * .5f, anim_mistura(.5f, 1.0f, f) * a);
    txt_desenhar_alpha(l, x + 56, cy - l.h * .5f, k * a);
    txt_desenhar_alpha(d, x + w - 5 - d.w, cy - d.h * .5f, anim_mistura(.5f, GFX_TOK_A(NV_C_GLASS_FG_88), f) * a);
    if (i < 3) quad(x, 544 + i * 57.3f + 28, w, 1, 0, NV_C_GLASS_DIVIDER, a);
    if (aberto) ponteiro_alvo(x, 544 + i * 57.3f - 28, w, 56, NULL, ptIrTV, i, 0);
  }
  // Acoes. A ultima dica so tem Pronto.
  {
    float bx = x;
    if (pagina < 3) bx += botaoTV("Próxima dica", 150, bx, 777, focoAcao == 0, ptProximo, 0, a) + 14;
    botaoTV("Pronto", 119, bx, 777, pagina == 3 || focoAcao == 1, concluir, 1, a);
  }
  // Palco: a arte bem escura, o controle e o que a tecla abre.
  {
    GfxRect r = { PALCO_X, PALCO_Y, GPC_PALCO_W, GPC_PALCO_H };
    unsigned filete = vid ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    const float pos[] = { 0, .3f, 1 };
    const unsigned cores[] = { (NV_C_GLASS_BG & ~255u) | (unsigned)(255 * a + .5f),
                               (NV_C_GLASS_BG & ~255u) | (unsigned)(235 * a + .5f),
                               (NV_C_GLASS_BG & ~255u) | (unsigned)(205 * a + .5f) };
    Gesto g = { prensa, gesto, ehSegurar(modo, pagina) };
    GfxRecorteAnt rec;
    // A pelicula escura vem por cima com o mesmo alfa: sem a compensacao a foto
    // passava clara no meio da abertura e so depois escurecia.
    { float ai = a * anim_suave(arteA);
      arteOk = tex_obter_larg(gpc_arte("guia20/past-lives-hero.jpg"), fmaxf(r.w, r.h * 1.78f)) != 0;
      if (ai < 0.998f) gfx_cor(r, NV_R_PANEL / r.h, GFX_TOK_RGB(NV_C_GLASS_BG), a);
      gpc_img("guia20/past-lives-hero.jpg", r, NV_R_PANEL, arteOk ? ai * 0.1f / (1.0f - 0.9f * ai) : a); }
    gfx_degrade(r, NV_R_PANEL, 1, 3, pos, cores);
    controle(modo, r.x, r.y, teclaDaDica(pagina), g, a);
    rec = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    if (saiPag >= 0) previa(saiPag, saiA > 0 ? 1 : 0, a * saiA);
    previa(pagina, previaA, a);
    gfx_recorte_voltar(rec);
    {
      TxtLinha l = txt_linha_corta(TXT_VOD_16S, modoAbre[pagina], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420);
      TxtLinha v = sai > 0.002f ? txt_linha_corta(TXT_VOD_16S, modoAbre[saiPag], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420) : l;
      GfxRect c = { r.x + 344, r.y + 632, anim_mistura(v.w, l.w, entra) + 56, 33 };
      gpc_cartao(c, 16.5f, a);
      gfx_icone((GfxRect){ c.x + 16, c.y + 9, 15, 15 }, "aj_arrow-right", GFX_TOK_RGB(NV_C_GLASS_FG), a);
      if (sai > 0.002f) txt_desenhar_alpha(v, c.x + 39, c.y + (c.h - v.h) * .5f, a * sai);
      txt_desenhar_alpha(l, c.x + 39, c.y + (c.h - l.h) * .5f, a * entra);
    }
    gfx_anel(r, NV_R_PANEL / r.h, 1, GFX_TOK_RGB(filete), GFX_TOK_A(filete) * a);
  }
  // Trilho e o que vem depois.
  {
    float dx = x;
    for (int i = 0; i < 4; i++) {
      float f = modal21_foco(&pagina, i, i == pagina), dw = anim_mistura(22, 48, f);
      if (f < 0.998f) quad(dx, 1020, dw, 5, 2.5f, i < pagina ? NV_C_GLASS_FG_45 : NV_C_GLASS_HIGHLIGHT, a * (1.0f - f));
      if (f > 0.002f) quad(dx, 1020, dw, 5, 2.5f, NV_C_GLASS_FG, a * f);
      if (aberto) ponteiro_alvo(dx - 2, 1006, dw + 4, 32, NULL, ptIrTV, i, 0);
      dx += dw + 8;
    }
    if (pagina < 3) {
      char seg[128];
      snprintf(seg, sizeof seg, i18n("A seguir: %02d · %s"), pagina + 2, i18n(DESTINO[pagina + 1]));
      TxtLinha l = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, seg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 520);
      txt_desenhar_alpha(l, 1850 - l.w, 1022.5f - l.h * .5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    }
  }
}

// O TOQUE: um celular com a ilha do relogio em cima. A pilula larga impede truncamento ("12:...").
static void celular(float x, float y, float s, int p, float g, float a) {
  GfxRect corpo = {x, y, 320 * s, 620 * s};
  gfx_cor(corpo, .12f, .24f, .25f, .28f, a);
  GfxRect tela = {x + 10 * s, y + 10 * s, 300 * s, 600 * s};
  gfx_cor(tela, .10f, .06f, .065f, .09f, a);
  GfxRect ilhaP = {x + 72 * s, y + 26 * s, 176 * s, 46 * s};
  gfx_cor(ilhaP, .5f, p == 0 ? .30f : .16f, p == 0 ? .31f : .17f, p == 0 ? .34f : .20f, a);
  {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor((GfxRect){ilhaP.x + 16 * s, ilhaP.y + 19 * s, 8 * s, 8 * s}, .5f, ar, ag, ab, a);
    TxtLinha h = txt_linha_bruta(s < 0.5f ? TXT_PAPEL_MIN : TXT_PAPEL_CAPTION_STRONG,
                                 "12:34", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(h, ilhaP.x + (ilhaP.w - (float)h.w) * 0.5f + 4.0f,
                       ilhaP.y + (ilhaP.h - (float)h.h) * 0.5f, 0.9f * a);
  }
  if (p == 1) {
    GfxRect busca = {x + 24 * s, y + 100 * s, 200 * s, 56 * s};
    gfx_cor(busca, .28f, .16f, .17f, .20f, a);
    texto("Buscar", TXT_CAPTION, busca.x, busca.y + 12 * s, busca.w, .8f * a);
    if (g > 0) anelSegurar(busca, g, a);
  }
  if (p == 2) {
    GfxRect cartaz = {x + 85 * s, y + 180 * s, 150 * s, 225 * s};
    gfx_cor(cartaz, .06f, .19f, .22f, .30f, a);
    gfx_cor((GfxRect){cartaz.x + 12 * s, cartaz.y + cartaz.h - 44 * s, cartaz.w - 24 * s, 10 * s}, .5f, 1, 1, 1, .25f * a);
    if (g > 0) anelSegurar(cartaz, g, a);
  }
  if (p == 3) {
    gfx_cor((GfxRect){x + 10 * s, y + 10 * s, 8 * s, 600 * s}, 0, .3f, .5f, .9f, (.25f + .35f * g) * a);
    float dedoX = x + (30 + g * 150) * s;
    for (int i = 0; i < 4; i++) {
      float al = .5f - i * .11f;
      if (al > 0) gfx_cor((GfxRect){dedoX - (28 + i * 26) * s, y + 300 * s, 18 * s, 18 * s}, .5f, 1, 1, 1, al * a);
    }
    gfx_cor((GfxRect){dedoX, y + 292 * s, 34 * s, 34 * s}, .5f, 1, 1, 1, .85f * a);
  } else if (p == 0 && g > 0) {
    onda(ilhaP, g, a);
  }
  gfx_cor((GfxRect){x + 120 * s, y + 592 * s, 80 * s, 5 * s}, .5f, 1, 1, 1, .5f * a);
}

static void poseRetrato(int modo, float t, int red, float *x, float *y, float *s, float *a) {
  float rw = 320, rh = 620;
  float sCheio = fminf(1.0f, (NV_TELA_H * .52f) / rh);
  float sCanto = fmaxf(0.42f, sCheio * .42f);
  float entra = red ? 1 : anim_suave(fminf(t / .8f, 1));
  float sai = red ? (t > tAbre(modo, pagina) ? 1 : 0)
                  : anim_suave(anim_clamp((t - tAbre(modo, pagina)) / .9f, 0, 1));
  float cxCheio = NV_TELA_W * .5f;
  float cxCanto = rw * sCanto * .5f + 48.0f;
  float yCheio = NV_TELA_H * .5f - rh * sCheio * .5f;
  float yCanto = NV_TELA_H - rh * sCanto - 170.0f;
  float cx = anim_mistura(cxCheio, cxCanto, sai);
  *s = anim_mistura(sCheio, sCanto, sai);
  *x = cx - rw * *s * .5f;
  *y = anim_mistura(yCheio + (1 - entra) * 90, yCanto, sai);
  *a = entra;
}

static void posePalco(int modo, float t, int red, GfxRect palco, float *x, float *y, float *s, float *a) {
  float rw = 320, rh = 620;
  float sCheio = 0.84f;
  float sCanto = 0.78f;
  float entra = red ? 1.0f : anim_suave(fminf(t / .8f, 1.0f));
  float sai = red ? (t > tAbre(modo, pagina) ? 1.0f : 0.0f)
                  : anim_suave(anim_clamp((t - tAbre(modo, pagina)) / .9f, 0.0f, 1.0f));
  *s = anim_mistura(sCheio, sCanto, sai);
  *x = palco.x + (palco.w - rw * *s) * 0.5f;
  *y = palco.y + 40.0f + (1.0f - entra) * 56.0f + (620.0f - rh) * *s * 0.5f;
  *a = entra;
}

static int deslizar(const PonteiroRolagem *e) {
  static float distancia;
  if (e->fase == PONT_ROL_INICIO) { distancia = 0; return aberto; }
  if (e->fase == PONT_ROL_MOVER && !e->eixoY) distancia += e->delta;
  if (e->fase == PONT_ROL_SOLTAR && !e->eixoY && fabsf(distancia) > 50)
    ir(pagina + (distancia < 0 ? 1 : -1), 0);
  return 1;
}

static void desenhaEditorialDica(int p, float colX, float colW, float a) {
  float aTxt = a;
  if (aTxt <= 0.002f || p < 0 || p > 3) return;
  float th = txt_bloco_corta(TXT_PAPEL_HERO, titulo(p), GFX_TOK_BYTES(NV_C_GLASS_FG),
                             colX, 190.0f, colW, 54.0f, aTxt, 2);
  txt_bloco_corta(TXT_PAPEL_BODY, frase(p), GFX_TOK_BYTES(NV_C_GLASS_FG),
                  colX, 190.0f + th + 12.0f, colW, 30.0f,
                  aTxt * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
}

static void desenharPaisagem(int modo, int red, float t, float gesto, float a) {
  int comp = compDaDica(modo, pagina);
  int vid = ajustes_vidro();
  float colX = 72.0f, colW = 588.0f;
  GfxRect palco = { 696.0f, 148.0f, 368.0f, 724.0f };
  int modoCentro = (comp == COMP_SPOT || comp == COMP_CTX);
  int modoMenu = (comp == COMP_MENU);

  if (modoCentro) {
    float veu = red ? (compPedido ? .18f : .42f)
                    : anim_mistura(.42f, .18f,
                          anim_suave(anim_clamp((t - tAbre(modo, pagina)) / .9f, 0, 1)));
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            GFX_TOK_RGB(vid ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO), veu * a);
    colX = 56.0f;
    colW = 420.0f;
    palco = (GfxRect){ NV_TELA_W - 44.0f - 368.0f, 148.0f, 368.0f, 724.0f };
    superficieCard((GfxRect){ 36.0f, 36.0f, 460.0f, 896.0f }, (float)NV_R_PANEL, 1, a);
  } else if (modoMenu) {
    colX = 396.0f;
    colW = 580.0f;
    palco = (GfxRect){ 1012.0f, 148.0f, 368.0f, 724.0f };
    float bx = 360.0f;
    gfx_cor((GfxRect){ bx, 0.0f, NV_TELA_W - bx, NV_TELA_H }, 0.0f,
            GFX_TOK_RGB(NV_C_BG_NEUTRAL), (vid ? 0.90f : 1.0f) * a);
    gfx_cor((GfxRect){ bx, 0.0f, 1.0f, NV_TELA_H }, 0.0f,
            GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  } else {
    float veu = red ? 0.0f : (1.0f - anim_suave(anim_clamp((t - tAbre(modo, pagina)) / .9f, 0, 1))) * 0.36f;
    if (veu > 0.002f)
      gfx_cor((GfxRect){ 1096.0f, 0.0f, NV_TELA_W - 1096.0f, NV_TELA_H }, 0.0f,
              GFX_TOK_RGB(NV_C_BG_NEUTRAL), veu * a);
    gfx_cor((GfxRect){ 0.0f, 0.0f, 1096.0f, NV_TELA_H }, 0.0f,
            GFX_TOK_RGB(NV_C_BG_NEUTRAL), (vid ? 0.92f : 1.0f) * a);
    gfx_cor((GfxRect){ 1095.0f, 0.0f, 1.0f, NV_TELA_H }, 0.0f,
            GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  }

  /* Cabecalho no topo esquerdo */
  {
    char countBuf[32], metaBuf[128];
    snprintf(countBuf, sizeof countBuf, i18n("%d de %d"), pagina + 1, 4);
    snprintf(metaBuf, sizeof metaBuf, "%s %s · %s", i18n("Dica"), countBuf, "Mobile");
    TxtLinha tit = txt_linha_corta(TXT_PAPEL_DISPLAY, "Dicas do controle",
                                   GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 620.0f);
    txt_desenhar_alpha(tit, colX, 44.0f, a);
    if (!modoCentro) {
      TxtLinha meta = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, metaBuf,
                                            GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420.0f);
      float my = 44.0f + ((float)tit.h - (float)meta.h) * 0.5f + 4.0f;
      txt_desenhar_alpha(meta, colX + (float)tit.w + 20.0f, my, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    }
  }

  /* Selo da plataforma */
  {
    const char *ic = "aj_smartphone";
    TxtLinha pl = txt_linha_corta(TXT_PAPEL_MIN, "Mobile", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 220.0f);
    GfxRect chip = { colX, 140.0f, 16.0f + 16.0f + 8.0f + (float)pl.w + 16.0f, 34.0f };
    unsigned cbg = vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    unsigned crim = vid ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_cor(chip, 0.5f, GFX_TOK_RGB(cbg), GFX_TOK_A(cbg) * a);
    gfx_anel(chip, 0.5f, 1.0f, GFX_TOK_RGB(crim), GFX_TOK_A(crim) * a);
    gfx_icone((GfxRect){ chip.x + 14.0f, chip.y + 9.0f, 16.0f, 16.0f }, ic,
              GFX_TOK_RGB(NV_C_GLASS_FG), a);
    txt_desenhar_alpha(pl, chip.x + 38.0f, chip.y + (chip.h - (float)pl.h) * 0.5f, a);
  }

  /* Titulo e frase com T7b (55% -> 100% em 160 ms, superficie unica) */
  desenhaEditorialDica(pagina, colX, colW, a * troca);

  /* Lista das 4 dicas */
  for (int i = 0; i < 4; i++) {
    GfxRect row = { colX, 432.0f + (float)i * 60.0f, colW, 52.0f };
    int ativo = (i == pagina);
    if (ativo) {
      superficieCard(row, (float)NV_R_CARD, 0, a);
      gfx_cor((GfxRect){ row.x + 12.0f, row.y + 14.0f, 3.0f, 26.0f }, 0.5f,
              GFX_TOK_RGB(NV_C_GLASS_FG), a);
    }
    if (aberto) ponteiro_alvo(row.x, row.y, row.w, row.h, NULL, ir, i, 0);
    char num[8];
    snprintf(num, sizeof num, "%02d", i + 1);
    TxtLinha ln = txt_linha_bruta(TXT_PAPEL_MIN, num, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(ln, row.x + 24.0f, row.y + (row.h - (float)ln.h) * 0.5f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66));
    TxtLinha lk = txt_linha_corta(ativo ? TXT_PAPEL_CAPTION_STRONG : TXT_PAPEL_CAPTION,
                                  dicascontrole_tecla(i), GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                  colW * 0.45f);
    txt_desenhar_alpha(lk, row.x + 56.0f, row.y + (row.h - (float)lk.h) * 0.5f,
                       ativo ? a : a * GFX_TOK_A(NV_C_GLASS_FG_66));
    TxtLinha lt = txt_linha_corta(TXT_PAPEL_CAPTION, titulo(i), GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                  colW * 0.44f);
    txt_desenhar_alpha(lt, row.x + row.w - 18.0f - (float)lt.w,
                       row.y + (row.h - (float)lt.h) * 0.5f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }

  /* Botoes padronizados modal21_botao (56 px, D25/COMP-1) */
  {
    float by = 712.0f;
    float bw0 = modal21_botao_largura("Concluir", NULL);
    float bw1 = modal21_botao_largura("Próximo", NULL);
    modal21_botao((GfxRect){ colX, by, bw0, MODAL21_BOTAO_H },
                  "Concluir", NULL, 1, MODAL21_BTN_NORMAL, a);
    modal21_botao((GfxRect){ colX + bw0 + 16.0f, by, bw1, MODAL21_BOTAO_H },
                  "Próximo", NULL, 0, MODAL21_BTN_NORMAL, a);
    if (aberto) {
      ponteiro_alvo(colX, by, bw0, MODAL21_BOTAO_H, NULL, concluir, 0, 0);
      ponteiro_alvo(colX + bw0 + 16.0f, by, bw1, MODAL21_BOTAO_H, NULL, ptProximo, 0, 0);
    }
  }

  /* Palco isolado para o controle / celular animado */
  {
    superficieCard(palco, (float)NV_R_PANEL, 1, a);
    float rx, ry, rs, ra;
    posePalco(modo, t, red, palco, &rx, &ry, &rs, &ra);
    celular(rx, ry, rs, pagina, gesto, a * ra);

    TxtLinha tk = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, dicascontrole_tecla(pagina),
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, palco.w - 48.0f);
    GfxRect pill = { palco.x + (palco.w - ((float)tk.w + 40.0f)) * 0.5f,
                     palco.y + palco.h - 62.0f, (float)tk.w + 40.0f, 38.0f };
    unsigned pbg = vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    unsigned prim = vid ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_cor(pill, 0.5f, GFX_TOK_RGB(pbg), GFX_TOK_A(pbg) * a);
    gfx_anel(pill, 0.5f, 1.0f, GFX_TOK_RGB(prim), GFX_TOK_A(prim) * a);
    txt_desenhar_alpha(tk, pill.x + 20.0f, pill.y + (pill.h - (float)tk.h) * 0.5f, a);
  }

  /* Rodape esquerdo: dica de teclas e trilho de progresso (4 passos) */
  {
    const char *dicaTxt = "Deslize para trocar · Concluir termina";
    TxtLinha dl = txt_linha_corta(TXT_PAPEL_CAPTION, dicaTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                  colW + 240.0f);
    txt_desenhar_alpha(dl, colX, 956.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));

    float dx = colX;
    for (int i = 0; i < 4; i++) {
      float dw = (i == pagina) ? 44.0f : 20.0f;
      unsigned dcor = (i == pagina) ? NV_C_GLASS_FG : (i < pagina ? NV_C_GLASS_FG_45 : NV_C_GLASS_HIGHLIGHT);
      float dal = a * (i == pagina ? 1.0f : GFX_TOK_A(dcor));
      gfx_cor((GfxRect){ dx, 1020.0f, dw, 4.0f }, 0.5f, GFX_TOK_RGB(dcor), dal);
      if (aberto) ponteiro_alvo(dx - 2.0f, 1006.0f, dw + 4.0f, 32.0f, NULL, ir, i, 0);
      dx += dw + 8.0f;
    }
  }
}

void dicascontrole_desenhar(Uint32 agora) {
  (void)agora;
  if (entrada <= .002f) return;
  int modo = dicascontrole_modo();
  int red = ajustes_animacoes_reduzidas();
  float a = anim_suave(entrada);
  float t = tempo;

  gfx_sem_recorte();
  if (aberto) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
    if (modo == DICAS_TOQUE) ponteiro_rolagem(deslizar);
  }

  float prensa = 0, gesto = 0;
  if (aberto) {
    if (ehSegurar(modo, pagina)) {
      float p = anim_clamp((t - T_PRENSA) / (T_ANELFIM - T_PRENSA), 0, 1);
      gesto = p;
      prensa = p >= 1 ? .8f : 0;
    } else if (modo == DICAS_TOQUE && pagina == 3) {
      gesto = anim_clamp((t - .9f) / 1.3f, 0, 1);
    } else if (t >= T_PRENSA && t < T_ONDA + .55f) {
      float f = (t - T_PRENSA) / .2f;
      prensa = f < 1 ? anim_suave(f) : anim_suave(anim_clamp(1 - (t - T_PRENSA - .2f) / .3f, 0, 1));
      gesto = anim_clamp((t - T_ONDA) / .55f, 0, 1);
    }
    if (red) { prensa = 0; gesto = modo == DICAS_TOQUE && pagina == 3 ? 1 : 0; }
  }

  if (modo != DICAS_TOQUE) {
    int recortado = telaP5.estado != M21_ABERTO, semAro = gfx_vidro_sem_aro;
    GfxRecorteAnt rec = { 0 };
    gfx_vidro_sem_aro = 1;
    modal21_p5_desenhar_fundo(&telaP5, 1.0f);
    gfx_vidro_sem_aro = semAro;
    if (telaP5.estado == M21_ABERTO || telaP5.estado == M21_ABRINDO) gpc_fundo_tela(telaP5.alfaConteudo);
    if (recortado) rec = modal21_p5_recorte_iniciar(&telaP5);
    if (red) { gesto = ehSegurar(modo, pagina) ? 1 : 0; prensa = 0; }
    desenharTV(modo, prensa, gesto, telaP5.alfaConteudo);
    if (recortado) modal21_p5_recorte_encerrar(rec);
    return;
  }
  if (NV_TELA_W >= NV_TELA_H) {
    desenharPaisagem(modo, red, t, gesto, a);
    return;
  }

  /* Modo retrato (Mobile Touch 1080x1920): preserva alvos em NV_TELA_H-92 / NV_TELA_H-50 */
  {
    int vid = ajustes_vidro();
    float veu = red ? (compPedido ? .10f : .38f)
                    : anim_mistura(.38f, .10f,
                          anim_suave(anim_clamp((t - tAbre(modo, pagina)) / .9f, 0, 1)));
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            GFX_TOK_RGB(vid ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO), veu * a);

    float rx, ry, rs, ra;
    poseRetrato(modo, t, red, &rx, &ry, &rs, &ra);
    celular(rx, ry, rs, pagina, gesto, a * ra);

    float ca = red ? (t >= T_LEGENDA ? 1 : 0) * a
                   : a * anim_suave(anim_clamp((t - T_LEGENDA) / .5f, 0, 1)) *
                         (1 - anim_suave(anim_clamp((t - tFecha(modo, pagina)) / .4f, 0, 1)));
    if (ca > .003f) {
      float cw = fminf(560, NV_TELA_W - 96);
      float cx2 = NV_TELA_W * .5f - cw * .5f, cy2 = NV_TELA_H * .64f;
      GfxRect scrim = { cx2 - 28.0f, cy2 - 22.0f, cw + 56.0f, 168.0f };
      superficieCard(scrim, (float)NV_R_PANEL, 1, ca);
      float th = txt_bloco_corta(TXT_PAPEL_TITLE, titulo(pagina),
                                 GFX_TOK_BYTES(NV_C_GLASS_FG), cx2, cy2, cw, 44, ca, 0);
      txt_bloco_corta(TXT_PAPEL_BODY, frase(pagina), GFX_TOK_BYTES(NV_C_GLASS_FG),
                      cx2, cy2 + th + 12, cw, 32, ca * GFX_TOK_A(NV_C_GLASS_FG_66), 0);
    }

    float dy = NV_TELA_H - 92;
    for (int i = 0; i < 4; i++) {
      GfxRect dot = {NV_TELA_W * .5f - 66 + i * 36, dy, 12, 12};
      gfx_cor(dot, .5f, 1, 1, 1, (i == pagina ? .95f : .25f) * a);
      if (aberto) ponteiro_alvo(dot.x - 16, dot.y - 16, 44, 44, NULL, ir, i, 0);
    }
    GfxRect fim = {NV_TELA_W * .5f - 130, NV_TELA_H - 76, 260, MODAL21_BOTAO_H};
    modal21_botao(fim, "Concluir", NULL, 1, MODAL21_BTN_NORMAL, a);
    if (aberto) ponteiro_alvo(fim.x, fim.y, fim.w, fim.h, NULL, concluir, 0, 0);
    texto("Deslize para trocar · Concluir termina",
          TXT_PAPEL_CAPTION, 0, NV_TELA_H - 132, NV_TELA_W, .6f * a);
  }
}
