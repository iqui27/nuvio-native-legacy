// A tela da Sessao e a pagina que o celular abre. Ver salaui.h.
#include "salaui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sala.h"
#include "celular.h"
#include "celbotao.h"
#include "catalogo.h"
#include "diario.h"
#include "perfilinfantil.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "ajustes.h"
#include "idioma.h"
#include "tex_cache.h"
#include "ponteiro.h"
#include "modal21.h"
#include "f07_social.h"
#include "perfis.h"
#include "companion.h"
#include "focovivo.h"

#define SU_CARTAS      20     // cabe em celular.c (pagina de 24 KB) com folga
#define SU_VALIDADE_S  1800   // a sala fica de pe meia hora
#define SU_VISTOS_MAX  120    // "outra rodada" nao repete estes

typedef struct { char imdb[64], titulo[160], meta[96], poster[200]; } Carta;

static Sala sala;
static Carta cartas[SU_CARTAS];
static int nCartas, aberta, semBaralho;
static Modal21P5 suTela;
static int suFoco, semRede, mostrarAssistidos, viaCompanion, suspensa;
static char suUrl[128], suCodigo[32], suConvite[COMP_NOME_MAX];
static long long tempoMs;
static char pediu[64];
static char vistos[SU_VISTOS_MAX][64];
static int nVistos;
static char pag[24000];

int salaui_disponivel(void) { return celular_disponivel(); }
int salaui_aberta(void) { return suTela.estado != M21_FECHADO; }

static int jaTem(const char *imdb) {
  int i;
  for (i = 0; i < nCartas; i++) if (!strcmp(cartas[i].imdb, imdb)) return 1;
  for (i = 0; i < nVistos; i++) if (!strcmp(vistos[i], imdb)) return 1;
  return 0;
}

// Uma carta do item, se servir: id do IMDb, com titulo, ainda nao mostrado e,
// num perfil infantil, de classificacao livre/10 anos.
static void cartaDe(const CatItem *it, const char *tipo, int infantil) {
  Carta *c;
  // Id com ':' e episodio (Continuar assistindo): a serie ja entra pelo id dela.
  if (nCartas >= SU_CARTAS || !it || strncmp(it->imdb, "tt", 2) || strchr(it->imdb, ':') || strcmp(it->tipo, tipo) ||
      !it->titulo[0] || jaTem(it->imdb) || (!mostrarAssistidos && (cat_visto(it) || diario_titulo(0, it->imdb, NULL)))) return;
  if (infantil && !perfil_infantil_classif_ok(it->classificacao)) return;
  c = &cartas[nCartas++];
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", it->imdb);
  snprintf(c->titulo, sizeof c->titulo, "%s", it->titulo);
  snprintf(c->meta, sizeof c->meta, "%s", it->meta);
  // So https, e curto e sem parametros: endereco de cartaz com chave embutida
  // (PostersPlus, ate 2 KB) nao vai para o celular de um visitante.
  if (!strncmp(it->poster, "https://", 8) && strlen(it->poster) < sizeof c->poster && !strchr(it->poster, '?'))
    snprintf(c->poster, sizeof c->poster, "%.*s", (int)(sizeof c->poster - 1), it->poster);
  // Cartaz local ou com chave: o endereco publico do mesmo id (metahub, o do
  // Cinemeta), que nao diz nada sobre a conta.
  else snprintf(c->poster, sizeof c->poster, "https://images.metahub.space/poster/medium/%.20s/img", it->imdb);
}

// O BARALHO: o que a Home ja mostra. Filmes primeiro, uma carta de cada
// fileira por volta (variedade), comecando num ponto sorteado; depois o resto
// do catalogo; e series so se os filmes nao encherem a rodada.
static void montarBaralho(void) {
  static const char *const TIPOS[] = { "movie", "series" };
  static int semeado;
  int nf = cat_n_fileiras(), n = cat_n(), volta, f, t, i, infantil = perfil_infantil_ativo();
  if (!semeado) { srand((unsigned)time(NULL)); semeado = 1; }
  nCartas = 0;
  for (t = 0; t < 2 && nCartas < SU_CARTAS; t++) {
    for (volta = 0; volta < 40 && nCartas < SU_CARTAS; volta++)
      for (f = 0; f < nf && nCartas < SU_CARTAS; f++) {
        const CatFileira *fl = cat_fileira(f);
        if (!fl || fl->n <= volta || strstr(fl->chave, "continue_watching")) continue;
        cartaDe(cat_item(fl->ini + (volta + (int)((unsigned)rand() % (unsigned)fl->n)) % fl->n), TIPOS[t], infantil);
      }
    if (n > 0) {
      int ini = (int)((unsigned)rand() % (unsigned)n);
      for (i = 0; i < n && nCartas < SU_CARTAS; i++) cartaDe(cat_item((ini + i) % n), TIPOS[t], infantil);
    }
  }
  for (f = 0; f < nCartas && nVistos < SU_VISTOS_MAX; f++)
    memcpy(vistos[nVistos++], cartas[f].imdb, sizeof vistos[0]);
}

#include "salapagina.h"
#include "relogiocap.h"
#include "horafmt.h"

static size_t poe(size_t k, const char *s) {
  size_t n = strlen(s);
  if (!k || k + n >= sizeof pag) return 0;
  memcpy(pag + k, s, n + 1);
  return k + n;
}
static size_t poeTexto(size_t k, const char *chave, const char *s) {
  char t[1200];
  t[0] = 0;
  if (s && s[0] && !sala_json_texto(t, sizeof t, s)) return 0;
  k = poe(k, "\""); k = poe(k, chave); k = poe(k, "\":\""); k = poe(k, t);
  return poe(k, "\"");
}

static int montarPagina(void) {
  static const char *const T[][2] = {
    { "t", "Sessão" }, { "nome", "Seu nome" }, { "entrar", "Participar" }, { "sim", "Sim" }, { "nao", "Não" },
    { "esp", "Esperando a TV começar…" }, { "outros", "Esperando os outros…" }, { "tv", "Olhe para a TV!" },
    { "fim", "A sessão terminou." }, { "de", "%d de %d" } };
  size_t k, i;
  pag[0] = 0;
  k = (size_t)snprintf(pag, sizeof pag, "%s", PAG_A);
  k = poe(k, "[");
  for (i = 0; i < (size_t)nCartas; i++) {
    k = poe(k, i ? ",{" : "{");
    k = poeTexto(k, "t", cartas[i].titulo); k = poe(k, ",");
    k = poeTexto(k, "m", cartas[i].meta); k = poe(k, ",");
    k = poeTexto(k, "p", cartas[i].poster);
    k = poe(k, "}");
  }
  k = poe(k, "],T={");
  for (i = 0; i < sizeof T / sizeof *T; i++) {
    if (i) k = poe(k, ",");
    k = poeTexto(k, T[i][0], i18n(T[i][1]));
  }
  k = poe(k, "}");
  k = poe(k, PAG_B);
  return k > 0;
}


static int destino;
static long long verificarEm;
static float transicaoMs;
static int linhaPreparar, suManual;
#define SU_TRANSICAO_MS 160.0f

static int reduzido(void) {
  return anim_politica_reduzida || ajustes_animacoes_reduzidas();
}

static void publicar(void) {
  char j[2048];
  if (sala_estado_json(&sala, j, sizeof j)) celular_status(j);
}

static void convidar(void) {
  if (suspensa || suConvite[0]) return;
  viaCompanion = !semBaralho && sala.fase == SALA_ENTRANDO && !perfil_infantil_ativo() &&
    companion_convidar_perfil(COMP_MOTIVO_GRUPO, suConvite, sizeof suConvite);
}

static void conectar(void) {
  verificarEm = tempoMs + 2000;
  if (!celular_sessao_rede()) {
    if (!celular_url()[0] || celular_sessao_ip_mudou()) {
      celular_fechar();
      celular_sessao_opcoes(SU_VALIDADE_S, 1);
      if (!celular_abrir_sessao("Nuvio", pag)) { semRede = 1; return; }
      if (suUrl[0] && strcmp(suUrl, celular_url())) {
        // Com outro endereco os telefones precisam entrar de novo.
        sala_iniciar(&sala, nCartas);
        suConvite[0] = 0;
      }
    } else { semRede = 1; return; }
  }
  const char *url = celular_url();
  const char *codigo = strrchr(url, '/');
  snprintf(suUrl, sizeof suUrl, "%s", url);
  snprintf(suCodigo, sizeof suCodigo, "%s", codigo ? codigo + 1 : "");
  semRede = 0;
  suFoco = 0;
  for (int i = 0; i < sala.nGente; i++) sala.g[i].ultimoMs = tempoMs;
  publicar();
  convidar();
}

static void novaRodada(void) {
  Sala participantes = sala;
  char estado[2048];
  suFoco = viaCompanion = suManual = 0;
  suConvite[0] = 0;
  transicaoMs = SU_TRANSICAO_MS;
  linhaPreparar = 0;
  montarBaralho();
  if (!nCartas && nVistos) { nVistos = 0; montarBaralho(); }
  semBaralho = nCartas == 0;
  sala_iniciar(&sala, nCartas);
  sala.nGente = participantes.nGente;
  for (int i = 0; i < sala.nGente; i++) {
    sala.g[i] = participantes.g[i];
    sala.g[i].visto = sala.g[i].sim = 0;
    sala.g[i].ultimoMs = tempoMs;
  }
  if (!montarPagina()) {
    semBaralho = 1;
    nCartas = sala.nCartas = 0;
    if (!montarPagina()) { salaui_fechar(); return; }
  }
  if (sala_estado_json(&sala, estado, sizeof estado) && celular_sessao_renovar(pag, estado)) {
    if (!sala.nGente) convidar();
    return;
  }
  conectar();
}

static int abrirTela(void) {
  linhaPreparar = suManual = 0;
  return modal21_p5_abrir(&suTela, MODAL21_FORMA_TELA, modal21_p5_origem_padrao(), 0,
                          (GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, 1, 0, reduzido());
}

void salaui_abrir(void) {
  if (suspensa) {
    salaui_fechar();
    modal21_p5_atualizar(&suTela, 1);
  }
  if (aberta || !salaui_disponivel() || !abrirTela()) return;
  celular_fechar();
  aberta = 1;
  nVistos = semRede = mostrarAssistidos = destino = suspensa = 0;
  tempoMs = 1;
  pediu[0] = suUrl[0] = suCodigo[0] = 0;
  sala_iniciar(&sala, 0);
  novaRodada();
}

static void fecharTela(void) {
  modal21_p5_fechar(&suTela);
}

void salaui_fechar(void) {
  if (!aberta) return;
  aberta = suspensa = destino = 0;
  fecharTela();
  celular_fechar();
}

void salaui_verificar_destino(int atual) {
  if (suspensa && !destino && suspensa != atual) salaui_fechar();
}

int salaui_pediu_ajustes(void) {
  int pedido = destino;
  destino = 0;
  return pedido;
}

void salaui_retornar(int de) {
  if (!aberta || suspensa != de) return;
  // A tecla Voltar pode chegar durante os 180 ms de saida.
  if (suTela.estado == M21_FECHANDO) modal21_p5_atualizar(&suTela, 1);
  if (!abrirTela()) { salaui_fechar(); return; }
  suspensa = 0;
  if (de == SALAUI_FONTES) novaRodada();
  else conectar();
}

int salaui_pediu_titulo(char *imdb, size_t n) {
  if (!pediu[0]) return 0;
  snprintf(imdb, n, "%s", pediu);
  pediu[0] = 0;
  return 1;
}

// A regra geral ainda informa a maioria. Na votacao da noite so a unanimidade
// libera Reproduzir, tanto na TV quanto na pagina dos participantes.
static void publicarMudanca(const Sala *antes) {
  if (sala.fase == SALA_DECIDIDO && !sala.unanime) {
    sala.fase = SALA_SEM_ACORDO;
    sala.vence = -1;
  }
  if (suManual && !antes->nGente && sala.nGente > 0) suFoco = 0;
  if (antes->fase < SALA_DECIDIDO && sala.fase >= SALA_DECIDIDO) {
    transicaoMs = reduzido() ? SU_TRANSICAO_MS : 0.0f;
    suFoco = 0;
  }
  if (sala.nGente > antes->nGente && suConvite[0] && sala.fase < SALA_DECIDIDO &&
      (sala.nGente == SALA_GENTE_MAX || !strcmp(sala.g[sala.nGente-1].nome, suConvite))) {
    viaCompanion = 0;
    suConvite[0] = 0;
    suFoco = 0;
  }
  publicar();
}

void salaui_atualizar(float dt) {
  char m[160];
  modal21_p5_atualizar(&suTela, dt);
  if (suTela.estado == M21_FECHADO && !aberta) {
    if (suUrl[0] || sala.nGente) {
      celb_qr_soltar();
      memset(&sala, 0, sizeof sala);
      memset(suUrl, 0, sizeof suUrl);
      memset(suCodigo, 0, sizeof suCodigo);
    }
    return;
  }
  if (transicaoMs < SU_TRANSICAO_MS) {
    if (reduzido()) {
      transicaoMs = SU_TRANSICAO_MS;
    } else if (dt > 0.0f) {
      transicaoMs += dt * 1000.0f;
      if (transicaoMs >= SU_TRANSICAO_MS) transicaoMs = SU_TRANSICAO_MS;
    }
  }
  if (!aberta) return;
  tempoMs += (long long)(dt * 1000.0f);
  if (tempoMs >= verificarEm && sala.fase < SALA_DECIDIDO) {
    verificarEm = tempoMs + 2000;
    if (semRede || !celular_url()[0]) {
      if (!celular_url()[0]) suConvite[0] = 0;
      conectar();
    }
    else if (!celular_sessao_rede()) {
      semRede = 1;
      suFoco = viaCompanion = 0;
      suConvite[0] = 0;
    }
  }
  if (semRede) return;
  if (celular_pegar(m, sizeof m)) {
    Sala antes = sala;
    if (sala_mensagem_em(&sala, m, tempoMs) == SALA_OK) publicarMudanca(&antes);
    memset(m, 0, sizeof m);
  }
  Sala antes = sala;
  if (sala_expirar(&sala, tempoMs, 45000) > 0) publicarMudanca(&antes);
}

static int ultimoBotao(void) {
  return semRede || semBaralho || sala.fase == SALA_DECIDIDO || viaCompanion ? 2 : 1;
}

// S-29. Antes da primeira entrada, sala_comecar não pode começar uma
// votação. O QR tem a tela para si, salvo no fluxo de convite do Companion.
// Navegar exibe o código e os controles manuais do Fluxo 09.
static int suEsperaCelular(void) {
  return !suManual && !semRede && !semBaralho && !viaCompanion && !suConvite[0] &&
         suUrl[0] && sala.fase == SALA_ENTRANDO && !sala.nGente && sala.nCartas > 0;
}

int salaui_mostra_relogio(void) {
  return aberta && !suspensa && suEsperaCelular();
}

static void suMostrarControles(int i, int j) {
  (void)i;
  (void)j;
  if (!salaui_mostra_relogio() || !modal21_p5_pode_ativar(&suTela)) return;
  suManual = 1;
  suFoco = ultimoBotao();
}

static int interativa(void) {
  return aberta && !suspensa && !suEsperaCelular() && transicaoMs >= SU_TRANSICAO_MS &&
         modal21_p5_pode_ativar(&suTela);
}

static void suAtivar(int i, int unused) {
  (void)unused;
  if (!interativa()) return;
  if (i == ultimoBotao()) { salaui_fechar(); return; }
  if (semRede || semBaralho) {
    if (i == 0) {
      destino = suspensa = semRede ? SALAUI_REDE : SALAUI_FONTES;
      fecharTela();
    } else if (semRede) conectar();
    else {
      mostrarAssistidos = 1;
      novaRodada();
    }
  } else if (sala.fase == SALA_DECIDIDO && i == 0) {
    if (sala.vence >= 0 && sala.vence < nCartas) snprintf(pediu, sizeof pediu, "%s", cartas[sala.vence].imdb);
    salaui_fechar();
  } else if (sala.fase >= SALA_DECIDIDO) novaRodada();
  else if (i == 1) { viaCompanion = 0; suFoco = 0; }
  else if (sala.fase == SALA_ENTRANDO) {
    if (sala_comecar(&sala)) {
      viaCompanion = 0;
      suConvite[0] = 0;
      publicar();
    }
  } else {
    Sala antes = sala;
    sala_encerrar(&sala);
    publicarMudanca(&antes);
  }
}

static void suFocar(int i, int unused) {
  (void)unused;
  if (interativa() && i <= ultimoBotao()) suFoco = i;
}

int salaui_evento(const SDL_Event *e) {
  int ativar = 0;
  if (!aberta || suspensa) return 0;
  if (modal21_p5_evento(&suTela, e, &ativar, NULL)) {
    if (suTela.estado == M21_FECHANDO || suTela.estado == M21_FECHADO) salaui_fechar();
    else if (ativar) suAtivar(suFoco, 0);
    return 1;
  }
  if (suEsperaCelular() && e->type == SDL_KEYDOWN &&
      (e->key.keysym.sym == SDLK_LEFT || e->key.keysym.sym == SDLK_RIGHT ||
       e->key.keysym.sym == SDLK_UP || e->key.keysym.sym == SDLK_DOWN)) {
    suMostrarControles(0, 0);
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return e->type == SDL_KEYUP || e->type == SDL_TEXTINPUT || e->type == SDL_TEXTEDITING;
  if (e->key.keysym.sym == SDLK_DELETE) salaui_fechar();
  if (interativa()) {
    if (e->key.keysym.sym == SDLK_LEFT && suFoco > 0) suFoco--;
    if (e->key.keysym.sym == SDLK_RIGHT && suFoco < ultimoBotao()) suFoco++;
  }
  return 1;
}

// Grade da Tela F09, em coordenadas de projeto (1920 x 1080).
static void suBox(GfxRect r, float raio, unsigned cor, float a) {
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static void suPainel(float x, float y, float w, float h, float a) {
  suBox((GfxRect){x, y, w, h}, NV_R_PANEL, ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, a);
}

static void suInterno(float x, float y, float w, float h, float a) {
  suBox((GfxRect){x, y, w, h}, NV_R_TILE, ajustes_vidro() ? NV_C_GLASS_ISLAND : NV_C_GLASS_TINTA, a);
}

static float suLinha(TxtEstilo estilo, const char *s, float x, float cy, float w, unsigned cor, float a) {
  TxtLinha t = txt_linha_corta_bruta(estilo, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(t, x, cy - t.h * 0.5f, a * GFX_TOK_A(cor));
  return t.w;
}

static void suTexto(const char *s, float x, float y, float w, int linhas, float a) {
  txt_bloco_corta_bruto(TXT_PAPEL_CAPTION, s, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 22,
                        a * GFX_TOK_A(NV_C_GLASS_FG_66), linhas);
}

// NULL para selo de texto, "" para ponto de status, ou o icone do selo.
static float suSeloIcone(const char *s, float x, float y, float limite, unsigned estado,
                         const char *icone, float a) {
  float recuo = !icone ? 12 : *icone ? 34 : 25;
  unsigned cor = estado ? estado : NV_C_GLASS_FG_88;
  TxtLinha t = txt_linha_corta_bruta(TXT_PAPEL_MIN, s, GFX_TOK_BYTES(cor), 255, limite - recuo - 12);
  float w = t.w + recuo + 12;
  if (x < 0) x = -x - w;
  unsigned fundo = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
  suBox((GfxRect){x, y, w, 28}, 14, estado ? estado : fundo, estado ? a * 0.12f : a);
  if (icone && *icone) gfx_icone((GfxRect){x+12, y+6, 16, 16}, icone, GFX_TOK_RGB(cor), a);
  else if (icone) suBox((GfxRect){x+12, y+10, 7, 7}, 3.5f, estado, a);
  txt_desenhar_alpha(t, x + recuo, y + 14 - t.h * 0.5f, a * GFX_TOK_A(cor));
  return w;
}

static float suSelo(const char *s, float x, float y, float limite, unsigned estado, float a) {
  return suSeloIcone(s, x, y, limite, estado, estado ? "" : NULL, a);
}

static void suAvatar(const char *nome, float x, float cy, float d, int indice, float a) {
  static const unsigned cores[] = {NV_C_PROFILE_1, NV_C_PROFILE_3, NV_C_PROFILE_4,
                                   NV_C_PROFILE_5, NV_C_PROFILE_2, NV_C_PROFILE_6};
  char inicial[5] = {0};
  if (!nome || !*nome) return;
  size_t n = 1;
  while (n < 4 && nome[n] && ((unsigned char)nome[n] & 0xc0) == 0x80) n++;
  memcpy(inicial, nome, n);
  TxtLinha t = txt_linha_bruta(TXT_PAPEL_LABEL_S, inicial, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  suBox((GfxRect){x, cy-d/2, d, d}, d/2, cores[indice % 6], a * 0.42f);
  txt_desenhar_alpha(t, x + (d-t.w)/2, cy-t.h/2, a);
}

static void suRelogio(float direita, float cy, float a) {
  const ContaPerfil *pf = perfis_item_ativo();
  char hora[16];
  if (layout_tv_ativo()) {   // na TV, a mesma hora e o mesmo rosto da capsula
    hora_tela_t(hora, sizeof hora, time(NULL));
    rel_desenhar(direita, cy, hora, a);
    return;
  }
  time_t agora = time(NULL);
  struct tm local;
  localtime_r(&agora, &local);
  strftime(hora, sizeof hora, "%H:%M", &local);
  suAvatar(pf && pf->nome[0] ? pf->nome : "A", direita-36, cy, 36, 0, a);
  suBox((GfxRect){direita-51, cy-10, 1, 20}, 0, NV_C_GLASS_DIVIDER, a);
  suLinha(TXT_PAPEL_BODY, hora, direita-66-txt_largura(TXT_PAPEL_BODY, hora), cy, 90, NV_C_GLASS_FG, a);
}

static void suPoster(const Carta *c, GfxRect r, float a) {
  GLuint tex = tex_obter_larg(c->poster, (int)r.w);
  if (!tex) {
    suBox(r, NV_R_CARD, NV_C_GLASS_SEG, a);
    return;
  }
  gfx_arte_cover(r, tex, tex_aspecto(c->poster), NV_R_CARD, 0, a);
}

// A caixa ja mede o peso forte: so a placa, a tinta e o peso acompanham o foco.
static void suBotaoVivo(GfxRect r, const char *rotulo, const char *icone, float f, float a) {
  static const TxtEstilo pesos[] = {TXT_PAPEL_BODY_L, TXT_PAPEL_T22B};
  unsigned tinta = ajustes_tinta_sobre_acento();
  float cor[3], offset = icone ? MODAL21_BOTAO_ICONE + MODAL21_BOTAO_ICONE_GAP : 0;
  TxtLinha l[2];
  for (int i = 0; i < 3; i++)
    cor[i] = anim_mistura((float)(NV_C_GLASS_FG >> (24 - 8 * i) & 255u), (float)(tinta >> (16 - 8 * i) & 255u), f) / 255.0f;
  if (f > 0) {
    float red, green, blue;
    ajustes_acento(&red, &green, &blue);
    gfx_cor(r, 0.5f, red, green, blue, a * f);
  }
  for (int i = 0; i < 2; i++)
    l[i] = txt_linha_corta_bruta(pesos[i], rotulo, 255, 255, 255, 255, r.w - offset - 24);
  float inicio = r.x + (r.w - anim_mistura((float)l[0].w, (float)l[1].w, f) - offset) / 2;
  if (icone) gfx_icone((GfxRect){inicio, r.y + 17, 22, 22}, icone, cor[0], cor[1], cor[2], a);
  for (int i = 0; i < 2; i++) {
    float peso = i ? f : 1 - f;
    if (peso > 0) txt_desenhar_tom(l[i], inicio + offset, r.y + (r.h - l[i].h) / 2, cor[0], cor[1], cor[2], a * peso);
  }
}

static float suBotao(float x, float y, const char *rotulo, const char *icone, int i, float a) {
  // A medida independe da disponibilidade de texturas no quadro do crossfade.
  float largura = txt_largura(TXT_PAPEL_BODY_L_STRONG, rotulo) + 2 * MODAL21_BOTAO_PAD_X;
  if (icone) largura += MODAL21_BOTAO_ICONE + MODAL21_BOTAO_ICONE_GAP + 20;
  GfxRect r = {x, y, largura, MODAL21_BOTAO_H};
  static const char dono;
  suBotaoVivo(r, rotulo, icone, foco_vivo(&dono, i, suFoco == i), a);
  if (interativa()) ponteiro_alvo(x,y,r.w,r.h,suFocar,suAtivar,i,0);
  return x+largura+MODAL21_BOTAO_GAP;
}

static void suBaralho(float a) {
  char rot[160];
  int n = nCartas < 4 ? nCartas : 4;
  suPainel(120, 407, 1282, 505, a);
  snprintf(rot, sizeof rot, i18n("Baralho de hoje · %d títulos"), nCartas);
  suLinha(TXT_PAPEL_LABEL_S, rot, 146, 442, 870, NV_C_GLASS_FG, a);
  snprintf(rot, sizeof rot, i18n("%d de %d na prévia"), n, nCartas);
  suSelo(rot, -1376, 429, 340, 0, a);
  for (int i = 0; i < n; i++) {
    const Carta *c = &cartas[i];
    float x = 146 + i * 312.5f;
    suPoster(c, (GfxRect){x, 472, 292.5f, 368}, a);
    suLinha(TXT_PAPEL_CAPTION_STRONG, c->titulo, x, 860, 292, NV_C_GLASS_FG, a);
    suLinha(TXT_PAPEL_MIN, c->meta, x, 881, 292, NV_C_GLASS_FG_55, a);
  }
}

static void suIcone(float x, float cy, float d, const char *icone, unsigned cor, float a) {
  suBox((GfxRect){x, cy-d/2, d, d}, d/2, cor, a * 0.12f);
  gfx_icone((GfxRect){x+d/4, cy-d/4, d/2, d/2}, icone, GFX_TOK_RGB(cor), a);
}

static int suVotaram(const Sala *s) {
  int n = 0;
  for (int i = 0; i < s->nGente; i++) if (s->g[i].visto) n++;
  return n;
}

// Em S05 a TV encabeca a lista mesmo se nenhum telefone entrou. O telefone
// com o mesmo nome do perfil ocupa essa linha uma unica vez, sem alterar votos.
static const char *suAnfitriao(void) {
  const ContaPerfil *pf = perfis_item_ativo();
  return pf && pf->nome[0] ? pf->nome : i18n("Esta TV");
}

static int suConvidados(const Sala *s, const char **nomes) {
  int n = 0, encontrou = 0;
  const char *tv = semRede ? suAnfitriao() : NULL;
  for (int i = 0; i < s->nGente; i++) {
    if (tv && !encontrou && !strcmp(tv, s->g[i].nome)) encontrou = 1;
    else nomes[n++] = s->g[i].nome;
  }
  return n;
}

// Enumerar apenas quando a lista cabe no cartao e a concordancia e plural.
static int suListaNomes(char *lista, size_t tamanho) {
  const char *nomes[SALA_GENTE_MAX];
  int n = suConvidados(&sala, nomes);
  if (n < 2 || n > 4) return 0;
  char inicio[4 * (SALA_NOME_MAX + 2)];
  int pos = 0;
  for (int i = 0; i < n-1; i++)
    pos += snprintf(inicio+pos, sizeof inicio-pos, "%s%s", i ? ", " : "", nomes[i]);
  snprintf(lista, tamanho, i18n("%s e %s"), inicio, nomes[n-1]);
  return txt_largura(TXT_PAPEL_CAPTION, lista) <= 200;
}

static float suPessoas(const Sala *s, float y, float a) {
  char texto[96];
  int final = s->fase >= SALA_DECIDIDO;
  int pendente = !final && !semRede && suConvite[0] && s->nGente < SALA_GENTE_MAX;
  const char *convidados[SALA_GENTE_MAX];
  int n = semRede ? 1 + suConvidados(s, convidados) : s->nGente + pendente;
  float passo = n > 4 ? 54 : 74;
  float h = n ? 105 + n * passo : 148;
  suPainel(1446, y, 404, h, a);
  suLinha(TXT_PAPEL_LABEL_S, semRede ? i18n("Últimos na sala") : i18n("Na sala"), 1470, y+37, 200, NV_C_GLASS_FG, a);
  if (final) snprintf(texto, sizeof texto, i18n("%d votaram"), suVotaram(s));
  else snprintf(texto, sizeof texto, i18n("%d pessoas"), n);
  suSeloIcone(semRede ? i18n("Sem rede") : texto, -1826, y+24, 148,
              semRede ? NV_C_PRESSURE_CRIT : s->unanime ? NV_C_PRESSURE_OK : 0, NULL, a);
  suInterno(1470, y+69, 356, h-93, a);
  if (!n) suTexto(i18n("Ninguém entrou ainda."), 1484, y+85, 320, 1, a);
  for (int i = 0; i < n; i++) {
    int entrou = i < s->nGente;
    float cy = y+75 + (i+0.5f)*passo;
    const char *nome = entrou ? s->g[i].nome : suConvite;
    if (semRede) nome = i == 0 ? suAnfitriao() : convidados[i-1];
    if (semRede ? i == 0 : entrou) suBox((GfxRect){1480, cy-passo/2+4, 336, passo-8}, NV_R_CARD,
                                   ajustes_vidro() ? NV_C_GLASS_SEG : NV_C_SOLID_SEG, a);
    suAvatar(nome, 1494, cy, n > 4 ? 36 : 44, i, a);
    const char *estado = entrou ? i18n("Entrou") : i18n("Entrando…");
    if (semRede) estado = i == 0 ? i18n("Você · esta TV") : i18n("Volta ao reconectar");
    else if (final && s->g[i].visto) estado = i18n("Votou");
    else if (entrou && s->fase == SALA_VOTANDO) {
      snprintf(texto, sizeof texto, i18n("%d de %d"), sala_votos(s,i), nCartas);
      estado = texto;
    }
    unsigned cor = semRede ? 0 : entrou ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;
    float w = suSelo(estado, -1802, cy-14, 176, cor, a);
    suLinha(TXT_PAPEL_BODY_L_STRONG, nome, 1552, cy, 238-w, NV_C_GLASS_FG, a);
  }
  return y+h+20;
}

static void suResumo(float y, const char *icone, unsigned cor, const char *meta, const char *titulo,
                     const char *texto, const char *selo, float a) {
  suPainel(1446, y, 404, 218, a);
  suIcone(1470, y+46, 44, icone, cor, a);
  suLinha(TXT_PAPEL_MIN, meta, 1528, y+35, 298, NV_C_GLASS_FG_55, a);
  suLinha(TXT_PAPEL_LABEL_S, titulo, 1528, y+55, 298, NV_C_GLASS_FG, a);
  suTexto(texto, 1470, y+84, 356, 3, a);
  if (viaCompanion && !semRede && !semBaralho && sala.fase < SALA_DECIDIDO)
    suSeloIcone(selo, 1470, y+165, 356, 0, "aj_wifi", a);
  else if (selo && *selo) suSelo(selo, 1470, y+165, 356, cor == NV_C_PRESSURE_OK ? cor : 0, a);
}

static void suInstrucoes(float y, float a) {
  char codigo[128], previa[160];
  snprintf(codigo, sizeof codigo, i18n("Leia o QR ou digite %s"), suCodigo);
  snprintf(previa, sizeof previa, i18n("Passe pelos %d títulos do baralho de hoje."), nCartas);
  const char *titulos[] = {codigo, i18n("Vote sim no celular"), i18n("Toque a escolha unânime")};
  const char *corpos[] = {i18n("Celulares no mesmo Wi-Fi entram na hora."), previa,
                           i18n("Quando todos concordarem, dê Play na TV.")};
  suPainel(1446, y, 404, 281, a);
  suLinha(TXT_PAPEL_LABEL_S, i18n("Como funciona a votação"), 1470, y+35, 356, NV_C_GLASS_FG, a);
  suInterno(1470, y+62, 356, 195, a);
  for (int i=0; i<3; i++) {
    char numero[2] = {(char)('1'+i), 0};
    float cy = y+96+54*i;
    suBox((GfxRect){1484,cy-15,30,30},15,NV_C_GLASS_CHIP,a);
    suLinha(TXT_PAPEL_MIN, numero, 1495, cy, 16, NV_C_GLASS_FG, a);
    suLinha(TXT_PAPEL_CAPTION_STRONG, titulos[i], 1526, cy-10, 286, NV_C_GLASS_FG, a);
    txt_bloco_corta_bruto(TXT_PAPEL_MIN, corpos[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 1526, cy+2,
                          i == 2 ? 254 : 286, 19, a*GFX_TOK_A(NV_C_GLASS_FG_55), i == 2 ? 2 : 1);
  }
}

static void suCabecalho(const char *meta, float a) {
  float w = suLinha(TXT_PAPEL_DISPLAY, i18n("Votação da noite"), 120, 63, 820, NV_C_GLASS_FG, a);
  suLinha(TXT_PAPEL_CAPTION, meta, 144+w, 63, 1500-w, NV_C_GLASS_FG_66, a);
}

static void suDigitos(float x, float y, float a) {
  for (int i = 0; suCodigo[i]; i++) {
    char letra[] = {suCodigo[i], 0};
    x += suLinha(TXT_PAPEL_HERO, letra, x, y, 60, NV_C_GLASS_FG, a) + 16;
  }
}

static void suEnviado(float y, float a) {
  char titulo[256], texto[512], selo[128];
  suInterno(966, 194, 410, 132, a);
  suIcone(986, 239, 48, "aj_smartphone", NV_C_PRESSURE_OK, a);
  snprintf(titulo, sizeof titulo, i18n("Enviado ao celular de %s"), suConvite);
  suLinha(TXT_PAPEL_SECTION, titulo, 1048, 228, 314, NV_C_GLASS_FG, a);
  snprintf(texto, sizeof texto, i18n("Código da sala %s"), suCodigo);
  suLinha(TXT_PAPEL_CAPTION, texto, 1048, 254, 310, NV_C_GLASS_FG_66, a);
  snprintf(selo, sizeof selo, i18n("Aguardando %s tocar em Entrar"), suConvite);
  suSelo(selo, 986, 277, 370, NV_C_PRESSURE_WARN, a);
  snprintf(titulo, sizeof titulo, i18n("Enviado direto para %s"), suConvite);
  snprintf(texto, sizeof texto, i18n("%s recebeu um aviso no app Companion do Nuvio. Quem mais quiser ainda pode ler o QR ou digitar %s."), suConvite, suCodigo);
  snprintf(selo, sizeof selo, i18n("Mesmo Wi-Fi · Sala %s"), suCodigo);
  suResumo(y, "aj_smartphone", NV_C_PRESSURE_OK, i18n("Convite via Companion"), titulo, texto, selo, a);
}

// xDP83 / HxByk. A placa inclui a margem branca do símbolo real de celular.c.
static void suEntradaSemParticipantes(float a) {
  enum { NV_SU_QR_LADO = 360, NV_SU_QR_TOPO = 200, NV_SU_SESSAO_CY = 86 };
  const float margem = 2 * NV_SP_TV_SAFE, lado = NV_SU_QR_LADO, topo = NV_SU_QR_TOPO;
  const float x = margem + lado + NV_SP_FLOW00_IME;
  const float largura = NV_TELA_W - margem - x;
  const float recuo = NV_SP_BUTTONS;
  f07_social_fundo(a);
  suLinha(TXT_VOD_40B, i18n("Sessão"), margem, NV_SU_SESSAO_CY, largura, NV_C_GLASS_FG, a);
  suBox((GfxRect){margem, topo, lado, lado}, NV_R_PANEL, NV_C_QR_PAPER, a);
  celb_qr_desenhar_placa(suUrl, margem + recuo, topo + recuo, lado - 2 * recuo, 0, a);
  if (salaui_mostra_relogio() && modal21_p5_pode_ativar(&suTela))
    ponteiro_alvo(margem, topo, lado, lado, NULL, suMostrarControles, 0, 0);
  suLinha(TXT_VOD_28B, i18n("Aponte a câmera para o código"), x, topo + NV_SP_ITEMS,
          largura, NV_C_GLASS_FG, a);
  suLinha(TXT_VOD_21R, i18n("Celular e TV na mesma rede Wi-Fi."), x, topo + NV_MARGEM_Y,
          largura, NV_C_GLASS_FG_66, a);
  const float centro = topo + NV_MARGEM_Y + MODAL21_BOTAO_H;
  const float avanco = NV_SP_BLOCKS + MODAL21_BOTAO_ICONE_GAP;
  gfx_icone((GfxRect){x, centro - NV_SP_BLOCKS * .5f, NV_SP_BLOCKS, NV_SP_BLOCKS},
            "aj_users", GFX_TOK_RGB(NV_C_GLASS_FG_66), a * GFX_TOK_A(NV_C_GLASS_FG_66));
  suLinha(TXT_VOD_22M, i18n("Ninguém entrou ainda."), x + avanco, centro,
          largura - avanco, NV_C_GLASS_FG_88, a);
}

static void suEntrada(const Sala *s, float a) {
  char meta[160];
  if (suConvite[0]) snprintf(meta, sizeof meta, i18n("%d entraram · 1 entrando"), s->nGente);
  else snprintf(meta, sizeof meta, i18n("%d entraram"), s->nGente);
  suCabecalho(meta, a);
  suPainel(120, 135, 1282, 250, a);
  celb_qr_desenhar_placa(suUrl, 146, 161, 198, NV_R_BADGE, a);
  float y = suPessoas(s, 135, a);
  float x = 376;
  if (viaCompanion) suEnviado(y, a);
  else {
    x += suSelo(i18n("Sala aberta"), 376, 190, 280, NV_C_PRESSURE_OK, a) + 12;
    suInterno(1128, 183, 248, 154, a);
    suIcone(1148, 221, 38, "aj_wifi", NV_C_PRESSURE_OK, a);
    suLinha(TXT_PAPEL_CAPTION_STRONG, i18n("Mesmo Wi-Fi"), 1148, 260, 208, NV_C_GLASS_FG, a);
    txt_bloco_corta_bruto(TXT_PAPEL_MIN, i18n("Não precisa de conta nos celulares convidados."),
                          GFX_TOK_BYTES(NV_C_GLASS_FG), 1148, 280, 208, 20, a*GFX_TOK_A(NV_C_GLASS_FG_66), 2);
    suInstrucoes(y, a);
  }
  suLinha(TXT_PAPEL_CAPTION, i18n("Código da sala"), x, 204, 920-x, NV_C_GLASS_FG_66, a);
  suDigitos(376, viaCompanion ? 254 : 260, a);
  suLinha(TXT_PAPEL_BODY, i18n("Celulares no mesmo Wi-Fi entram com este código."), 376, 316,
          viaCompanion ? 574 : 720, NV_C_GLASS_FG_66, a);
  // O QR e a entrada manual abrem exatamente o mesmo endereco na LAN.
  if (!strncmp(suUrl, "http://", 7))
    suLinha(TXT_PAPEL_CAPTION, suUrl+7, 376, 346, 570, NV_C_GLASS_FG_66, a);
  suBaralho(a);
  const char *acao = s->fase == SALA_VOTANDO ? i18n("Encerrar votação") : i18n("Iniciar votação");
  x = suBotao(120, 934, acao, "aj_play", 0, a);
  if (viaCompanion) x = suBotao(x, 934, i18n("Usar código QR"), "aj_qr-code", 1, a);
  suBotao(x, 934, i18n("Fechar"), NULL, viaCompanion ? 2 : 1, a);
}

static void suBarra(float x, float y, float largura, int votos, unsigned cor, float a) {
  suBox((GfxRect){x,y,largura,8}, 4, NV_C_GLASS_CHIP, a);
  if (votos && sala.nGente) suBox((GfxRect){x,y,largura*votos/sala.nGente,8}, 4, cor, a);
}

static void suDecidido(const int *ordem, int n, float a) {
  const Carta *c = &cartas[sala.vence];
  char texto[512], selo[128];
  int total = sala.nGente;
  snprintf(texto, sizeof texto, i18n("Decidido · %d de %d votaram"), suVotaram(&sala), total);
  suCabecalho(texto, a);
  suPainel(120, 151, 1282, 696, a);
  suPoster(c, (GfxRect){156,187,416,624}, a);
  snprintf(selo, sizeof selo, i18n("Unânime · %d de %d"), total, total);
  float w = suSeloIcone(selo, 616, 270, 380, NV_C_PRESSURE_OK, "aj_check", a);
  suLinha(TXT_PAPEL_CAPTION, i18n("Escolha de hoje"), 628+w, 284, 730-w, NV_C_GLASS_FG_66, a);
  suLinha(TXT_PAPEL_HERO, c->titulo, 616, 342, 750, NV_C_GLASS_FG, a);
  suLinha(TXT_PAPEL_BODY_L, c->meta, 616, 399, 750, NV_C_GLASS_FG, a);
  suInterno(616, 442, 750, 288, a);
  suLinha(TXT_PAPEL_CAPTION_STRONG, i18n("Placar final"), 640, 474, 350, NV_C_GLASS_FG_88, a);
  snprintf(texto, sizeof texto, i18n("%d títulos votados"), n);
  suLinha(TXT_PAPEL_MIN, texto, 1210, 474, 136, NV_C_GLASS_FG_55, a);
  for (int i = 0; i < n; i++) {
    int votos = sala_sins(&sala, ordem[i]);
    float y = 514 + i*56;
    unsigned cor = i ? NV_C_GLASS_FG_55 : NV_C_PRESSURE_OK;
    suLinha(i ? TXT_PAPEL_BODY : TXT_PAPEL_LABEL_S, cartas[ordem[i]].titulo, 640, y, 540,
            i ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG, a);
    snprintf(texto, sizeof texto, i18n("%d de %d"), votos, total);
    suLinha(TXT_PAPEL_CAPTION, texto, 1292, y, 65, cor, a);
    suBarra(640, y+16, 650, votos, cor, a);
  }
  snprintf(texto, sizeof texto, i18n("Todas as %d pessoas na sala disseram sim para %s. Aperte Reproduzir para começar agora nesta TV."), total, c->titulo);
  snprintf(selo, sizeof selo, i18n("%d de %d sims · Pronto para tocar"), total, total);
  suResumo(suPessoas(&sala,151,a), "aj_check", NV_C_PRESSURE_OK, i18n("Rodada encerrada"),
           i18n("Todos concordaram"), texto, selo, a);
  float x = suBotao(120, 875, i18n("Reproduzir"), "aj_play", 0, a);
  x = suBotao(x, 875, i18n("Nova rodada"), "aj_shuffle", 1, a);
  suBotao(x, 875, i18n("Fechar"), NULL, 2, a);
}

static void suSemAcordo(int melhor, int n, float a) {
  char texto[512];
  int votos = sala_sins(&sala, melhor);
  snprintf(texto, sizeof texto, i18n("Sem acordo · %d de %d votaram"), suVotaram(&sala), sala.nGente);
  suCabecalho(texto, a);
  suPainel(120, 143, 1282, 110, a);
  suIcone(148, 198, 62, "aj_shuffle", NV_C_PRESSURE_WARN, a);
  suLinha(TXT_PAPEL_TITLE, i18n("Nenhum título recebeu sim de todos."), 228, 182, 970, NV_C_GLASS_FG, a);
  suLinha(TXT_PAPEL_BODY, i18n("Uma nova rodada sorteia títulos que ninguém aqui viu. Todos continuam na sala."),
          228, 217, 970, NV_C_GLASS_FG_66, a);
  suSeloIcone(i18n("0 unânimes"), -1376, 184, 175, NV_C_PRESSURE_WARN, NULL, a);
  suPainel(120, 275, 1282, 552, a);
  suLinha(TXT_PAPEL_LABEL_S, i18n("Resultado da rodada"), 144, 311, 600, NV_C_GLASS_FG, a);
  snprintf(texto, sizeof texto, i18n("Mais perto: %s · %d de %d"), cartas[melhor].titulo, votos, sala.nGente);
  suSelo(texto, -1378, 297, 620, NV_C_PRESSURE_WARN, a);
  for (int i = 0; i < n; i++) {
    int j = i == n-1 && melhor >= n ? melhor : i;
    int sim = sala_sins(&sala, j);
    float x = 144 + i*312.5f;
    unsigned cor = j == melhor ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG_55;
    if (j == melhor) suBox((GfxRect){x,341,296,462}, NV_R_TILE,
                            ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
    else suInterno(x,341,296,462,a);
    suPoster(&cartas[j], (GfxRect){x+12,353,272,360}, a);
    suLinha(TXT_PAPEL_LABEL_S, cartas[j].titulo, x+16, 736, 264, NV_C_GLASS_FG, a);
    suBarra(x+16, 754, 264, sim, cor, a);
    if (sim == 1) snprintf(texto, sizeof texto, i18n("1 de %d disse sim"), sala.nGente);
    else snprintf(texto, sizeof texto, i18n("%d de %d disseram sim"), sim, sala.nGente);
    suLinha(TXT_PAPEL_CAPTION, texto, x+16, 780, 264, cor, a);
  }
  char nomes[160], corpo[512];
  if (suListaNomes(nomes, sizeof nomes))
    snprintf(corpo, sizeof corpo, i18n("Iniciar uma nova rodada mantém %s conectados — ninguém precisa ler o código de novo."), nomes);
  else snprintf(corpo, sizeof corpo, "%s", i18n("Iniciar uma nova rodada mantém todos conectados — ninguém precisa ler o código de novo."));
  if (sala.nGente-votos == 1)
    snprintf(texto, sizeof texto, i18n("Faltou 1 voto para %s"), cartas[melhor].titulo);
  else snprintf(texto, sizeof texto, i18n("Faltam %d votos para %s"), sala.nGente-votos, cartas[melhor].titulo);
  suResumo(suPessoas(&sala,143,a), "aj_sparkles", NV_C_PRESSURE_WARN, i18n("Próxima rodada"),
           i18n("Novos títulos prontos"), corpo, texto, a);
  float x = suBotao(120, 849, i18n("Nova rodada"), "aj_shuffle", 0, a);
  suBotao(x, 849, i18n("Fechar"), NULL, 1, a);
}

static void suResultado(float a) {
  int ordem[SU_CARTAS];
  for (int i = 0; i < nCartas; i++) {
    int j = i;
    while (j > 0 && sala_sins(&sala, ordem[j-1]) < sala_sins(&sala, i)) {
      ordem[j] = ordem[j-1];
      j--;
    }
    ordem[j] = i;
  }
  int n = nCartas < 4 ? nCartas : 4;
  if (sala.fase == SALA_DECIDIDO) suDecidido(ordem, n, a);
  else if (n) suSemAcordo(ordem[0], n, a);
}
static void suOrientacao(float x, const char *icone, unsigned cor, const char *titulo, const char *texto, float a) {
  suInterno(x, 562, 597, 166, a);
  suIcone(x+24, 602, 40, icone, cor, a);
  suLinha(TXT_PAPEL_LABEL_S, titulo, x+24, 644, 549, NV_C_GLASS_FG, a);
  suTexto(texto, x+24, 665, 549, 2, a);
}

static void suIndisponivel(float a) {
  char titulo[192], selo[192];
  const char *estado = semRede ? i18n("Sem rede") : i18n("Aguardando títulos");
  unsigned cor = semRede ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN;
  suCabecalho(estado, a);
  suPainel(120, 151, 1282, 209, a);
  if (suUrl[0]) celb_qr_desenhar_placa(suUrl, 148, 173, 165, NV_R_BADGE, semRede ? a*0.3f : a);
  else suIcone(186, 255, 88, "aj_wifi-off", cor, a);
  suLinha(TXT_PAPEL_CAPTION, semRede ? i18n("Código da sala · indisponível") : i18n("Código da sala"),
          341, 210, 790, NV_C_GLASS_FG_66, a);
  suDigitos(341, 252, semRede ? a*0.45f : a);
  suLinha(TXT_PAPEL_BODY, semRede ? i18n("Celulares não podem entrar agora.") : i18n("Os celulares continuam na sala."),
          341, 299, 810, NV_C_GLASS_FG_66, a);
  suSelo(estado, -1374, 241, 238, cor, a);
  suPainel(120, 384, 1282, 378, a);
  suIcone(156, 476, 68, semRede ? "aj_wifi-off" : "aj_film", cor, a);
  suLinha(TXT_PAPEL_DISPLAY, semRede ? i18n("Esta TV está sem rede local") : i18n("Nenhum título para votar"),
          246, 440, 1120, NV_C_GLASS_FG, a);
  const char *texto = semRede
    ? i18n("Celulares só entram quando a TV está no Wi-Fi ou cabo da mesma casa. Quando reconectar, você pode convidar direto pelo Companion.")
    : i18n("Seu catálogo não tem filmes ainda não vistos por este perfil. Adicione uma fonte ou desligue «Ocultar assistidos».");
  txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 246, 470, 1120, 32,
                        a*GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  float y = suPessoas(&sala, 151, a);
  float x;
  if (semRede) {
    suOrientacao(156, "aj_wifi", NV_C_PRESSURE_CRIT, i18n("Reconectar Wi-Fi ou cabo"),
                 i18n("Abra os Ajustes de rede para reconectar ao roteador e liberar o Companion e a sala local."), a);
    snprintf(titulo, sizeof titulo, i18n("Sala %s pausada"), suCodigo);
    char nomes[160], retorno[512];
    snprintf(retorno, sizeof retorno, i18n("%s voltam automaticamente assim que esta TV retornar à rede."),
             suListaNomes(nomes, sizeof nomes) ? nomes : i18n("Os celulares"));
    suOrientacao(769, "aj_users", NV_C_GLASS_FG, suCodigo[0] ? titulo : estado, retorno, a);
    snprintf(selo, sizeof selo, i18n("Código %s · Retomada automática"), suCodigo);
    suResumo(y, "aj_refresh-cw", cor, i18n("Descoberta local"), i18n("Aguardando Wi-Fi local"),
             i18n("A votação fica só na sua rede local. Ao reconectar, convide pelo Companion."), suCodigo[0] ? selo : NULL, a);
    x = suBotao(120, 786, i18n("Ajustes de rede"), "aj_wifi", 0, a);
    x = suBotao(x, 786, i18n("Tentar de novo"), "aj_refresh-cw", 1, a);
  } else {
    suOrientacao(156, "aj_layers", NV_C_GLASS_FG, i18n("Adicionar fonte de catálogo"),
                 i18n("Conecte um add-on ou biblioteca em Fontes para trazer novos filmes para a votação."), a);
    suOrientacao(769, "aj_eye", NV_C_GLASS_FG, i18n("Incluir filmes assistidos"),
                 i18n("Desligue «Ocultar assistidos» para incluir favoritos já vistos por este perfil."), a);
    suResumo(y, "aj_sparkles", cor, i18n("Estado do baralho"), i18n("Sala continua aberta"),
             i18n("Os celulares seguem conectados enquanto você adiciona uma fonte ou desliga Ocultar assistidos."),
             mostrarAssistidos ? NULL : i18n("Filtro: Ocultar assistidos ligado"), a);
    x = suBotao(120, 786, i18n("Fontes"), "aj_layers", 0, a);
    x = suBotao(x, 786, i18n("Mostrar assistidos"), "aj_eye", 1, a);
  }
  suBotao(x, 786, i18n("Fechar"), NULL, 2, a);
}

// T1/T2 compartilham o limite de rasterizacao com a tela de origem. Enquanto
// a sala espera votos, prepare no maximo uma linha fixa por quadro ocioso.
static void suPrepararResultado(void) {
  static const struct { TxtEstilo estilo; const char *texto; unsigned cor; } linhas[] = {
    {TXT_PAPEL_T22B, "Reproduzir", 0},
    {TXT_PAPEL_T22B, "Nova rodada", 0},
    {TXT_PAPEL_BODY_L, "Nova rodada", 0},
    {TXT_PAPEL_MIN, "Votou", NV_C_PRESSURE_OK},
    {TXT_PAPEL_CAPTION, "Escolha de hoje", NV_C_GLASS_FG_66},
    {TXT_PAPEL_CAPTION_STRONG, "Placar final", NV_C_GLASS_FG_88},
    {TXT_PAPEL_MIN, "Rodada encerrada", NV_C_GLASS_FG_55},
    {TXT_PAPEL_LABEL_S, "Todos concordaram", NV_C_GLASS_FG},
    {TXT_PAPEL_MIN, "Próxima rodada", NV_C_GLASS_FG_55},
    {TXT_PAPEL_LABEL_S, "Novos títulos prontos", NV_C_GLASS_FG},
    {TXT_PAPEL_LABEL_S, "Resultado da rodada", NV_C_GLASS_FG},
    {TXT_PAPEL_TITLE, "Nenhum título recebeu sim de todos.", NV_C_GLASS_FG},
    {TXT_PAPEL_BODY, "Uma nova rodada sorteia títulos que ninguém aqui viu. Todos continuam na sala.", NV_C_GLASS_FG_66},
    {TXT_PAPEL_MIN, "0 unânimes", NV_C_PRESSURE_WARN},
  };
  int fixas = (int)(sizeof linhas / sizeof linhas[0]);
  int i = linhaPreparar;
  if (i < fixas) {
    unsigned cor = linhas[i].cor ? linhas[i].cor : 0xffffffffu;   // botoes: linha branca, tinta no desenho
    txt_linha_bruta(linhas[i].estilo, i18n(linhas[i].texto), GFX_TOK_BYTES(cor), 255);
  } else {
    int carta = (i - fixas) / 2;
    if (carta >= nCartas || carta >= 4) return;
    TxtEstilo estilo = (i - fixas) % 2 ? TXT_PAPEL_BODY : TXT_PAPEL_LABEL_S;
    txt_linha_bruta(estilo, cartas[carta].titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  }
  linhaPreparar++;
}

static void suFundo(void) {
  modal21_p5_desenhar_fundo(&suTela, 1);
  if (ajustes_vidro() && suTela.alfaConteudo > 0) {
    suBox(suTela.curRect, suTela.curRaio, NV_C_GLASS_MODAL, 0.64f * suTela.alfaConteudo);
    suBox(suTela.curRect, suTela.curRaio, NV_C_VEU_TELA_VIDRO, 0.5f * suTela.alfaConteudo);
  }
}

void salaui_desenhar(void) {
  if (suTela.estado == M21_FECHADO) return;
  int linhasAntes = txt_rasterizadas;
  ponteiro_camada();
  // A espera do celular e uma pagina inteira: ela se funde por cima da votacao, ao
  // entrar e ao sair, e a votacao nao chega a apagar.
  static float esperaVis;
  int espera = suEsperaCelular();
  float passo = anim_dt_quadro * 1000.0f / (reduzido() ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_SETTINGS_SCENE_MS);
  if (suTela.estado != M21_ABERTO || passo <= 0) esperaVis = espera;
  else esperaVis = anim_clamp(esperaVis + (espera ? passo : -passo), 0, 1);
  int soEspera = esperaVis >= 1;
  if (!soEspera || suTela.estado != M21_ABERTO) suFundo();
  float a = suTela.alfaConteudo;
  if (a <= 0) return;
  GfxRecorteAnt recorte = modal21_p5_recorte_iniciar(&suTela);
  // As outras trocas: a nova entra como o resultado, de 55% a 100%.
  static int paginaAntes = -1;
  static float paginaMs = SU_TRANSICAO_MS;
  int pagina = espera ? paginaAntes : semBaralho || semRede ? 1 : sala.fase < SALA_DECIDIDO ? 2 : 3;
  if (suTela.estado != M21_ABERTO || soEspera) paginaMs = SU_TRANSICAO_MS;
  else if (pagina != paginaAntes && paginaAntes >= 0 && pagina != 3 && esperaVis <= 0) paginaMs = 0;
  else paginaMs = fminf(SU_TRANSICAO_MS, paginaMs + anim_dt_quadro * 1000.0f);
  if (anim_dt_quadro <= 0) paginaMs = SU_TRANSICAO_MS;
  paginaAntes = pagina;
  float ap = a * modal21_crossfade(paginaMs, SU_TRANSICAO_MS, reduzido());
  if (soEspera) { }
  else if (semBaralho || semRede) suIndisponivel(ap);
  else if (sala.fase < SALA_DECIDIDO) suEntrada(&sala, ap);
  else {
    /* T1/T2: superficie unica, entrada linear 55% -> 100% em 160 ms (corte em RM). */
    float t = modal21_crossfade(transicaoMs, SU_TRANSICAO_MS, reduzido());
    suResultado(ap * t);
  }
  if (!soEspera) suRelogio(layout_tv_ativo() ? REL_DIR : 1850, REL_YC, ap);
  if (esperaVis > 0) suEntradaSemParticipantes(a * anim_suave(esperaVis));
  modal21_p5_recorte_encerrar(recorte);
  if (interativa() && !semRede && !semBaralho && sala.fase < SALA_DECIDIDO &&
      txt_rasterizadas == linhasAntes) suPrepararResultado();
}
