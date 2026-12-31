// A lista "O que os amigos acharam". Ver amigostitulo_ui.h.
#include "amigostitulo_ui.h"
#include "svdesenho.h"
#include "recomenda.h"
#include "socialvis.h"
#include "plrui.h"
#include "text.h"
#include "gfx.h"
#include "layout.h"
#include "anim.h"
#include "ajustes.h"
#include "idioma.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#define NV_ESCALA_TELA_ATIVA   // desenhado dentro da camada de quem chama (escala.h)
#include "escala.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

// A FOLHA mora a direita, como as outras folhas da pagina (fontes, episodios):
// a arte do titulo continua visivel a esquerda e a pessoa sabe onde esta.
#define AMTUI_W      820.0f
#define AMTUI_MARGEM  48.0f
#define AMTUI_PAD     40.0f
#define AMTUI_TOPO   150.0f   // primeira linha (abaixo do titulo da folha)
#define AMTUI_LIN_H  128.0f
#define AMTUI_REV_H  168.0f
#define AMTUI_AV      72.0f
#define AMTUI_MAX     28

typedef struct {
  AmigoTit am;
  RecResenha rv;
  int temAmigo, temResenha;
} AmtuiLinha;

static AmigosTitulo lista;
static AmtuiLinha linhas[AMTUI_MAX];
static int nLinhas;
static int spoilerVisivel[AMTUI_MAX];
static int aberta, foco, ultT, ultE;
static char titulo[160];
static float rolagem, rolagemVel, entrada;
static Uint32 ultimoQuadro;
#ifdef NV_TOUCH_UI
static ToqueRolagem toque;
static int toqueRolar(const PonteiroRolagem *e) {
  int r = toquerol_evento(&toque, e);
  if (r && e->fase == PONT_ROL_INICIO) rolagemVel = 0.0f;
  return r;
}
#endif

static float alturaLinha(int i) {
  return (i >= 0 && i < nLinhas && linhas[i].temResenha) ? AMTUI_REV_H : AMTUI_LIN_H;
}

static void amtuiMesclarResenhas(void) {
  RecResenha revs[20];
  int i, r, nr;
  nLinhas = 0;
  for (i = 0; i < lista.n && nLinhas < AMTUI_MAX; i++) {
    memset(&linhas[nLinhas], 0, sizeof linhas[0]);
    linhas[nLinhas].am = lista.a[i];
    linhas[nLinhas].temAmigo = 1;
    nLinhas++;
  }
  nr = lista.imdb[0] ? recomenda_resenhas(lista.imdb, revs, 20) : 0;
  for (r = 0; r < nr; r++) {
    int achou = -1;
    for (i = 0; i < nLinhas; i++) {
      if (linhas[i].am.id[0] && !strcmp(linhas[i].am.id, revs[r].pessoaId)) {
        achou = i;
        break;
      }
    }
    if (achou >= 0) {
      linhas[achou].temResenha = 1;
      linhas[achou].rv = revs[r];
    } else if (nLinhas < AMTUI_MAX) {
      AmtuiLinha *ln = &linhas[nLinhas++];
      memset(ln, 0, sizeof *ln);
      snprintf(ln->am.id, sizeof ln->am.id, "%s", revs[r].pessoaId);
      snprintf(ln->am.nome, sizeof ln->am.nome, "%s", revs[r].pessoaNome);
      snprintf(ln->am.avatar, sizeof ln->am.avatar, "%s", revs[r].pessoaAvatar);
      ln->am.reacao = SV_REAC_NADA;
      ln->am.nota = revs[r].nota10 * 10;
      ln->am.quando = revs[r].atualizado;
      ln->temResenha = 1;
      ln->rv = revs[r];
    }
  }
  if (foco >= nLinhas) foco = nLinhas > 0 ? nLinhas - 1 : 0;
}

void amtui_abrir(const AmigosTitulo *t, int t2, int e2, const char *tit) {
  if (!t || (t->n <= 0 && !t->imdb[0])) return;
  lista = *t;
  ultT = t2; ultE = e2;
  snprintf(titulo, sizeof titulo, "%s", tit ? tit : "");
  memset(spoilerVisivel, 0, sizeof spoilerVisivel);
  foco = 0;
  if (lista.imdb[0]) recomenda_resenhas_pedir(lista.imdb);
  amtuiMesclarResenhas();
  if (nLinhas <= 0) { aberta = 0; return; }
  aberta = 1;
  rolagem = rolagemVel = 0.0f;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toque);
#endif
  entrada = 0.0f; ultimoQuadro = 0;
}

int  amtui_aberta(void) { return aberta; }
void amtui_fechar(void) {
  aberta = 0;
  memset(spoilerVisivel, 0, sizeof spoilerVisivel);
}

// PONTEIRO (#99). A linha sob o cursor vira o foco (a MESMA variavel das
// setas). O clique revela/oculta spoiler quando ha veu, senao fecha a folha.
static void ponteiroLinha(int i, int b) {
  (void)b;
  if (!aberta || i < 0 || i >= nLinhas) return;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toque);
#endif
  foco = i;
}
static void ponteiroAtivar(int i, int b) {
  ponteiroLinha(i, b);
  if (!aberta || i < 0 || i >= nLinhas) return;
  if (linhas[i].temResenha && linhas[i].rv.spoiler) {
    spoilerVisivel[i] = !spoilerVisivel[i];
    return;
  }
  amtui_fechar();
}
int amtui_teste_foco(void) { return aberta ? foco : -1; }

void amtui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberta || !e || e->type != SDL_KEYDOWN) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) {
    if (toquerol_livre(&toque) && nLinhas > 0) {
      float y = rolagem + toque.regiao.h * 0.35f, acc = 0.0f;
      int i;
      foco = nLinhas - 1;
      for (i = 0; i < nLinhas; i++) {
        acc += alturaLinha(i);
        if (acc >= y) { foco = i; break; }
      }
    }
    toquerol_limpar(&toque);
  }
#endif
  k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    amtui_fechar();
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (foco >= 0 && foco < nLinhas && linhas[foco].temResenha && linhas[foco].rv.spoiler) {
      spoilerVisivel[foco] = !spoilerVisivel[foco];
      return;
    }
    if (k != SDLK_SPACE) amtui_fechar();
    return;
  }
  if (k == SDLK_DOWN && foco + 1 < nLinhas) foco++;
  else if (k == SDLK_UP && foco > 0) foco--;
}

static void juntarTags(int mask, char *dst, size_t tam) {
  int bit, n = 0;
  dst[0] = 0;
  for (bit = 0; bit < 15 && n < 3; bit++) {
    const char *tn;
    size_t k;
    if (!(mask & (1 << bit))) continue;
    tn = socialvis_tag_nome(bit);
    if (!tn || !tn[0]) continue;
    k = strlen(dst);
    snprintf(dst + k, tam - k, "%s%s", n > 0 ? " \xc2\xb7 " : "", tn);
    n++;
  }
}

void amtui_desenhar(Uint32 agora) {
  float dt, a, x, y0, h, areaH, alvo, maxY, acc, curY;
  long long agoraS = (long long)time(NULL);
  int i;
  if (!aberta) return;
  amtuiMesclarResenhas();
  dt = ultimoQuadro ? (float)(Uint32)(agora - ultimoQuadro) * 0.001f : 0.0f;
  if (dt > 0.08f) dt = 0.08f;
  ultimoQuadro = agora;
  entrada = ajustes_animacoes_reduzidas() ? 1.0f : entrada + (1.0f - entrada) * (1.0f - expf(-dt * 14.0f));
  if (entrada > 0.995f) entrada = 1.0f;
  a = entrada;

  // O veu escurece a pagina: a folha e modal.
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f * a);
  h = NV_TELA_H - 2.0f * AMTUI_MARGEM;
  x = NV_TELA_W - AMTUI_MARGEM - AMTUI_W + (1.0f - a) * 60.0f;
  y0 = AMTUI_MARGEM;
  plrui_material((GfxRect){ x, y0, AMTUI_W, h }, 36.0f, 1, a);

  { TxtLinha k = txt_linha_corta(TXT_ILHA_SEG, titulo, 243, 242, 239, 255, AMTUI_W - 2 * AMTUI_PAD);
    TxtLinha t = txt_linha(TXT_ILHA_TITULO, i18n("O que os amigos acharam"), 243, 242, 239, 255);
    txt_desenhar_alpha(k, x + AMTUI_PAD, y0 + 34.0f, a * 0.5f);
    txt_desenhar_alpha(t, x + AMTUI_PAD, y0 + 34.0f + k.h + 6.0f, a); }

  areaH = h - AMTUI_TOPO - 24.0f;
  acc = 0.0f;
  alvo = 0.0f;
  for (i = 0; i < nLinhas; i++) {
    acc += alturaLinha(i);
    if (i == foco) alvo = acc - areaH;
  }
  maxY = acc - areaH;
  if (alvo < 0.0f) alvo = 0.0f;
  if (maxY < 0.0f) maxY = 0.0f;
  if (alvo > maxY) alvo = maxY;
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toque, (GfxRect){ x, y0 + AMTUI_TOPO, AMTUI_W, areaH }, gfx_escala(), 0.0f, maxY, 1, &rolagem);
  ponteiro_rolagem(toqueRolar);
  if (!toquerol_livre(&toque))
#endif
    rolagem = ajustes_animacoes_reduzidas() ? alvo : anim_mola2(&rolagemVel, rolagem, alvo, dt, NV_MOLA2_SCROLL);

  gfx_recorte(x, y0 + AMTUI_TOPO, AMTUI_W, areaH + 12.0f);
  curY = 0.0f;
  for (i = 0; i < nLinhas; i++) {
    const AmtuiLinha *ln = &linhas[i];
    const AmigoTit *am = &ln->am;
    float lh = alturaLinha(i);
    float ly = y0 + AMTUI_TOPO + curY - rolagem;
    float tx = x + AMTUI_PAD + AMTUI_AV + 24.0f, tw = x + AMTUI_W - AMTUI_PAD - tx;
    char st[240] = "", extra[240] = "", notaTxt[32] = "", tagTxt[128] = "";
    TxtLinha lNome, lEst, ls, le;
    float bloco, ty, nomeMaxW = tw;
    curY += lh;
    if (ly + lh < y0 + AMTUI_TOPO - 4.0f || ly > y0 + h) continue;
    if (a >= 1.0f)
      ponteiro_alvo_faixa(x + 16.0f, ly + 4.0f, AMTUI_W - 32.0f, lh - 8.0f,
                          y0 + AMTUI_TOPO, y0 + AMTUI_TOPO + areaH + 12.0f,
                          ponteiroLinha, ponteiroAtivar, i, 0);
    if (i == foco)
      plrui_linha_foco((GfxRect){ x + 16.0f, ly + 4.0f, AMTUI_W - 32.0f, lh - 8.0f }, 24.0f, a);
    svd_avatar((GfxRect){ x + AMTUI_PAD, ly + (lh - AMTUI_AV) * 0.5f, AMTUI_AV, AMTUI_AV },
               am->avatar, am->nome, am->id, a);
    if (am->agora)
      svd_ponto_vivo(x + AMTUI_PAD + AMTUI_AV - 9.0f, ly + (lh + AMTUI_AV) * 0.5f - 9.0f,
                     16.0f, 3.0f, a, agora);
    if (ln->temAmigo) {
      amigostitulo_frase_amigo(am, ultT, ultE, agoraS, st, sizeof st, extra, sizeof extra);
      if (!st[0] && extra[0]) { snprintf(st, sizeof st, "%s", extra); extra[0] = 0; }
    } else if (ln->temResenha) {
      socialvis_quando(ln->rv.atualizado, st, sizeof st);
    }
    lEst.w = lEst.h = 0;
    if (ln->temResenha && ln->rv.nota10 > 0) {
      socialvis_nota_texto(ln->rv.nota10, notaTxt, sizeof notaTxt);
      lEst = txt_linha_bruta(TXT_ILHA_SEG, notaTxt, 243, 207, 133, 255);
      nomeMaxW = tw - (float)lEst.w - 16.0f;
    }
    if (ln->temResenha && ln->rv.tags) {
      juntarTags(ln->rv.tags, tagTxt, sizeof tagTxt);
      if (tagTxt[0]) {
        size_t sk = strlen(st);
        snprintf(st + sk, sizeof st - sk, "%s%s", sk ? " \xc2\xb7 " : "", tagTxt);
      }
    }
    lNome = txt_linha_corta(TXT_ILHA_NOME, am->nome, 243, 242, 239, 255, nomeMaxW);
    ls = txt_linha_corta_bruta(TXT_ILHA_SUB, st, 243, 242, 239, 255, tw);
    if (ln->temResenha && ln->rv.spoiler && !spoilerVisivel[i]) {
      le.w = 0;
      le.h = 34;
    } else if (ln->temResenha && ln->rv.texto[0]) {
      char lin3[560];
      if (ln->rv.spoiler) snprintf(lin3, sizeof lin3, "%s  (%s)", ln->rv.texto, i18n("OK oculta"));
      else snprintf(lin3, sizeof lin3, "%s", ln->rv.texto);
      le = txt_linha_corta_bruta(TXT_ILHA_HORA, lin3, 214, 213, 218, 255, tw);
    } else {
      le = txt_linha_corta(TXT_ILHA_HORA, extra, 243, 242, 239, 255, tw);
    }
    bloco = (float)lNome.h + (st[0] ? 6.0f + (float)ls.h : 0.0f) + (le.h > 0 ? 8.0f + (float)le.h : 0.0f);
    ty = ly + (lh - bloco) * 0.5f;
    txt_desenhar_alpha(lNome, tx, ty, a);
    if (lEst.w > 0) txt_desenhar_alpha(lEst, tx + tw - (float)lEst.w, ty + 2.0f, a);
    ty += (float)lNome.h + 6.0f;
    if (st[0]) {
      txt_desenhar_alpha(ls, tx, ty, a * (i == foco ? 0.9f : 0.72f));
      ty += (float)ls.h + 6.0f;
    }
    if (ln->temResenha && ln->rv.spoiler && !spoilerVisivel[i]) {
      TxtLinha lsp = txt_linha(TXT_ILHA_HORA, "Contém spoiler · pressione OK para mostrar",
                               230, 206, 156, 255);
      float sw = (float)lsp.w + 46.0f;
      GfxRect sr = { tx, ty, sw < tw ? sw : tw, 32.0f };
      plrui_material_plano(sr, 16.0f, a);
      gfx_icone((GfxRect){ sr.x + 12.0f, sr.y + 8.0f, 16.0f, 16.0f }, "aj_eye", 0.92f, 0.82f, 0.60f, a);
      txt_desenhar_alpha(lsp, sr.x + 34.0f, sr.y + (sr.h - (float)lsp.h) * 0.5f, a);
    } else if (le.w > 0) {
      txt_desenhar_alpha(le, tx, ty, a * (ln->temResenha ? 0.90f : (i == foco ? 0.7f : 0.5f)));
    }
  }
  gfx_sem_recorte();
  if (lista.total > nLinhas) {
    char b[48];
    TxtLinha l;
    snprintf(b, sizeof b, "+%d", lista.total - nLinhas);
    l = txt_linha(TXT_ILHA_HORA, b, 243, 242, 239, 255);
    txt_desenhar_alpha(l, x + AMTUI_W - AMTUI_PAD - l.w, y0 + 40.0f, a * 0.5f);
  }
}
