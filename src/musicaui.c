#include "musicaui.h"
#include "catalogo.h"
#include "anim.h"
#include "focovivo.h"
#include "video.h"
#include "player.h"
#include "trailer.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "corviva.h"
#include "qrtex.h"
#include "idioma.h"
#include "ajustes.h"
#include "teclavoltar.h"
#include "nv_tokens.h"
#include "extras.h"
#include "detail_troca.inc"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static struct {
  MusAlbum a;
  MusPrevia p;
  char imdb[16], titulo[128], qrUrl[512];
  int aberta, embutida, temp, ano, foco, guardado, suporta, pendente, som, erro, volumePronto;
  Uint32 entrada, mudou, toast, agora;
  unsigned previaPedido;
  int atualizada, retentou, indisponivel[MUS_FAIXAS_MAX];
  GLuint qr;
  int rolo;             // primeira faixa a vista
  float rolY, rolYV;    // onde a lista esta (em faixas): corre, nao troca de pagina
  // Cinema B: pausa da previa embutida, QR no lugar da capa, foco do modal.
  int pausado, qrMostra, cbAcao;
  int temporadas[CAT_TEMP_MAX], nTemp, pedTemp, semTemp;
  Uint32 mudouTemp;
  Uint32 pausadoEm;
  float qrT;
} ui;

static void parar(void);
static int roloAlvo(int r);
static int estiloCb;   // Cinema B: modal CB-12/13 (quem abre liga depois de musicaui_abrir)
static GfxRect origem;
static float abertura, aberturaVel;
static Uint32 aberturaTick;
void musicaui_origem(GfxRect r) { origem=r; }
int musicaui_visivel(void) { return ui.aberta || abertura>.001f; }
static void voltar(void) { parar(); ui.aberta=0; }

static int suportePrevia = -1;

static int consultarSuporte(void) {
#if defined(NV_MUSICA_SHOT)
  return 1;
#elif defined(NV_TIZEN3_LITE) || \
    ((defined(__APPLE__) || defined(NV_LINUX_DESKTOP)) && (!defined(NV_DESKTOP_MPV) || defined(NV_DESKTOP_UI)))
  return 0;   // sem mpv (ou no app de desktop) nao ha previa; no preview de TV com mpv ha
#else
  return video_iniciar_auto();
#endif
}
void musicaui_preparar_previa(void) {
  if (suportePrevia < 0) suportePrevia = consultarSuporte();
}
int musicaui_previa_disponivel(void) { return suportePrevia > 0; }

static int suporta(void) {
  // Uma ação explícita pode tentar novamente após uma falha do backend.
  if (suportePrevia <= 0) suportePrevia = consultarSuporte();
  return suportePrevia;
}
static int ocupado(void) { return player_aberto() || player_retido() || player_mini_ativo(); }
static void parar(void) {
  if (ui.p.ativa && !ui.pendente && !ocupado()) { video_parar(); video_volume(ui.som ? 100 : 0); }
  mus_previa_parar(&ui.p); ui.pendente = 0; ui.previaPedido = 0; ui.pausado = 0;
  if (ui.foco == 4) ui.foco = ui.suporta ? 1 : 3;
}
void musicaui_fechar(void) {
  parar(); ui.aberta = ui.embutida = 0; abertura=aberturaVel=0; trailer_bloquear_musica(0);
  if (ui.qr) { gfx_tex_esquecer(ui.qr); glDeleteTextures(1, &ui.qr); ui.qr = 0; }
}
int musicaui_aberta(void) { return ui.aberta; }
void musicaui_abrir(const MusAlbum *a, const char *imdb, const char *titulo, int ano, int temp) {
  // CB-12: a previa que toca na secao Musica continua no modal, na mesma faixa.
  int segue = ui.embutida && ui.p.ativa && ui.temp == temp && !strcmp(ui.imdb, imdb);
  if (segue) {
    static __typeof__(ui) antes;
    antes = ui;
    memset(&ui, 0, sizeof ui);
    ui.p = antes.p; ui.pendente = antes.pendente; ui.previaPedido = antes.previaPedido;
    ui.pausado = antes.pausado; ui.pausadoEm = antes.pausadoEm; ui.volumePronto = antes.volumePronto;
    abertura = aberturaVel = 0; estiloCb = 0;
  } else { musicaui_fechar(); memset(&ui, 0, sizeof ui); estiloCb = 0; }
  ui.a = *a; ui.aberta = 1; ui.ano = ano; ui.temp = temp;
  trailer_bloquear_musica(1);
  snprintf(ui.imdb, sizeof ui.imdb, "%s", imdb);
  snprintf(ui.titulo, sizeof ui.titulo, "%s", titulo);
  ui.guardado = mus_guardado(imdb, temp); ui.suporta = suporta();
  int tem = 0;
  for (int i = 0; i < a->n; i++) tem |= a->faixa[i].previa[0] != 0;
  ui.suporta &= tem; ui.foco = ui.suporta ? 1 : 3;
  ui.entrada = ui.mudou = SDL_GetTicks(); aberturaTick=ui.entrada;
  ui.rolY = (float)(ui.rolo = roloAlvo(0));
  ui.som = trailer_aberto() ? trailer_com_som() : 1;
  // Retained main playback owns the backend; closing a trailer is safe only otherwise.
  if (!ocupado()) trailer_fechar();
  mus_url_celular(ui.qrUrl, sizeof ui.qrUrl, imdb, titulo, ano, temp);
  // The worker resolves canonical metadata from IMDb; keep long/CJK titles
  // within the existing QR version-6 capacity without changing identity.
  if (strlen(ui.qrUrl) > 134) mus_url_celular(ui.qrUrl, sizeof ui.qrUrl, imdb, ".", ano, temp);
  if (ui.qrUrl[0]) qr_textura(&ui.qr, ui.qrUrl);
}
static void tocar(int faixa, int shuffle) {
  if (!ui.suporta) return;
  if (faixa < -1 || faixa >= ui.a.n || (faixa >= 0 && !ui.a.faixa[faixa].previa[0])) return;
  // A previa em curso ja e nossa: parar o backend aqui libera a troca de
  // faixa; ui.pendente espera a parada assincrona antes de abrir a proxima URL.
  int propria = ui.p.ativa;
  if (propria) { video_parar(); video_volume(ui.som ? 100 : 0); }
  else if (ocupado() || (!trailer_aberto() && video_ativo())) { ui.erro = 1; ui.toast = SDL_GetTicks(); return; }
  if (trailer_aberto()) { ui.som = trailer_com_som(); trailer_fechar(); }
  int k = mus_previa_iniciar(&ui.p, &ui.a, faixa, shuffle, SDL_GetTicks(), SDL_GetTicks(), 0);
  if (k >= 0) { ui.atualizada = ui.retentou = 0; ui.indisponivel[k] = 0; ui.pendente = 1; ui.pausado = 0; ui.mudou = SDL_GetTicks(); ui.foco = 5 + k; }
}
int musicaui_previa_faixa(const MusAlbum *a, const char *imdb, int temp, int faixa) {
  if (faixa<0 || faixa>=a->n || !a->faixa[faixa].previa[0]) return 0;
  if (ui.embutida && ui.temp == temp && !strcmp(ui.imdb,imdb) && ui.p.faixa == faixa) {
    musicaui_fechar();
    return 1;
  }
  if (!suporta()) return 0;
  musicaui_fechar(); memset(&ui,0,sizeof ui);
  ui.a=*a; ui.temp=temp; ui.suporta=1; ui.som=1;
  snprintf(ui.imdb,sizeof ui.imdb,"%s",imdb);
  tocar(faixa,0);
  ui.embutida=ui.p.ativa;
  if (ui.embutida) trailer_bloquear_musica(1);
  return ui.embutida;
}

void musicaui_previa_sair(void) { if (ui.embutida) musicaui_fechar(); }

int musicaui_previa_em_curso(const char *imdb, int temp, int faixa) {
  return ui.embutida && ui.p.ativa && !ui.pendente && ui.temp==temp && ui.p.faixa==faixa &&
         !strcmp(ui.imdb,imdb) && video_tocando();
}

// ---- Cinema B (CB-11 a CB-13) ----------------------------------------------
// Na secao Musica a previa embutida segue pelo album a partir de `faixa`
// (A seguir), e Pausar segura a faixa em vez de parar.
void musicaui_estilo_cb(int sim) {
  estiloCb = sim;
  if (sim && ui.qrUrl[0]) {   // CB-13: a placa do QR em $glass-fg
    Qr q;
    if (qr_gerar(&q, ui.qrUrl)) qr_textura_q_cor(&ui.qr, &q, 0, NV_C_GLASS_FG >> 8);
  }
}
int musicaui_previa_album(const MusAlbum *a, const char *imdb, int temp, int faixa) {
  int i;
  if (faixa < 0 || faixa >= a->n || !suporta()) return 0;
  musicaui_fechar(); memset(&ui, 0, sizeof ui);
  ui.a = *a; ui.temp = temp; ui.suporta = 1; ui.som = 1;
  snprintf(ui.imdb, sizeof ui.imdb, "%s", imdb);
  tocar(-1, 0);
  if (!ui.p.ativa) return 0;
  for (i = 0; i < ui.p.n && ui.p.ordem[i] < faixa; i++) {}
  if (i >= ui.p.n) { parar(); return 0; }
  ui.p.pos = i; ui.p.faixa = ui.p.ordem[i];
  ui.embutida = 1;
  trailer_bloquear_musica(1);
  return 1;
}
int musicaui_previa_atual(void) { return ui.embutida && ui.p.ativa ? ui.p.faixa : -1; }
int musicaui_previa_pausada(void) { return ui.embutida && ui.p.ativa && ui.pausado; }
double musicaui_previa_pos(void) { return ui.p.ativa && !ui.pendente ? video_pos() : 0.0; }
void musicaui_previa_pausar(int sim) {
  if (!ui.p.ativa || ui.pendente || sim == ui.pausado) return;
  video_pausar(sim);
  if (sim) ui.pausadoEm = SDL_GetTicks();
  else ui.p.desde += SDL_GetTicks() - ui.pausadoEm;
  ui.pausado = sim;
}
// Abre o modal ja com o QR do album no lugar da capa (Ouca no Apple Music
// sem app da TV: CB-13).
void musicaui_mostrar_qr(void) { if (ui.aberta) { ui.qrMostra = 1; ui.cbAcao = 3; ui.foco = 3; } }

// Campo de cor da capa desfocada, ja composto sobre `base` (opaco): a camada
// "capa do album desfocada" do Pencil (rect com blur) feita numa textura de
// baixa resolucao — o filtro linear da o desfoque, e os cantos arredondados
// de quem desenha nao vazam. `campo` e a area coberta (px); `brilho` o rect
// da capa (px, no mesmo sistema), `sigma` a borda gaussiana, `alfa` a
// opacidade da camada. `veuModal` aplica os dois veus do modal (CB-12).
static float erfAprox(float x) {
  float t = 1.0f / (1.0f + 0.3275911f * fabsf(x));
  float y = 1.0f - (((((1.061405429f * t - 1.453152027f) * t) + 1.421413741f) * t - 0.284496736f) * t + 0.254829592f) * t * expf(-x * x);
  return x < 0 ? -y : y;
}
static float bordaGauss(float p, float a, float b, float sigma) {
  float k = 1.0f / (sigma * 1.41421356f);
  return 0.5f * (erfAprox((p - a) * k) - erfAprox((p - b) * k));
}
GLuint musicaui_campo(int vaga, const char *capa, GfxRect campo, GfxRect brilho, float sigma, float alfa,
                      unsigned base, int veuModal) {
  enum { CW = 96, CH = 54 };
  static char chave[2][600];
  static GLuint tex[2];
  char k[600];
  unsigned char px[16 * 16 * 4];
  static unsigned char out[CW * CH * 4];
  int x, y, c;
  if (vaga < 0 || vaga > 1 || !capa || !capa[0]) return 0;
  snprintf(k, sizeof k, "%s|%.0f,%.0f,%.0f,%.0f|%.0f,%.0f,%.0f,%.0f|%d", capa, campo.x, campo.y, campo.w, campo.h,
           brilho.x, brilho.y, brilho.w, brilho.h, veuModal);
  if (tex[vaga] && !strcmp(k, chave[vaga])) return tex[vaga];
  if (!tex_cores(capa, px)) return tex[vaga] && !strcmp(k, chave[vaga]) ? tex[vaga] : 0;
  // O desfoque de 70 da prancha sobre a capa de 1200 da ~0,93 celula da grade:
  // sem ele as celulas apareciam como manchas.
  { static const float g[5] = { 0.043f, 0.241f, 0.432f, 0.241f, 0.043f };
    float t[16 * 16 * 3];
    int i, j, d;
    for (j = 0; j < 16; j++) for (i = 0; i < 16; i++) for (c = 0; c < 3; c++) {
      float s = 0;
      for (d = -2; d <= 2; d++) { int q = i + d < 0 ? 0 : i + d > 15 ? 15 : i + d; s += g[d + 2] * px[(j * 16 + q) * 4 + c]; }
      t[(j * 16 + i) * 3 + c] = s;
    }
    for (j = 0; j < 16; j++) for (i = 0; i < 16; i++) for (c = 0; c < 3; c++) {
      float s = 0;
      for (d = -2; d <= 2; d++) { int q = j + d < 0 ? 0 : j + d > 15 ? 15 : j + d; s += g[d + 2] * t[(q * 16 + i) * 3 + c]; }
      px[(j * 16 + i) * 4 + c] = (unsigned char)(s + 0.5f);
    } }
  for (y = 0; y < CH; y++) for (x = 0; x < CW; x++) {
    float sx = campo.x + (x + 0.5f) * campo.w / CW, sy = campo.y + (y + 0.5f) * campo.h / CH;
    float w = alfa * bordaGauss(sx, brilho.x, brilho.x + brilho.w, sigma) * bordaGauss(sy, brilho.y, brilho.y + brilho.h, sigma);
    // A capa amostrada (bilinear nos 16 x 16) no ponto, presa a borda.
    float u = (sx - brilho.x) / brilho.w * 16.0f - 0.5f, v = (sy - brilho.y) / brilho.h * 16.0f - 0.5f;
    int u0, v0, u1, v1; float fu, fv;
    if (u < 0) u = 0; if (u > 15) u = 15; if (v < 0) v = 0; if (v > 15) v = 15;
    u0 = (int)u; v0 = (int)v; u1 = u0 < 15 ? u0 + 1 : 15; v1 = v0 < 15 ? v0 + 1 : 15; fu = u - u0; fv = v - v0;
    for (c = 0; c < 3; c++) {
      float a00 = px[(v0 * 16 + u0) * 4 + c], a01 = px[(v0 * 16 + u1) * 4 + c];
      float a10 = px[(v1 * 16 + u0) * 4 + c], a11 = px[(v1 * 16 + u1) * 4 + c];
      float cor = (a00 * (1 - fu) + a01 * fu) * (1 - fv) + (a10 * (1 - fu) + a11 * fu) * fv;
      float b = (float)((base >> (24 - 8 * c)) & 0xFF);
      float r = b + (cor - b) * w;
      if (veuModal) {
        // grad270: aberto em 0, glass-bg de 0,58 a 1; grad180: aberto ate 0,4, glass-bg de 0,96.
        float hx = (x + 0.5f) / CW, hy = (y + 0.5f) / CH;
        float a1 = hx >= 0.58f ? 1.0f : hx / 0.58f;
        float a2 = hy <= 0.4f ? 0.0f : hy >= 0.96f ? 1.0f : (hy - 0.4f) / 0.56f;
        r = r + (b - r) * a1; r = r + (b - r) * a2;
      }
      out[(y * CW + x) * 4 + c] = (unsigned char)(r < 0 ? 0 : r > 255 ? 255 : r);
    }
    out[(y * CW + x) * 4 + 3] = 255;
  }
  if (!tex[vaga]) glGenTextures(1, &tex[vaga]);
  glBindTexture(GL_TEXTURE_2D, tex[vaga]);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, CW, CH, 0, GL_RGBA, GL_UNSIGNED_BYTE, out);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(tex[vaga]);
  snprintf(chave[vaga], sizeof chave[vaga], "%s", k);
  return tex[vaga];
}

// Teclas do modal Cinema B: acoes 1 Tocar previas, 2 Aleatorio, 3 Salvar no
// Apple Music (troca a capa pelo QR); faixas 5.. ; Voltar tira o QR e, de
// novo, fecha (o foco volta a Ver faixas: quem abriu sabe).
static void tocarDesde(int k) {
  if (k < 0 || k >= ui.a.n || !ui.a.faixa[k].previa[0]) return;
  tocar(-1, 0);
  if (ui.p.ativa) {
    int i;
    for (i = 0; i < ui.p.n && ui.p.ordem[i] != k; i++) {}
    if (i < ui.p.n) { ui.p.pos = i; ui.p.faixa = k; ui.foco = 5 + k; }
  }
}
void musicaui_temporadas(const int *temporadas, int n) {
  ui.nTemp = 0;
  for (int i = 0; i < n && i < CAT_TEMP_MAX; ++i)
    if (temporadas[i] > 0) ui.temporadas[ui.nTemp++] = temporadas[i];
}
static void trocarTemporada(int d) {
  int de = ui.pedTemp ? ui.pedTemp : ui.temp;
  for (int i = 0; i < ui.nTemp; ++i) {
    if (ui.temporadas[i] != de || i+d < 0 || i+d >= ui.nTemp) continue;
    ui.pedTemp = ui.temporadas[i+d]; ui.semTemp = 0;
    if (ui.pedTemp == ui.temp) ui.pedTemp = 0;
    else mus_pedir(ui.imdb, ui.titulo, ui.ano, ui.pedTemp);
    return;
  }
}
static void conferirTemporada(Uint32 agora) {
  static MusAlbum al;
  MusEstado estado = mus_estado(ui.imdb, ui.pedTemp, &al);
  if (estado == MUS_CARREGANDO) return;
  if (estado != MUS_PRONTO || !al.n) {
    ui.semTemp = ui.pedTemp; ui.mudouTemp = agora;
    ui.pedTemp = 0; return;
  }
  // abrir zera ui. Preservar a origem e não reiniciar a animação do painel.
  char id[sizeof ui.imdb], titulo[sizeof ui.titulo];
  int temps[CAT_TEMP_MAX], n = ui.nTemp;
  float k = abertura;
  memcpy(temps, ui.temporadas, sizeof temps);
  strcpy(id, ui.imdb); strcpy(titulo, ui.titulo);
  musicaui_abrir(&al, id, titulo, ui.ano, ui.pedTemp);
  musicaui_estilo_cb(1); musicaui_temporadas(temps, n);
  abertura = k; ui.foco = 5; ui.entrada = agora - 800;
}
static void eventoCb(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int f = ui.foco;
  if (nv_tecla_voltar(e)) { if (ui.qrMostra) ui.qrMostra = 0; else voltar(); return; }
  if (f >= 5 && !ui.qrMostra && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
    if (!e->key.repeat) trocarTemporada(k == SDLK_RIGHT ? 1 : -1);
    return;
  }
  if (ui.pedTemp) return;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (e->key.repeat) return;
    if (f == 3) { ui.qrMostra = !ui.qrMostra; return; }
    // A previa veio pausada da secao Musica (CB-12): OK nela continua de onde
    // parou, em vez de encerrar.
    if (ui.p.ativa && ui.pausado && (f == 1 || f - 5 == ui.p.faixa)) { musicaui_previa_pausar(0); return; }
    if (f == 1 || f == 2) { if (ui.p.ativa) parar(); else tocar(-1, f == 2); ui.foco = f; return; }
    if (f >= 5) { if (ui.p.ativa && ui.p.faixa == f - 5) parar(); else tocarDesde(f - 5); ui.foco = f; }
    return;
  }
  if (f >= 1 && f <= 3) {
    if (k == SDLK_LEFT && f > (ui.suporta ? 1 : 3)) ui.foco--;
    if (k == SDLK_RIGHT && f < 3) ui.foco++;
    if (k == SDLK_DOWN && ui.a.n > 0) { ui.cbAcao = f; ui.foco = 5; }
  } else if (f >= 5) {
    if (k == SDLK_UP) ui.foco = f == 5 ? (ui.cbAcao >= 1 ? ui.cbAcao : (ui.suporta ? 1 : 3)) : f - 1;
    if (k == SDLK_DOWN && f < ui.a.n + 4) ui.foco++;
  } else ui.foco = ui.suporta ? 1 : 3;
  if (f != ui.foco) ui.mudou = SDL_GetTicks();
}

void musicaui_evento(const SDL_Event *e) {
  if (!ui.aberta || e->type != SDL_KEYDOWN) return;
  if (estiloCb) { eventoCb(e); return; }
  SDL_Keycode k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) {
    if (ui.p.ativa) parar(); else voltar(); return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (e->key.repeat) return;
    if (ui.p.ativa) { parar(); return; }
    if (ui.foco == 0) voltar();
    else if (ui.foco == 3) {
      ui.guardado = mus_alternar_guardado(ui.imdb, ui.temp, ui.a.titulo, ui.a.artista);
      ui.erro = 0; ui.toast = SDL_GetTicks();
    } else if (ui.foco == 1 || ui.foco == 2) tocar(-1, ui.foco == 2);
    else if (ui.foco >= 5) tocar(ui.foco - 5, 0);
    return;
  }
  int f = ui.foco;
  if (f >= 5) {
    if (k == SDLK_UP) ui.foco = f == 5 ? (ui.suporta ? 1 : 3) : f - 1;
    if (k == SDLK_DOWN && f < ui.a.n + 4) ui.foco++;
    if (k == SDLK_LEFT) ui.foco = ui.suporta ? 1 : 3;
    if (k == SDLK_RIGHT && ui.p.ativa) ui.foco = 4;
  } else if (f == 4) {
    if (k == SDLK_LEFT || k == SDLK_UP) ui.foco = 5 + ui.p.faixa;
  } else {
    if (k == SDLK_UP) ui.foco = 0;
    if (k == SDLK_DOWN) ui.foco = f == 0 ? (ui.suporta ? 1 : 3) : 5;
    if (k == SDLK_LEFT) ui.foco = ui.suporta ? (f > 0 ? f - 1 : 0) : 0;
    if (k == SDLK_RIGHT) ui.foco = ui.suporta ? (f < 3 ? f + 1 : 3) : 3;
  }
  if (f != ui.foco) ui.mudou = SDL_GetTicks();
}
static int pagina(void) {
  return ui.foco >= 5 ? (ui.foco - 5) / MUS_POR_PAGINA :
         ui.p.ativa ? ui.p.faixa / MUS_POR_PAGINA : 0;
}
// A janela de sete segue o foco (ou a faixa que toca) uma faixa por vez.
static int roloAlvo(int r) {
  int f = ui.foco >= 5 ? ui.foco - 5 : ui.p.ativa ? ui.p.faixa : r, max = ui.a.n - MUS_POR_PAGINA;
  if (f < r) r = f;
  if (f > r + MUS_POR_PAGINA - 1) r = f - MUS_POR_PAGINA + 1;
  return r > max ? (max > 0 ? max : 0) : r < 0 ? 0 : r;
}
void musicaui_atualizar(Uint32 agora) {
  static Uint32 passoAnt;
  float passo = passoAnt ? fminf((agora - passoAnt) * .001f, .1f) : 0;
  passoAnt = agora;
  if (!ui.embutida) {
    if (!musicaui_visivel()) return;
    float dt=aberturaTick ? (agora-aberturaTick)*.001f : 0;
    aberturaTick=agora;
    if (ajustes_animacoes_reduzidas()) { if (dt > 0) abertura=cbRampa(abertura,ui.aberta ? 1 : 0,fminf(dt,.05f),1); aberturaVel=0; }
    else abertura=anim_mola2(&aberturaVel,abertura,ui.aberta ? 1 : 0,dt,ui.aberta ? 18 : 24);
    if (!ui.aberta && abertura<.001f) { musicaui_fechar(); return; }
  }
  if (ui.aberta && ui.pedTemp) conferirTemporada(agora);
  ui.agora = agora;
  if (ui.p.ativa) {
    if (ocupado() || trailer_aberto()) { parar(); return; }
    if (ui.pausado) return;   // Cinema B: Pausar segura a faixa (e o relogio de 30 s)
    if (ui.pendente) {
      // Wait for asynchronous trailer release; never overlap native sessions.
      if (video_ativo()) {
        if (agora - ui.p.desde > 2000u) parar();
        return;
      }
      // Deezer album metadata can outlive signed CDN URLs by weeks.
      if (strstr(ui.a.faixa[ui.p.faixa].previa, ".dzcdn.net/") && !ui.atualizada) {
        if (!ui.previaPedido) ui.previaPedido = mus_previa_pedir(&ui.a, ui.p.faixa);
        char url[768];
        int estado = ui.previaPedido ? mus_previa_resultado(ui.previaPedido, url, sizeof url) : -1;
        if (estado == 1 && ui.retentou && !strcmp(url, ui.a.faixa[ui.p.faixa].previa)) estado = -1;
        if (!estado) return;
        ui.previaPedido = 0;
        if (estado < 0) { ui.indisponivel[ui.p.faixa] = 1; parar(); return; }
        snprintf(ui.a.faixa[ui.p.faixa].previa, sizeof ui.a.faixa[0].previa, "%s", url);
        ui.atualizada = 1;
      }
      video_definir_cabecalhos(strstr(ui.a.faixa[ui.p.faixa].previa, ".dzcdn.net/") ?
          "User-Agent: Mozilla/5.0\nReferer: https://www.deezer.com/" : "");
      video_definir_mp4(1); video_definir_modo_live(2);
      if (!video_tocar(ui.a.faixa[ui.p.faixa].previa)) {
        ui.indisponivel[ui.p.faixa] = 1;
        video_parar(); video_volume(ui.som ? 100 : 0); parar(); return;
      }
      video_volume(100); ui.volumePronto = 0; ui.pendente = 0; ui.p.desde = agora;
    } else {
      // uMS and TPK may ignore volume before their load/playing event.
      if (!ui.volumePronto && (video_pronto() || video_tocando())) {
        video_volume(100); ui.volumePronto = 1;
      }
      int old = ui.p.faixa;
      if (video_falhou()) {
        if (!ui.retentou && strstr(ui.a.faixa[old].previa, ".dzcdn.net/")) {
          video_parar(); ui.retentou = 1; ui.atualizada = 0;
          ui.pendente = 1; ui.p.desde = agora; return;
        }
        ui.indisponivel[old] = 1;
      }
      int next = mus_previa_passo(&ui.p, agora, video_pos(), video_tocando() || video_pronto() || video_pos() > 0,
                                  video_falhou() ? MUS_PREV_ERRO : video_terminou() ? MUS_PREV_FIM : MUS_PREV_CONTINUA);
      if (next != old) {
        video_parar(); video_volume(ui.som ? 100 : 0);
        if (next >= 0) { ui.atualizada = ui.retentou = 0; ui.pendente = 1; ui.mudou = agora;
          // Cinema B: a troca automatica so leva o foco que estava na faixa.
          if (!estiloCb || ui.foco == 5 + old) ui.foco = 5 + next; }
        else if (ui.foco == 4) ui.foco = ui.suporta ? 1 : 3;
      }
    }
  }
  if (ui.embutida) {
    if (!ui.p.ativa) musicaui_fechar();
    return;
  }
  ui.rolo = roloAlvo(ui.rolo);
  if (ajustes_animacoes_reduzidas()) { ui.rolY = (float)ui.rolo; ui.rolYV = 0.0f; }
  else ui.rolY = anim_mola2(&ui.rolYV, ui.rolY, (float)ui.rolo, passo, NV_MOLA2_SCROLL);
}
static const char focoUi;   // dono dos focos vivos do modal: item 1..3 botoes, 5+ faixas
static float focoDe(int item) { return foco_vivo(&focoUi, item, ui.foco == item); }
// As faixas em cena enquanto a lista corre (a que sai e a que entra) e o quanto
// cada uma ainda aparece na borda da janela de sete.
static void faixasVisiveis(int *ini, int *fim) {
  *ini = (int)ui.rolY;
  *fim = (int)ceilf(ui.rolY - 0.001f) + MUS_POR_PAGINA - 1;
  if (*ini < 0) *ini = 0;
  if (*fim > ui.a.n - 1) *fim = ui.a.n - 1;
}
static float faixaBorda(float k) {
  return 1.0f - anim_clamp(fmaxf(-k, k - (float)(MUS_POR_PAGINA - 1)) * 1.4f, 0.0f, 1.0f);
}
// Com a tecla segurada o foco corre na frente da lista. A placa dele espera na
// ponta da janela (*vaga) e as faixas passam por baixo, em vez de sumir com ele.
static float focoPreso(float *vaga) {
  int alvo = ui.foco - 5, k = (int)ui.rolY, fim = (int)ceilf(ui.rolY) + MUS_POR_PAGINA - 1;
  float v = 0.0f;
  *vaga = 0.0f;
  if (alvo >= 0 && alvo < k) k = alvo;
  if (alvo > fim) fim = alvo;
  for (; k <= fim && k < ui.a.n; k++) {
    float lin = (float)k - ui.rolY, f;
    if (lin >= 0.0f && lin <= (float)(MUS_POR_PAGINA - 1)) continue;
    f = focoDe(5 + k);
    if (f > v) { v = f; *vaga = lin < 0.0f ? 0.0f : (float)(MUS_POR_PAGINA - 1); }
  }
  return v;
}
static float ease(float t) { if (t < 0) return 0; if (t > 1) return 1; return 1 - powf(1 - t, 5); }
static void texto(TxtEstilo estilo, const char *s, float x, float y, float w, float alpha) {
  TxtLinha l = txt_linha_corta(estilo, s, 243, 242, 239, 255, w);
  txt_desenhar_alpha(l, x, y, alpha);
}
static void icone(const char *nome, float x, float y, float size, float tinta) {
  gfx_icone((GfxRect){x,y,size,size}, nome, tinta, tinta, tinta, 1);
}
static void botao(int foco, const char *label, const char *icon, float x, float y, float w) {
  float r,g,b; ajustes_acento(&r,&g,&b);
  float f = focoDe(foco), tinta = anim_mistura(243, ajustes_tinta_foco(), f);
  if (f < 1) gfx_cor((GfxRect){x,y,w,60}, .5f, 1, 1, 1, .08f*(1-f));
  if (f > 0) gfx_cor((GfxRect){x,y,w,60}, .5f, r, g, b, f);
  icone(icon, x+26,y+17,25,tinta/255.0f);
  TxtLinha l = txt_linha(TXT_G22M, label, 255,255,255,255);
  tinta /= 255.0f;
  txt_desenhar_tom(l,x+63,y+(60-l.h)*.5f,tinta,tinta,tinta,1);
}
// One cached cover gradient shared by the Detail card and album page.
GLuint musicaui_ambiente(const char *capa) {
  static char chave[512];
  static GLuint textura;
  if (strcmp(chave,capa)) {
    if (textura) { gfx_tex_esquecer(textura); glDeleteTextures(1,&textura); textura=0; }
    snprintf(chave,sizeof chave,"%s",capa);
  }
  if (!textura) {
    unsigned char px[16*16*4], ambient[32*18*4];
    if (!tex_cores(capa,px)) return 0;
    mus_cores(px,16,16,64,ambient);
    CorvivaPaleta paleta;
    tex_publicar_paleta(capa);
    if (corviva_paleta(capa,&paleta) && paleta.ok) {
      for (int y=0;y<18;y++) for (int x=0;x<32;x++) {
        float k=(x/31.0f+y/17.0f)*.5f;
        for (int c=0;c<3;c++) ambient[(y*32+x)*4+c]=(unsigned char)
          (255*.36f*(paleta.grad[0][c]*(1-k)+paleta.grad[2][c]*k));
      }
    }
    glGenTextures(1,&textura); glBindTexture(GL_TEXTURE_2D,textura);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,32,18,0,GL_RGBA,GL_UNSIGNED_BYTE,ambient);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  }
  return textura;
}
static void ilha(GfxRect r) {
  gfx_cor(r, r.h > 60 ? 26.0f/r.h : .5f, .055f,.059f,.071f, ajustes_vidro() ? .9f : 1);
}
// The album opens as a modal island (DESIGN.md modal radius 36) that grows
// out of the Detail card. Content is laid out 1:1 in a 1600x900 canvas pinned
// to the panel's top-left, so the close button never leaves the panel while
// it grows; the cover flies from the card as the shared element. Detail stays
// alive behind a light veil, and closing runs the same spring backwards.
#define MW 1600.0f
static const GfxRect MODAL = {160,90,1600,900};
// ASCII e o bloco Latin-1 (C3 A0..BE): so o ASCII deixava "PRéVIA · DURAçãO".
static void muCaixaAlta(char *t) {
  for (unsigned char *p=(unsigned char *)t;*p;p++) {
    if (*p>='a'&&*p<='z') *p-=32;
    else if (*p==0xC3&&p[1]>=0xA0&&p[1]<=0xBE&&p[1]!=0xB7) { p++; *p-=32; }
  }
}
// Interface abaixo de 100%: os modais inteiros encolhem, centrados na tela virtual.
// Acima de 100% ficam como na prancha.
static float muFator(void) { float k=gfx_escala_txt(); return k<1 ? k : 1; }
static float muMX(void) { return (1920/muFator()-1920)*.5f; }
static float muMY(void) { return (1080/muFator()-1080)*.5f; }
static GfxRect muCentrado(GfxRect r) { return (GfxRect){r.x+muMX(),r.y+muMY(),r.w,r.h}; }
// A origem do voo chega em px reais.
static GfxRect muOrigem(void) {
  float k=muFator();
  return (GfxRect){origem.x/k,origem.y/k,origem.w/k,origem.h/k};
}
static GfxRect misturar(GfxRect a, GfxRect b, float k) {
  return (GfxRect){a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,a.w+(b.w-a.w)*k,a.h+(b.h-a.h)*k};
}
GfxRect musicaui_painel(void) {
  if (ajustes_animacoes_reduzidas()) return muCentrado(MODAL);   // so a opacidade anda
  return misturar(origem.w>0 ? muOrigem() : muCentrado((GfxRect){280,158,1360,765}),muCentrado(MODAL),abertura);
}
static void rotulo(TxtEstilo e, const char *s, float x, float y, float w, float tom, float a, int direita) {
  TxtLinha l = txt_linha_corta(e,s,243,242,239,255,w);
  txt_desenhar_tom(l,direita ? x-l.w : x,y,tom,tom,tom,a);
}
// ---- Cinema B · modal de faixas (CB-12 OdDCo) e QR do album (CB-13 mNrxH) ---
// M-07: o veu escurece, a capa viaja da secao para o modal e o painel nasce do
// retangulo dela (canto de $r-card a $r-island); o conteudo entra da direita
// depois de 45 % da abertura e as faixas descem em cascata. Salvar troca a
// capa pelo QR ($motion-exit-ms, QR de $motion-sheet-scale a 1).
static const GfxRect CB_MODAL = { 160, 110, 1600, 860 };
static const GfxRect CB_CAPA  = { 224, 174, 440, 440 };
static void corTok(GfxRect r, float raio, unsigned c, float a) {
  if (a > 0.002f && r.w > 0) gfx_cor(r, raio, GFX_TOK_RGB(c), GFX_TOK_A(c) * a);
}
static float txtTok(TxtEstilo e, const char *s, unsigned c, float x, float y, float w, float a, int direita) {
  TxtLinha l;
  if (!s || !s[0]) return 0;
  l = txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(c), 255, w);
  if (a > 0.002f) txt_desenhar_alpha(l, direita ? x - l.w : x, y, a * GFX_TOK_A(c));
  return (float)l.w;
}
static void icoTok(const char *n, float x, float y, float t, unsigned c, float a) {
  if (!strcmp(n, "aj_play")) { x += t * 0.13f; y += t * 0.13f; t *= 0.74f; }   // como no cbIcone
  if (a > 0.002f) gfx_icone((GfxRect){ x, y, t, t }, n, GFX_TOK_RGB(c), GFX_TOK_A(c) * a);
}
static void durTxt(int seg, char *dst, size_t n) {
  if (seg > 0) snprintf(dst, n, "%d:%02d", seg / 60, seg % 60); else dst[0] = 0;
}
// Equalizador da faixa tocando: quatro barras (5 px) que respiram.
static void equalizador(float x, float y, int vivo, float a) {
  static const float H[4] = { 14, 26, 10, 20 };
  int i;
  for (i = 0; i < 4; i++) {
    float h = H[i];
    if (vivo && !ajustes_animacoes_reduzidas())
      h = 8.0f + (H[i] + 4.0f) * 0.5f * (1.0f + sinf((float)ui.agora * 0.009f + (float)i * 1.7f));
    if (h > 30) h = 30;
    corTok((GfxRect){ x + 3 + 9 * i, y + 16 - h * 0.5f, 5, h }, 0.5f, NV_C_GLASS_FG, a);
  }
}
static float acaoCb(int foco, const char *ico, const char *rot, float x, float y, float a) {
  float w = 62.0f + (float)txt_largura(TXT_CB_24B, rot) + 28.0f;
  GfxRect r = { x, y, w, 64 };
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
  corTok(r, 0.5f, NV_C_GLASS_SEG, a * (1.0f - focoDe(foco)));
  corTok(r, 0.5f, NV_C_GLASS_SEG_ON, a * focoDe(foco));
  icoTok(ico, x + 20, y + 16, 32, NV_C_GLASS_FG, a);
  txtTok(TXT_CB_24B, rot, NV_C_GLASS_FG, x + 62, y + 15, 600, a, 0);
  return w;
}
static void desenharCb(Uint32 agora) {
  static Uint32 antes;
  float dt = antes ? (agora - antes) * 0.001f : 0.0f, k = abertura, red = ajustes_animacoes_reduzidas();
  float c, dx, raio, previousScale = gfx_escala(), mx = muMX(), my = muMY();
  const GfxRect modal = muCentrado(CB_MODAL), capaF = muCentrado(CB_CAPA);
  GfxRect p, capaR, ini = origem.w > 0 ? muOrigem() : capaF;
  GLuint capa, campo, marca;
  char buf[256];
  int i, total = 0;
  const char *mPath;
  if (dt > 0.1f) dt = 0.1f;
  antes = agora;
  gfx_escala_sair(muFator());
  gfx_sem_recorte();
  // Veu da pagina e o painel que nasce da capa.
  corTok((GfxRect){ 0, 0, 1920 + 2 * mx, 1080 + 2 * my }, 0, NV_C_FLOW00_HERO_SCRIM_65, 0.85f * k);
  p = red ? modal : misturar(ini, modal, k);
  raio = (float)NV_R_CARD + ((float)NV_R_ISLAND - (float)NV_R_CARD) * (red ? 1.0f : k);
  {
    float pa = anim_clamp(k * (red ? 2.0f : 3.0f), 0.0f, 1.0f);
    gfx_sombra_caixa(p, raio, 0, 24, 64, (NV_C_FLOW00_SHADOW & 0xFFFFFF00u) | (unsigned)(GFX_TOK_A(NV_C_FLOW00_SHADOW) * 255.0f * pa));
    campo = musicaui_campo(1, ui.a.capa, CB_MODAL, (GfxRect){ -156, -206, 1200, 1200 }, 70.0f, 0.55f, NV_C_GLASS_BG, 1);
    if (campo) gfx_arte_cover(p, campo, CB_MODAL.w / CB_MODAL.h, raio, 0, pa);
    else corTok(p, raio / p.h, NV_C_GLASS_BG, pa);
  }
  c = red ? cbMeia(k) : anim_clamp((k - 0.45f) / 0.55f, 0.0f, 1.0f);
  dx = red ? 0.0f : (1.0f - c) * 48.0f;
  // Capa (ou o QR) — a capa viaja; o QR nasce no lugar dela.
  ui.qrT = cbRampa(ui.qrT, ui.qrMostra ? 1.0f : 0.0f, dt, (float)NV_MOTION_EXIT_MS * 2.2f);
  capaR = red ? capaF : misturar(ini, capaF, k);
  capa = tex_obter_larg(ui.a.capa, 600);
  if (ui.qrT < 0.999f) {
    gfx_sombra_caixa(capaR, (float)NV_R_CARD, 0, 16, 40,
                     (NV_C_FLOW00_SHADOW & 0xFFFFFF00u) | (unsigned)((NV_C_FLOW00_SHADOW & 255u) * (red ? k : 1.0f) * (1.0f - ui.qrT)));
    if (capa) gfx_arte_cover(capaR, capa, 1.0f, (float)NV_R_CARD, 0, (red ? k : 1.0f) * (1.0f - ui.qrT));
  }
  if (ui.qrT > 0.001f && ui.qr) {
    float e = (float)NV_MOTION_SHEET_SCALE + (1.0f - (float)NV_MOTION_SHEET_SCALE) * ui.qrT;
    GfxRect q = { capaF.x + capaF.w * (1 - e) * 0.5f, capaF.y + capaF.h * (1 - e) * 0.5f, capaF.w * e, capaF.h * e };
    // CB-13: modulos em 354 de 440. A textura ja traz a margem de silencio.
    gfx_arte_cover(q, ui.qr, 1.0f, (float)NV_R_CARD, 0, ui.qrT * c);
  }
  // Coluna da capa: selo e legenda.
  mPath = extras_caminho_marca_nome("apple-music-ouca");
  marca = mPath[0] ? tex_obter(mPath) : 0;
  if (marca) {
    float asp = tex_aspecto(mPath);
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ 224 + mx, 642 + my, 44 * (asp > 0 ? asp : 4.64f), 44 }, marca, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, c);
  }
  // A legenda acompanha a troca: a velha some antes, a nova entra depois.
  if (ui.qrT > 0.5f)
    txt_bloco_corta_bruto(TXT_CB_22R, i18n("Aponte a câmera do celular para abrir e salvar o álbum"),
                          GFX_TOK_BYTES(NV_C_GLASS_FG_66), 224 + mx, 704 + my, 440, 29, c * (ui.qrT * 2.0f - 1.0f) * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  else txtTok(TXT_CB_22R, i18n("Faixa inteira com a sua conta"), NV_C_GLASS_FG_66, 224 + mx, 704 + my, 440, c * (1.0f - ui.qrT * 2.0f), 0);
  txtTok(TXT_CB_22R, ui.a.direitos, NV_C_GLASS_FG_66, 224 + mx, 899 + my, 440, c, 0);   // CB-12: "℗ 2022 …"
  // Coluna das faixas (entra da direita).
  {
    float x = 728 + mx + dx, y;
    if (ui.temp > 0) snprintf(buf, sizeof buf, i18n("Trilha sonora original   ·   Temporada %d"), ui.temp);
    else snprintf(buf, sizeof buf, "%s", i18n("Trilha sonora original"));
    if (ui.pedTemp) snprintf(buf, sizeof buf, "%s…", i18n("Carregando"));
    else if (ui.semTemp && ui.agora - ui.mudouTemp < 2500) snprintf(buf, sizeof buf, "%s", i18n("Sem trilha nesta temporada"));
    icoTok("aj_circle-dot", x, 175 + my, 32, NV_C_GLASS_FG_88, c);
    txtTok(TXT_CB_24B, buf, NV_C_GLASS_FG_88, x + 42, 174 + my, 900, c, 0);
    // 52/700 sem aperto (a Display do estilo ja vem apertada); o titulo que
    // nao cabe corta como antes.
    if (txt_largura(TXT_G52B, ui.a.titulo) < 880) txt_tracking(TXT_G52B, ui.a.titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), x, 216 + my, c, 0.9f);
    else txtTok(TXT_G52B, ui.a.titulo, NV_C_GLASS_FG, x, 216 + my, 968, c, 0);
    for (i = 0; i < ui.a.n; i++) total += ui.a.faixa[i].dur;
    {
      char ano[16] = "", nf[32], min[32] = "";
      if (ui.a.ano > 0) snprintf(ano, sizeof ano, "   ·   %d", ui.a.ano);
      snprintf(nf, sizeof nf, i18n("%d faixas"), ui.a.n);
      if (total > 0) snprintf(min, sizeof min, i18n("   ·   %d min"), (total + 30) / 60);
      // Ordem da prancha: artista · ano · faixas · minutos.
      snprintf(buf, sizeof buf, "%s%s%s%s%s%s", ui.a.artista, ui.a.artista[0] ? "   ·   " : "",
               ano[0] ? ano + 8 : "", ano[0] ? "   ·   " : "", nf, min);
      txtTok(TXT_CB_24R, buf, NV_C_GLASS_FG_88, x, 288 + my, 968, c, 0);
    }
    {
      float ax = x;
      if (ui.suporta) {
        ax += acaoCb(1, "aj_play", i18n("Tocar prévias"), ax, 346 + my, c) + 16;
        ax += acaoCb(2, "aj_shuffle", i18n("Aleatório"), ax, 346 + my, c) + 16;
      }
      acaoCb(3, "aj_copy-plus", i18n("Salvar no Apple Music"), ax, 346 + my, c);
    }
    // Faixas: sete a vista, a lista corre sob o foco, cada linha acende no
    // lugar; a que toca com o equalizador.
    {
      int f, ini7, fim7;
      static const char tocaVivo;
      float vaga, preso = focoPreso(&vaga);
      faixasVisiveis(&ini7, &fim7);
      corTok((GfxRect){ x, 438.0f + my + 64.0f * vaga, 968, 64 }, 20.0f / 64.0f, NV_C_GLASS_SEG_ON, c * preso);
      for (f = ini7; f <= fim7; f++) {
        int toca = ui.p.ativa && ui.p.faixa == f;
        float lin = (float)f - ui.rolY, fo = focoDe(5 + f), tv = foco_vivo(&tocaVivo, f, toca);
        float fAnt = f > 0 ? focoDe(4 + f) : 0.0f, tAnt = f > 0 ? foco_vivo(&tocaVivo, f - 1, ui.p.ativa && ui.p.faixa == f - 1) : 0.0f;
        float e = red ? c : anim_atraso((float)(agora - ui.entrada) / 1000.0f - 0.34f, (int)lin, (float)NV_MOTION_STAGGER_MS, 400.0f) * c;
        float ry, forte = fmaxf(fo, tv), ta;
        char num[8], d[16];
        e *= faixaBorda(lin);
        if (e <= 0.002f) continue;
        y = 438.0f + my + 64.0f * lin;
        ry = y + (1.0f - e) * (lin >= 0.0f && lin <= MUS_POR_PAGINA - 1 ? (float)NV_MOTION_ENTER_DY : 0.0f);
        corTok((GfxRect){ x, ry, 968, 64 }, 20.0f / 64.0f, NV_C_GLASS_SEG, e * tv * (1.0f - fo));
        if (lin >= 0.0f && lin <= MUS_POR_PAGINA - 1) corTok((GfxRect){ x, ry, 968, 64 }, 20.0f / 64.0f, NV_C_GLASS_SEG_ON, e * fo);
        if (lin > 0.5f)
          corTok((GfxRect){ x + 20, ry, 928, 1 }, 0, NV_C_GLASS_SEG, e * (1.0f - forte) * (1.0f - fmaxf(fAnt, tAnt)));
        if (tv > 0.002f) equalizador(x + 20, ry + 16, !ui.pendente && !ui.pausado, e * tv);
        if (tv < 0.998f) { snprintf(num, sizeof num, "%d", f + 1); txtTok(TXT_CB_24R, num, NV_C_GLASS_FG_62, x + 40 - txt_largura(TXT_CB_24R, num) * 0.5f, ry + 15, 40, e * (1.0f - tv), 0); }
        durTxt(ui.a.faixa[f].dur, d, sizeof d);
        // Mesma tinta nos dois estados: so a opacidade anda.
        txtTok(TXT_CB_24R, d, NV_C_GLASS_FG, x + 948, ry + 15, 120,
               e * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_62), GFX_TOK_A(NV_C_GLASS_FG_88), forte), 1);
        ta = e * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_88), 1.0f, forte) * (ui.indisponivel[f] ? 0.5f : 1.0f);
        txtTok(TXT_CB_24M, ui.a.faixa[f].titulo, NV_C_GLASS_FG, x + 76, ry + 15, 948 - 76 - 120, ta * (1.0f - tv), 0);
        if (tv > 0.002f) txtTok(TXT_CB_24B, ui.a.faixa[f].titulo, NV_C_GLASS_FG, x + 76, ry + 15, 948 - 76 - 120, ta * tv, 0);
      }
    }
    {
      int resto = ui.a.n - (int)(ui.rolY + 0.5f) - MUS_POR_PAGINA;
      if (resto > 0) {
        snprintf(buf, sizeof buf, i18n("Mais %d faixas"), resto);
        icoTok("aj_chevron-down", x, 900 + my, 30, NV_C_GLASS_FG_62, c);
        txtTok(TXT_CB_22R, buf, NV_C_GLASS_FG_62, x + 40, 900 + my, 600, c, 0);
      }
    }
  }
  gfx_escala_sair(previousScale);
}
void musicaui_desenhar(Uint32 agora) {
  if (!musicaui_visivel()) return;
  if (estiloCb) { desenharCb(agora); return; }
  float previousScale=gfx_escala();
  gfx_escala_sair(muFator());
  float previousAlpha=gfx_opacidade_grupo;
  float k=abertura;
  GfxRect p=musicaui_painel();
  float s=p.w/MW, raio=(24+12*k)/p.h;
  gfx_sem_recorte();
  gfx_cor((GfxRect){0,0,1920+2*muMX(),1080+2*muMY()},0,0,0,0,(ajustes_vidro() ? .30f : .42f)*k);
  gfx_rect((GfxRect){p.x-p.w*.03f,p.y+p.h*.02f,p.w*1.06f,p.h*1.08f},0,GFX_SOMBRA,.36f,0,0,36/p.w,0,0,0,k);
  // Same material as the card, so the morph reads as one surface.
  float pa=ajustes_animacoes_reduzidas() ? k : 1;
  gfx_cor(p,raio,GFX_TOK_RGB(NV_C_HOME21_C_0A0D12),pa);
  GLuint capa = tex_obter_larg(ui.a.capa, 600);
  GLuint ambiente=musicaui_ambiente(ui.a.capa);
  if (ambiente) gfx_rect(p,ambiente,GFX_ARTE,0,0,0,raio,0,0,0,pa*(ajustes_vidro() ? .9f : 1));
  gfx_anel(p,raio,1,1,1,1,.09f*pa);
  GfxRecorteAnt corte=gfx_recorte_dentro(p.x,p.y,p.w,p.h);
  gfx_transformar(0,0,s,p.x,p.y);
  gfx_opacidade_grupo=previousAlpha*(ajustes_animacoes_reduzidas() ? k : ease((k-.4f)/.6f));
  float ent = ajustes_animacoes_reduzidas() ? 1 : ease((agora-ui.entrada)/360.0f);
  float header = ajustes_animacoes_reduzidas() ? 1 : ease(((float)(agora-ui.entrada)-80)/300.0f);
  const float cx = 72, cy = 124, cs = 380, hy = 16*(1-header);
  char buf[512];
  ilha((GfxRect){40,36,56,56}); icone("aj_x",56,52,24,1);
  if (ui.foco == 0) gfx_cor((GfxRect){40,36,56,56},.5f,1,1,1,.2f);
  txt_tracking(TXT_MUS_KICK,i18n("A MÚSICA POR TRÁS DA HISTÓRIA"),243,242,239,cx,536,.7f*ent,2.24f);
  const char *note = i18n("Reviva a história, uma faixa de cada vez.");
  if (!strcmp(ui.imdb,"tt0468569")) note = i18n("Da primeira nota de tensão ao último acerto de contas em Gotham.");
  if (!strcmp(ui.imdb,"tt0944947")) note = i18n("Volte a Westeros, um tema de cada vez.");
  float nh = txt_bloco_corta(TXT_G22M,note,243,242,239,cx,568,cs,33,ent*.78f,2);
  float phoneY = 568+nh+28;
  gfx_cor((GfxRect){cx,phoneY,cs,1},0,1,1,1,.1f);
  if (ui.qr) {
    gfx_cor((GfxRect){cx,phoneY+25,96,96},10.0f/96,.953f,.949f,.937f,1);
    gfx_rect((GfxRect){cx+7,phoneY+32,82,82},ui.qr,GFX_SNAP,0,0,0,0,0,0,0,1);
    texto(TXT_G20M,i18n("Abrir no celular"),cx+116,phoneY+36,cs-116,1);
    texto(TXT_MUS_17,"Spotify / Apple Music / YouTube",cx+116,phoneY+69,cs-116,.72f);
    texto(TXT_MUS_17,i18n("Aponte a câmera para abrir o álbum"),cx+116,phoneY+96,cs-116,.72f);
  }
  const float x = 508, w = 1036, R = x+w;
  char kicker[160], season[64];
  snprintf(season,sizeof season,i18n("Temporada %d"),ui.temp);
  snprintf(kicker,sizeof kicker,"%s%s%s",ui.temp ? season : "",ui.temp ? " · " : "",i18n("Trilha sonora original"));
  muCaixaAlta(kicker);
  txt_tracking(TXT_MUS_KICK,kicker,243,242,239,x,40+hy,.72f*header,2.4f);
  texto(TXT_MUS_TIT,ui.titulo,x,66+hy,w,header);
  texto(TXT_MUS_ART,ui.a.artista,x,138+hy,w,.92f*header);
  int dur = 0; for (int i = 0; i < ui.a.n; i++) dur += ui.a.faixa[i].dur;
  char tracks[64], minutes[64];
  snprintf(tracks,sizeof tracks,i18n("%d faixas"),ui.a.n);
  snprintf(minutes,sizeof minutes,i18n("%d min"),(dur+30)/60);
  snprintf(buf,sizeof buf,"%d · %s · %s · %s",ui.a.ano ? ui.a.ano : ui.ano,i18n("Trilha sonora"),tracks,minutes);
  texto(TXT_G20M,buf,x,178+hy,w,.75f*header);
  if (ui.suporta) {
    botao(1,i18n("Tocar prévias"),"aj_play",x,214,219);
    botao(2,i18n("Aleatório"),"aj_shuffle",x+231,214,176);
  }
  TxtLinha save = txt_linha(TXT_G22M,i18n(ui.guardado ? "Salvo" : "Salvar"),243,242,239,255);
  botao(3,i18n(ui.guardado ? "Salvo" : "Salvar"),ui.guardado ? "aj_check" : "aj_bookmark",R-save.w-89,214,save.w+89);
  // Dark well under the track list: rows stay readable on any album colour.
  gfx_cor((GfxRect){x-16,294,w+32,494},26.0f/494,.03f,.035f,.045f,.62f);
  char upper[256];
  snprintf(upper,sizeof upper,"%s",i18n("Faixas"));
  muCaixaAlta(upper);
  txt_tracking(TXT_MUS_16,upper,243,242,239,x+20,314,.78f,1.6f);
  snprintf(buf,sizeof buf,"%s · %s",i18n("Prévia"),i18n("Duração"));
  muCaixaAlta(buf);
  TxtLinha cols = txt_linha(TXT_MUS_16,buf,243,242,239,255);
  txt_desenhar_alpha(cols,R-20-cols.w,314,.78f);
  gfx_cor((GfxRect){R-20-cols.w-138,306,120,34},8.0f/34,.055f,.059f,.071f,.72f); texto(TXT_MUS_16,"Apple Music",R-20-cols.w-125,314,106,1);
  int page = pagina(), first = ui.rolo, ini1, fim1;
  float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
  float tinta = ajustes_tinta_foco()/243.0f;
  faixasVisiveis(&ini1, &fim1);
  float grupo = gfx_opacidade_grupo, vaga, preso = focoPreso(&vaga);
  if (preso > 0) gfx_cor((GfxRect){x,344+vaga*58+hy,w,58},20.0f/58,ar,ag,ab,preso);
  for (int k = ini1; k <= fim1; k++) {
    int playing = ui.p.ativa && ui.p.faixa == k;
    float j = k-ui.rolY, y = 344+j*58+hy, dentro = j >= 0 && j <= MUS_POR_PAGINA-1, f = dentro ? focoDe(5+k) : 0;
    float tom = 1+(tinta-1)*fmaxf(f, preso*anim_clamp(1-fabsf(j-vaga),0,1));
    gfx_opacidade_grupo = grupo*faixaBorda(j);
    // Focused row takes the accent fill like the buttons, text flips to the focus ink.
    if (f > 0) gfx_cor((GfxRect){x,y,w,58},20.0f/58,ar,ag,ab,f);
    if (f < 1) gfx_cor((GfxRect){x+82,y+57,w-102,1},0,1,1,1,.12f*(1-f));
    if (playing) {
      for (int bar = 0; bar < 4; bar++) {
        float h = ajustes_animacoes_reduzidas() ? 16 : 7+16*(.5f+.5f*sinf(agora*(6.283185f/(600+bar*110))+bar));
        gfx_cor((GfxRect){x+31+bar*8,y+29-h*.5f,4,h},.5f,f>.5f?tom:ar,f>.5f?tom:ag,f>.5f?tom:ab,1);
      }
    } else { snprintf(buf,sizeof buf,"%d",ui.a.faixa[k].n ? ui.a.faixa[k].n : k+1); rotulo(TXT_G20M,buf,x+36,y+18,45,tom,.8f,0); }
    TxtLinha title = txt_linha_corta(TXT_MUS_TRACK,ui.a.faixa[k].titulo,243,242,239,255,w-322);
    int acc = playing && f < .5f;
    txt_desenhar_tom(title,x+82,y+1,acc?ar:tom,acc?ag:tom,acc?ab:tom,header);
    rotulo(TXT_G18R,ui.a.faixa[k].artista,x+82,y+33,w-322,tom,.8f*header,0);
    const char *tag = ui.suporta && ui.a.faixa[k].previa[0] && !ui.indisponivel[k] ? "30 s" : i18n("Indisponível");
    rotulo(TXT_G18R,tag,R-94,y+19,200,tom,.8f,1);
    snprintf(buf,sizeof buf,"%d:%02d",ui.a.faixa[k].dur/60,ui.a.faixa[k].dur%60);
    rotulo(TXT_G20M,buf,R-20,y+18,80,tom,.9f,1);
  }
  gfx_opacidade_grupo = grupo;
  int pages = (ui.a.n+6)/7;
  float dx = x+w*.5f-(pages*16+14)*.5f;
  for (int j=0;j<pages;j++) { gfx_cor((GfxRect){dx,766,j==page?20:6,6},.5f,j==page?ar:1,j==page?ag:1,j==page?ab:1,j==page?1:.27f); dx+=j==page?30:16; }
  snprintf(buf,sizeof buf,i18n("%d–%d de %d"),first+1,first+7<ui.a.n?first+7:ui.a.n,ui.a.n);
  TxtLinha range = txt_linha(TXT_MUS_16,buf,243,242,239,255); txt_desenhar_alpha(range,R-20-range.w,760,.78f);
  if (ui.p.ativa) {
    float anim = ajustes_animacoes_reduzidas() ? 1 : ease((agora-ui.mudou)/220.0f);
    float y = 800+12*(1-anim);
    ilha((GfxRect){x,y,w,76});
    if(capa) gfx_rect((GfxRect){x+18,y+10,56,56},capa,GFX_ARTE,0,0,0,8.0f/56,0,0,0,1);
    texto(TXT_G20M,ui.a.faixa[ui.p.faixa].titulo,x+92,y+12,430,1);
    texto(TXT_MUS_16,i18n("Tocando prévia de 30 segundos"),x+92,y+43,430,.75f);
    double sec = ui.pendente ? 0 : video_pos(); if(sec<0)sec=0;if(sec>30)sec=30;
    gfx_cor((GfxRect){x+540,y+36,260,4},.5f,1,1,1,.16f);
    gfx_cor((GfxRect){x+540,y+36,260*(float)sec/30,4},.5f,ar,ag,ab,1);
    snprintf(buf,sizeof buf,"0:%02d / 0:30",(int)sec);
    txt_glifos(TXT_MUS_17,buf,243,242,239,x+820,y+28,.75f);
    gfx_cor((GfxRect){R-66,y+14,48,48},.5f,1,1,1,ui.foco==4?.2f:.08f);
    icone("mus_square",R-52,y+28,20,1);
  }
  if (ui.toast && agora-ui.toast<3500u && (ui.guardado || ui.erro)) {
    float width = ui.erro ? 528 : 310, tx = R-width;
    gfx_cor((GfxRect){tx,36,width,84},28.0f/84,.055f,.059f,.071f,ajustes_vidro()?.94f:1);
    icone("aj_check",tx+26,65,24,.85f);
    texto(TXT_G20M,i18n(ui.erro ? "Pare o vídeo antes de tocar prévias" : "Álbum salvo"),tx+65,54,width-85,1);
    if (!ui.erro) texto(TXT_MUS_17,i18n("Encontre em Listas › Músicas"),tx+65,85,width-85,.72f);
  }
  gfx_cor((GfxRect){cx,808,36,28},.25f,1,1,1,.12f); texto(TXT_G14B,"OK",cx+8,815,36,1);
  texto(TXT_G18R,i18n(ui.p.ativa ? "Parar prévia" : ui.suporta ? "Tocar prévia de 30 segundos" : "Selecionar"),cx+45,813,cs-45,.75f);
  TxtLinha back = txt_linha(TXT_G14B,i18n("Voltar"),243,242,239,255);
  gfx_cor((GfxRect){cx,846,back.w+16,28},.25f,1,1,1,.12f); txt_desenhar_alpha(back,cx+8,853,1);
  texto(TXT_G18R,i18n("Voltar ao título"),cx+back.w+25,851,cs-back.w-25,.75f);
  gfx_sem_transformar();
  gfx_recorte_voltar(corte);
  gfx_opacidade_grupo=previousAlpha;
  GfxRect fim={p.x+cx*s,p.y+cy*s,cs*s,cs*s}, ini=fim;
  GfxRect de=muOrigem();
  float q=de.w/960, ri=26*s;
  if (de.w>0) { ini=(GfxRect){de.x+28*q,de.y+46*q,200*q,200*q}; ri=12*q; }
  GfxRect art=misturar(ini,fim,k);
  gfx_rect((GfxRect){art.x-art.w*.055f,art.y+art.w*.022f,art.w*1.11f,art.w*1.155f},0,GFX_SOMBRA,.36f,0,0,.052f,0,0,0,k);
  if (capa) gfx_rect(art,capa,GFX_ARTE,0,0,0,(ri+(26*s-ri)*k)/art.w,0,0,0,1);
  gfx_escala_sair(previousScale);
}
