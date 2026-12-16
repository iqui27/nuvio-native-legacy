#include "pausao.h"
#include "catalogo.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "sinopse.h"
#include "anim.h"
#include "layout.h"
#include "telefoneui.h"
#include "idioma.h"
#include "relogiofim.h"
#include "plrui.h"
#include "plrilha.h"
#include "artehero.h"
#include "pausacom.h"
#include "extras.h"
#include "notasui.h"
#include "imdbnota.h"
#include "agendaui.h"
#include "comentordem.h"
#include "ambiente.h"
#include "idiomacod.h"
#include "neste.h"
#include "tex_cache.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "ponteiro.h"
#include "modal21.h"
#include <ctype.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

// Os quatro segundos (o web usa cinco, playerScreen.js:567; o dono pediu 4).
// Nao e um numero de gosto: e o que separa "parei um instante" de "parei para ler". Encurtar faz o painel
// pular na cara de quem so ajustou o volume.
#define PAUSAO_ESPERA_MS  4000u

// P3 (psXxO, Fluxo 05 V-20): duas colunas ancoradas na base, a da obra (x 96)
// e a de extras (x 1040: comentario do Trakt e elenco), as acoes e a barra do
// OSD embaixo. A geometria fina esta nos P3_* junto do desenho.
#define PAUSAO_SIN_LINHAS     3
// NOTAS: todas as que o titulo tem (IMDb, TMDB, Rotten Tomatoes, Metacritic,
// Letterboxd...), numa linha propria, com vao de 40 entre elas. Sem caber, cai
// a de menor prioridade, nunca aperta.
#define PAUSAO_NOTAS_H    34.0f
#define PAUSAO_NOTAS_VAO  40.0f

// Quantos nomes de elenco cabem: o que o CatItem guarda; o layout corta pela
// largura da coluna.
#define PAUSAO_ELENCO_MAX CAT_ELENCO_MAX
// Rotulo 19 + 14 + medalhao 68 + 8 + nome 19 + 8 + papel 19.
#define PAUSAO_ELENCO_H   155.0f
// Comentario do Trakt: cabecalho 19 + 12 + duas linhas 61 + 12 + rodape 19.
// Altura FIXA: a coluna nao pula a cada troca. Giram a cada 6,5 s com fade.
#define PAUSAO_COM_LINHAS      2
#define PAUSAO_COM_H      123.0f
#define PAUSAO_COM_MS    6500u
#define PAUSAO_COM_FADE   350.0f
// Topo minimo das colunas: escala grande reflui (cai comentario, depois elenco).
#define PAUSAO_TOPO_MIN   120.0f

// VM14 (Fluxo 05): entrada de 220 ms em cubic-bezier(.22,1,.36,1) com a ficha
// subindo 24 px; saida de 160 ms ease-in (.42,0,1,1) a partir do ponto em que
// estiver. No Reduzido: crossfade linear de 120 ms, sem deslocamento. As setas
// so valem 100 ms depois da entrada (a tecla que acordou o controle nao anda
// no painel).
#define PAUSAO_VM14_ENTRA_MS   220.0f
#define PAUSAO_VM14_SAI_MS     160.0f
#define PAUSAO_VM14_RED_MS     120.0f
#define PAUSAO_VM14_SOBE        24.0f
#define PAUSAO_SETAS_MS        100u

static int    visivel;
static float  anim;            // 0..1, a curva VM14 da entrada/saida
static int    animAlvo;        // para onde a curva corre (1 = entrando)
static float  animDe;          // de onde ela partiu
static Uint32 animT0;          // quando partiu
static Uint32 subiuEm;         // quando o painel ficou visivel (trava das setas)
static Uint32 agoraUlt;        // o relogio do ultimo pausao_atualizar
static Uint32 desdeQuando;     // quando a condicao passou a valer; 0 = nao vale
static Uint32 comT0;           // quando o painel subiu: relogio da rotacao dos comentarios
static int    comProntos;      // havia comentarios quando o painel subiu (nao pula depois)
static int    idxItem = -1;
static char   idItem[64];      // o titulo de idxItem (#190; ver pausao.h)
static char   epLinha[220];
static int    epTemp, epEp;  // temporada/episodio em cena (0 = filme)
static char   epSinopse[420];  // sinopse do EPISODIO; vazia cai na da serie
// TELA AMBIENTE (ambiente.h): a arte do titulo por baixo da ficha. `ambAlfa`
// fica com o ultimo valor enquanto o painel sai, para a arte sair junto dele.
static Ambiente amb;
static float    ambAlfa;
static int      ambOverride;   // 0 = automatico, 1 = forcar ambiente, -1 = forcar quadro

enum { PAC_RETOMAR = 0, PAC_PERDI, PAC_MARCAR, PAC_CENAS, PAC_AMBIENTE, PAC_N };
static int acaoLista[PAC_N], nAcoes, acaoIdx;
static int comFoco, comManual = -1, comAtualVisivel, ultimoNCom;
static int acaoPendente;
static int nesteProntoSubida;

static void painelResetInteracao(void) {
  acaoIdx = 0;
  comFoco = 0;
  comManual = -1;
  comAtualVisivel = 0;
  ultimoNCom = 0;
  ambOverride = 0;
  acaoPendente = 0;
  nesteProntoSubida = 0;
}

// See pausao.h. Clearing `desdeQuando` makes pausao_atualizar re-arm from NOW
// on the next frame, which is exactly what the web's schedulePauseOverlay() does.
void pausao_activity(void) {
  desdeQuando = 0;
}

void pausao_dispensar(void) {
  visivel = 0;
  desdeQuando = 0;
  painelResetInteracao();
}

void pausao_fechar(void) {
  visivel = 0;
  anim = 0.0f; animAlvo = 0; animDe = 0.0f;
  desdeQuando = 0;
  idxItem = -1;
  ambiente_zerar(&amb); ambAlfa = 0.0f;
  idItem[0] = 0;
  epLinha[0] = 0;
  epSinopse[0] = 0;
  painelResetInteracao();
  nAcoes = 0;
}

int pausao_indice(void) { return cat_indice_vivo(idxItem, idItem); }

static float curvaVm14(Uint32 agora) {
  float ms = (float)(Uint32)(agora - animT0), p, e;
  if (anim_politica_reduzida) {
    p = ms / PAUSAO_VM14_RED_MS;
    if (p > 1.0f) p = 1.0f;
    return animAlvo ? animDe + (1.0f - animDe) * p : animDe * (1.0f - p);
  }
  if (animAlvo) {
    p = ms / PAUSAO_VM14_ENTRA_MS;
    e = modal21_bezier(0.22f, 1.0f, 0.36f, 1.0f, p > 1.0f ? 1.0f : p);
    return animDe + (1.0f - animDe) * e;
  }
  p = ms / PAUSAO_VM14_SAI_MS;
  e = modal21_bezier(0.42f, 0.0f, 1.0f, 1.0f, p > 1.0f ? 1.0f : p);
  return animDe * (1.0f - e);
}

static float sobeVm14(void) {
  return anim_politica_reduzida ? 0.0f : (1.0f - anim) * PAUSAO_VM14_SOBE;
}

#ifdef NV_SHOT_HOOKS
float pausao_shot_anim(void) { return anim; }
float pausao_shot_sobe(void) { return sobeVm14(); }
int pausao_shot_acao(void) { return acaoIdx; }
#endif

void pausao_atualizar(float dt, Uint32 agora, int podeSubir, int idx,
                      const char *imdb, int temporada, int episodio,
                      const char *linhaEp, const char *sinopseEp) {
  agoraUlt = agora;
  idxItem = idx;
  snprintf(idItem, sizeof idItem, "%s", imdb ? imdb : "");
  snprintf(epLinha, sizeof epLinha, "%s", linhaEp ? linhaEp : "");
  snprintf(epSinopse, sizeof epSinopse, "%s", sinopseEp ? sinopseEp : "");
  epTemp = temporada; epEp = episodio;
  // As notas tambem sao pedidas na espera (resumo por IMDb, cache e fio proprios).
  if (podeSubir && ajustes_pausa_overlay() && ajustes_pausa_notas() && imdb && !strncmp(imdb, "tt", 2) && episodio <= 0) {
    const CatItem *c = cat_item(pausao_indice());
    if (c) extras_resumo_pedir(imdb, !strcmp(c->tipo, "series"), c->sinopse[0] == 0);
  }
  // Os comentarios sao pedidos enquanto o painel ainda espera os 4 s: quando
  // ele sobe ja estao la. Idempotente por chave (pausacom.h).
  // Sem imdb o pedido limpa a lista: comentario de outro titulo nunca fica.
  if (podeSubir && ajustes_pausa_overlay() && ajustes_pausa_comentarios()) {
    pausacom_definir_idioma(idioma_iso(ajustes_idioma()));
    pausacom_pedir(imdb, temporada, episodio);
  } else if (!ajustes_pausa_comentarios()) {
    pausacom_limpar();   // desligado com o painel de pe: nada fica na tela nem na memoria
  }
  if (podeSubir && ajustes_pausa_overlay() && ajustes_pausa_elenco() &&
      imdb && imdb[0] && episodio > 0) {
    neste_pedir(imdb, temporada, episodio);
  }

  // O ajuste e consultado AQUI e nao na abertura: desligar a opcao com o painel
  // de pe tem de derrubar o painel, e nao valer so no filme seguinte.
  if (!podeSubir || !ajustes_pausa_overlay()) {
    // schedulePauseOverlay/syncPauseOverlayState (:7397): condicao que cai
    // derruba o painel e ZERA o relogio. Rearmar de onde parou faria uma
    // sequencia de pausas curtas somar quatro segundos e o painel subir sozinho
    // no meio de uma cena.
    visivel = 0;
    desdeQuando = 0;
    painelResetInteracao();
  } else {
    if (!desdeQuando) desdeQuando = agora;
    if (!visivel && agora - desdeQuando >= PAUSAO_ESPERA_MS) {
      painelResetInteracao();
      visivel = 1; comT0 = agora; subiuEm = agora;
      // So entra no painel o que ja chegou: comentario tardio faria a ficha
      // inteira subir 140 px no meio da leitura.
      comProntos = pausacom_n() > 0;
      nesteProntoSubida = (temporada >= 0 && episodio > 0 && imdb && imdb[0] &&
                           neste_estado(imdb, temporada, episodio, NULL) == NESTE_PRONTO);
    }
  }

  if (visivel != animAlvo) { animAlvo = visivel; animDe = anim; animT0 = agora; }
  anim = curvaVm14(agora);
  if (!visivel && anim < 0.004f) anim = 0.0f;

  // TELA AMBIENTE. A mesma url e o mesmo pedido da tela de carga do player
  // (tex_obter_hero(artehero_url)): no caso comum a textura ja esta no cache e
  // nada novo e decodificado com o filme parado.
  if (visivel) {
    const CatItem *c = cat_item(pausao_indice());
    const char *arte = c && c->backdrop[0] ? artehero_url(c) : NULL;
    unsigned ms = agora - comT0;
    int liga = ajustes_pausa_ambiente();
    if (ambOverride > 0) {
      GLuint t = (liga && arte && arte[0]) ? tex_obter_hero(arte) : 0;
      ambAlfa = t ? anim_mola(ambAlfa, 1.0f, dt, NV_MOLA_FOCO)
                  : anim_mola(ambAlfa, 0.0f, dt, NV_MOLA_DESFOCO);
    } else if (ambOverride < 0) {
      ambAlfa = anim_mola(ambAlfa, 0.0f, dt, NV_MOLA_DESFOCO);
      if (ambAlfa < 0.004f) ambAlfa = 0.0f;
    } else {
      GLuint t = ambiente_pedir(ms, liga, arte && arte[0]) ? tex_obter_hero(arte) : 0;
      ambAlfa = ambiente_passo(&amb, agora, ms, liga, t != 0);
    }
  } else {
    ambiente_zerar(&amb);
    if (anim <= 0.0f) ambAlfa = 0.0f;
  }
}

// Enquanto o painel ainda esta saindo ele continua desenhado, mas ja NAO e
// visivel para quem pergunta: se fosse, o player manteria os controles
// recolhidos durante a saida e a barra so voltaria depois do fade.
int pausao_visivel(void) { return visivel; }

int pausao_consumir_acao(void) {
  int a = acaoPendente;
  acaoPendente = 0;
  return a;
}

static void passoComentario(int d) {
  if (ultimoNCom <= 1) return;
  int base = comManual >= 0 && comManual < ultimoNCom ? comManual : comAtualVisivel;
  comManual = (base + d + ultimoNCom) % ultimoNCom;
  comFoco = 1;
}

int pausao_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!visivel || !e || e->type != SDL_KEYDOWN) return PAUSAO_LIVRE;
  k = e->key.keysym.sym;

  // player_evento dismisses this panel on Back before reaching this handler.
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE) return PAUSAO_LIVRE;

  if (k == SDLK_SPACE) {
    visivel = 0;
    desdeQuando = 0;
    painelResetInteracao();
    return PAUSAO_RETOMAR;
  }

  if ((k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN) &&
      (Uint32)(agoraUlt - subiuEm) < PAUSAO_SETAS_MS) return PAUSAO_INTERNO;

  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = (k == SDLK_RIGHT) ? 1 : -1;
    if (comFoco && ultimoNCom > 1) {
      passoComentario(d);
      return PAUSAO_INTERNO;
    }
    if (nAcoes > 1) {
      int prox = acaoIdx + d;
      if (prox >= 0 && prox < nAcoes) acaoIdx = prox;
      return PAUSAO_INTERNO;
    }
    visivel = 0;
    desdeQuando = 0;
    painelResetInteracao();
    return PAUSAO_CONSUMIU;
  }

  if (k == SDLK_UP) {
    if (!comFoco && ultimoNCom > 1) {
      comFoco = 1;
      if (comManual < 0 || comManual >= ultimoNCom) comManual = comAtualVisivel % ultimoNCom;
      return PAUSAO_INTERNO;
    }
    return PAUSAO_INTERNO;
  }

  if (k == SDLK_DOWN) {
    if (comFoco) {
      comFoco = 0;
      return PAUSAO_INTERNO;
    }
    visivel = 0;
    desdeQuando = 0;
    painelResetInteracao();
    return PAUSAO_CONSUMIU;
  }

  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (comFoco && ultimoNCom > 1) {
      passoComentario(1);
      return PAUSAO_INTERNO;
    }
    int ac = (nAcoes > 0 && acaoIdx >= 0 && acaoIdx < nAcoes) ? acaoLista[acaoIdx] : PAC_RETOMAR;
    switch (ac) {
      case PAC_PERDI:  return PAUSAO_PERDI;
      case PAC_MARCAR: return PAUSAO_MARCAR_CENA;
      case PAC_CENAS:  return PAUSAO_CENAS;
      case PAC_AMBIENTE:
        ambOverride = (ambAlfa > 0.5f) ? -1 : 1;
        return PAUSAO_INTERNO;
      case PAC_RETOMAR:
      default:
        visivel = 0;
        desdeQuando = 0;
        painelResetInteracao();
        return PAUSAO_RETOMAR;
    }
  }

  visivel = 0;
  desdeQuando = 0;
  painelResetInteracao();

  // Qualquer outra tecla (:22218): derruba o painel e devolve os controles. O
  // relogio dos 5s recomeca sozinho no proximo `pausao_atualizar`, porque
  // `desdeQuando` foi zerado — que e o `schedulePauseOverlay()` do web.
  return PAUSAO_CONSUMIU;
}

// O SELO "Pausado" (pilula de 56 px com o icone). Publico desde 29/09/2026: o
// OSD do canal ao vivo pausado usa este mesmo selo, e nao um parecido.
float pausao_selo(float x, float y, int direita, float a) {
  TxtLinha lp = txt_linha(TXT_PLR_CORPO, i18n("Pausado"), 246, 247, 250, 255);
  float d = PAUSAO_SELO_H, pw = d + 18.0f + (float)lp.w + 26.0f;
  GfxRect pil, ic;
  if (direita) x -= pw;
  pil = (GfxRect){ x, y, pw, d };
  ic  = (GfxRect){ x + 8.0f, y + 8.0f, d - 16.0f, d - 16.0f };
  if (ajustes_vidro()) gfx_vidro_painel(pil, 0.5f, 0.55f, a);
  else                 gfx_cor(pil, 0.5f, 1, 1, 1, 0.16f * a);
  gfx_icone(ic, "pause", 0.96f, 0.96f, 0.96f, 0.94f * a);
  txt_desenhar_alpha(lp, x + d + 6.0f, y + (d - (float)lp.h) * 0.5f, a);
  return pw;
}


// PONTEIRO (#99): alvo de fundo na tela inteira para manter a ficha clicavel;
// as pilulas de acao e setas de comentario registradas depois vencem nos pontos delas.
static void ponteiroFicha(int a, int b) { (void)a; (void)b; }
// Clique no fundo (fora de qualquer pilula): retomar, nao ativar o botao em
// foco. Sem `ativar` proprio o clique vira um OK sintetico (ponteiro.c) e o
// painel disparava a acao focada — "Marcar cena" em vez de voltar a tocar.
static void ponteiroFichaRetomar(int a, int b) { (void)a; (void)b; if (visivel) acaoPendente = PAUSAO_RETOMAR; }
static void ponteiroAcaoFocar(int idx, int b) { (void)b; if (visivel && idx >= 0 && idx < nAcoes) { acaoIdx = idx; comFoco = 0; } }
static void ponteiroAcaoAtivar(int idx, int b) {
  int ac;
  (void)b;
  if (!visivel || idx < 0 || idx >= nAcoes) return;
  acaoIdx = idx; comFoco = 0;
  ac = acaoLista[idx];
  switch (ac) {
    case PAC_AMBIENTE: ambOverride = (ambAlfa > 0.5f) ? -1 : 1; break;
    case PAC_PERDI:    acaoPendente = PAUSAO_PERDI; break;
    case PAC_MARCAR:   acaoPendente = PAUSAO_MARCAR_CENA; break;
    case PAC_CENAS:    acaoPendente = PAUSAO_CENAS; break;
    case PAC_RETOMAR:
    default:           acaoPendente = PAUSAO_RETOMAR; break;
  }
}
static void ponteiroComPasso(int d, int b) { (void)b; if (visivel) passoComentario(d); }

static int nomesIguais(const char *a, const char *b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    a++; b++;
  }
  return *a == *b;
}

typedef struct {
  const char *nome;
  const char *papel;
  const char *foto;
  int convidado;
} PausaoPessoa;

static void pausao_desenharCorpo_(Uint32 agora, const PausaoCena *cena);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void pausao_desenhar(Uint32 agora, const PausaoCena *cena) {
  ESCALA_INI();
  pausao_desenharCorpo_(agora, cena);
  ESCALA_FIM();
}
// --- P3 (psXxO, Fluxo 05 V-20): geometria da prancha a 1080p ---------------
#define P3_X           96.0f    // coluna da obra e acoes
#define P3_COL_W      780.0f
#define P3_COL_BASE   813.0f    // base da coluna da obra (Linha Nuvio Sense)
#define P3_EXT_X     1040.0f    // coluna de extras: Trakt e elenco
#define P3_EXT_W      784.0f
#define P3_EXT_BASE   858.0f
#define P3_BARRA_Y    900.0f    // trilho da barra (Qz0v2 em y 890 + 10)
#define P3_ACOES_Y    938.0f
#define P3_ACAO        48.0f
#define P3_GAP_OBRA    16.0f
#define P3_GAP_EXT     36.0f
#define P3_LD_SIN      29.4f    // 21 px x 1,4
#define P3_LD_COM     30.45f    // 21 px x 1,45
#define P3_LOGO_W     384.0f
#define P3_LOGO_H      64.0f
#define P3_SENSE_W    728.0f
#define P3_SENSE_H     52.0f
#define P3_PESSOA_W   136.0f
#define P3_PESSOA_VAO  26.0f
#define P3_MEDALHAO    68.0f
#define P3_LINHA       19.0f    // caixa de uma linha de 16 px (Inter)

static unsigned p3Alfa(unsigned tok, float a) {
  float v = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
  return (tok & ~0xFFu) | (unsigned)(v * 255.0f + 0.5f);
}
static void p3Texto(TxtLinha l, float x, float y, unsigned tok, float a) {
  txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(tok));
}
static TxtLinha p3Linha(int corpo, int peso, const char *s, unsigned tok) {
  return txt_linha(txt_papel_vod(corpo, peso), s, GFX_TOK_BYTES(tok), 255);
}
static TxtLinha p3LinhaCorta(int corpo, int peso, const char *s, unsigned tok, float w) {
  return txt_linha_corta(txt_papel_vod(corpo, peso), s, GFX_TOK_BYTES(tok), 255, w);
}
// Veu de leitura (radial, escuro no centro): $flow00-hero-scrim-65 ate o raio
// `cheio`, $veu-tela-vidro em `vidro` e aberto na borda da elipse. Duas
// vinhetas empilhadas: a de fora ($veu-tela-vidro, rampa vidro -> 1) e a de
// dentro com o alfa que, sobre ela, soma o scrim-65 no `cheio` (a parada
// $veu-tela-solido do meio cai na rampa).
static void p3VeuLeitura(GfxRect r, float cheio, float vidro, float a) {
  float af = GFX_TOK_A(NV_C_VEU_TELA_VIDRO), ac = GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_65);
  float ad = 1.0f - (1.0f - ac) / (1.0f - af);
  gfx_rect(r, 0, GFX_VINHETA, 0, 1.0f, vidro, 0.0f, GFX_TOK_RGB(NV_C_VEU_TELA_VIDRO), af * a);
  gfx_rect(r, 0, GFX_VINHETA, 0, vidro, cheio, 0.0f, GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_65), ad * a);
}
// Iniciais do medalhao: a 1a letra de ate duas palavras («Adam Scott» -> «AS»).
static void p3Iniciais(const char *nome, char *out, size_t n) {
  size_t k = 0;
  int palavras = 0;
  const char *p = nome;
  out[0] = 0;
  while (*p && palavras < 2 && k + 5 < n) {
    while (*p == ' ') p++;
    if (!*p) break;
    { int len = 1; unsigned char c = (unsigned char)*p;
      if (c >= 0xF0) len = 4; else if (c >= 0xE0) len = 3; else if (c >= 0xC0) len = 2;
      memcpy(out + k, p, (size_t)len); k += (size_t)len;
      if (len == 1) out[k - 1] = (char)toupper((unsigned char)out[k - 1]); }
    palavras++;
    while (*p && *p != ' ') p++;
  }
  out[k] = 0;
}
// A gota do Nuvio Sense (tH4Le, 26 px): esfera nas cores do Sense e o brilho.
static void p3Gota(float x, float y, float d, float a) {
  GfxRect r = { x, y, d, d };
  gfx_sombra_caixa(r, d * 0.5f, 0, 0, 10.0f, p3Alfa(NV_C_SENSE_BLUE, 0.40f * a));
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_SENSE_VIOLET), a);
  gfx_luz_canto(r, 0.5f, d * 0.25f, d * 0.3f, d * 0.9f, GFX_TOK_RGB(NV_C_SENSE_MAGENTA), 0.85f * a);
  gfx_luz_canto(r, 0.5f, d * 0.8f, d * 0.8f, d * 0.8f, GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.65f * a);
  gfx_luz_canto(r, 0.5f, d * 0.35f, d * 0.28f, d * 0.4f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.75f * a);
}

static void pausao_desenharCorpo_(Uint32 agora, const PausaoCena *cena) {
  const CatItem *c;
  float a = anim, sobe, lw = 0.0f, lh = 0.0f, hSin = 0.0f, yObra, yExt, hObra, hExt;
  const char *marca, *sin;
  GLuint logo = 0;
  TxtLinha lEp = { 0 };
  int temCast, nCom, i, vidro = ajustes_vidro(), temSense;
  int nPessoas = 0, temConvidado = 0;
  PausaoPessoa pessoas[PAUSAO_ELENCO_MAX + NESTE_MAX];
  NesteElenco nel;
  NotasPlano notas;
  char ep[320];

  if (a <= 0.004f) return;
  if (visivel) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, ponteiroFicha, ponteiroFichaRetomar, 0, 0);
  // PELO TITULO, e nao so pelo indice (#190): uma troca de bloco entre o
  // pausao_atualizar e este desenho poe outro titulo na mesma posicao.
  { int i = cat_indice_vivo(idxItem, idItem);
    if (i < 0) return;
    idxItem = i; }
  c = cat_item(idxItem);
  if (!c) return;

  // --- TELA AMBIENTE: a arte do titulo cobre o quadro congelado, PARADA (o
  // movimento lento tremia na TV, ver descanso.c). Os veus de baixo sao os
  // mesmos, entao a ficha le igual sobre o quadro ou sobre a arte.
  if (ambAlfa > 0.004f && c->backdrop[0]) {
    const char *arte = artehero_url(c);
    GLuint t = arte && arte[0] ? tex_obter_hero(arte) : 0;
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_card_forcar_cover_atual = 1.0f;
      gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, t, GFX_CARD, 0, 0, 0, 0.0f, 1, 1, 1, ambAlfa * a);
      gfx_card_forcar_cover_atual = 0.0f;
      gfx_tex_aspect_atual = 0.0f;
    }
  }

  // --- VEUS (P3): o de tela ($veu-tela-vidro / -solido), o de borda da base
  // (520 px, 0 -> 55% -> 85%) e os dois de leitura, atras de cada coluna.
  { unsigned veu = vidro ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    float pos[3] = { 0.0f, 0.45f, 1.0f };
    unsigned cor[3] = { p3Alfa(veu, 0.0f), p3Alfa(veu, 0.55f * a), p3Alfa(veu, 0.85f * a) };
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(veu), GFX_TOK_A(veu) * a);
    gfx_degrade((GfxRect){ 0, NV_TELA_H - 520.0f, NV_TELA_W, 520.0f }, 0.0f, 0, 3, pos, cor);
    p3VeuLeitura((GfxRect){ 560.0f, 285.0f, 1744.0f, 640.0f }, 0.35f, 0.80f, a);
    p3VeuLeitura((GfxRect){ -560.0f, 260.0f, 1570.0f, 680.0f }, 0.45f, 0.84f, a); }

  // --- A PILULA DA ILHA diz "Pausado" (nao sobrescreve avisos ou paineis da ilha) ----
  if (visivel && !(cena && cena->temAviso)) { PlrIlhaPedido p;
    memset(&p, 0, sizeof p);
    p.icone = "pl_pause-f"; p.texto = i18n("Pausado");
    plrilha_pedir(&p); }

  // --- COLUNA DA OBRA: medida antes, ancorada na base -------------------------
  // Episodio e ponto: «T1:E4 · Nome · 2022 · faltam 38 min» (o ano e o do
  // episodio; num filme, o do titulo).
  { char ano[8] = "", resta[48] = "";
    int k;
    for (k = 0; k < cat_n_episodios(idxItem) && epEp > 0; k++) {
      const CatEp *e = cat_episodio(idxItem, k);
      size_t n = e ? strlen(e->data) : 0;
      if (e && e->temporada == epTemp && e->episodio == epEp && n >= 4 &&
          isdigit((unsigned char)e->data[n - 1])) { snprintf(ano, sizeof ano, "%s", e->data + n - 4); break; }
    }
    if (!ano[0] && isdigit((unsigned char)c->meta[0]) && isdigit((unsigned char)c->meta[3]))
      snprintf(ano, sizeof ano, "%.4s", c->meta);
    if (cena && cena->dur > 0.0f && cena->dur > cena->pos)
      snprintf(resta, sizeof resta, i18n("faltam %d min"), (int)((cena->dur - cena->pos) / 60.0f));
    snprintf(ep, sizeof ep, "%s", epLinha);
    if (ano[0]) snprintf(ep + strlen(ep), sizeof ep - strlen(ep), "%s%s", ep[0] ? " \xC2\xB7 " : "", ano);
    if (resta[0]) snprintf(ep + strlen(ep), sizeof ep - strlen(ep), "%s%s", ep[0] ? " \xC2\xB7 " : "", resta); }
  if (ep[0]) lEp = p3LinhaCorta(16, NV_TXT_CAPTION_STRONG_WEIGHT, ep, NV_C_GLASS_FG, P3_COL_W);
  marca = artehero_logo_sessao(c);
  logo = marca ? tex_obter_larg_qualquer(marca, 420) : 0;
  if (logo) {
    float ar = tex_aspecto(marca);
    lw = P3_LOGO_W; lh = ar > 0.0f ? lw / ar : P3_LOGO_H;
    if (lh > P3_LOGO_H) { lh = P3_LOGO_H; lw = lh * ar; }
  } else lh = P3_LOGO_H;
  hObra = (ep[0] ? P3_LINHA + P3_GAP_OBRA : 0.0f) + P3_LOGO_H;
  { int f, cru[EX_NFONTES];
    unsigned char querer[EX_NFONTES];
    float disp = P3_COL_W;
    memset(cru, 0, sizeof cru);
    for (f = 0; f < EX_NFONTES; f++)
      querer[f] = epEp > 0 ? ajustes_nota_episodio(f) : ajustes_nota_titulo(f);
    if (!ajustes_pausa_notas()) {
      /* desligado nas Opcoes: sem fileira, sem pedido */
    } else if (epEp > 0) {
      // EPISODIO: so o que existe POR EPISODIO (IMDb e TMDB, no catalogo). A nota
      // da serie nao e a do episodio, e uma fonte sem nota nao aparece.
      int k;
      for (k = 0; k < cat_n_episodios(idxItem); k++) {
        const CatEp *e = cat_episodio(idxItem, k);
        if (e && e->temporada == epTemp && e->episodio == epEp) {
          cru[EX_IMDB] = e->notaImdb;      // x10, como o IMDb do titulo
          cru[EX_TMDB] = e->nota * 10;     // a escala do site (79 = 7,9 -> 790)
          break;
        }
      }
    } else {
      ExResumo r;
      if (idItem[0] && extras_resumo_obter(idItem, &r))
        for (f = 0; f < EX_NFONTES; f++) cru[f] = r.cru[f];
      if (!cru[EX_IMDB] && ajustes_mdblist_fonte(EX_IMDB) && c->imdb[0])
        cru[EX_IMDB] = imdbnota_obter(c->imdb, c->nota, !strcmp(c->tipo, "series"));
    }
    notasui_modo_icone(1);
    // O plano encaixa com o vao de 24; com o de 40 pode passar: aperta o espaco
    // ate caber (cai uma nota), em vez de juntar as que ficam.
    do {
      notasui_planejar(&notas, cru, disp, 0.0f, querer);
      disp -= 16.0f;
    } while (notas.n > 0 && notasui_ladrilhos(&notas, 0.0f, 0.0f, PAUSAO_NOTAS_VAO, 0, 0.0f) > P3_COL_W);
    notasui_modo_icone(0);
    if (notas.n > 0) hObra += P3_GAP_OBRA + PAUSAO_NOTAS_H; }
  sin = epSinopse[0] ? epSinopse : c->sinopse;
  if (sin[0]) {
    hSin = sinopse_bloco_corta(txt_papel_vod(21, NV_TXT_BODY_WEIGHT), sin, 0, 0, 0, -1.0f, 0.0f,
                               P3_COL_W, P3_LD_SIN, 0.0f, PAUSAO_SIN_LINHAS);
    hObra += P3_GAP_OBRA + hSin;
  }
  temSense = cena && cena->engasgos >= 2;
  if (temSense) hObra += P3_GAP_OBRA + P3_SENSE_H;

  // --- COLUNA DE EXTRAS: comentario do Trakt e elenco --------------------------
  for (i = 0; i < c->nElenco && i < PAUSAO_ELENCO_MAX; i++) {
    if (!c->elenco[i].nome[0]) continue;
    pessoas[nPessoas].nome = c->elenco[i].nome;
    pessoas[nPessoas].papel = c->elenco[i].papel;
    pessoas[nPessoas].foto = c->elenco[i].foto;
    pessoas[nPessoas].convidado = 0;
    nPessoas++;
  }
  if (epEp > 0 && ajustes_pausa_elenco() && idItem[0] &&
      (nPessoas > 0 || nesteProntoSubida) &&
      neste_estado(idItem, epTemp, epEp, &nel) == NESTE_PRONTO && nel.n > 0) {
    for (i = 0; i < nel.n && nPessoas < PAUSAO_ELENCO_MAX + NESTE_MAX; i++) {
      int dup = 0, q;
      if (!nel.p[i].nome[0]) continue;
      for (q = 0; q < nPessoas; q++)
        if (nomesIguais(pessoas[q].nome, nel.p[i].nome)) { dup = 1; break; }
      if (dup) continue;
      pessoas[nPessoas].nome = nel.p[i].nome;
      pessoas[nPessoas].papel = nel.p[i].personagem[0] ? nel.p[i].personagem : i18n("Participação");
      pessoas[nPessoas].foto = "";
      pessoas[nPessoas].convidado = 1;
      nPessoas++;
      temConvidado = 1;
    }
  }
  temCast = nPessoas > 0 && ajustes_pausa_elenco();
  nCom = comProntos ? pausacom_n() : 0;
  ultimoNCom = nCom;
  if (nCom <= 1) { comFoco = 0; comManual = -1; }
  hExt = 0.0f;
  if (nCom > 0) hExt += PAUSAO_COM_H;
  if (temCast) hExt += (hExt > 0.0f ? P3_GAP_EXT : 0.0f) + PAUSAO_ELENCO_H;
  // Escala de interface/texto grande encolhe a tela virtual (escala.h): as
  // colunas REFLUEM em vez de sair pelo topo — cai o comentario, depois o elenco.
  { float teto = P3_EXT_BASE - PAUSAO_TOPO_MIN;
    if (hExt > teto && nCom > 0) { hExt -= PAUSAO_COM_H + (temCast ? P3_GAP_EXT : 0.0f); nCom = 0; comFoco = 0; }
    if (hExt > teto && temCast) { hExt = 0.0f; temCast = 0; } }

  // VM14: o bloco editorial e as acoes sobem 24 px (sem subida no Reduzido).
  sobe = sobeVm14();
  yObra = P3_COL_BASE - hObra + sobe;
  yExt = P3_EXT_BASE - hExt + sobe;

  if (ep[0]) {
    // Sombra de leitura do texto sobre o quadro ($flow00-hero-scrim-90).
    TxtLinha sh = p3LinhaCorta(16, NV_TXT_CAPTION_STRONG_WEIGHT, ep, NV_C_FLOW00_HERO_SCRIM_90, P3_COL_W);
    txt_desenhar_borda(sh, P3_X, yObra + 1.0f, 2, a * GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_90) * 0.6f);
    p3Texto(lEp, P3_X, yObra, NV_C_GLASS_FG, a);
    yObra += P3_LINHA + P3_GAP_OBRA;
  }
  if (logo) {
    gfx_rect((GfxRect){ P3_X, yObra + (P3_LOGO_H - lh) * 0.5f, lw, lh }, logo,
             tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  } else {
    TxtLinha lt = p3LinhaCorta(58, 700, c->titulo, NV_C_GLASS_FG, P3_COL_W);
    p3Texto(lt, P3_X, yObra + (P3_LOGO_H - (float)lt.h) * 0.5f, NV_C_GLASS_FG, a);
  }
  yObra += P3_LOGO_H;
  if (notas.n > 0) {
    yObra += P3_GAP_OBRA;
    notasui_modo_icone(1);
    notasui_ladrilhos(&notas, P3_X, yObra + PAUSAO_NOTAS_H * 0.5f, PAUSAO_NOTAS_VAO, 1, a);
    notasui_modo_icone(0);
    yObra += PAUSAO_NOTAS_H;
  }
  if (hSin > 0.0f) {
    yObra += P3_GAP_OBRA;
    sinopse_bloco_corta(txt_papel_vod(21, NV_TXT_BODY_WEIGHT), sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), P3_X, yObra,
                        P3_COL_W, P3_LD_SIN, a * GFX_TOK_A(NV_C_GLASS_FG_88), PAUSAO_SIN_LINHAS);
    yObra += hSin;
  }
  // LINHA NUVIO SENSE (SzNay, repouso): o que o Sense viu da reproducao.
  if (temSense) {
    GfxRect r = { P3_X, yObra + P3_GAP_OBRA, P3_SENSE_W, P3_SENSE_H };
    char est[96];
    float x = r.x + 20.0f, cy = r.y + r.h * 0.5f;
    if (vidro) {
      gfx_vidro_painel_sem_aro(r, 0.5f, 0.0f, a);
      gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), 0.5f * a);
    } else gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), 0.92f * a);
    gfx_anel(r, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.32f * a);
    p3Gota(x, cy - 13.0f, 26.0f, a);
    x += 26.0f + 14.0f;
    { TxtLinha ln = p3Linha(21, 600, i18n("Nuvio Sense"), NV_C_TEXT_PRIMARY);
      p3Texto(ln, x, cy - (float)ln.h * 0.5f, NV_C_TEXT_PRIMARY, a);
      x += (float)ln.w + 12.0f; }
    gfx_sombra_caixa((GfxRect){ x, cy - 3.5f, 7.0f, 7.0f }, 3.5f, 0, 0, 6.0f, p3Alfa(NV_C_AMBER, 0.53f * a));
    gfx_cor((GfxRect){ x, cy - 3.5f, 7.0f, 7.0f }, 0.5f, GFX_TOK_RGB(NV_C_AMBER), a);
    x += 7.0f + 8.0f;
    snprintf(est, sizeof est, i18n("A reprodução engasgou %d vezes em %d minutos"), cena->engasgos, cena->engasgosMin);
    { TxtLinha ls = p3LinhaCorta(16, 500, est, NV_C_GLASS_FG, r.x + r.w - 20.0f - 18.0f - 14.0f - x);
      p3Texto(ls, x, cy - (float)ls.h * 0.5f, NV_C_GLASS_FG, a); }
    gfx_icone((GfxRect){ r.x + r.w - 20.0f - 18.0f, cy - 9.0f, 18.0f, 18.0f }, "aj_chevron-right",
              GFX_TOK_RGB(NV_C_GLASS_FG), a);
  }

  // COMENTARIO DO TRAKT (l0uMCG): um por vez, sem cartao, altura fixa (duas
  // linhas) para a coluna nao pular a cada troca. Com mais de 1 comentario,
  // CIMA -> ESQUERDA/DIREITA troca a mao; no Reduzido o rodizio para.
  if (nCom > 0) {
    Uint32 t = agora - comT0;
    int rodizio = comManual < 0 && nCom > 1 && !anim_politica_reduzida;
    int k = (comManual >= 0 && comManual < nCom) ? comManual
          : rodizio ? (int)((t / PAUSAO_COM_MS) % (Uint32)nCom) : comAtualVisivel % nCom;
    float fase = (float)(t % PAUSAO_COM_MS), af = 1.0f;
    PcComentario cm;
    comAtualVisivel = k;
    if (rodizio && fase < PAUSAO_COM_FADE) af = fase / PAUSAO_COM_FADE;
    else if (rodizio && fase > (float)PAUSAO_COM_MS - PAUSAO_COM_FADE)
      af = ((float)PAUSAO_COM_MS - fase) / PAUSAO_COM_FADE;
    if (comFoco) plrui_linha_foco((GfxRect){ P3_EXT_X - 16.0f, yExt - 12.0f, P3_EXT_W + 32.0f, PAUSAO_COM_H + 24.0f }, 20.0f, a);
    if (pausacom_obter(k, &cm)) {
      char cab[48], nota[16], autor[160], txt[PC_TEXTO + 16];
      float ca = a * af, yr = yExt + PAUSAO_COM_H - P3_LINHA;
      snprintf(cab, sizeof cab, "Trakt \xC2\xB7 %s", "");
      snprintf(cab + strlen(cab), sizeof cab - strlen(cab), i18n("%d de %d"), k + 1, nCom);
      { TxtLinha lc = p3Linha(16, NV_TXT_CAPTION_STRONG_WEIGHT, cab, NV_C_GLASS_FG_66);
        p3Texto(lc, P3_EXT_X, yExt, NV_C_GLASS_FG_66, a); }
      if (cm.nota > 0) {
        snprintf(nota, sizeof nota, "%d/10", cm.nota);
        { TxtLinha lnn = p3Linha(16, NV_TXT_CAPTION_STRONG_WEIGHT, nota, NV_C_GLASS_FG_66);
          p3Texto(lnn, P3_EXT_X + P3_EXT_W - (float)lnn.w, yExt, NV_C_GLASS_FG_66, ca); }
      }
      snprintf(txt, sizeof txt, "\xE2\x80\x9C%s\xE2\x80\x9D", cm.texto);
      agendaui_sinopse(txt_papel_vod(21, NV_TXT_BODY_WEIGHT), txt, P3_EXT_X, yExt + P3_LINHA + 12.0f,
                       P3_EXT_W, P3_LD_COM, PAUSAO_COM_LINHAS, GFX_TOK_BYTES(NV_C_GLASS_FG), ca * GFX_TOK_A(NV_C_GLASS_FG));
      // Rodape: autor · curtidas · idioma do comentario (quando difere do da
      // interface: o texto e de uma pessoa e nao se traduz, mas se diz).
      snprintf(autor, sizeof autor, "%s \xC2\xB7 ", cm.autor);
      snprintf(autor + strlen(autor), sizeof autor - strlen(autor), i18n("%d curtidas"), cm.curtidas);
      if (cm.lingua[0]) {
        char tag[8]; size_t q;
        for (q = 0; q < sizeof tag - 1 && cm.lingua[q]; q++)
          tag[q] = (char)toupper((unsigned char)cm.lingua[q]);
        tag[q] = 0;
        snprintf(autor + strlen(autor), sizeof autor - strlen(autor), " \xC2\xB7 %s", tag);
      }
      { TxtLinha la = p3LinhaCorta(16, NV_TXT_CAPTION_WEIGHT, autor, NV_C_GLASS_FG_66, P3_EXT_W - 96.0f - 16.0f);
        p3Texto(la, P3_EXT_X, yr, NV_C_GLASS_FG_66, ca); }
      // Barra de rodizio (96 x 2, linear em 6,5 s); parada sem rodizio.
      if (nCom > 1) {
        GfxRect rb = { P3_EXT_X + P3_EXT_W - 96.0f, yr + P3_LINHA * 0.5f - 1.0f, 96.0f, 2.0f };
        float p = rodizio ? fase / (float)PAUSAO_COM_MS : 1.0f;
        gfx_cor(rb, 0.5f, GFX_TOK_RGB(NV_C_STROKE_SOFT), GFX_TOK_A(NV_C_STROKE_SOFT) * a);
        gfx_cor((GfxRect){ rb.x, rb.y, rb.w * p, rb.h }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.92f * a);
        if (visivel) {
          ponteiro_alvo(P3_EXT_X, yExt, P3_EXT_W * 0.5f, PAUSAO_COM_H, NULL, ponteiroComPasso, -1, 0);
          ponteiro_alvo(P3_EXT_X + P3_EXT_W * 0.5f, yExt, P3_EXT_W * 0.5f, PAUSAO_COM_H, NULL, ponteiroComPasso, 1, 0);
        }
      }
    }
    yExt += PAUSAO_COM_H + P3_GAP_EXT;
  }

  // ELENCO + PARTICIPACOES (nmvsi): medalhao de 68 px com as iniciais (ou a
  // foto), nome e papel, uma fileira so.
  if (temCast) {
    float x = P3_EXT_X;
    TxtLinha lr = p3Linha(16, NV_TXT_CAPTION_STRONG_WEIGHT,
                          i18n(temConvidado ? "Elenco e participações" : "Elenco"), NV_C_GLASS_FG);
    p3Texto(lr, P3_EXT_X, yExt, NV_C_GLASS_FG, a);
    yExt += P3_LINHA + 14.0f;
    for (i = 0; i < nPessoas; i++) {
      const char *nome = pessoas[i].nome, *foto = pessoas[i].foto, *papel = pessoas[i].papel;
      GfxRect av = { x, yExt, P3_MEDALHAO, P3_MEDALHAO };
      GLuint tf;
      if (!nome[0]) continue;
      if (x + P3_PESSOA_W > P3_EXT_X + P3_EXT_W + 0.5f) break;   // uma fileira so
      tf = foto[0] ? tex_obter_larg(foto, P3_MEDALHAO) : 0;
      if (tf) {
        gfx_tex_aspect_atual = tex_aspecto(foto);
        gfx_rect(av, tf, GFX_AVATAR, 0, 0, 0, 0.0f, 0, 0, 0, a);
        gfx_tex_aspect_atual = 0.0f;
      } else {
        char ini[12];
        if (vidro) {
          gfx_vidro_chip(av, 0.5f, 0.3f, a);
          gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), 0.3f * a);
          gfx_anel(av, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.14f * a);
        } else {
          gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
          gfx_anel(av, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.11f * a);
        }
        p3Iniciais(nome, ini, sizeof ini);
        { TxtLinha li = p3Linha(18, 500, ini, NV_C_GLASS_FG_88);
          p3Texto(li, av.x + (av.w - (float)li.w) * 0.5f, av.y + (av.h - (float)li.h) * 0.5f, NV_C_GLASS_FG_88, a); }
      }
      { TxtLinha ln = p3LinhaCorta(16, NV_TXT_CAPTION_STRONG_WEIGHT, nome, NV_C_GLASS_FG, P3_PESSOA_W);
        p3Texto(ln, x, yExt + P3_MEDALHAO + 8.0f, NV_C_GLASS_FG, a); }
      if (papel && papel[0]) {
        TxtLinha lp = p3LinhaCorta(16, NV_TXT_CAPTION_WEIGHT, papel, NV_C_GLASS_FG_66, P3_PESSOA_W);
        p3Texto(lp, x, yExt + P3_MEDALHAO + 8.0f + P3_LINHA + 8.0f, NV_C_GLASS_FG_66, a);
      }
      x += P3_PESSOA_W + P3_PESSOA_VAO;
    }
  }

  // --- ACOES (D3U4Xn): a em foco e a pilula clara com rotulo; as outras, so o
  // icone num slot de 48 px.
  nAcoes = 0;
  acaoLista[nAcoes++] = PAC_RETOMAR;
  if (cena && cena->temPerdi) acaoLista[nAcoes++] = PAC_PERDI;
  if (cena && cena->temMarcar) acaoLista[nAcoes++] = PAC_MARCAR;
  if (cena && cena->nCenas > 0) acaoLista[nAcoes++] = PAC_CENAS;
  if (ajustes_pausa_ambiente() && c->backdrop[0]) acaoLista[nAcoes++] = PAC_AMBIENTE;
  if (acaoIdx < 0) acaoIdx = 0;
  if (acaoIdx >= nAcoes) acaoIdx = nAcoes - 1;
  { float ax = P3_X, yA = P3_ACOES_Y + sobe;
    for (i = 0; i < nAcoes; i++) {
      int ac = acaoLista[i], focado = visivel && !comFoco && i == acaoIdx;
      int marcada = ac == PAC_MARCAR && cena && cena->cenaMarcada;
      const char *ic = "aj_play";
      char lbl[64];
      GfxRect rp;
      switch (ac) {
        case PAC_PERDI: ic = "aj_sparkles"; snprintf(lbl, sizeof lbl, "%s", i18n("O que eu perdi?")); break;
        case PAC_MARCAR:
          ic = marcada ? "pl_bookmark" : "aj_bookmark";
          snprintf(lbl, sizeof lbl, "%s", i18n(marcada ? "Cena marcada" : "Marcar cena"));
          break;
        case PAC_CENAS: ic = "aj_clapperboard"; snprintf(lbl, sizeof lbl, "%s (%d)", i18n("Cenas"), cena ? cena->nCenas : 0); break;
        case PAC_AMBIENTE:
          ic = ambAlfa > 0.5f ? "aj_eye" : "aj_image";
          snprintf(lbl, sizeof lbl, "%s", i18n(ambAlfa > 0.5f ? "Ver quadro" : "Ambiente"));
          break;
        case PAC_RETOMAR:
        default: ic = "aj_play"; snprintf(lbl, sizeof lbl, "%s", i18n("Retomar")); break;
      }
      if (focado) {
        TxtLinha tl = p3Linha(19, 600, lbl, NV_C_GLASS_BG);
        rp = (GfxRect){ ax, yA, 24.0f + 19.0f + 9.0f + (float)tl.w + 24.0f, P3_ACAO };
        gfx_sombra_caixa(rp, P3_ACAO * 0.5f, 0, 5.0f, 18.0f, p3Alfa(NV_C_FLOW00_HERO_SCRIM_65, 0.29f * a));
        gfx_cor(rp, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
        gfx_icone((GfxRect){ ax + 24.0f, yA + (P3_ACAO - 19.0f) * 0.5f, 19.0f, 19.0f }, ic,
                  GFX_TOK_RGB(NV_C_GLASS_BG), a);
        p3Texto(tl, ax + 24.0f + 19.0f + 9.0f, yA + (P3_ACAO - (float)tl.h) * 0.5f, NV_C_GLASS_BG, a);
      } else {
        rp = (GfxRect){ ax, yA, P3_ACAO, P3_ACAO };
        gfx_icone((GfxRect){ ax + 13.0f, yA + 13.0f, 22.0f, 22.0f }, ic,
                  GFX_TOK_RGB(marcada ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_88),
                  (marcada ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_88)) * a);
        if (marcada) gfx_cor((GfxRect){ ax + 22.0f, yA + 42.0f, 4.0f, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
      }
      if (visivel) ponteiro_alvo(rp.x, rp.y, rp.w, rp.h, ponteiroAcaoFocar, ponteiroAcaoAtivar, i, 0);
      ax += rp.w + 8.0f;
    } }

  // --- BARRA (a do OSD) e o tempo «18:42 / 57:10» na ponta direita ------------
  if (cena && cena->dur > 0.0f) {
    char t1[24], t2[32], d[24];
    plrui_tempo(t1, sizeof t1, cena->pos);
    plrui_tempo(d, sizeof d, cena->dur);
    snprintf(t2, sizeof t2, "/ %s", d);
    if (cena->barra) cena->barra(P3_X, P3_BARRA_Y, NV_TELA_W - 2.0f * P3_X, a);
    else {
      plrui_barra(P3_X, P3_BARRA_Y, NV_TELA_W - 2.0f * P3_X, cena->pos / cena->dur, 0.0f, 0, NULL, 0, a);
      if (cena->marcas && cena->nMarcas > 0)
        plrui_barra_marcas(P3_X, P3_BARRA_Y, NV_TELA_W - 2.0f * P3_X, 0, cena->marcas, cena->nMarcas, a);
    }
    { TxtLinha l2 = p3Linha(21, NV_TXT_BODY_WEIGHT, t2, NV_C_GLASS_FG_66);
      TxtLinha l1 = p3Linha(22, NV_TXT_BODY_L_WEIGHT, t1, NV_C_GLASS_FG);
      float base = P3_ACOES_Y + sobe + 12.0f + 27.0f;   // fundo da linha de 22 px (alinhamento «end»)
      float xr = NV_TELA_W - P3_X - (float)l2.w;
      p3Texto(l2, xr, base - (float)l2.h, NV_C_GLASS_FG_66, a);
      p3Texto(l1, xr - 6.0f - (float)l1.w, base - (float)l1.h, NV_C_GLASS_FG, a); }
  }
}
