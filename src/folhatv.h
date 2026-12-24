// FOLHA DA TV (pranchas do Fluxo 08 de 22/12): a gaveta que sai do relogio.
//
// Uma so folha para busca, predefinicoes, vinculo, PIN, teclado, assistentes e
// perguntas. Quem usa MONTA a cena (tfTexto, tfLinha, tfBotao...) so quando algo
// muda; por quadro a cena e apenas redesenhada: nada se mede nem se formata de
// novo. A cena guardada tambem e o que se ve na saida e na troca de etapa,
// depois de o estado de quem abriu ja ter mudado.
//
// A superficie, o veu, o desfoque e o morfismo saem do modal21 (P5, por mola,
// movimento reduzido incluso). O conteudo chega em cascata e o foco cresce no lugar:
// as regras estao em docs/ui-direto/MOVIMENTO.md. Medidas em px de 1080p, a partir do canto da folha.
#ifndef NV_FOLHATV_H
#define NV_FOLHATV_H
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "relogiocap.h"
#include "anim.h"
#include "celbotao.h"
#include "fluxo00_ui.h"
#include "gfx.h"
#include "idioma.h"
#include "modal21.h"
#include "modal21_topo.h"
#include "movfoco.h"
#include "ponteiro.h"
#include "text.h"

#define TF_LISTA    760.0f   // MODAL21_FOLHA_LISTA_W
#define TF_CURTA    640.0f
#define TF_TECLADO  992.0f
#define TF_PERGUNTA 840.0f
#define TF_LADO      32.0f   // recuo do conteudo
#define TF_CORPO     84.0f   // onde o conteudo comeca
#define TF_R_LINHA   16.0f
#define TF_BOTAO_H   60.0f

enum { TF_CMD = 420, TF_POOL = 14000, TF_LUZES = 6 };
enum { TFC_TX = 0, TFC_IC, TFC_RET, TFC_ANEL, TFC_QR, TFC_AVATAR, TFC_LIVRE, TFC_ALVO, TFC_ROLA, TFC_ROLA_FIM };
enum { TF_ESQ = 0, TF_DIR, TF_CEN };
#define TF_PARADA    2.0f     // segundos: a cena ja assentou
#define TF_TROCA_S   0.040f   // a etapa nova espera a antiga comecar a sair (modal21_troca)
#define TF_FAIXA    72.0f     // uma linha da cascata
// O foco: a linha neutra, a pilula branca, o campo com o aro, a tecla branca com
// o aro e a pilula de acento.
enum { TFF_NADA = 0, TFF_LINHA, TFF_BRANCO, TFF_CAMPO, TFF_TECLA, TFF_ACENTO, TFF_PEGO };

typedef void (*TfDesenho)(GfxRect r, int p, float a);
typedef struct {
  unsigned char t, al;
  short est, s;              // s: texto (indice em pool)
  unsigned cor;
  float a, raio;
  GfxRect r;                 // TX: x, y do centro da linha, w = largura maxima
  PonteiroFn f1, f2;
  TfDesenho livre;
  int p, q;
  float esc, ex, ey;         // cresce com o item dele em torno de (ex, ey), 0 = parado (tfEscalar)
} TfCmd;
typedef struct {
  int n, u, ft;
  float w, h, fr;
  GfxRect f;                 // o foco; dentro da rolagem, em coordenadas dela
  int fRola;
  int rola;                  // indice do TFC_ROLA (-1 = sem)
  float rolH;                // altura do conteudo que rola
  int pergunta;
  int luzPropria;            // a cena desenha os proprios focos (teclado): a tinta ja vem certa dela
  short tit;
  TfCmd c[TF_CMD];
  char s[TF_POOL];
} TfCena;
// `v` e a luz (0..1); `forma` o tamanho, que passa um pouco de 1; `lado` de onde chega.
typedef struct { GfxRect r; float raio, v, forma, vel, lado, ladoV; int tipo, rola; unsigned toque; } TfLuz;
typedef struct {
  Modal21P5 p5;
  TfCena cena[2];
  int at, id, etapa, aberta, montou;
  float escala;              // tamanho da interface de quem abre
  int semTopo;               // outra capsula ja mostra a hora: o cabecalho fica so com o titulo
  float seg, segAnt;         // ha quanto tempo a cena de agora e a anterior comecaram
  int abriu;                 // a cena de agora chegou com a folha, e nao no lugar de outra
  GfxRect cx; float perg;    // a caixa e o cabecalho perseguem a cena
  GfxRect cxV; float pergV;
  // O foco acende no lugar (docs/ui-direto/MOVIMENTO.md): uma luz por item que o tem
  // ou acabou de perder. A cena so diz onde ele esta (c->f).
  TfLuz luz[TF_LUZES], luzAnt[TF_LUZES];   // luzAnt sai com a cena anterior: a tinta escura nunca fica sem a placa
  int fOn;                   // 0 = a proxima luz nasce acesa
  AnimBorda ponta;           // a lista acabou: o item em foco cede e volta
  int setaX, setaY; unsigned setaSoma;
  float rol, rolV, rolAnt;
  float bate;                // relogio do que pisca e respira
} Folha;

static inline int tfReduz(void) { return ajustes_animacoes_reduzidas() || anim_politica_reduzida; }
static inline TfCena *tfCena(Folha *f) { return &f->cena[f->at]; }

// --- MONTAR ----------------------------------------------------------------------------
static inline short tfGuardar(TfCena *c, const char *s) {
  size_t n = strlen(s) + 1;
  short p = (short)c->u;
  if (c->u + (int)n > TF_POOL) {      // o que nao couber sai cortado, nunca fora do vetor
    if (c->u >= TF_POOL - 1) { c->s[TF_POOL - 1] = 0; return (short)(TF_POOL - 1); }
    n = (size_t)(TF_POOL - c->u);
  }
  memcpy(c->s + p, s, n);
  c->s[p + (int)n - 1] = 0;
  c->u += (int)n;
  return p;
}
static inline TfCmd *tfCmd(TfCena *c, int t) {
  static TfCmd sobra;
  TfCmd *m = c->n < TF_CMD ? &c->c[c->n++] : &sobra;
  memset(m, 0, sizeof *m);
  m->t = (unsigned char)t; m->a = 1; m->s = -1;
  return m;
}
// `s` ja no idioma de quem ve. yc = centro vertical; largMax 0 = sem corte.
static inline void tfTexto(TfCena *c, TxtEstilo e, const char *s, float x, float yc, float largMax, unsigned cor, int al) {
  TfCmd *m;
  if (!s || !s[0]) return;
  m = tfCmd(c, TFC_TX);
  m->est = (short)e; m->al = (unsigned char)al; m->cor = cor; m->r = (GfxRect){ x, yc, largMax, 0 };
  m->s = tfGuardar(c, s);
}
static inline void tfIcone(TfCena *c, const char *nome, float xc, float yc, float lado, unsigned cor) {
  TfCmd *m;
  if (!nome) return;
  m = tfCmd(c, TFC_IC);
  m->cor = cor; m->r = (GfxRect){ xc - lado * 0.5f, yc - lado * 0.5f, lado, lado }; m->s = tfGuardar(c, nome);
}
static inline void tfRet(TfCena *c, GfxRect r, float raio, unsigned cor) {
  TfCmd *m = tfCmd(c, TFC_RET);
  m->r = r; m->raio = raio; m->cor = cor;
}
static inline void tfQr(TfCena *c, const char *url, float x, float y, float lado, float a) {
  TfCmd *m;
  if (!url || !url[0]) { tfRet(c, (GfxRect){ x, y, lado, lado }, 16, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP); return; }
  m = tfCmd(c, TFC_QR);
  m->r = (GfxRect){ x, y, lado, lado }; m->a = a; m->s = tfGuardar(c, url);
}
static inline void tfLivre(TfCena *c, TfDesenho d, GfxRect r, int p) {
  TfCmd *m = tfCmd(c, TFC_LIVRE);
  m->livre = d; m->r = r; m->p = p;
}
static inline void tfAlvo(TfCena *c, GfxRect r, PonteiroFn focar, PonteiroFn agir, int a, int b) {
  TfCmd *m = tfCmd(c, TFC_ALVO);
  m->r = r; m->f1 = focar; m->f2 = agir; m->p = a; m->q = b;
}
static inline void tfFoco(TfCena *c, int tipo, GfxRect r, float raio) {
  c->ft = tipo; c->f = r; c->fr = raio; c->fRola = c->rola >= 0 && c->rolH < 0;
}
// O trecho que rola: `yBase` e o fim da janela, na folha.
static inline void tfRolaIni(TfCena *c, float y, float yBase) {
  TfCmd *m = tfCmd(c, TFC_ROLA);
  m->r = (GfxRect){ 0, y, c->w, yBase - y };
  c->rola = (int)(m - c->c); c->rolH = -1;
}
static inline void tfRolaFim(TfCena *c, float altura) { tfCmd(c, TFC_ROLA_FIM); c->rolH = altura > 0 ? altura : 1; }
// Texto corrido; devolve quantas linhas saiu. `passo` entre linhas.
static inline int tfBloco(TfCena *c, TxtEstilo e, const char *s, float x, float y1, float larg, float passo, unsigned cor, int max) {
  char l[300], t[300];
  size_t u = 0;
  int n = 0;
  l[0] = 0;
  while (s && *s && n < max) {
    size_t k = txt_token_tam(s), v;
    int esp = u > 0 && s[-1] == ' ', dura = 0;
    const char *q = s + k;
    if (!k) break;
    v = (size_t)snprintf(t, sizeof t, "%s%s%.*s", l, esp ? " " : "", (int)k, s);
    if (v >= sizeof t || (u > 0 && txt_largura_familia(e, t, txt_fonte_interface()) > larg)) {
      if (n + 1 >= max) { if (u + 4 < sizeof l) memcpy(l + u, "…", 4); break; }
      tfTexto(c, e, l, x, y1 + passo * (float)n++, larg, cor, TF_ESQ);
      snprintf(l, sizeof l, "%.*s", (int)k, s);
    } else memcpy(l, t, v + 1);
    u = strlen(l);
    while (*q == ' ' || *q == '\n') { if (*q == '\n') dura = 1; q++; }
    if (dura && *q) { if (n + 1 >= max) break; tfTexto(c, e, l, x, y1 + passo * (float)n++, larg, cor, TF_ESQ); l[0] = 0; u = 0; }
    s = q;
  }
  if (l[0] && n < max) tfTexto(c, e, l, x, y1 + passo * (float)n++, larg, cor, TF_ESQ);
  return n;
}
static inline float tfLargura(TxtEstilo e, const char *s) { return s && s[0] ? (float)txt_largura_familia(e, s, txt_fonte_interface()) : 0; }

// Botao em pilula: so o do foco tem fundo. Devolve a largura.
static inline float tfBotaoLarg(const char *rot, const char *icone) {
  return 64.0f + (icone ? 32.0f : 0) + tfLargura(TXT_VOD_22B, rot);
}
static inline float tfBotao(TfCena *c, float x, float y, float w, float h, const char *rot, const char *icone, int tipo,
                            int foco, int ativo, PonteiroFn focar, PonteiroFn agir, int a, int b) {
  TxtEstilo e = foco && tipo != TFF_LINHA ? TXT_VOD_22B : TXT_VOD_22M;
  float tw = tfLargura(e, rot), larg = w > 0 ? w : tfBotaoLarg(rot, icone), cx, max;
  unsigned cor = foco ? (tipo == TFF_BRANCO ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG) : NV_C_GLASS_FG;
  if (!ativo) cor = NV_C_GLASS_FG_38;
  max = larg - 32.0f - (icone ? 32.0f : 0);
  if (tw > max) tw = max;
  cx = w > 0 || !icone ? x + (larg - tw - (icone ? 32.0f : 0)) * 0.5f : x + 32.0f;
  if (foco) tfFoco(c, tipo, (GfxRect){ x, y, larg, h }, h * 0.5f);
  if (icone) { tfIcone(c, icone, cx + 11, y + h * 0.5f, 22, cor); cx += 32; }
  if (w > 0 && !icone) tfTexto(c, e, rot, x + larg * 0.5f, y + h * 0.5f, max, cor, TF_CEN);
  else tfTexto(c, e, rot, cx, y + h * 0.5f, max + 1, cor, TF_ESQ);
  if (ativo) tfAlvo(c, (GfxRect){ x, y, larg, h }, focar, agir, a, b);
  return larg;
}
// O ponto de estado (vivo, parado, erro) e a frase ao lado.
static inline void tfPonto(TfCena *c, float xc, float yc, unsigned cor) { tfRet(c, (GfxRect){ xc - 5, yc - 5, 10, 10 }, 5, cor); }

// O campo de texto: rotulo em cima quando ha, valor ou a dica.
static inline void tfCampo(TfCena *c, GfxRect r, const char *icone, const char *valor, const char *dica, int foco, int tipo) {
  float x = r.x + 24;
  if (foco) tfFoco(c, tipo, r, 16);
  else tfRet(c, r, 16, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
  if (icone) { tfIcone(c, icone, r.x + 32, r.y + r.h * 0.5f, 24, foco ? NV_C_GLASS_FG : NV_C_GLASS_FG_66); x = r.x + 56; }
  if (valor && valor[0]) tfTexto(c, TXT_VOD_22M, valor, x, r.y + r.h * 0.5f, r.x + r.w - 24 - x, NV_C_GLASS_FG, TF_ESQ);
  else tfTexto(c, TXT_VOD_22M, dica, x, r.y + r.h * 0.5f, r.x + r.w - 24 - x, NV_C_GLASS_FG_55, TF_ESQ);
}

// Uma cena nova: `etapa` diferente troca com passagem; igual, so atualiza.
static inline TfCena *tfMontar(Folha *f, int id, int etapa, float w, const char *titulo, int pergunta) {
  TfCena *c;
  if (f->aberta && f->montou && (f->id != id || f->etapa != etapa)) {
    f->at ^= 1; memcpy(f->luzAnt, f->luz, sizeof f->luz); f->segAnt = f->seg; f->seg = 0; f->abriu = 0; f->fOn = 0; f->rolAnt = f->rol; f->rol = f->rolV = 0;
    f->setaX = f->setaY = 0;
  } else if (!f->aberta) { f->seg = TF_PARADA; f->fOn = 0; f->rol = f->rolV = 0; }
  f->id = id; f->etapa = etapa; f->montou = 1;
  c = tfCena(f);
  c->n = c->u = 0; c->ft = TFF_NADA; c->rola = -1; c->rolH = 0; c->fRola = 0; c->luzPropria = 0;
  c->w = w; c->h = 0; c->pergunta = pergunta;
  c->tit = tfGuardar(c, titulo ? titulo : "");
  return c;
}
static inline float tfEscala(const Folha *f, const TfCena *c) {
  float e = f->escala > 1 ? f->escala : 1, max = c->pergunta ? 1040.0f : 1018.0f;
  if (c->h > 0 && c->h * e > max) e = max / c->h;
  if (c->w * e > 1824.0f) e = 1824.0f / c->w;
  return e < 1 ? 1 : e;
}
// O teto da folha no tamanho de interface de quem abriu.
static inline float tfMaxH(const Folha *f) { return f->escala > 1 ? fmaxf(620, 1018.0f / f->escala) : 1018.0f; }
static inline GfxRect tfDestino(const Folha *f, const TfCena *c) {
  float e = tfEscala(f, c);
  if (c->pergunta) return (GfxRect){ (1920.0f / e - c->w) * 0.5f, roundf((1080.0f / e - c->h) * 0.5f), c->w, c->h };
  return (GfxRect){ (1920.0f - MODAL21_FOLHA_MARGEM) / e - c->w, MODAL21_FOLHA_TOPO / e, c->w, c->h };
}
// Onde a rolagem para com o foco inteiro a vista.
static inline float tfRolAlvo(const TfCena *c, float rol) {
  float jan, max;
  if (c->rola < 0) return 0;
  jan = c->c[c->rola].r.h; max = fmaxf(0, c->rolH - jan);
  if (c->ft && c->fRola) {
    float y0 = c->f.y - c->c[c->rola].r.y, y1 = y0 + c->f.h, folga = fminf(c->f.h, fmaxf(0, (jan - c->f.h) * 0.5f));
    if (y0 - folga < rol) rol = y0 - folga;
    if (y1 + folga > rol + jan) rol = y1 + folga - jan;
  }
  return anim_clamp(rol, 0, max);
}
// A SETA QUE NAO FEZ NADA: quem trata a tecla chama tfSeta ANTES; se a cena remontada
// sai igual a que estava, a lista acabou e o item em foco cede e volta.
static inline unsigned tfSoma(const TfCena *c) {
  const unsigned char *q = (const unsigned char *)c->c, *fim = (const unsigned char *)(c->c + c->n);
  unsigned h = 2166136261u;
  for (; q < fim; q++) h = (h ^ *q) * 16777619u;
  for (q = (const unsigned char *)c->s, fim = q + c->u; q < fim; q++) h = (h ^ *q) * 16777619u;
  for (q = (const unsigned char *)&c->f, fim = q + sizeof c->f; q < fim; q++) h = (h ^ *q) * 16777619u;
  return h;
}
static inline void tfSeta(Folha *f, SDL_Keycode k) {
  const TfCena *c = tfCena(f);
  f->setaX = (k == SDLK_RIGHT) - (k == SDLK_LEFT);
  f->setaY = (k == SDLK_DOWN) - (k == SDLK_UP);
  // Teclado: ali a tecla nunca se desloca.
  if (!f->aberta || !f->montou || c->luzPropria || !c->ft) f->setaX = f->setaY = 0;
  if (f->setaX || f->setaY) f->setaSoma = tfSoma(c);
}
static inline void tfPonta(Folha *f) {
  if ((f->setaX || f->setaY) && tfSoma(tfCena(f)) == f->setaSoma) {
    if (f->setaY) anim_borda_bater(&f->ponta, (float)f->setaY);
    else for (int i = 0; i < TF_LUZES; i++)   // numa linha larga nao ha item ao lado
      if (f->luz[i].v > 0.5f && f->luz[i].r.w <= tfCena(f)->w * 0.75f && f->luz[i].lado * (float)f->setaX <= 2.0f && !anim_politica_reduzida)
        f->luz[i].ladoV = (float)f->setaX * MOVF_BORDA_V;
  }
  f->setaX = f->setaY = 0;
}
static inline void tfPronta(Folha *f, float altura) {
  TfCena *c = tfCena(f);
  c->h = fminf(altura, 1018.0f);
  if (f->aberta && f->p5.estado != M21_FECHANDO && f->p5.estado != M21_FECHADO) { tfPonta(f); return; }
  { int volta = f->p5.estado == M21_FECHANDO && f->aberta;
    GfxRect o = modal21_p5_origem_padrao();
    float e = tfEscala(f, c);
    f->cx = tfDestino(f, c);
    o.x /= e; o.y /= e; o.w /= e; o.h /= e;
    f->cxV = (GfxRect){ 0, 0, 0, 0 }; f->pergV = 0;
    // Reaberta no meio da saida, a folha volta de onde esta; na fusao, comeca de novo.
    for (int de = 0; de < 2; de++) {
      if (modal21_p5_abrir(&f->p5, c->pergunta ? MODAL21_FORMA_PERGUNTA : MODAL21_FORMA_FOLHA, o, o.h * 0.5f, f->cx,
                           (float)NV_R_ISLAND_MODAL, 1, 0, tfReduz())) break;
      f->p5.estado = M21_FECHADO; volta = 0;
    }
    f->aberta = 1; f->abriu = 1; if (!volta) f->seg = 0;
      f->fOn = 0; f->rol = tfRolAlvo(c, 0); f->rolV = 0; f->perg = c->pergunta ? 1 : 0; }
}
static inline void tfFechar(Folha *f) { if (f->aberta && f->p5.estado != M21_FECHANDO) { modal21_p5_fechar(&f->p5); f->montou = 0; } }
static inline void tfSumir(Folha *f) { f->aberta = f->montou = 0; f->p5.estado = M21_FECHADO; }
static inline int tfVisivel(const Folha *f) { return f->aberta && f->p5.estado != M21_FECHADO; }
static inline int tfPronto(const Folha *f) { return f->aberta && f->p5.estado != M21_ABRINDO && f->p5.estado != M21_FECHANDO; }

// Botao solto numa fileira (docs/ui-direto/MOVIMENTO.md): anda e abre espaco. A linha
// larga so acende; a aba, o chip e a pilula de dentro da linha crescem no lugar.
static inline int tfLarga(const TfCena *c, GfxRect r) { return r.w > c->w * 0.75f; }
static inline int tfBotaoSolto(const TfCena *c, GfxRect r, float raio) { return raio >= r.h * 0.5f - 1 && r.h >= 56 && !tfLarga(c, r); }
// A rolagem e as luzes do foco, na folha e no painel.
static inline void tfMoverFoco(Folha *f, float dt, int red) {
  const TfCena *c = tfCena(f);
  { float alvo = tfRolAlvo(c, f->rol);
    f->rol = anim_mola2_reduzida(&f->rolV, f->rol, alvo, dt, NV_MOLA2_SCROLL, red);
    if (fabsf(f->rol - alvo) < 0.3f && fabsf(f->rolV) < 6) { f->rol = alvo; f->rolV = 0; } }
  { float e = red ? 1 : 1 - expf(-(float)NV_MOTION_FOCUS_K * dt);
    int i, qual = -1, vaga = 0;
    if (!f->fOn) memset(f->luz, 0, sizeof f->luz);
    for (i = 0; i < TF_LUZES; i++) {
      GfxRect q = f->luz[i].r;
      if (f->luz[i].v < f->luz[vaga].v) vaga = i;
      if (c->ft && f->luz[i].v > 0 && f->luz[i].tipo == c->ft && f->luz[i].rola == c->fRola &&
          fabsf(q.x - c->f.x) + fabsf(q.y - c->f.y) + fabsf(q.w - c->f.w) + fabsf(q.h - c->f.h) < 2) qual = i;
    }
    if (c->ft && qual < 0) {
      qual = vaga; memset(&f->luz[vaga], 0, sizeof f->luz[vaga]);
      f->luz[vaga].r = c->f; f->luz[vaga].v = f->luz[vaga].forma = f->fOn ? 0 : 1;
    }
    if (qual >= 0) {
      f->luz[qual].tipo = c->ft; f->luz[qual].rola = c->fRola; f->luz[qual].raio = c->fr;
      // Numa fileira de botoes ele chega do lado de onde veio a seta.
      if (tfBotaoSolto(c, f->luz[qual].r, c->fr) && f->luz[qual].forma < 0.5f && !red)
        for (i = 0; i < TF_LUZES; i++)
          if (i != qual && f->luz[i].v > 0.99f && fabsf(f->luz[i].r.y - c->f.y) < 1 && fabsf(f->luz[i].r.h - c->f.h) < 1)
            { f->luz[qual].lado = c->f.x > f->luz[i].r.x ? -MOVF_LADO_PX : MOVF_LADO_PX; f->luz[qual].ladoV = 0; }
      if (f->luz[qual].v > 0 && foco_toque_g.id && anim_quadro_id - foco_toque_g.q <= 2u) f->luz[qual].toque = foco_toque_g.id;
    }
    for (i = 0; i < TF_LUZES; i++) {
      float alvo = i == qual ? 1 : 0;
      f->luz[i].v += (alvo - f->luz[i].v) * e;
      if (fabsf(f->luz[i].v - alvo) < 0.01f) f->luz[i].v = alvo;
      f->luz[i].forma = red ? alvo : anim_foco_forma(&f->luz[i].vel, f->luz[i].forma, i == qual, dt);
      f->luz[i].lado = mov_mola_assenta(&f->luz[i].ladoV, f->luz[i].lado, 0, dt, MOVF_LADO_W, MOVF_LADO_Z);
    }
    anim_borda_passo(&f->ponta, dt, red);
    f->fOn = c->ft != TFF_NADA; }
}
// --- O TEMPO ---------------------------------------------------------------------------
static inline void tfRelogio(Folha *f, float dt) {
  f->seg = fminf(TF_PARADA, f->seg + dt);
  f->segAnt = fminf(TF_PARADA, f->segAnt + dt);
}
// Reduzido: a fusao inteira em 120 ms, e nada anda.
static inline float tfFusao(float seg) { return anim_clamp(seg * 1000.0f / (float)NV_MOTION_FADE_REDUCED_MS, 0, 1); }
// Quanto da cena anterior ainda se ve: apagada em 80 ms, subindo de leve.
static inline float tfSaida(const Folha *f, float *dy) {
  float sai, entra;
  *dy = 0;
  if (f->abriu) return 0;
  if (tfReduz()) return 1 - tfFusao(f->seg);
  modal21_troca(f->seg * 1000.0f, &sai, &entra);
  *dy = -(float)NV_MOTION_EXIT_DY * anim_sair(f->seg);
  return sai;
}
static inline void tfAtualizar(Folha *f, float dt) {
  TfCena *c = tfCena(f);
  int red = tfReduz();
  if (!f->aberta) return;
  f->bate += dt;
  modal21_p5_atualizar(&f->p5, dt);
  if (f->p5.estado == M21_FECHADO) { f->aberta = f->montou = 0; return; }
  tfRelogio(f, dt);
  if (f->p5.estado == M21_FECHANDO) return;
  { GfxRect d = tfDestino(f, c);
    f->cx.x = mov_mola(&f->cxV.x, f->cx.x, d.x, dt, MOV_FOLHA); f->cx.y = mov_mola(&f->cxV.y, f->cx.y, d.y, dt, MOV_FOLHA);
    f->cx.w = mov_mola(&f->cxV.w, f->cx.w, d.w, dt, MOV_FOLHA); f->cx.h = mov_mola(&f->cxV.h, f->cx.h, d.h, dt, MOV_FOLHA);
    f->perg = mov_mola_assenta(&f->pergV, f->perg, c->pergunta ? 1.0f : 0.0f, dt, MOV_FOLHA);
    if (fabsf(f->cx.x - d.x) + fabsf(f->cx.y - d.y) + fabsf(f->cx.w - d.w) + fabsf(f->cx.h - d.h) < 0.8f &&
        fabsf(f->cxV.x) + fabsf(f->cxV.y) + fabsf(f->cxV.w) + fabsf(f->cxV.h) < 12) { f->cx = d; f->cxV = (GfxRect){ 0, 0, 0, 0 }; }
    f->p5.destino = f->cx;
    if (f->p5.estado == M21_ABERTO && !f->p5.assentando) f->p5.curRect = f->cx; }
  tfMoverFoco(f, dt, red);
}

// --- DESENHAR --------------------------------------------------------------------------
static inline void tfCorR(GfxRect r, float raio, unsigned cor, float a) {
  if (r.h > 0) gfx_cor(r, fminf(raio / r.h, 0.5f), GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static inline void tfFocoDesenhar(int tipo, GfxRect r, float raio, float a) {
  float ar, ag, ab;
  if (tipo == TFF_LINHA && gfx_foco_placa(r, raio / r.h, 1, a)) return;
  switch (tipo) {
    case TFF_LINHA: tfCorR(r, raio, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, a); break;
    case TFF_PEGO:
      gfx_sombra_caixa_sob(r, raio, 0, 12, 28, NV_C_FLOW00_SHADOW, a);
      tfCorR(r, raio, NV_C_SOLID_ROW_FOCUS, a); break;
    case TFF_BRANCO: gfx_sombra_caixa_sob(r, raio, 0, 8, 24, NV_C_FLOW00_SHADOW, 0.6f * a); fluxo00_papel(r, raio, a); break;
    case TFF_ACENTO: ajustes_acento(&ar, &ag, &ab); gfx_cor(r, raio / r.h, ar, ag, ab, a); break;
    case TFF_CAMPO:
      // O campo e largo demais para crescer: sem o contorno ligado, a placa do foco
      // acende por cima da de repouso.
      if (ajustes_vidro()) tfCorR(r, raio, NV_C_GLASS_KEY, a);
      tfCorR(r, raio, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
      if (!ajustes_vidro_contorno()) break;
      ajustes_acento(&ar, &ag, &ab);
      gfx_anel(r, raio / r.h, (float)NV_FOCUS_RING_W, ar, ag, ab, a); break;
    case TFF_TECLA: {
      GfxRect aro = { r.x - 2, r.y - 2, r.w + 4, r.h + 4 };
      fluxo00_papel(r, raio, a);
      if (!ajustes_vidro_contorno()) break;   // a tecla cresce (teclado_folha.inc)
      ajustes_acento(&ar, &ag, &ab);
      gfx_anel(aro, (raio + 2) / aro.h, (float)NV_FOCUS_RING_W, ar, ag, ab, a); break; }
  }
}
// A POSE de cada item da cena: o que tem (ou acabou de perder) o foco e os botoes da
// mesma fileira. Tudo o que esta dentro do retangulo dele anda junto; o alvo do
// ponteiro continua no de repouso.
typedef struct { GfxRect r; int rola; float s, dx, dy; } TfPose;
enum { TF_POSES = 12 };
static inline int tfPoses(const Folha *f, const TfCena *c, TfPose *p) {
  int i, k, n = 0, dentro;
  if (tfReduz()) return 0;
  for (i = 0; i < TF_LUZES; i++, n++) {
    GfxRect r = f->luz[i].r;
    float fo = f->luz[i].forma;
    int solto = tfBotaoSolto(c, r, f->luz[i].raio);
    p[n] = (TfPose){ r, f->luz[i].rola, 1, 0, 0 };
    if (f->luz[i].v <= 0 && fo == 0) { p[n].r.w = -1; continue; }
    if (!tfLarga(c, r) && f->luz[i].tipo != TFF_CAMPO && f->luz[i].tipo != TFF_PEGO)
      p[n].s = 1 + ((r.w <= r.h * 1.2f && f->luz[i].raio >= r.h * 0.5f - 1 ? MOVF_CIRCULO : MOVF_BOTAO) - 1) * fo;
    if (f->luz[i].toque == foco_toque_g.id) p[n].s *= foco_toque_g.esc;
    if (solto) p[n].dy = -MOVF_SOBE_PX * fo;
    p[n].dx = f->luz[i].lado;
    if (f->luz[i].v > 0.5f) p[n].dy += f->ponta.x;
  }
  for (i = 0; i < TF_LUZES; i++) {
    GfxRect r = f->luz[i].r;
    if (f->luz[i].forma == 0 || p[i].r.w < 0 || !tfBotaoSolto(c, r, f->luz[i].raio)) continue;
    for (k = 0, dentro = 0; k < c->n; k++) {
      const TfCmd *m = &c->c[k];
      int j;
      if (m->t == TFC_ROLA) dentro = 1;
      else if (m->t == TFC_ROLA_FIM) dentro = 0;
      if (m->t != TFC_ALVO || dentro != f->luz[i].rola || fabsf(m->r.y - r.y) >= 1 || fabsf(m->r.h - r.h) >= 1 ||
          fabsf(m->r.x - r.x) < 1 || tfLarga(c, m->r)) continue;
      for (j = 0; j < n; j++) if (p[j].r.w > 0 && p[j].rola == dentro && fabsf(p[j].r.x - m->r.x) < 1 && fabsf(p[j].r.y - m->r.y) < 1) break;
      if (j == n) { if (n == TF_POSES) continue; p[n++] = (TfPose){ m->r, dentro, 1, 0, 0 }; }
      p[j].dx += (m->r.x > r.x ? MOVF_VIZ_PX : -MOVF_VIZ_PX) * f->luz[i].forma;
    }
  }
  return n;
}
// A pose do item que contem o desenho `m`; a menor, quando um item mora dentro de outro.
static inline const TfPose *tfPoseDe(const TfPose *p, int n, const TfCmd *m, int dentro) {
  float ic = m->t == TFC_TX ? 0 : 0.5f, x = m->r.x + m->r.w * ic, y = m->r.y + m->r.h * ic;
  const TfPose *q = NULL;
  for (; n-- > 0; p++) {
    if (p->rola != dentro || x < p->r.x || x > p->r.x + p->r.w || y < p->r.y || y > p->r.y + p->r.h) continue;
    if (m->t != TFC_TX && (m->r.w > p->r.w + 1 || m->r.h > p->r.h + 1)) continue;
    if (!q || p->r.w < q->r.w) q = p;
  }
  return q && (q->s != 1 || q->dx != 0 || q->dy != 0) ? q : NULL;
}
static inline void tfPoseIni(const TfPose *p, float x0, float y0) {
  gfx_transformar_sobre(x0 + p->r.x + p->r.w * 0.5f, y0 + p->r.y + p->r.h * 0.5f, p->s, p->dx, p->dy);
}
// Marca o que foi montado desde `desde` para crescer junto em torno do centro de `r`
// (a cena que anima os proprios focos: o teclado).
static inline void tfEscalar(TfCena *c, int desde, GfxRect r, float s) {
  for (; desde < c->n; desde++) { c->c[desde].esc = s; c->c[desde].ex = r.x + r.w * 0.5f; c->c[desde].ey = r.y + r.h * 0.5f; }
}
// O tempo de cada altura da cena: a cascata de cima para baixo, 34 ms por linha. O atraso
// e continuo na altura para o titulo e o apoio da mesma linha nao se separarem.
static inline float tfChega(float seg, float y) {
  if (seg >= TF_PARADA) return 1;
  if (tfReduz()) return tfFusao(seg);
  return anim_chegar(seg - anim_clamp(y / TF_FAIXA, 0, 7) * (float)NV_MOTION_STAGGER_MS * 0.001f);
}
static inline float tfSobe(float e) { return tfReduz() ? 0 : (float)NV_MOTION_ENTER_DY * (1 - e); }
static inline void tfLuzes(const TfLuz *luz, const TfPose *p, int rola, float rol, float x0, float y0, float a, float seg) {
  for (int i = 0; i < TF_LUZES; i++) {
    GfxRect r = luz[i].r;
    float e;
    if (luz[i].v <= 0 || luz[i].rola != rola) continue;
    e = tfChega(seg, r.y + r.h * 0.5f - (rola ? rol : 0));
    r.x += x0; r.y += y0 + tfSobe(e);
    if (p) { GfxTransforma t = gfx_transforma_ler();
      tfPoseIni(&p[i], x0, y0 + tfSobe(e));
      tfFocoDesenhar(luz[i].tipo, r, luz[i].raio, a * e * luz[i].v);
      gfx_transforma_por(t); }
    else tfFocoDesenhar(luz[i].tipo, r, luz[i].raio, a * e * luz[i].v);
  }
}
// Quanto da luz clara cobre o ponto (x, y) da cena: a tinta do item segue ela.
static inline float tfClara(const Folha *f, float x, float y) {
  float v = 0;
  for (int i = 0; i < TF_LUZES; i++) {
    GfxRect r = f->luz[i].r;
    if ((f->luz[i].tipo == TFF_BRANCO || f->luz[i].tipo == TFF_TECLA) && x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h)
      v = fmaxf(v, f->luz[i].v);
  }
  return v;
}
// `seg`: ha quanto tempo a cena chega (TF_PARADA = assentada). `vivo`: 1 a cena de agora,
// 2 a que fecha com a folha (o foco segue aceso, sem ponteiro), 0 a que outra trocou.
static inline void tfCenaDesenhar(const Folha *f, const TfCena *c, float x0, float y0, float a, float rol, int vivo, float hJan, float seg) {
  GfxRecorteAnt ant = { 0 };
  const GfxTransforma tr = gfx_transforma_ler();
  TfPose pose[TF_POSES];
  float dy = 0, base = 0, topo = 0;
  int i, dentro = 0, np;
  if (a <= 0.004f) return;
  const TfLuz *luz = vivo ? f->luz : f->luzAnt;
  np = vivo && !c->luzPropria ? tfPoses(f, c, pose) : 0;
  tfLuzes(luz, np ? pose : NULL, 0, 0, x0, y0, a, seg);
  for (i = 0; i < c->n; i++) {
    const TfCmd *m = &c->c[i];
    GfxRect r = { x0 + m->r.x, y0 + m->r.y - dy, m->r.w, m->r.h };
    int fixo = m->t == TFC_ALVO || m->t == TFC_ROLA || m->t == TFC_ROLA_FIM;   // o retangulo de repouso
    float e = fixo ? 1 : tfChega(seg, m->r.y + (m->t == TFC_TX ? 0 : m->r.h * 0.5f) - dy), ae = a * e;
    const TfPose *ps;
    float k = GFX_TOK_A(m->cor) * m->a * ae, tom[3] = { GFX_TOK_RGB(m->cor) };
    int vira = vivo && !c->luzPropria && (m->t == TFC_TX || m->t == TFC_IC) && (m->cor == NV_C_GLASS_FG || m->cor == NV_C_OSK_FOCUS_INK);
    if (vira) {
      float ic = m->t == TFC_IC ? 0.5f : 0, u = modal21_tinta(tfClara(f, m->r.x + m->r.w * ic, m->r.y + m->r.h * ic));
      const float de[3] = { GFX_TOK_RGB(NV_C_GLASS_FG) }, ate[3] = { GFX_TOK_RGB(NV_C_OSK_FOCUS_INK) };
      vira = u != (m->cor == NV_C_OSK_FOCUS_INK ? 1.0f : 0.0f);
      if (vira) for (int q = 0; q < 3; q++) tom[q] = de[q] + (ate[q] - de[q]) * u;
    }
    if (dentro && m->t != TFC_ROLA_FIM && (r.y - 60 > base || r.y + r.h + 60 < topo)) continue;
    if (!fixo) {
      if (ae <= 0.004f) continue;
      r.y += tfSobe(e);
      ps = np ? tfPoseDe(pose, np, m, dentro) : NULL;
      if (ps) tfPoseIni(ps, x0, r.y - m->r.y);
      else if (m->esc != 0 && m->esc != 1) gfx_transformar_sobre(x0 + m->ex, r.y - m->r.y + m->ey, m->esc, 0, 0);
    }
    switch (m->t) {
      case TFC_TX: {
        const char *s = c->s + m->s;
        // A meio da virada, a linha branca tingida: a cor nova nao rasteriza outra vez.
        unsigned cor = vira ? 0xFFFFFFFFu : m->cor;
        TxtLinha t = m->r.w > 0 ? txt_linha_corta_bruta((TxtEstilo)m->est, s, GFX_TOK_BYTES(cor), 255, m->r.w)
                                : txt_linha_bruta((TxtEstilo)m->est, s, GFX_TOK_BYTES(cor), 255);
        float x = m->al == TF_DIR ? r.x - t.w : m->al == TF_CEN ? r.x - t.w * 0.5f : r.x;
        if (vira) txt_desenhar_tom(t, x, r.y - t.h * 0.5f, tom[0], tom[1], tom[2], k);
        else txt_desenhar_alpha(t, x, r.y - t.h * 0.5f, k);
        break; }
      case TFC_IC: gfx_icone(r, c->s + m->s, tom[0], tom[1], tom[2], k); break;
      case TFC_RET: tfCorR(r, m->raio, m->cor, m->a * ae); break;
      case TFC_QR:
        celb_qr_desenhar_placa(c->s + m->s, r.x, r.y, r.w, 16, ae);
        if (m->a < 1) gfx_cor(r, 16 / r.h, GFX_TOK_RGB(NV_C_SOLID_SHEET_BG), (1 - m->a) * ae);   // apagado por cima: o QR sai em duas camadas
        break;
      case TFC_LIVRE: m->livre(r, m->p, m->a * ae); break;
      case TFC_ALVO:
        if (vivo != 1 || !ponteiro_ativo()) break;
        if (dentro) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, m->f1, m->f2, m->p, m->q);
        else ponteiro_alvo(r.x, r.y, r.w, r.h, m->f1, m->f2, m->p, m->q);
        break;
      case TFC_ROLA:
        dentro = 1; dy = rol; topo = r.y; base = r.y + fminf(r.h, y0 + hJan - r.y);
        ant = gfx_recorte_dentro(x0, topo, c->w, base - topo);
        tfLuzes(luz, np ? pose : NULL, 1, rol, x0, y0 - rol, a, seg);
        break;
      case TFC_ROLA_FIM: if (dentro) gfx_recorte_voltar(ant); dentro = 0; dy = 0; break;
    }
    if (!fixo) gfx_transforma_por(tr);
  }
  if (dentro) gfx_recorte_voltar(ant);
}
// O relogio e o perfil acompanham o canto enquanto a capsula vira folha.
static inline void tfTopo(GfxRect r, float perg, float p, float a) {
  char hora[16] = "";
  if (a <= 0.004f) return;
  hora_tela_t(hora, sizeof hora, time(NULL));
  rel_desenhar(r.x + r.w - REL_PAD - 26 * perg * p, r.y + REL_H * 0.5f + 36 * perg * p, hora, a);
}
static inline void tfDesenhar(Folha *f) {
  const TfCena *c = tfCena(f), *v = &f->cena[f->at ^ 1];
  float e, esc, ca, dyA;
  GfxRect r;
  GfxRecorteAnt ant;
  int vivo;
  if (!tfVisivel(f) || !(e = tfEscala(f, c))) return;
  esc = gfx_escala();
  gfx_escala_sair(e);
  vivo = f->montou && f->p5.estado != M21_FECHANDO ? 1 : 2;
  if (vivo == 1) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, 1920.0f / e, 1080.0f / e, NULL, NULL, 0, 0);
  }
  modal21_p5_desenhar_fundo(&f->p5, 1);
  r = f->p5.curRect;
  ca = f->p5.alfaConteudo;
  if (!f->semTopo) tfTopo(r, f->perg, f->p5.reduzida ? 1 : f->p5.p, f->p5.formaA);
  ant = modal21_p5_recorte_iniciar(&f->p5);
#define TF_X0(q) ((q)->pergunta ? r.x + (r.w - (q)->w) * 0.5f : r.x + r.w - (q)->w)
  { float seg = f->abriu || tfReduz() ? f->seg : f->seg - TF_TROCA_S, sai = tfSaida(f, &dyA), entra = tfChega(seg, 0);
    float x = c->pergunta ? 48 : TF_LADO, ty = c->pergunta ? 68 : 32;
    float vx = v->pergunta ? 48 : TF_LADO, vy = v->pergunta ? 68 : 32;
    int mesmo = !f->abriu && c->pergunta == v->pergunta && !strcmp(c->s + c->tit, v->s + v->tit);
    if (sai > 0) {
      tfCenaDesenhar(f, v, TF_X0(v), r.y + dyA, ca * sai, f->rolAnt, 0, r.h, f->segAnt);
      if (!mesmo) { TxtLinha t = txt_linha_corta_bruta(TXT_VOD_28B, v->s + v->tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, v->w - vx - 180); txt_desenhar_alpha(t, r.x + vx, r.y + vy - t.h * 0.5f + dyA, ca * sai); }
    }
    { TxtLinha t = txt_linha_corta_bruta(TXT_VOD_28B, c->s + c->tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, c->w - x - 180);
      if (c->s[c->tit]) txt_desenhar_alpha(t, r.x + x, r.y + ty - t.h * 0.5f + (mesmo || tfReduz() ? 0 : (float)NV_MOTION_TEXT_DY * (1 - entra)), ca * (mesmo ? 1 : entra)); }
    tfCenaDesenhar(f, c, TF_X0(c), r.y, ca, f->rol, vivo, r.h, seg);
  }
#undef TF_X0
  modal21_p5_recorte_encerrar(ant);
  gfx_escala_sair(esc);
}
// --- PAINEL: a mesma cena guardada, dentro de uma ilha da pagina e sem folha ------------
static inline void tfPainelPronto(Folha *f, float altura) {
  tfCena(f)->h = altura;
  if (!f->aberta) { f->aberta = 1; f->seg = TF_PARADA; f->fOn = 0; f->rol = tfRolAlvo(tfCena(f), 0); f->rolV = 0; }
  else tfPonta(f);
}
static inline void tfPainelAtualizar(Folha *f, float dt) {
  int red = tfReduz();
  if (!f->aberta) return;
  tfRelogio(f, dt);
  tfMoverFoco(f, dt, red);
}
static inline void tfPainelDesenhar(Folha *f, GfxRect r, float a, int vivo) {
  const TfCena *c = tfCena(f), *v = &f->cena[f->at ^ 1];
  // Aqui a cena troca a cada passo do foco (o texto do inspetor): um bloco so, no tempo do
  // texto, e nao a cascata de uma tela que chega.
  float dyA, sai = tfSaida(f, &dyA), entra = tfReduz() ? tfFusao(f->seg) : anim_curva_mola(f->seg - TF_TROCA_S, (float)NV_MOTION_TEXT_W);
  GfxRecorteAnt ant;
  if (!f->aberta) return;
  ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  if (sai > 0) tfCenaDesenhar(f, v, r.x, r.y + dyA, a * sai, f->rolAnt, 0, r.h, TF_PARADA);
  tfCenaDesenhar(f, c, r.x, r.y + (tfReduz() ? 0 : (float)NV_MOTION_TEXT_DY * (1 - entra)), a * entra, f->rol, vivo, r.h, TF_PARADA);
  gfx_recorte_voltar(ant);
}
// A cena do teclado aberto por teclado_apresentacao(TECLADO_FOLHA_TV).
void teclado_folha_montar(Folha *f, int id);
#endif
