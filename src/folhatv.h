// FOLHA DA TV (pranchas do Fluxo 08 de 22/12): a gaveta que sai do relogio.
//
// Uma so folha para busca, predefinicoes, vinculo, PIN, teclado, assistentes e
// perguntas. Quem usa MONTA a cena (tfTexto, tfLinha, tfBotao...) so quando algo
// muda; por quadro a cena e apenas redesenhada: nada se mede nem se formata de
// novo. A cena guardada tambem e o que se ve na saida e na troca de etapa,
// depois de o estado de quem abriu ja ter mudado.
//
// A superficie, o veu, o desfoque e o morfismo saem do modal21 (P5, 320/180 ms,
// movimento reduzido incluso). Medidas em px de 1080p, a partir do canto da folha.
#ifndef NV_FOLHATV_H
#define NV_FOLHATV_H
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "relogiocap.h"
#include "anim.h"
#include "celbotao.h"
#include "escala.h"
#include "fluxo00_ui.h"
#include "gfx.h"
#include "idioma.h"
#include "modal21.h"
#include "motion_nuvio.h"
#include "modal21_topo.h"
#include "ponteiro.h"
#include "text.h"

#define TF_LISTA    760.0f   // MODAL21_FOLHA_LISTA_W
#define TF_CURTA    640.0f
#define TF_TECLADO  992.0f
#define TF_PERGUNTA 840.0f
#define TF_LADO      32.0f   // recuo do conteudo
#define TF_CORPO     84.0f   // onde o conteudo comeca
#define TF_R_LINHA   24.0f
#define TF_BOTAO_H   56.0f

enum { TF_CMD = 420, TF_POOL = 14000, TF_LUZES = 6 };
enum { TFC_TX = 0, TFC_IC, TFC_RET, TFC_ANEL, TFC_QR, TFC_AVATAR, TFC_LIVRE, TFC_ALVO, TFC_ROLA, TFC_ROLA_FIM };
enum { TF_ESQ = 0, TF_DIR, TF_CEN };
// O foco: a linha neutra, a pilula branca, o campo com o aro, a tecla branca com
// o aro e a pilula de acento.
enum { TFF_NADA = 0, TFF_LINHA, TFF_BRANCO, TFF_CAMPO, TFF_TECLA, TFF_ACENTO, TFF_PEGO, TFF_PLACA, TFF_CARTAO };   // as duas ultimas: a placa e o cartao das paginas dos Ajustes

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
} TfCmd;
typedef struct {
  int n, u, ft;
  float w, h, fr;
  GfxRect f;                 // o foco; dentro da rolagem, em coordenadas dela
  int fRola;
  int rola;                  // indice do TFC_ROLA (-1 = sem)
  float rolH;                // altura do conteudo que rola
  int pergunta;
  int base;                  // comandos desenhados antes do foco (os cartoes que ficam atras dele)
  int sobe;                  // o item em foco sobe e cresce, como nas paginas (teclado)
  short tit;
  TfCmd c[TF_CMD];
  char s[TF_POOL];
} TfCena;
typedef struct {
  Modal21P5 p5;
  TfCena cena[2];
  int at, id, etapa, aberta, montou;
  float escala;              // tamanho da interface de quem abre (0 = 100%; abaixo de 1 a folha encolhe)
  int semTopo;               // outra capsula ja mostra a hora: o cabecalho fica so com o titulo
  float troca;               // troca de etapa 0..1
  GfxRect cx; float perg;    // a caixa e o cabecalho perseguem a cena
  // O foco acende no lugar (docs/ui-direto/MOVIMENTO.md): uma luz por item que o tem
  // ou acabou de perder. A cena so diz onde ele esta (c->f).
  struct { GfxRect r; float raio, v; int tipo, rola; NvMola m, vx, vy; } luz[TF_LUZES];
  int desliza;               // 1 = pagina dos Ajustes: o item sobe com o foco (tfSubir) e a cena chega em cascata
  NvMola toque;              // o OK afunda o item
  NvMola il, ia;             // a folha cresce da Ilha: largura e altura, cada uma com a sua mola
  int fOn;                   // 0 = a proxima luz nasce acesa
  int piso;                  // 1 = copie a tela depois do fundo; 2 = o fundo ja veio na copia (gfx_piso)
  unsigned pisoGer;
  int subia;                 // a cena de antes ja usava as molas
  GfxRect fAnt;              // onde o foco estava: de que lado o novo chega
  float rol, rolAnt;
  float bate;                // relogio do que pisca e respira
} Folha;

static inline int tfReduz(void) { return ajustes_animacoes_reduzidas() || anim_politica_reduzida; }
static inline TfCena *tfCena(Folha *f) { return &f->cena[f->at]; }

#define TF_CASCATA_MS 680.0f   // sete atrasos de 34 ms e a chegada inteira do ultimo item
// Chegar (w 15) e sair (w 30) como funcao do tempo: a mola critica resolvida.
static inline float nv_chegada(float ms) { float t = ms * 0.015f; return t <= 0 ? 0 : 1 - (1 + t) * expf(-t); }
static inline float nv_partida(float ms) { float t = ms * 0.030f; return t <= 0 ? 0 : 1 - (1 + t) * expf(-t); }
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
  return (icone ? 48.0f + 32.0f : 52.0f) + tfLargura(TXT_CB_22B, rot);
}
static inline float tfBotao(TfCena *c, float x, float y, float w, float h, const char *rot, const char *icone, int tipo,
                            int foco, int ativo, PonteiroFn focar, PonteiroFn agir, int a, int b) {
  TxtEstilo e = TXT_CB_22B;
  float tw = tfLargura(e, rot), larg = w > 0 ? w : tfBotaoLarg(rot, icone), cx, max;
  unsigned cor = foco ? (tipo == TFF_BRANCO ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG) : NV_C_GLASS_FG;
  if (!ativo) cor = NV_C_GLASS_FG_38;
  max = larg - (icone ? 48.0f + 32.0f : 52.0f);
  if (tw > max) tw = max;
  cx = w > 0 || !icone ? x + (larg - tw - (icone ? 32.0f : 0)) * 0.5f : x + 22.0f;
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
  if (foco) tfFoco(c, tipo == TFF_LINHA ? TFF_CAMPO : tipo, r, 16);   // o campo so clareia
  else tfRet(c, r, 16, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
  if (icone) { tfIcone(c, icone, r.x + 32, r.y + r.h * 0.5f, 24, foco ? NV_C_GLASS_FG : NV_C_GLASS_FG_66); x = r.x + 56; }
  if (valor && valor[0]) tfTexto(c, TXT_VOD_22M, valor, x, r.y + r.h * 0.5f, r.x + r.w - 24 - x, NV_C_GLASS_FG, TF_ESQ);
  else tfTexto(c, TXT_VOD_22M, dica, x, r.y + r.h * 0.5f, r.x + r.w - 24 - x, NV_C_GLASS_FG_55, TF_ESQ);
}

// Uma cena nova: `etapa` diferente troca com passagem; igual, so atualiza.
static inline TfCena *tfMontar(Folha *f, int id, int etapa, float w, const char *titulo, int pergunta) {
  TfCena *c;
  if (f->aberta && f->montou && (f->id != id || f->etapa != etapa)) {
    f->at ^= 1; f->troca = 0; f->fOn = 0; f->rolAnt = f->rol; f->rol = 0;
  } else if (!f->aberta) { f->troca = 1; f->fOn = 0; f->rol = 0; }
  f->id = id; f->etapa = etapa; f->montou = 1;
  c = tfCena(f);
  c->n = c->u = 0; c->ft = TFF_NADA; c->rola = -1; c->rolH = 0; c->fRola = 0; c->sobe = 1; c->base = 0;
  c->w = w; c->h = 0; c->pergunta = pergunta;
  c->tit = tfGuardar(c, titulo ? titulo : "");
  return c;
}
// So a interface menor da TV encolhe a folha: a densidade do computador (0,78) nao chega aqui.
static inline float tfPedida(const Folha *f) { return fmaxf(f->escala > 0 ? f->escala : 1, fminf(1, gfx_escala_txt())); }
static inline float tfEscala(const Folha *f, const TfCena *c) {
  float e = tfPedida(f), piso = fminf(e, 1), max = c->pergunta ? 1040.0f : 1018.0f;
  if (c->h > 0 && c->h * e > max) e = max / c->h;
  if (c->w * e > NV_LAYOUT_REAL_W - 96.0f) e = (NV_LAYOUT_REAL_W - 96.0f) / c->w;   // 1824 na TV
  return e < piso ? piso : e;
}
// O teto da folha no tamanho de interface de quem abriu.
static inline float tfMaxH(const Folha *f) { float e = tfPedida(f); return e > 1 ? fmaxf(620, 1018.0f / e) : 1018.0f / e; }
static inline GfxRect tfDestino(const Folha *f, const TfCena *c) {
  float e = tfEscala(f, c);
  // A tela logica real: 1920x1080 na TV; no retrato e na janela estreita e outra.
  if (c->pergunta) return (GfxRect){ (NV_LAYOUT_REAL_W / e - c->w) * 0.5f, roundf((NV_LAYOUT_REAL_H / e - c->h) * 0.5f), c->w, c->h };
  return (GfxRect){ (NV_LAYOUT_REAL_W - MODAL21_FOLHA_MARGEM) / e - c->w, MODAL21_FOLHA_TOPO / e, c->w, c->h };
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
static inline void tfPronta(Folha *f, float altura) {
  TfCena *c = tfCena(f);
  c->h = fminf(altura, fmaxf(1018.0f, tfMaxH(f)));
  if (f->aberta && f->p5.estado != M21_FECHANDO && f->p5.estado != M21_FECHADO) return;
  { GfxRect o = modal21_p5_origem_padrao();
    float e = tfEscala(f, c);
    f->cx = tfDestino(f, c);
    if (e < 1) { o.x = (o.x + o.w) / e - o.w; o.y /= e; }   // a capsula encolhe junto, presa ao canto
    else { o.x /= e; o.y /= e; o.w /= e; o.h /= e; }
    f->p5.estado = M21_FECHADO;
    modal21_p5_abrir(&f->p5, c->pergunta ? MODAL21_FORMA_PERGUNTA : MODAL21_FORMA_FOLHA, o, o.h * 0.5f, f->cx,
                     (float)NV_R_ISLAND_MODAL, 1, 0, tfReduz());
    f->il = nv_mola(0, NV_MV_ILHA_L); f->ia = nv_mola(0, NV_MV_ILHA_A); f->il.alvo = f->ia.alvo = 1;
    if (c->pergunta) f->il.w = 0;
    f->aberta = 1; f->troca = 1; f->fOn = 0; f->rol = tfRolAlvo(c, 0); f->perg = c->pergunta ? 1 : 0; }
}
static inline void tfFechar(Folha *f) { if (f->aberta && f->p5.estado != M21_FECHANDO) { modal21_p5_fechar(&f->p5); f->montou = 0; } }
static inline void tfSumir(Folha *f) { f->aberta = f->montou = 0; f->p5.estado = M21_FECHADO; }
static inline int tfVisivel(const Folha *f) { return f->aberta && f->p5.estado != M21_FECHADO; }
static inline int tfPronto(const Folha *f) { return f->aberta && f->p5.estado != M21_ABRINDO && f->p5.estado != M21_FECHANDO; }

// SUBIR COM O FOCO (docs/motion): nas paginas dos Ajustes o proprio item cresce e ganha a
// luz; nada desliza entre eles. Ele chega 9 px do lado de onde veio a seta.
// Quanto a placa do foco esta acesa para o valor `x` da mola: 40 ms para acender, e a que
// perde apaga primeiro. A letra vira com ela.
static inline float tfPlacaA(float x, int ganha) {
  float t = anim_clamp(ganha ? (x - 0.12f) / 0.38f : (x - 0.62f) / 0.30f, 0, 1);
  return t * t * (3 - 2 * t);
}
static inline int tfSobe(const Folha *f) { return f->desliza || f->cena[f->at].sobe; }
static inline float tfLuzA(const Folha *f, int i) { return tfSobe(f) ? tfPlacaA(f->luz[i].m.x, f->luz[i].m.alvo > 0.5f) : f->luz[i].v; }
// Claro: o botao vai a 1,06, o cartao cresce 5 px de cada lado e a linha nao cresce, so acende.
// Discreto: 4 px maior de cada lado em toda peca.
static inline float tfCresce(GfxRect r, float v) {
  float m = fmaxf(fmaxf(r.w, r.h), 1);
  if (!ajustes_foco_branco()) return 1.0f + (8.0f / m) * v;
  return 1.0f + (r.w > 300 && r.h < 160 ? 0 : fminf(NV_MV_FOCO_BOTAO - 1.0f, 10.0f / m)) * v;
}
static inline void tfTocar(Folha *f) { if (!tfReduz()) { f->toque.x = NV_MV_TOQUE_ESC; f->toque.v = -0.6f; } f->toque.alvo = 1; }
static inline void tfSubir(Folha *f, const TfCena *c, float dt, int red) {
  int i, qual = -1, vaga = 0;
  if (!f->fOn) memset(f->luz, 0, sizeof f->luz);
  if (f->toque.w <= 0) f->toque = nv_mola(1, NV_MV_TOQUE);
  nv_mola_anda(&f->toque, dt, red);
  for (i = 0; i < TF_LUZES; i++) {
    GfxRect q = f->luz[i].r;
    if (f->luz[i].v < f->luz[vaga].v) vaga = i;
    if (c->ft && f->luz[i].v > 0 && f->luz[i].tipo == c->ft && f->luz[i].rola == c->fRola &&
        fabsf(q.x - c->f.x) + fabsf(q.y - c->f.y) + fabsf(q.w - c->f.w) + fabsf(q.h - c->f.h) < 2) qual = i;
  }
  if (c->ft && qual < 0) {
    float dx = c->f.x + c->f.w * 0.5f - f->fAnt.x - f->fAnt.w * 0.5f, dy = c->f.y + c->f.h * 0.5f - f->fAnt.y - f->fAnt.h * 0.5f;
    int deitado = fabsf(dx) > c->f.w * 0.5f && fabsf(dy) < c->f.h;
    qual = vaga;
    f->luz[vaga].r = c->f; f->luz[vaga].v = 0.001f;
    f->luz[vaga].m = nv_mola(f->fOn ? 0 : 1, NV_MV_FOCO);
    f->luz[vaga].vx = nv_mola(!f->fOn || !deitado ? 0 : dx > 0 ? -NV_MV_FOCO_VEM : NV_MV_FOCO_VEM, NV_MV_LIMITE);
    f->luz[vaga].vy = nv_mola(!f->fOn || deitado ? 0 : dy > 0 ? -NV_MV_FOCO_VEM : NV_MV_FOCO_VEM, NV_MV_LIMITE);
  }
  for (i = 0; i < TF_LUZES; i++) {
    if (f->luz[i].v <= 0) continue;
    if (i == qual) { f->luz[i].tipo = c->ft; f->luz[i].rola = c->fRola; f->luz[i].raio = c->fr; f->fAnt = c->f; }
    nv_mola_vai(&f->luz[i].m, i == qual, i == qual ? NV_MV_FOCO : NV_MV_DESFOCO);
    f->luz[i].vx.alvo = f->luz[i].vy.alvo = 0;
    nv_mola_anda(&f->luz[i].m, dt, red); nv_mola_anda(&f->luz[i].vx, dt, red); nv_mola_anda(&f->luz[i].vy, dt, red);
    f->luz[i].v = i == qual ? fmaxf(0.001f, anim_clamp(f->luz[i].m.x, 0, 1)) : f->luz[i].m.x < 0.01f ? 0 : anim_clamp(f->luz[i].m.x, 0, 1);
  }
  f->fOn = c->ft != TFF_NADA;
}
// O item da luz `i` sob a transformacao dele: conteudo e luz sobem juntos.
static inline void tfErguer(const Folha *f, int i, float x0, float y0) {
  GfxRect r = f->luz[i].r;
  float e = tfCresce(r, f->luz[i].m.x) * (f->luz[i].m.alvo > 0.5f && f->toque.w > 0 ? 1 - (1 - f->toque.x) * (r.w > 300 ? 0.571f : 1) : 1);
  gfx_transformar(x0 + r.x + r.w * 0.5f, y0 + r.y + r.h * 0.5f, e, f->luz[i].vx.x, f->luz[i].vy.x - NV_MV_FOCO_LIFT * f->luz[i].m.x);
}
// A rolagem e as luzes do foco, na folha e no painel.
static inline void tfMoverFoco(Folha *f, float dt, int red) {
  const TfCena *c = tfCena(f);
  { float alvo = tfRolAlvo(c, f->rol);
    f->rol = red ? alvo : anim_mola(f->rol, alvo, dt, (float)NV_MOTION_FOCUS_K);
    if (fabsf(f->rol - alvo) < 0.3f) f->rol = alvo; }
  if (f->subia != tfSobe(f)) { f->subia = tfSobe(f); f->fOn = 0; }   // as luzes de uma e de outra guardam coisas diferentes
  if (f->subia) { tfSubir(f, c, dt, red); return; }
  { float e = red ? 1 : 1 - expf(-(float)NV_MOTION_FOCUS_K * dt);
    int i, qual = -1, vaga = 0;
    if (!f->fOn) memset(f->luz, 0, sizeof f->luz);
    for (i = 0; i < TF_LUZES; i++) {
      GfxRect q = f->luz[i].r;
      if (f->luz[i].v < f->luz[vaga].v) vaga = i;
      if (c->ft && f->luz[i].v > 0 && f->luz[i].tipo == c->ft && f->luz[i].rola == c->fRola &&
          fabsf(q.x - c->f.x) + fabsf(q.y - c->f.y) + fabsf(q.w - c->f.w) + fabsf(q.h - c->f.h) < 2) qual = i;
    }
    if (c->ft && qual < 0) { qual = vaga; f->luz[vaga].r = c->f; f->luz[vaga].v = f->fOn ? 0 : 1; }
    if (qual >= 0) { f->luz[qual].tipo = c->ft; f->luz[qual].rola = c->fRola; f->luz[qual].raio = c->fr; }
    for (i = 0; i < TF_LUZES; i++) {
      float alvo = i == qual ? 1 : 0;
      f->luz[i].v += (alvo - f->luz[i].v) * e;
      if (fabsf(f->luz[i].v - alvo) < 0.01f) f->luz[i].v = alvo;
    }
    f->fOn = c->ft != TFF_NADA; }
}
// --- O TEMPO ---------------------------------------------------------------------------
static inline void tfAtualizar(Folha *f, float dt) {
  TfCena *c = tfCena(f);
  int red = tfReduz();
  if (!f->aberta) return;
  f->bate += dt;
  modal21_p5_atualizar(&f->p5, dt);
  if (f->p5.estado == M21_FECHADO) { f->aberta = f->montou = 0; return; }
  if (c->pergunta) f->il.w = 0;   // virou pergunta no meio da chegada: quem conduz e a caixa
  if (!red && !c->pergunta && f->il.w > 0 && (f->p5.estado == M21_ABRINDO || f->p5.estado == M21_ABERTO)) {
    GfxRect o = f->p5.origem, d = f->cx, *r = &f->p5.curRect;
    int anda = nv_mola_anda(&f->il, dt, 0) | nv_mola_anda(&f->ia, dt, 0);
    if (anda || f->p5.estado == M21_ABRINDO) {   // presa a direita e ao topo, como a capsula de onde sai
      float dir = o.x + o.w + (d.x + d.w - o.x - o.w) * f->il.x;
      r->w = o.w + (d.w - o.w) * f->il.x; r->h = o.h + (d.h - o.h) * f->ia.x;
      r->x = dir - r->w; r->y = o.y + (d.y - o.y) * f->ia.x;
    } else f->il.w = 0;
  }
  f->troca = fminf(1, f->troca + dt * 1000.0f / (red ? (float)NV_MOTION_FADE_REDUCED_MS : (float)NV_MOTION_SETTINGS_SCENE_MS));
  if (f->p5.estado == M21_FECHANDO) return;
  { GfxRect d = tfDestino(f, c);
    float k = red ? 1 : 1 - expf(-(float)NV_MOTION_FOCUS_K * dt);
    f->cx.x += (d.x - f->cx.x) * k; f->cx.y += (d.y - f->cx.y) * k;
    f->cx.w += (d.w - f->cx.w) * k; f->cx.h += (d.h - f->cx.h) * k;
    f->perg += ((c->pergunta ? 1.0f : 0.0f) - f->perg) * k;
    if (fabsf(f->cx.x - d.x) + fabsf(f->cx.y - d.y) + fabsf(f->cx.w - d.w) + fabsf(f->cx.h - d.h) < 0.8f) f->cx = d;
    f->p5.destino = f->cx;
    if (f->p5.estado == M21_ABERTO && f->il.w <= 0) f->p5.curRect = f->cx; }
  tfMoverFoco(f, dt, red);
}

// --- DESENHAR --------------------------------------------------------------------------
static inline void tfCorR(GfxRect r, float raio, unsigned cor, float a) {
  if (r.h > 0) gfx_cor(r, fminf(raio / r.h, 0.5f), GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static inline void tfFocoDesenhar(int tipo, GfxRect r, float raio, float a) {
  float ar, ag, ab;
  switch (tipo) {
    case TFF_PEGO:
      gfx_sombra_caixa_sob(r, raio, 0, 12, 28, NV_C_FLOW00_SHADOW, a);
      tfCorR(r, raio, NV_C_SOLID_ROW_FOCUS, a); break;
    case TFF_LINHA:   // nas folhas dos Ajustes a linha usa o mesmo foco das paginas
    case TFF_BRANCO: foco_papel(r, raio, a); break;
    case TFF_PLACA: foco_papel(r, raio, a); break;
    case TFF_CARTAO: break;   // o cartao acende a propria cor e sobe
    case TFF_ACENTO: ajustes_acento(&ar, &ag, &ab); gfx_cor(r, raio / r.h, ar, ag, ab, a); break;
    case TFF_CAMPO: tfCorR(r, raio, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a); break;   // so acende: nada aqui tem contorno
    case TFF_TECLA: foco_papel(r, raio, a); break;
  }
}
static inline void tfLuzes(const Folha *f, int rola, float x0, float y0, float a) {
  for (int i = 0; i < TF_LUZES; i++) {
    GfxRect r = f->luz[i].r;
    if (f->luz[i].v <= 0 || f->luz[i].rola != rola) continue;
    r.x += x0; r.y += y0;
    if (tfSobe(f)) tfErguer(f, i, x0, y0);
    tfFocoDesenhar(f->luz[i].tipo, r, f->luz[i].raio, a * tfLuzA(f, i));
    if (tfSobe(f)) gfx_sem_transformar();
  }
}
// Quanto da luz clara cobre o ponto (x, y) da cena: a tinta do item segue ela.
static inline float tfClara(const Folha *f, float x, float y) {
  float v = 0;
  for (int i = 0; i < TF_LUZES; i++) {
    GfxRect r = f->luz[i].r;
    if (ajustes_foco_branco() && (f->luz[i].tipo == TFF_BRANCO || f->luz[i].tipo == TFF_TECLA || f->luz[i].tipo == TFF_PLACA || f->luz[i].tipo == TFF_LINHA) && x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h)
      v = fmaxf(v, tfLuzA(f, i));
  }
  return v;
}
static inline void tfCenaDesenhar(const Folha *f, const TfCena *c, float x0, float y0, float a, float rol, int vivo, float hJan) {
  GfxRecorteAnt ant = { 0 };
  float dy = 0, base = 0, topo = 0;
  int i, dentro = 0;
  if (a <= 0.004f) return;
  float cheio = a;
  int casc = f->desliza && vivo && f->troca < 1 && !tfReduz();   // a pagina chega de cima para baixo
  if (vivo && !c->base) tfLuzes(f, 0, x0, y0, a);
  for (i = 0; i < c->n; i++) {
    const TfCmd *m = &c->c[i];
    int erg = -1;
    if (vivo && c->base && i == c->base) tfLuzes(f, 0, x0, y0, cheio);
    GfxRect r = { x0 + m->r.x, y0 + m->r.y - dy, m->r.w, m->r.h };
    if (casc) {
      float e = nv_chegada(f->troca * TF_CASCATA_MS - (float)nv_cascata_ms((int)(m->r.y / 110.0f)));
      a = cheio * e; if (m->t != TFC_ROLA) r.y += NV_MV_ENTRA_Y * (1 - e);
    }
    float k = GFX_TOK_A(m->cor) * m->a * a, tom[3] = { GFX_TOK_RGB(m->cor) };
    int vira = vivo && (m->t == TFC_TX || m->t == TFC_IC) && ((m->cor >> 8) == (NV_C_GLASS_FG >> 8) || m->cor == NV_C_OSK_FOCUS_INK);   // os claros apagados tambem viram tinta
    if (vira) {
      float ic = m->t == TFC_IC ? 0.5f : 0, u = modal21_tinta(tfClara(f, m->r.x + m->r.w * ic, m->r.y + m->r.h * ic));
      const float de[3] = { GFX_TOK_RGB(NV_C_GLASS_FG) }, ate[3] = { GFX_TOK_RGB(NV_C_OSK_FOCUS_INK) };
      vira = u != (m->cor == NV_C_OSK_FOCUS_INK ? 1.0f : 0.0f);
      if (vira) for (int q = 0; q < 3; q++) tom[q] = de[q] + (ate[q] - de[q]) * u;
    }
    if (dentro && m->t != TFC_ROLA_FIM && (r.y - 60 > base || r.y + r.h + 60 < topo)) continue;
    if (tfSobe(f) && vivo && i >= c->base && m->t < TFC_ALVO) {   // o que mora dentro do item sobe com ele
      float px = m->r.x + (m->t == TFC_TX ? 0 : m->r.w * 0.5f), py = m->r.y + (m->t == TFC_TX ? 0 : m->r.h * 0.5f);
      for (int q = 0; q < TF_LUZES; q++) { GfxRect b = f->luz[q].r;
        if (f->luz[q].v > 0 && f->luz[q].rola == dentro && px >= b.x && px <= b.x + b.w && py >= b.y && py <= b.y + b.h) erg = q; }
      if (erg >= 0) tfErguer(f, erg, x0, y0 - dy);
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
      case TFC_RET: tfCorR(r, m->raio, m->cor, m->a * a); break;
      case TFC_QR:
        celb_qr_desenhar_placa(c->s + m->s, r.x, r.y, r.w, 16, a);
        if (m->a < 1) gfx_cor(r, 16 / r.h, GFX_TOK_RGB(NV_C_SOLID_SHEET_BG), (1 - m->a) * a);   // apagado por cima: o QR sai em duas camadas
        break;
      case TFC_LIVRE: m->livre(r, m->p, m->a * a); break;
      case TFC_ALVO:
        if (!vivo || !ponteiro_ativo()) break;
        if (dentro) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, m->f1, m->f2, m->p, m->q);
        else ponteiro_alvo(r.x, r.y, r.w, r.h, m->f1, m->f2, m->p, m->q);
        break;
      case TFC_ROLA:
        dentro = 1; dy = rol; topo = r.y; base = r.y + fminf(r.h, y0 + hJan - r.y);
        ant = gfx_recorte_dentro(x0, topo, c->w, base - topo);
        if (vivo) tfLuzes(f, 1, x0, y0 - rol, a);
        break;
      case TFC_ROLA_FIM: if (dentro) gfx_recorte_voltar(ant); dentro = 0; dy = 0; break;
    }
    if (erg >= 0) gfx_sem_transformar();
  }
  if (dentro) gfx_recorte_voltar(ant);
}
// O relogio e o perfil acompanham o canto enquanto a capsula vira folha.
static inline void tfTopo(GfxRect r, float perg, float p, float a) {
  char hora[16] = "";
  float yc = rel_linha(r.y);
  if (a <= 0.004f) return;
  hora_tela_t(hora, sizeof hora, time(NULL));
  rel_desenhar(r.x + r.w - REL_PAD - 26 * perg * p, yc + 36 * perg * p, hora, a);
}
static inline void tfDesenhar(Folha *f) {
  const TfCena *c = tfCena(f), *v = &f->cena[f->at ^ 1];
  float e, esc, ca, dyN;
  GfxRect r;
  GfxRecorteAnt ant;
  int vivo, red = tfReduz();
  if (!tfVisivel(f) || !(e = tfEscala(f, c))) return;
  esc = gfx_escala();
  gfx_escala_sair(e);
  vivo = f->montou && f->p5.estado != M21_FECHANDO;
  if (vivo) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_LAYOUT_REAL_W / e, NV_LAYOUT_REAL_H / e, NULL, NULL, 0, 0);
  }
  if (f->piso != 2) modal21_p5_desenhar_fundo(&f->p5, 1);
  if (f->piso == 1) { if (gfx_piso_copiar()) f->pisoGer = gfx_piso_geracao(); else f->piso = 0; }
  r = f->p5.curRect;
  ca = f->p5.alfaConteudo;
  if (!f->semTopo) tfTopo(r, f->perg, f->p5.reduzida ? 1 : f->p5.p, f->p5.formaA);
  ant = modal21_p5_recorte_iniciar(&f->p5);
#define TF_X0(q) ((q)->pergunta ? r.x + (r.w - (q)->w) * 0.5f : r.x + r.w - (q)->w)
  { float k = f->troca, sai = anim_clamp(1 - k * 2.5f, 0, 1), entra = red ? k : anim_clamp(k * 1.7f - 0.6f, 0, 1);
    float x = c->pergunta ? 48 : TF_LADO, ty = c->pergunta ? 68 : 32;
    float vx = v->pergunta ? 48 : TF_LADO, vy = v->pergunta ? 68 : 32;
    int mesmo = c->pergunta == v->pergunta && !strcmp(c->s + c->tit, v->s + v->tit);
    dyN = red || k >= 1 ? 0 : (float)NV_MOTION_ENTER_DY * (1 - anim_suave(k));
    if (k < 1) {
      tfCenaDesenhar(f, v, TF_X0(v), r.y, ca * sai, f->rolAnt, 0, r.h);
      if (!mesmo) { TxtLinha t = txt_linha_corta_bruta(TXT_VOD_28B, v->s + v->tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, v->w - vx - 180); txt_desenhar_alpha(t, r.x + vx, r.y + vy - t.h * 0.5f, ca * sai); }
    }
    { TxtLinha t = txt_linha_corta_bruta(TXT_VOD_28B, c->s + c->tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, c->w - x - 180);
      if (c->s[c->tit]) txt_desenhar_alpha(t, r.x + x, r.y + ty - t.h * 0.5f, ca * (mesmo ? 1 : entra)); }
    tfCenaDesenhar(f, c, TF_X0(c), r.y + dyN, ca * (k < 1 ? entra : 1), f->rol, vivo, r.h);
  }
#undef TF_X0
  modal21_p5_recorte_encerrar(ant);
  gfx_escala_sair(esc);
}
// --- PAINEL: a mesma cena guardada, dentro de uma ilha da pagina e sem folha ------------
static inline void tfPainelPronto(Folha *f, float altura) {
  tfCena(f)->h = altura;
  if (!f->aberta) { f->aberta = 1; f->troca = 1; f->fOn = 0; f->rol = tfRolAlvo(tfCena(f), 0); }
}
static inline void tfPainelAtualizar(Folha *f, float dt) {
  int red = tfReduz();
  if (!f->aberta) return;
  f->troca = fminf(1, f->troca + dt * 1000.0f / (red ? (float)NV_MV_REDUZIDO_MS : f->desliza ? TF_CASCATA_MS : (float)NV_MOTION_SETTINGS_SCENE_MS));
  tfMoverFoco(f, dt, red);
}
static inline void tfPainelDesenhar(Folha *f, GfxRect r, float a, int vivo) {
  const TfCena *c = tfCena(f), *v = &f->cena[f->at ^ 1];
  float k = f->troca, entra = tfReduz() ? k : f->desliza ? 1 : anim_clamp(k * 1.7f - 0.6f, 0, 1), dy = tfReduz() || f->desliza || k >= 1 ? 0 : (float)NV_MOTION_ENTER_DY * (1 - anim_suave(k));
  GfxRecorteAnt ant;
  if (!f->aberta) return;
  ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  if (k < 1 && f->desliza && !tfReduz()) { float q = 1 - nv_partida(k * TF_CASCATA_MS); tfCenaDesenhar(f, v, r.x, r.y + NV_MV_SAI_Y * (1 - q), a * q, f->rolAnt, 0, r.h); }
  else if (k < 1) tfCenaDesenhar(f, v, r.x, r.y, a * anim_clamp(1 - k * 2.5f, 0, 1), f->rolAnt, 0, r.h);
  tfCenaDesenhar(f, c, r.x, r.y + dy, a * (k < 1 ? entra : 1), f->rol, vivo, r.h);
  gfx_recorte_voltar(ant);
}
// A cena do teclado aberto por teclado_apresentacao(TECLADO_FOLHA_TV).
void teclado_folha_montar(Folha *f, int id);
#endif
