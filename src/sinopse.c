#include "sinopse.h"
#include "ajustes.h"
#include "extras.h"
#include "tex_cache.h"
#include <stdlib.h>
#include "gfx.h"
#include "idioma.h"
#include "perfis.h"
#include "dethero.h"
#include "nv_tokens.h"
#include "tintafoco.h"
#include "plrui.h"
#include "ponteiro.h"
#include "layout.h"
#include "rolagemtoque.h"
#include "detail_troca.inc"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define NV_ESCALA_TELA
#include "escala.h"

static int corpoOriginal(TxtEstilo e) {
  switch (e) {
    case TXT_ILHA_APOIO: return 16;
    case TXT_AJ_ESTADO: return 18;
    case TXT_ILHA_SUB: return 19;
    case TXT_ILHA_TEXTO: return 20;
    case TXT_CAPTION: case TXT_HERO_SIN: return 22;
    case TXT_DET_META2: return 23;
    case TXT_DET_SIN: return 26;
    default: return 0;
  }
}
static int corpo(TxtEstilo original) {
  int n = corpoOriginal(original), tamanho = ajustes_sinopse_tamanho();
  if (!tamanho || !n) return n;
  if (original == TXT_HERO_SIN) return 24; // Integration: Grande is 24/32.
  return (n * 125 + 50) / 100;
}
TxtEstilo sinopse_estilo(TxtEstilo original) {
  if (!ajustes_sinopse_tamanho()) return original;
  switch (corpo(original)) {
    case 19: return TXT_SINOPSE_19;
    case 20: return TXT_SINOPSE_20;
    case 21: return TXT_SINOPSE_21;
    case 22: return TXT_SINOPSE_22;
    case 23: return TXT_SINOPSE_23;
    case 24: return TXT_SINOPSE_24;
    case 25: return TXT_SINOPSE_25;
    case 26: return TXT_SINOPSE_26;
    case 27: return TXT_SINOPSE_27;
    case 28: return TXT_SINOPSE_28;
    case 29: return TXT_SINOPSE_29;
    case 30: return TXT_SINOPSE_30;
    case 31: return TXT_SINOPSE_31;
    case 33: return TXT_SINOPSE_33;
    case 34: return TXT_SINOPSE_34;
    case 35: return TXT_SINOPSE_35;
    case 39: return TXT_SINOPSE_39;
    default: return original;
  }
}
float sinopse_entrelinha(TxtEstilo original, float leading) {
  int n = corpoOriginal(original);
  if (!ajustes_sinopse_tamanho()) return leading;
  if (original == TXT_HERO_SIN) return 32.0f;
  return n ? leading * (float)corpo(original) / (float)n : leading;
}
int sinopse_linhas(TxtEstilo original, float leading, int maxLinhas) {
  if (!ajustes_sinopse_tamanho() || original == TXT_HERO_SIN) return maxLinhas;
  float novo = sinopse_entrelinha(original, leading);
  int n = maxLinhas > 0 && novo > 0 ? (int)floorf((float)maxLinhas * leading / novo + .001f) : maxLinhas;
  return maxLinhas > 0 && n < 1 ? 1 : n;
}
float sinopse_bloco_corta(TxtEstilo original, const char *texto, int r, int g, int b,
                          float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  int linhas = sinopse_linhas(original, leading, maxLinhas);
  if (maxLinhas > 0 && linhas <= 0) return 0;
  return txt_bloco_corta(sinopse_estilo(original), texto, r, g, b, x, y, larg,
                         sinopse_entrelinha(original, leading), alpha, linhas);
}
float sinopse_bloco(TxtEstilo original, const char *texto, int r, int g, int b,
                    float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  if (!ajustes_sinopse_tamanho())
    return txt_bloco(original, texto, r, g, b, x, y, larg, leading, alpha, maxLinhas);
  return sinopse_bloco_corta(original, texto, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}

// Copy metadata at open: a late catalog refresh cannot replace the text under
// the reader or transfer it to another account/profile visit.
static struct {
  int aberta;
  uint64_t sessao;
  char titulo[160], *texto, data[40];
  int comentario, nota, curtidas, respostas, oculto, posicao, total;
  int spoiler0;              // spoiler original: "Spoilers · revelado" no rodape
  int util;                  // "Marcar como util" registrado nesta sessao
  int ficha;
  int frase;                 // leitor de frase (x22br): mesma base, outra folha
  char arte[512], credito[256], logo[512];
  char kicker[96], meta[192], credito1[256], credito2[384];
  float scroll, scrollV, destino, max, pagina, passo;
  Uint32 tick;
  float largura, escala;
  TxtFamilia familia;
  TxtEstilo estilo;
  int nLinhas;
  struct SinopseLinha { size_t inicio, n; } *linhas;
#ifdef NV_TOUCH_UI
  ToqueRolagem toque;
#endif
} leitor;
// O MOVIMENTO DO LEITOR. `ent`: a folha chega na mola da folha e sai mais rapido;
// `troca`: o conteudo quando a pagina vira com o leitor aberto; as bordas respondem
// a seta que nao tinha para onde ir. O texto fica guardado ate a saida terminar.
static struct {
  float ent, entV, troca, trocaV, dt;
  int saindo;
  unsigned quadro;
  AnimBorda x, y;
} mov;
void sinopse_fechar(void) {
  free(leitor.texto); free(leitor.linhas); memset(&leitor, 0, sizeof leitor);
  mov.saindo = 0;
}
// Fechada por quem le: sai de cena em vez de sumir. Sem relogio (testes), direto.
static void leitorSair(void) {
  if (anim_dt_quadro <= 0.0f || anim_quadro_id - mov.quadro > FOCO_VIVO_VAO) { sinopse_fechar(); return; }
  leitor.aberta = 0; mov.saindo = 1;
}
// Um passo por quadro. Devolve 0 quando nao ha mais nada a desenhar.
static int leitorPasso(void) {
  if (mov.quadro != anim_quadro_id || anim_dt_quadro <= 0.0f) {
    int parou = anim_quadro_id - mov.quadro > FOCO_VIVO_VAO;   // a tela saiu do ar no meio da saida
    mov.dt = anim_dt_quadro;
    if (mov.dt <= 0.0f) { mov.ent = mov.troca = leitor.aberta ? 1.0f : 0.0f; mov.entV = mov.trocaV = 0.0f; }
    else {
      mov.ent = cbFolha(&mov.entV, mov.ent, leitor.aberta && !mov.saindo, mov.dt);
      mov.troca = anim_politica_reduzida ? cbRampa(mov.troca, 1.0f, mov.dt, 1.0f)
                                         : mov_mola_assenta(&mov.trocaV, mov.troca, 1.0f, mov.dt, MOV_TEXTO);
    }
    if (mov.saindo && (parou || mov.ent <= 0.004f || !perfis_sessao_atual(leitor.sessao))) sinopse_fechar();
    anim_borda_passo(&mov.x, mov.dt, anim_politica_reduzida);
    anim_borda_passo(&mov.y, mov.dt, anim_politica_reduzida);
    mov.quadro = anim_quadro_id;
  }
  return leitor.aberta || mov.saindo;
}
// Depois do veu: a folha sobe NV_MOTION_ENTER_DY (o veu cobre a tela e fica parado).
static void leitorFolha(void) {
  float dy = anim_politica_reduzida ? 0.0f : (1.0f - mov.ent) * (float)(mov.saindo ? NV_MOTION_EXIT_DY : NV_MOTION_ENTER_DY);
  if (dy != 0.0f || mov.x.x != 0.0f) gfx_transformar_sobre(0, 0, 1, mov.x.x, dy);
}
// Depois da folha pintada: o que muda de uma pagina para a outra.
static void leitorConteudo(void) {
  if (mov.troca == 1.0f) return;
  gfx_opacidade_grupo *= anim_clamp(mov.troca, 0.0f, 1.0f);
  gfx_transformar_sobre(0, 0, 1, 0, cbTrocaDy(mov.troca));
}
// O texto corre na mola da rolagem do app.
static void leitorRola(float dt) {
  if (dt <= 0.0f && anim_dt_quadro <= 0.0f && !leitor.comentario) { leitor.scroll = leitor.destino; leitor.scrollV = 0.0f; return; }
  leitor.scroll = anim_mola2_reduzida(&leitor.scrollV, leitor.scroll, leitor.destino, dt, NV_MOLA2_SCROLL,
                                      ajustes_animacoes_reduzidas());
  if (fabsf(leitor.destino - leitor.scroll) < .1f && fabsf(leitor.scrollV) < 1.0f) { leitor.scroll = leitor.destino; leitor.scrollV = 0.0f; }
}
// A pagina vizinha que nao existe (detail.c pagina o leitor): so a folha cede.
void sinopse_ponta(int lado) { anim_borda_bater(&mov.x, (float)lado); }
int sinopse_comentario_aberto(void) { return sinopse_aberta() && leitor.comentario; }
int sinopse_aberta(void) {
  if (leitor.aberta && !perfis_sessao_atual(leitor.sessao)) sinopse_fechar();
  return leitor.aberta;
}
static void copiar(char *dst, size_t cap, const char *src) {
  size_t n = strlen(src);
  if (n >= cap) {
    n = cap - 1;
    while (n && ((unsigned char)src[n] & 0xc0) == 0x80) n--;
  }
  memcpy(dst, src, n); dst[n] = 0;
}
void sinopse_abrir(const char *titulo, const char *texto) {
  int pagina = leitor.aberta;   // virou a pagina: a folha fica, so o conteudo chega
  sinopse_fechar();
  if (!pagina) { mov.ent = mov.entV = 0.0f; mov.troca = 1.0f; mov.quadro = anim_quadro_id - 1u; }
  else mov.troca = 0.0f;
  mov.trocaV = 0.0f;
  if (!texto || !texto[0]) return;
  copiar(leitor.titulo, sizeof leitor.titulo, titulo ? titulo : "");
  leitor.texto = strdup(texto);
  if (!leitor.texto) return;
  leitor.sessao = perfis_sessao_geracao(); leitor.aberta = 1;
}
void sinopse_comentario(const char *autor, const char *texto, const char *data,
                        int nota, int curtidas, int respostas, int spoiler,
                        int posicao, int total) {
  sinopse_abrir(autor, texto);
  leitor.comentario = 1; leitor.nota = nota; leitor.curtidas = curtidas;
  leitor.respostas = respostas; leitor.oculto = spoiler; leitor.spoiler0 = spoiler;
  leitor.posicao = posicao; leitor.total = total;
  copiar(leitor.data, sizeof leitor.data, data ? data : "");
}
void sinopse_frase(const char *quem, const char *texto, const char *arte,
                   const char *credito, int posicao, int total) {
  sinopse_abrir(quem, texto);
  if (!leitor.aberta) return;
  leitor.frase = 1;
  leitor.posicao = posicao; leitor.total = total;
  copiar(leitor.arte, sizeof leitor.arte, arte ? arte : "");
  copiar(leitor.credito, sizeof leitor.credito, credito ? credito : "");
  leitor.logo[0] = 0;
}
void sinopse_frase_logo(const char *logo) {
  if (sinopse_frase_aberta()) copiar(leitor.logo, sizeof leitor.logo, logo ? logo : "");
}
int sinopse_frase_aberta(void) { return sinopse_aberta() && leitor.frase; }
#ifdef NV_SHOT_HOOKS
int sinopse_shot_comentario(int *oculto) {
  *oculto = leitor.oculto;
  return sinopse_comentario_aberto() ? leitor.posicao : 0;
}
int sinopse_shot_frase(void) {
  return sinopse_frase_aberta() ? leitor.posicao : 0;
}
int sinopse_shot_util(void) {
  return sinopse_comentario_aberto() ? leitor.util : -1;
}
#endif
void sinopse_abrir_ficha(const char *kicker, const char *titulo, const char *meta,
                         const char *texto, const char *credito1, const char *credito2) {
  sinopse_abrir(titulo, texto);
  if (!leitor.aberta) return;
  leitor.ficha = 1;
  copiar(leitor.kicker, sizeof leitor.kicker, kicker ? kicker : "");
  copiar(leitor.meta, sizeof leitor.meta, meta ? meta : "");
  copiar(leitor.credito1, sizeof leitor.credito1, credito1 ? credito1 : "");
  copiar(leitor.credito2, sizeof leitor.credito2, credito2 ? credito2 : "");
}
int sinopse_ficha_aberta(void) { return sinopse_aberta() && leitor.ficha; }
static void fecharPonteiro(int a, int b) { (void)a; (void)b; if (leitor.aberta) leitorSair(); }
static void revelarPonteiro(int a, int b) {
  (void)a; (void)b;
  if (sinopse_comentario_aberto() && leitor.oculto) { leitor.oculto=0; mov.troca = mov.trocaV = 0.0f; }
}
// C-05: "Marcar como util" alterna a marca do comentario revelado. O feed nao
// traz id de comentario para curtir na origem: a marca vale para esta leitura.
static void utilPonteiro(int a, int b) {
  (void)a; (void)b;
  if (sinopse_comentario_aberto() && leitor.spoiler0 && !leitor.oculto) leitor.util = !leitor.util;
}
#ifdef NV_TOUCH_UI
static int rolar(const PonteiroRolagem *e) { return sinopse_aberta() && toquerol_evento(&leitor.toque, e); }
#endif
static int sinopseTv(void);
void sinopse_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!sinopse_aberta() || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  // Esq/Dir no leitor de frase e paginacao, consumida por detail.c — aqui as
  // setas nao rolam nada (a frase cabe inteira no painel).
  if (leitor.frase && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) return;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      ((!leitor.comentario || leitor.frase) && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    leitorSair(); return;
  }
  if (leitor.comentario && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    if (e->key.repeat) return;
    if (leitor.oculto) revelarPonteiro(0,0);
    else if (leitor.spoiler0 && sinopseTv()) utilPonteiro(0,0);
    else leitorSair();
    return;
  }
  if (leitor.oculto) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toquerol_limpar(&leitor.toque);
#endif
  // Na TV todo leitor desliza ate o alvo; no toque a sinopse segue direta, porque
  // ali quem manda em `scroll` e o dedo.
  const int desliza = leitor.comentario || (sinopseTv() && anim_dt_quadro > 0.0f);
  float anterior = leitor.scroll, alvo = desliza ? leitor.destino : leitor.scroll;
  if (desliza) leitor.scroll = leitor.destino;
  if (k == SDLK_UP) leitor.scroll -= leitor.passo;
  else if (k == SDLK_DOWN) leitor.scroll += leitor.passo;
  else if (k == SDLK_PAGEUP) leitor.scroll -= leitor.pagina;
  else if (k == SDLK_PAGEDOWN) leitor.scroll += leitor.pagina;
  else if (k == SDLK_HOME) leitor.scroll = 0;
  else if (k == SDLK_END) leitor.scroll = leitor.max;
  if (leitor.scroll < 0) leitor.scroll = 0;
  if (leitor.scroll > leitor.max) leitor.scroll = leitor.max;
  if (leitor.scroll == alvo && !e->key.repeat && (k == SDLK_UP || k == SDLK_DOWN))
    anim_borda_bater(&mov.y, k == SDLK_DOWN ? 1.0f : -1.0f);
  leitor.destino = leitor.scroll;
  if (desliza) leitor.scroll = anterior;
}

// Complete UTF-8 wrapping, including a word longer than the viewport. Work in
// codepoints rather than cutting bytes or dropping the rest of a long token.
// The same pass measures and draws, so rotation/font changes cannot leave an
// unreachable tail. Metadata is already bounded by the catalog's own limits.
static size_t proximo(const char *p) {
  size_t n = 1;
  while (p[n] && ((unsigned char)p[n] & 0xc0) == 0x80) n++;
  return n;
}
static float textoCompleto(TxtEstilo estilo, float x, float y, float w, float lead, int desenhar) {
  char linha[2048];
  int i;
  if (!leitor.nLinhas || leitor.largura != w || leitor.estilo != estilo || leitor.escala != gfx_escala() || leitor.familia != txt_fonte_interface()) {
    const char *p = leitor.texto;
    size_t bytes = strlen(p);
    struct SinopseLinha *linhas = realloc(leitor.linhas, (bytes + 1) * sizeof *linhas);
    if (!linhas) return 0;
    leitor.linhas = linhas;
    leitor.nLinhas = 0; leitor.largura = w; leitor.estilo = estilo;
    leitor.escala = gfx_escala(); leitor.familia = txt_fonte_interface();
    while (*p) {
      size_t n = 0, quebra = 0;
      const char *inicio;
      while (*p == ' ' || *p == '\r') p++;
      if (!*p) break;
      inicio = p;
      while (*p && *p != '\n') {
        size_t k = proximo(p);
        if (n + k >= sizeof linha) break;
        memcpy(linha + n, p, k); linha[n + k] = 0;
        if (n && txt_largura(estilo, linha) > w) break;
        if (*p == ' ') quebra = n;
        n += k; p += k;
      }
      if (*p && *p != '\n' && quebra) { n = quebra; p = inicio + quebra; }
      i = leitor.nLinhas++;
      leitor.linhas[i].inicio = (size_t)(inicio - leitor.texto);
      leitor.linhas[i].n = n;
      if (*p == '\n') p++;
      // The minimum sheet width accommodates ordinary glyphs. In case of a
      // malformed/wider glyph, still advance and keep drawing inside scissor.
      if (p == inicio && *p) p += proximo(p);
    }
  }
  int primeira = lead > 0 ? (int)fmaxf(0, floorf(leitor.scroll / lead) - 1) : 0;
  int ultima = lead > 0 ? (int)ceilf((leitor.scroll + leitor.pagina) / lead) + 1 : leitor.nLinhas;
  if (ultima > leitor.nLinhas) ultima = leitor.nLinhas;
  if (desenhar) for (i = primeira; i < ultima; i++) {
    float top = (float)i * lead;
    size_t n = leitor.linhas[i].n;
    if (top + lead < leitor.scroll - mov.y.x || top > leitor.scroll + leitor.pagina - mov.y.x) continue;
    memcpy(linha, leitor.texto + leitor.linhas[i].inicio, n); linha[n] = 0;
    txt_desenhar_alpha(leitor.ficha ? txt_linha_bruta(estilo, linha, GFX_TOK_BYTES(NV_C_GLASS_FG), 255)
                                    : txt_linha(estilo, linha, 243, 242, 239, 255),
                       x, y + top - leitor.scroll + mov.y.x, 1);
  }
  return (float)leitor.nLinhas * lead;
}

// ---- leitores da TV (Fluxo 02 · Lote 4) ------------------------------------
//
// RIO4h/DbUQb (comentario) e x22br (frase): o painel e um so, centrado, com o
// veu da pagina atras. A paginacao "n / total" fica na base a direita, entre
// as setas — Esq/Dir trocam de pagina (detail.c reabre o leitor na vizinha).
static int sinopseTv(void) {
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) return 0;
#endif
  return !layout_desktop_ativo();
}
// "1,284" / "1.284": o separador de milhar segue o locale (virgula no ingles,
// ponto nas demais latinas). Numeros menores saem sem separador.
static void milhar(char *dst, size_t n, int v) {
  char num[24];
  snprintf(num, sizeof num, "%d", v);
  size_t len = strlen(num);
  if (len <= 3) { snprintf(dst, n, "%s", num); return; }
  char sep = !strcmp(idioma_iso(ajustes_idioma()), "en") ? ',' : '.';
  size_t o = 0, grupos = (len - 1) / 3, primeiro = len - grupos * 3;
  for (size_t i = 0; i < len && o + 2 < n; i++) {
    if (i && (i - primeiro) % 3 == 0 && o + 2 < n) dst[o++] = sep;
    dst[o++] = num[i];
  }
  dst[o] = 0;
}
// a contagem "← 2 / 1,284 →" na base do painel, a direita. Retorna a faixa.
static void paginacaoDesenhar(float xBase, float yBase, float larg, float a) {
  char totalTxt[24], contagem[64];
  milhar(totalTxt, sizeof totalTxt, leitor.total);
  snprintf(contagem, sizeof contagem, "%d / %s", leitor.posicao, totalTxt);
  TxtLinha pos = txt_linha_bruta(txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_S_WEIGHT),
                                 contagem, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float cx = xBase + larg - 24.0f - 18.0f - 12.0f - pos.w - 12.0f - 18.0f;
  float cy = yBase + 4.0f;
  gfx_icone((GfxRect){ cx, cy - 1, 18, 18 }, "aj_arrow-left",
            GFX_TOK_RGB(NV_C_GLASS_FG), (leitor.posicao > 1 ? 1.0f : 0.3f) * a);
  gfx_icone((GfxRect){ xBase + larg - 24.0f - 18.0f, cy - 1, 18, 18 }, "aj_arrow-right",
            GFX_TOK_RGB(NV_C_GLASS_FG), (leitor.posicao < leitor.total ? 1.0f : 0.3f) * a);
  txt_desenhar_alpha(pos, xBase + larg - 24.0f - 18.0f - 12.0f - pos.w, yBase, a);
  // A dica no rodape da TELA ("2 of 1,284"), centrada, como no desenho.
  char dica[64];
  milhar(totalTxt, sizeof totalTxt, leitor.total);
  snprintf(dica, sizeof dica, i18n("%d de %s"), leitor.posicao, totalTxt);
  TxtLinha d = txt_linha_bruta(txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
                               dica, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(d, (NV_TELA_W - d.w) * 0.5f, NV_TELA_H - 60.0f, 0.38f * a);
}
// O chip "Back" + a palavra "Close" no canto superior direito do painel. Os
// dois fecham (na TV nao ha camada intermediaria entre os dois gestos).
static float cabecalhoAcoes(float x, float y, float a) {
  TxtLinha back = txt_linha_bruta(txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_LABEL_S_WEIGHT),
                                  i18n("Voltar"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  TxtLinha close = txt_linha_bruta(txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_LABEL_S_WEIGHT),
                                   i18n("Fechar"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float bw = back.w + 40.0f;
  GfxRect chip = { x - bw - close.w - 30.0f, y, bw, 40.0f };
  gfx_cor(chip, 0.5f, GFX_TOK_RGBA(NV_C_GLASS_CHIP));
  txt_desenhar_alpha(back, chip.x + 20.0f, chip.y + (chip.h - back.h) * 0.5f, a);
  txt_desenhar_alpha(close, x - close.w, y + (40.0f - close.h) * 0.5f, 0.88f * a);
  ponteiro_alvo(chip.x, chip.y, chip.w + 30.0f + close.w, chip.h, NULL, fecharPonteiro, 0, 0);
  return 40.0f;
}
// A pilula de acento do rodape (Revelar comentario / Marcar como util), com o
// brilho do acento — e o alvo de foco do leitor de spoiler (uChfo).
static void pilulaAcento(GfxRect r, const char *icone, const char *rotulo, float a, PonteiroFn ativar) {
  float cr, cg, cb;
  unsigned tinta = tintafoco(NV_C_GLASS_FG);
  ajustes_acento(&cr, &cg, &cb);
  if (ativar) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ativar, 0, 0);
  // E o unico alvo da folha, sempre em foco: so afunda no OK.
  static const char pilulaViva;
  GfxTransforma antes = gfx_item_ini(r, foco_vivo_escala(&pilulaViva, 0, 1, 1.0f));
  brilhofoco(r, r.h / 2.0f, 10, NV_BLUR_SURFACE, a);
  gfx_cor(r, 0.5f, cr, cg, cb, a);
  TxtLinha t = txt_linha_bruta(txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_S_WEIGHT),
                               rotulo, GFX_TOK_BYTES(tinta), 255);
  float conteudo = 22.0f + 14.0f + t.w;
  float xi = r.x + (r.w - conteudo) * 0.5f;
  gfx_icone((GfxRect){ xi, r.y + (r.h - 22.0f) * 0.5f, 22.0f, 22.0f }, icone,
            GFX_TOK_RGB(tinta), a);
  txt_desenhar_alpha(t, xi + 22.0f + 14.0f, r.y + (r.h - t.h) * 0.5f, a);
  gfx_transforma_por(antes);
}
static void comentarioTvDesenhar(void) {
  ESCALA_INI();
  float w = 1120.0f, h = 620.0f, pad = 60.0f;
  float x = (NV_TELA_W - w) * 0.5f, y = (NV_TELA_H - h) * 0.5f;
  GfxRect folha = { x, y, w, h };
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, fecharPonteiro, 0, 0);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.8f);
  leitorFolha();
  gfx_cor(folha, 28.0f / fminf(w, h), 0.082f, 0.094f, 0.118f, 1);
  gfx_anel(folha, 28.0f / fminf(w, h), 1, 1, 1, 1, 0.10f);
  ponteiro_alvo(folha.x, folha.y, folha.w, folha.h, NULL, NULL, 0, 0);
  float cx = x + pad, cw = w - 2.0f * pad;
  // CABECALHO: o papel da folha a esquerda; Back/Close a direita.
  txt_desenhar_alpha(txt_linha_bruta(txt_papel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT),
      i18n("Comentário da comunidade"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255), cx, y + 44.0f, 1);
  cabecalhoAcoes(x + w - pad, y + 44.0f, 1);
  leitorConteudo();
  // AUTOR: avatar redondo com a inicial, o nome forte e a data embaixo; a nota
  // em acento no canto direito da fileira.
  GfxRect avatar = { cx, y + 160.0f, 56.0f, 56.0f };
  gfx_cor(avatar, 0.5f, GFX_TOK_RGBA(NV_C_GLASS_CHIP));
  char inicial[8] = "";
  size_t ini = leitor.titulo[0] ? proximo(leitor.titulo) : 0;
  if (ini < sizeof inicial) memcpy(inicial, leitor.titulo, ini);
  TxtLinha il = txt_linha_bruta(txt_papel(NV_TXT_TITLE_SIZE, 500), inicial,
                                GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(il, avatar.x + (avatar.w - il.w) * 0.5f, avatar.y + (avatar.h - il.h) * 0.5f, 0.9f);
  txt_desenhar_alpha(txt_linha_corta_bruta(txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_S_WEIGHT),
      leitor.titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw - 300.0f), cx + 82.0f, y + 162.0f, 1);
  txt_desenhar_alpha(txt_linha_corta_bruta(txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
      leitor.data, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, cw - 300.0f), cx + 82.0f, y + 196.0f,
      GFX_TOK_A(NV_C_GLASS_FG_66));
  if (leitor.nota > 0) {
    // C-01..C-05: a nota do leitor e em $gold (a cor da estrela das notas),
    // nao na cor de acento da interface.
    float cr = ((NV_C_GOLD >> 24) & 0xff) / 255.0f;
    float cg = ((NV_C_GOLD >> 16) & 0xff) / 255.0f;
    float cb = ((NV_C_GOLD >> 8) & 0xff) / 255.0f;
    int ri = (int)(cr * 255.0f + 0.5f), gi = (int)(cg * 255.0f + 0.5f), bi = (int)(cb * 255.0f + 0.5f);
    char nota[24];
    snprintf(nota, sizeof nota, "%d / 10", leitor.nota);
    TxtLinha nt = txt_linha_bruta(txt_papel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT), nota, ri, gi, bi, 255);
    txt_desenhar_alpha(nt, x + w - pad - nt.w, y + 168.0f, 1);
  }
  // CORPO: o texto inteiro (revelado) ou a chamada de spoiler com a pilula.
  GfxRect corpo = { cx, y + 300.0f, cw, 220.0f };
  if (leitor.spoiler0 && !leitor.oculto) {
    // C-05 (uChfo): com o spoiler revelado a tarja "Spoilers · revelado" e a
    // pilula "Marcar como útil" dividem a faixa de baixo. O corpo sobe e o
    // recorte cabe a tarja com folga: 3 linhas cheias em repouso e o resto
    // rola, sem colidir com a tarja, a pilula ou a paginacao. O retangulo de
    // 220 segue servindo aos comentarios comuns (C-01/C-02).
    corpo.y = y + 232.0f;
    corpo.h = 160.0f;
  }
  if (leitor.oculto) {
    txt_desenhar_alpha(txt_linha_bruta(txt_papel(34, 700), i18n("Este comentário contém spoilers."),
        GFX_TOK_BYTES(NV_C_GLASS_FG), 255), cx, y + 300.0f, 1);
    txt_desenhar_alpha(txt_linha_corta_bruta(txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT),
        i18n("Revele este comentário quando estiver pronto."), GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, cw),
        cx, y + 370.0f, GFX_TOK_A(NV_C_GLASS_FG_66));
    TxtLinha rot = txt_linha_bruta(txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_S_WEIGHT),
                                   i18n("Revelar comentário"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    pilulaAcento((GfxRect){ cx, y + h - 96.0f - 64.0f, 22.0f + 14.0f + rot.w + 56.0f, 64.0f },
                 "aj_eye", i18n("Revelar comentário"), 1, revelarPonteiro);
  } else {
    float lead = 52.0f;
    leitor.pagina = corpo.h; leitor.passo = lead;
    Uint32 now = SDL_GetTicks();
    float dt = leitor.tick ? fminf((now - leitor.tick) * .001f, .08f) : 0;
    leitor.tick = now;
    leitorRola(dt);
    leitor.max = fmaxf(0, textoCompleto(txt_papel(34, 400), corpo.x, corpo.y, corpo.w, lead, 0) - corpo.h);
    leitor.destino = fmaxf(0, fminf(leitor.max, leitor.destino));
    leitor.scroll = fmaxf(0, fminf(leitor.max, leitor.scroll));
    gfx_recorte(corpo.x, corpo.y, corpo.w, corpo.h);
    textoCompleto(txt_papel(34, 400), corpo.x, corpo.y, corpo.w, lead, 1);
    gfx_sem_recorte();
    if (leitor.spoiler0) {
      txt_desenhar_alpha(txt_linha_bruta(txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
          i18n("Spoilers · revelado"), GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255),
          cx, y + h - 190.0f, GFX_TOK_A(NV_C_GLASS_FG_66));
      TxtLinha rot = txt_linha_bruta(txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_S_WEIGHT),
                                     i18n("Marcar como útil"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      pilulaAcento((GfxRect){ cx, y + h - 96.0f - 64.0f, 22.0f + 14.0f + rot.w + 56.0f, 64.0f },
                   leitor.util ? "aj_check" : "aj_thumbs-up", i18n("Marcar como útil"), 1, utilPonteiro);
    } else {
      char curt[48];
      snprintf(curt, sizeof curt, i18n("%d curtidas"), leitor.curtidas);
      gfx_icone((GfxRect){ cx, y + h - 96.0f - 22.0f, 22.0f, 22.0f }, "aj_thumbs-up",
                GFX_TOK_RGB(NV_C_GLASS_FG_62), GFX_TOK_A(NV_C_GLASS_FG_62));
      txt_desenhar_alpha(txt_linha_bruta(txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT),
          curt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255), cx + 34.0f, y + h - 96.0f - 22.0f, 0.92f);
    }
  }
  paginacaoDesenhar(cx, y + h - 96.0f - 18.0f, cw, 1);
  ESCALA_FIM();
}
// x22br: a arte do titulo cobre a lateral esquerda do painel (capa em cover,
// credito embaixo); a frase ocupa a parte direita com as aspas em acento.
static void fraseTvDesenhar(void) {
  ESCALA_INI();
  float w = 1520.0f, h = 820.0f, pad = 60.0f;
  float x = (NV_TELA_W - w) * 0.5f, y = (NV_TELA_H - h) * 0.5f;
  GfxRect folha = { x, y, w, h };
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, fecharPonteiro, 0, 0);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.82f);
  leitorFolha();
  gfx_cor(folha, 30.0f / fminf(w, h), 0.075f, 0.086f, 0.11f, 1);
  ponteiro_alvo(folha.x, folha.y, folha.w, folha.h, NULL, NULL, 0, 0);
  // ARTE A ESQUERDA: cover na faixa de 540, com veu de base e o credito.
  float aw = 540.0f;
  GfxRect arte = { x, y, aw, h };
  GLuint tex = leitor.arte[0] ? tex_obter(leitor.arte) : 0;
  if (tex) {
    gfx_recorte(arte.x, arte.y, arte.w, arte.h);
    gfx_arte_cover(arte, tex, tex_aspecto(leitor.arte), 0, 0, 1);
    gfx_cor((GfxRect){ arte.x, arte.y + arte.h - 220.0f, arte.w, 220.0f }, 0, 0, 0, 0, 0.5f);
    // x22br: o wordmark do titulo senta na base da lateral, com o credito
    // (ator · personagem) logo abaixo dele.
    if (leitor.logo[0]) {
      GLuint lt = tex_obter_logo_larg(leitor.logo, 320.0f);
      if (lt) {
        float asp = tex_aspecto(leitor.logo);
        if (asp <= 0.0f) asp = 2.5f;
        float lw = fminf(300.0f, arte.w - 120.0f), lh = lw / asp;
        gfx_logo((GfxRect){ arte.x + (arte.w - lw) * 0.5f, arte.y + arte.h - 160.0f - lh, lw, lh }, lt, 1);
      }
    }
    gfx_sem_recorte();
  } else gfx_cor(arte, 0, 0.051f, 0.059f, 0.075f, 1);
  if (leitor.credito[0]) {
    TxtLinha cr = txt_linha_corta_bruta(txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT),
        leitor.credito, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, arte.w - 60.0f);
    txt_desenhar_alpha(cr, arte.x + (arte.w - cr.w) * 0.5f, arte.y + arte.h - 84.0f, 0.92f);
  }
  // PAINEL DIREITO: "Memorable quotes", Back/Close, aspas, frase e personagem.
  float px = x + aw, pw = w - aw;
  float cx = px + pad, cw = pw - 2.0f * pad;
  txt_desenhar_alpha(txt_linha_bruta(txt_papel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT),
      i18n("Frases memoráveis"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255), cx, y + 56.0f, 1);
  cabecalhoAcoes(x + w - pad, y + 52.0f, 1);
  leitorConteudo();   // a arte e a mesma de uma frase a outra
  { // C-03 (x22br): as aspas da frase sao douradas (a mesma cor da nota do
    // leitor), nao na cor de acento da interface.
    float cr = ((NV_C_GOLD >> 24) & 0xff) / 255.0f;
    float cg = ((NV_C_GOLD >> 16) & 0xff) / 255.0f;
    float cb = ((NV_C_GOLD >> 8) & 0xff) / 255.0f;
    gfx_icone((GfxRect){ cx, y + 220.0f, 48.0f, 48.0f }, "aj_quote", cr, cg, cb, 1);
  }
  // A frase ocupa o centro do painel: bloco em 44/400, no maximo 4 linhas.
  GfxRect corpo = { cx, y + 320.0f, cw, 240.0f };
  float hFrase = txt_bloco_corta_bruto(txt_papel(44, 400), leitor.texto ? leitor.texto : "", 243, 242, 239,
                  corpo.x, corpo.y, corpo.w, 60.0f, 1, 4);
  // x22br: o personagem senta logo depois do ultimo glifo da frase (medido),
  // nao num y fixo — frases de 1 linha nao deixam um buraco de 3 linhas.
  if (leitor.titulo[0])
    txt_desenhar_alpha(txt_linha_bruta(txt_papel(NV_TXT_LABEL_SIZE, 500), leitor.titulo,
        GFX_TOK_BYTES(NV_C_GLASS_FG), 255), cx, corpo.y + hFrase + 30.0f, 1);
  paginacaoDesenhar(cx, y + h - 96.0f, cw, 1);
  ESCALA_FIM();
}
// ---- ficha (NjJ50) ---------------------------------------------------------
#define SF_X          120.0f   // a coluna do hero
#define SF_Y          170.0f
#define SF_W          880.0f
#define SF_LEAD       1.4f     // entrelinha do texto (corpo * 1,4)
#define SF_PISO       1032.0f  // nada passa daqui (margem de base da TV), em 1080
#define SF_CREDITO_LINHAS 2
static void fichaDesenhar(void) {
  const float pad = (float)NV_SP_COLUMNS, gap = (float)NV_SP_ITEMS, in = SF_W - 2.0f * pad;
  const float lead = (float)NV_TXT_BODY_L_SIZE * SF_LEAD;
  TxtEstilo estilo = txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT);
  float fixo, altura, vista, hC1, hC2, hDica = dethero_dica_altura(), y, x;
  GfxRect painel, texto, dica;
  // Mede o que nao rola: kicker, titulo, meta, divisor, creditos e dicas.
  hC1 = leitor.credito1[0] ? dethero_linha(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88,
                                           0, 0, in, leitor.credito1, 0.0f) : 0.0f;
  hC2 = dethero_paragrafo(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88, 0, 0, in,
                          1.2109375f, leitor.credito2, SF_CREDITO_LINHAS, 0.0f);
  fixo = dethero_kicker(0, 0, leitor.kicker, 0.0f) + gap +
         dethero_linha(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT, NV_C_GLASS_FG, 0, 0, in, leitor.titulo, 0.0f) + gap +
         (leitor.meta[0] ? dethero_linha(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88, 0, 0, in,
                                         leitor.meta, 0.0f) + gap : 0.0f) +
         gap + (float)NV_BORDER_FLOW00_HAIRLINE + gap +
         (hC1 > 0.0f ? hC1 + gap : 0.0f) + (hC2 > 0.0f ? hC2 + gap : 0.0f) + hDica;
  altura = textoCompleto(estilo, 0, 0, in, lead, 0);
  // A ficha desenha na camada do detalhe (escala de texto): o piso acompanha
  // a base da tela ativa.
  vista = SF_PISO + (NV_LAYOUT_REAL_H / gfx_escala() - NV_TELA_BASE_H) - SF_Y - 2.0f * pad - fixo;
  if (vista < lead) vista = lead;
  if (altura < vista) vista = altura;
  leitor.pagina = vista; leitor.passo = lead;
  leitor.max = fmaxf(0, altura - vista);
  if (sinopseTv()) leitorRola(mov.dt);
  leitor.destino = fmaxf(0, fminf(leitor.max, leitor.destino));
  leitor.scroll = fmaxf(0, fminf(leitor.max, leitor.scroll));
  painel = (GfxRect){ SF_X, SF_Y, SF_W, 2.0f * pad + fixo + vista };
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_LAYOUT_REAL_W / gfx_escala(), NV_LAYOUT_REAL_H / gfx_escala(), NULL, fecharPonteiro, 0, 0);
  ponteiro_alvo(painel.x, painel.y, painel.w, painel.h, NULL, NULL, 0, 0);
  dethero_veu_modal(1.0f);
  leitorFolha();
  dethero_painel(painel, 1.0f);
  x = painel.x + pad; y = painel.y + pad;
  y += dethero_kicker(x, y, leitor.kicker, 1.0f) + gap;
  y += dethero_linha(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT, NV_C_GLASS_FG, x, y, in, leitor.titulo, 1.0f) + gap;
  if (leitor.meta[0])
    y += dethero_linha(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88, x, y, in, leitor.meta, 1.0f) + gap;
  texto = (GfxRect){ x, y, in, vista };
  gfx_recorte(texto.x, texto.y, texto.w, texto.h);
  textoCompleto(estilo, texto.x, texto.y, texto.w, lead, 1);
  gfx_sem_recorte();
  y += vista + gap;
  gfx_cor((GfxRect){ x, y, in, (float)NV_BORDER_FLOW00_HAIRLINE }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
          GFX_TOK_A(NV_C_GLASS_DIVIDER));
  y += (float)NV_BORDER_FLOW00_HAIRLINE + gap;
  if (hC1 > 0.0f)
    y += dethero_linha(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88, x, y, in, leitor.credito1, 1.0f) + gap;
  if (hC2 > 0.0f) {
    dethero_paragrafo(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, NV_C_GLASS_FG_88, x, y, in, 1.2109375f,
                      leitor.credito2, SF_CREDITO_LINHAS, 1.0f);
    y += hC2 + gap;
  }
  dica.x = x; dica.y = y; dica.h = hDica;
  dica.w = dethero_dica(x, y, i18n("Voltar"), DETHERO_TECLA_TEXTO, i18n("Fechar"), 1.0f);
  ponteiro_alvo(dica.x, dica.y, dica.w, dica.h, NULL, fecharPonteiro, 0, 0);
  x += dica.w + gap;
  dethero_dica(x, y, NULL, DETHERO_SETAS_CIMA, i18n("Rolar"), 1.0f);
#ifdef NV_TOUCH_UI
  toquerol_vincular(&leitor.toque, texto, gfx_escala(), 0, leitor.max, 1, &leitor.scroll);
  ponteiro_rolagem(rolar);
#endif
}

static void leitorDesenhar(void);
void sinopse_desenhar(void) {
  (void)sinopse_aberta();   // outra conta ou perfil: fecha aqui
  if (!leitorPasso()) return;
  const GfxTransforma antes = gfx_transforma_ler();
  const float grupo = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= anim_clamp(mov.ent, 0.0f, 1.0f);
  leitorDesenhar();
  gfx_opacidade_grupo = grupo;
  gfx_transforma_por(antes);
}
static void leitorDesenhar(void) {
  float w, h, pad, x, y, lead, altura;
  GfxRect folha, texto, fechar, toqueFechar;
  TxtLinha cab, titulo, botao;
  TxtEstilo estilo = sinopse_estilo(TXT_DET_SIN);
  if (leitor.ficha) { fichaDesenhar(); return; }
  if (leitor.frase) { fraseTvDesenhar(); return; }
  // Fluxo 02 (Lote 4, RIO4h/DbUQb): na TV o leitor de comentario usa a
  // composicao propria — painel unico com "Community comment", a nota em
  // acento no canto e a paginacao na base. Fora da TV segue a folha de sempre.
  if (leitor.comentario && sinopseTv()) { comentarioTvDesenhar(); return; }
  ESCALA_INI();
  w = fminf(1100, NV_TELA_W - 48);
  h = leitor.comentario ? fminf(860, NV_TELA_H - 96) : NV_TELA_H - 48;
  pad = fminf(40, w * .06f); x = (NV_TELA_W - w) * .5f; y = (NV_TELA_H - h) * .5f;
  folha = (GfxRect){ x, y, w, h };
  cab = txt_linha_corta(TXT_AJ_INSP, leitor.comentario ? leitor.titulo : i18n("Ler sinopse"), 243, 242, 239, 255, w - 2 * pad - (leitor.comentario ? 240 : 0));
  titulo = txt_linha_corta(TXT_ILHA_SUB, leitor.comentario ? leitor.data : leitor.titulo, 243, 242, 239, 255, w - 2 * pad);
  botao = txt_linha_corta(TXT_PG_ROTULO, i18n("Fechar"), 243, 242, 239, 255, w - 2 * pad - 40);
  { float visualH = fmaxf(56, botao.h + 24), alvoH = visualH;
#ifdef NV_TOUCH_UI
    // The Mobile canvas normalizes the short edge to1080. Reserve48dp on a
    // 360dp phone, independently of UI zoom, without covering scrollable text.
    if (layout_modo_mobile()) alvoH = fmaxf(alvoH, 144.0f / gfx_escala());
#endif
    toqueFechar = (GfxRect){ x + pad, y + h - pad - alvoH, w - 2 * pad, alvoH };
    fechar = toqueFechar; fechar.y += (alvoH - visualH) * .5f; fechar.h = visualH;
  }
  texto = (GfxRect){ x + pad, y + pad + cab.h + 8 + titulo.h + 24, w - 2 * pad - 12, 0 };
  texto.h = toqueFechar.y - 24 - texto.y;
  if (texto.h < 1) texto.h = 1;
  lead = sinopse_entrelinha(TXT_DET_SIN, 40);
  leitor.pagina = texto.h; leitor.passo = lead;
  if (leitor.comentario) {
    texto.y = y + pad + 112; texto.h = toqueFechar.y - 48 - texto.y;
    Uint32 now = SDL_GetTicks();
    float dt = leitor.tick ? fminf((now - leitor.tick) * .001f, .08f) : 0;
    leitor.tick = now;
    leitorRola(dt);
  } else if (sinopseTv()) leitorRola(mov.dt);
  altura = leitor.oculto ? 0 : textoCompleto(estilo, texto.x, texto.y, texto.w, lead, 0);
  leitor.max = fmaxf(0, altura - texto.h);
  leitor.destino = fmaxf(0, fminf(leitor.max, leitor.destino));
  leitor.scroll = fmaxf(0, fminf(leitor.max, leitor.scroll));
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  GfxRect fundo = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (leitor.comentario) {
    gfx_cor(fundo, 0, GFX_TOK_RGBA(NV_C_GLASS_BG));
    leitorFolha();
    gfx_cor(folha, 28 / fminf(w, h), .082f, .094f, .118f, 1);
    gfx_anel(folha, 28 / fminf(w, h), 1, 1, 1, 1, .10f);
    GfxRect avatar = {x + pad, y + pad, 64, 64};
    gfx_cor(avatar, .5f, .20f, .25f, .32f, 1);
    char inicial[8] = "";
    size_t n = leitor.titulo[0] ? proximo(leitor.titulo) : 0;
    if (n < sizeof inicial) memcpy(inicial, leitor.titulo, n);
    TxtLinha ini = txt_linha(TXT_ILHA_NOME, inicial, 243, 242, 239, 255);
    txt_desenhar_alpha(ini, avatar.x + (64 - ini.w) * .5f, avatar.y + (64 - ini.h) * .5f, 1);
    txt_desenhar_alpha(cab, x + pad + 84, y + pad, 1);
    txt_desenhar_alpha(titulo, x + pad + 84, y + pad + cab.h + 8, .65f);
    GLuint marca = tex_obter(extras_caminho_marca_nome("trakt_wordmark"));
    if (marca) gfx_rect((GfxRect){x + w - pad - 104, y + pad + 8, 104, 32}, marca, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, 1);
    else txt_desenhar_alpha(txt_linha(TXT_ILHA_NOME, "Trakt", 243, 242, 239, 255), x + w - pad - 84, y + pad + 8, 1);
    char stats[128], counter[32];
    snprintf(stats, sizeof stats, i18n("%d curtidas · %d respostas"), leitor.curtidas, leitor.respostas);
    txt_desenhar_alpha(txt_linha(TXT_ILHA_SUB, stats, 170, 179, 195, 255), texto.x, texto.y + texto.h + 12, 1);
    if (leitor.nota > 0) {
      gfx_icone((GfxRect){texto.x + texto.w - 112, texto.y + texto.h + 13, 24, 24}, "aj_heart", .9f, .45f, .5f, 1);
      snprintf(counter, sizeof counter, "%d/10", leitor.nota);
      txt_desenhar_alpha(txt_linha(TXT_ILHA_NOME, counter, 243, 242, 239, 255), texto.x + texto.w - 76, texto.y + texto.h + 10, 1);
    }
    snprintf(counter, sizeof counter, "%d / %d", leitor.posicao, leitor.total);
    TxtLinha pos = txt_linha(TXT_ILHA_SUB, counter, 170, 179, 195, 255);
    txt_desenhar_alpha(pos, x + w - pad - pos.w, y + pad + 62, 1);
  } else {
    gfx_cor(fundo, 0, 0, 0, 0, .65f);
    leitorFolha();
    plrui_material(folha, 28, 1, 1);
    txt_desenhar_alpha(cab, x + pad, y + pad, 1);
    txt_desenhar_alpha(titulo, x + pad, y + pad + cab.h + 8, .65f);
  }
  if (leitor.oculto) {
    TxtLinha aviso = txt_linha_corta_bruta(estilo, i18n("O texto contém detalhes da história."),
                                          GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, texto.w);
    TxtLinha acao = txt_linha_corta_bruta(TXT_PG_ROTULO, i18n("Revelar spoiler"),
                                         GFX_TOK_BYTES(NV_C_GLASS_FG), 255, texto.w - 2 * NV_SP_BLOCKS);
    float largura = acao.w + 2 * NV_SP_BLOCKS;
    GfxRect revelar = { texto.x + (texto.w - largura) * .5f, texto.y + (texto.h - fechar.h) * .5f,
                        largura, fechar.h };
    txt_desenhar_alpha(aviso, texto.x + (texto.w - aviso.w) * .5f,
                       revelar.y - NV_SP_ITEMS - aviso.h, GFX_TOK_A(NV_C_GLASS_FG_88));
    plrui_linha_foco(revelar, NV_R_TILE, 1);
    txt_desenhar_alpha(acao, revelar.x + NV_SP_BLOCKS, revelar.y + (revelar.h - acao.h) * .5f, 1);
    ponteiro_alvo(revelar.x, revelar.y - (toqueFechar.h - revelar.h) * .5f, revelar.w, toqueFechar.h,
                  NULL, revelarPonteiro, 0, 0);
  } else {
    gfx_recorte(texto.x, texto.y, texto.w, texto.h);
    textoCompleto(estilo, texto.x, texto.y, texto.w, lead, 1);
    gfx_sem_recorte();
  }
  if (leitor.max > 0) {
    float bh = fmaxf(20, texto.h * texto.h / altura);
    gfx_cor((GfxRect){ x + w - pad - 4, texto.y + (texto.h - bh) * leitor.scroll / leitor.max, 4, bh }, .5f, 1, 1, 1, .4f);
  }
  if (leitor.oculto)
    gfx_cor(fechar, NV_R_TILE / fechar.h, GFX_TOK_RGBA(NV_C_GLASS_CHIP));
  else plrui_linha_foco(fechar, NV_R_TILE, 1);
  txt_desenhar_alpha(botao, fechar.x + (fechar.w - botao.w) * .5f, fechar.y + (fechar.h - botao.h) * .5f,
                     leitor.oculto ? GFX_TOK_A(NV_C_GLASS_FG_66) : 1);
  ponteiro_alvo(toqueFechar.x, toqueFechar.y, toqueFechar.w, toqueFechar.h, NULL, fecharPonteiro, 0, 0);
#ifdef NV_TOUCH_UI
  toquerol_vincular(&leitor.toque, texto, gfx_escala(), 0, leitor.max, 1, &leitor.scroll);
  ponteiro_rolagem(rolar);
#endif
  ESCALA_FIM();
}
