#include "pausao.h"
#include "catalogo.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "sinopse.h"
#include "farol.h"
#include "faroltexto.h"
extern __attribute__((weak)) int senseui_disponivel_pausa(void);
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
#include <ctype.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

// Os quatro segundos (o web usa cinco, playerScreen.js:567; o dono pediu 4).
// Nao e um numero de gosto: e o que separa "parei um instante" de "parei para ler". Encurtar faz o painel
// pular na cara de quem so ajustou o volume.
#define PAUSAO_ESPERA_MS  4000u

// GLASS UI (mockup aprovado em 03/10, quadro "pausa"): o veu e um degrade da
// ESQUERDA (sai o .34 da tela inteira), o titulo e o LOGO, o elenco ganha
// rosto e a barra e a MESMA do OSD (plrui_barra), na margem de 96. A hora vai
// para a pilula da ilha, que diz "Pausado". Tudo ancorado na base: o bloco
// termina a 150 px dela.
#define PAUSAO_X          96.0f    // mesmo recuo do conteudo do player (PLR_MARGEM)
#define PAUSAO_BASE      186.0f    // margem inferior da ficha (deixa respiro para a fileira de acoes)
#define PAUSAO_ACOES_Y   (PAUSAO_BARRA_Y - 72.0f)
#define PAUSAO_ACOES_H    44.0f
#define PAUSAO_SENSE_W   728.0f    // V-20 (fNfB1): 96..824
#define PAUSAO_SENSE_H    52.0f
#define PAUSAO_LARG      900.0f    // largura da sinopse
#define PAUSAO_LD_SIN     36.0f    // 23 px x 1,55
#define PAUSAO_SIN_LINHAS     3
#define PAUSAO_CHIP_H     56.0f
// NOTAS: todas as que o titulo tem (IMDb, TMDB, Rotten Tomatoes, Metacritic,
// Letterboxd...), numa linha propria embaixo da meta, com vao de 40 entre elas
// (a pagina do titulo usa 24; aqui o painel e mais calmo). Sem caber, cai a de
// menor prioridade, nunca aperta.
#define PAUSAO_NOTAS_H    34.0f
#define PAUSAO_NOTAS_VAO  40.0f
#define PAUSAO_BARRA_Y   (NV_TELA_H - 90.0f)   // 990 em 1080; tela virtual (escala.h)

// Quantos nomes de elenco cabem: o que o CatItem guarda; o layout corta pela
// largura da tela.
#define PAUSAO_ELENCO_MAX CAT_ELENCO_MAX
// ELENCO e COMENTARIOS falam a lingua da pagina do titulo (detail.c: desenhaElenco
// e desenhaComentarios): avatar redondo com nome e papel centralizados; cartao de
// vidro com usuario, texto, e o rodape "9/10   17 curtidas" (mesmas cores, mesmas
// fontes, mesmas frases do i18n). Os comentarios giram a cada 6,5 s com fade nas
// pontas — sem interacao, o painel e so para olhar.
#define PAUSAO_FOTO       112.0f
#define PAUSAO_FOTO_VAO    38.0f
#define PAUSAO_CARTA_H    (PAUSAO_FOTO + 10.0f + 26.0f + 24.0f)
#define PAUSAO_COM_PAD     24.0f
#define PAUSAO_COM_LINHAS      2
#define PAUSAO_COM_H      142.0f   // 24 + 2 x 30 + 12 + rodape 22 + 24
#define PAUSAO_COM_MS    6500u
#define PAUSAO_COM_FADE   350.0f

static int    visivel;
static float  anim;            // 0..1, a entrada por mola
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
// V-20 (fluxo05) / S-26: a linha "Nuvio Sense" abaixo da sinopse. Foco proprio
// entre o comentario (acima) e a fileira de acoes (abaixo). O texto de contexto
// vem dos fatos do Farol (engasgos nos ultimos 5 min), lidos 1x por segundo.
static int senseFoco, senseVisivel, senseParadas;
static Uint32 senseLidoT;
int pausao_sense_engasgos(void) { return senseParadas >= 2; }
static int acaoPendente;
static int nesteProntoSubida;

static void painelResetInteracao(void) {
  acaoIdx = 0;
  comFoco = 0; senseFoco = 0;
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
  anim = 0.0f;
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

void pausao_atualizar(float dt, Uint32 agora, int podeSubir, int idx,
                      const char *imdb, int temporada, int episodio,
                      const char *linhaEp, const char *sinopseEp) {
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
      visivel = 1; comT0 = agora;
      // So entra no painel o que ja chegou: comentario tardio faria a ficha
      // inteira subir 140 px no meio da leitura.
      comProntos = pausacom_n() > 0;
      nesteProntoSubida = (temporada >= 0 && episodio > 0 && imdb && imdb[0] &&
                           neste_estado(imdb, temporada, episodio, NULL) == NESTE_PRONTO);
    }
  }

  anim = anim_mola(anim, visivel ? 1.0f : 0.0f, dt,
                   visivel ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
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

  if (senseFoco && (k == SDLK_LEFT || k == SDLK_RIGHT)) return PAUSAO_INTERNO;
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

  // Ordem visual de baixo para cima: acoes -> comentario -> Nuvio Sense.
  if (k == SDLK_UP) {
    if (senseFoco) return PAUSAO_INTERNO;
    if (comFoco) { if (senseVisivel) { comFoco = 0; senseFoco = 1; } return PAUSAO_INTERNO; }
    if (ultimoNCom > 1) {
      comFoco = 1;
      if (comManual < 0 || comManual >= ultimoNCom) comManual = comAtualVisivel % ultimoNCom;
      return PAUSAO_INTERNO;
    }
    if (senseVisivel) senseFoco = 1;
    return PAUSAO_INTERNO;
  }

  if (k == SDLK_DOWN) {
    if (senseFoco) {
      senseFoco = 0;
      if (ultimoNCom > 1) {
        comFoco = 1;
        if (comManual < 0 || comManual >= ultimoNCom) comManual = comAtualVisivel % ultimoNCom;
      }
      return PAUSAO_INTERNO;
    }
    if (comFoco) { comFoco = 0; return PAUSAO_INTERNO; }
    visivel = 0;
    desdeQuando = 0;
    painelResetInteracao();
    return PAUSAO_CONSUMIU;
  }

  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (senseFoco) return e->key.repeat ? PAUSAO_INTERNO : PAUSAO_SENSE;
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


// Os campos da meta do catalogo com o ponto de 4 px entre eles (21/400 a 66%).
static float metaPontos(const char *meta, float x, float y, float maxW, float a) {
  char m[192];
  char *q = m, *f;
  float x0 = x;
  int prim = 1;
  snprintf(m, sizeof m, "%s", meta);
  while (q && *q) {
    TxtLinha l;
    f = strstr(q, " \xc2\xb7 ");
    if (f) *f = 0;
    if (!*q) { q = f ? f + 4 : NULL; continue; }   // campo vazio: sem ponto solto
    l = txt_linha(TXT_CAPTION2, q, 243, 242, 239, 168);
    if (!prim) {
      gfx_cor((GfxRect){ x + 10.0f, y + l.h * 0.5f - 2.0f, 4.0f, 4.0f }, 0.5f, 0.953f, 0.949f, 0.937f, 0.40f * a);
      x += 24.0f;
    }
    if (x + l.w > x0 + maxW) break;
    txt_desenhar_alpha(l, x, y, a);
    x += l.w; prim = 0;
    q = f ? f + 4 : NULL;
  }
  return (float)txt_linha(TXT_CAPTION2, "Ag", 0, 0, 0, 255).h;
}

// PONTEIRO (#99): alvo de fundo na tela inteira para manter a ficha clicavel;
// as pilulas de acao e setas de comentario registradas depois vencem nos pontos delas.
static void ponteiroFicha(int a, int b) { (void)a; (void)b; }
// Clique no fundo (fora de qualquer pilula): retomar, nao ativar o botao em
// foco. Sem `ativar` proprio o clique vira um OK sintetico (ponteiro.c) e o
// painel disparava a acao focada — "Marcar cena" em vez de voltar a tocar.
static void ponteiroFichaRetomar(int a, int b) { (void)a; (void)b; if (visivel) acaoPendente = PAUSAO_RETOMAR; }
static void ponteiroAcaoFocar(int idx, int b) { (void)b; if (visivel && idx >= 0 && idx < nAcoes) { acaoIdx = idx; comFoco = 0; senseFoco = 0; } }
static void ponteiroSenseFocar(int idx, int b) { (void)idx; (void)b; if (visivel) { senseFoco = 1; comFoco = 0; } }
static void ponteiroSenseAtivar(int idx, int b) { (void)idx; (void)b; if (visivel) { senseFoco = 1; comFoco = 0; acaoPendente = PAUSAO_SENSE; } }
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
static void pausao_desenharCorpo_(Uint32 agora, const PausaoCena *cena) {
  const CatItem *c;
  float a = anim, y, sobe, alt = 0.0f, hSin = 0.0f, hMeta = 0.0f, lw = 0.0f, lh = 0.0f;
  const char *marca, *sin;
  GLuint logo = 0;
  TxtLinha lEp = { 0 };
  int temEp = 0, temCast, nCom, i;
  int nPessoas = 0, temConvidado = 0;
  PausaoPessoa pessoas[PAUSAO_ELENCO_MAX + NESTE_MAX];
  NesteElenco nel;
  NotasPlano notas;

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

  // --- VEUS: o degrade da esquerda (.78 -> 0 a 80%) e o leve de baixo, pelo
  // shader com dither. A arte continua viva a direita.
  gfx_veu_css((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 2, 0.0f, 0.80f, 0.78f * a);
  gfx_veu_css((GfxRect){ 0, NV_TELA_H - 300.0f, NV_TELA_W, 300.0f }, 0, 1.0f, 1.0f, 0.60f * a);

  // --- A PILULA DA ILHA diz "Pausado" (nao sobrescreve avisos ou paineis da ilha) ----
  if (visivel && !(cena && cena->temAviso)) { PlrIlhaPedido p;
    memset(&p, 0, sizeof p);
    p.icone = "pl_pause-f"; p.texto = i18n("Pausado");
    plrilha_pedir(&p); }

  // --- FICHA: medida antes, ancorada na base -----------------------------------
  marca = artehero_logo_sessao(c);
  logo = marca ? tex_obter_larg_qualquer(marca, 420) : 0;
  if (logo) {
    float ar = tex_aspecto(marca);
    lw = 420.0f; lh = ar > 0.0f ? lw / ar : 120.0f;
    if (lh > 120.0f) { lh = 120.0f; lw = lh * ar; }
  } else lh = (float)txt_linha_corta(TXT_TITULO2, c->titulo, 255, 255, 255, 255, PAUSAO_LARG).h;
  alt = 18.0f + 18.0f + lh;                         // kicker + vao + logo
  if (epLinha[0]) {
    lEp = txt_linha_corta(TXT_G30B, epLinha, 243, 242, 239, 255, PAUSAO_LARG);
    temEp = 1;
    alt += 20.0f + (float)lEp.h;
  }
  if (c->meta[0]) { hMeta = 25.0f; alt += 12.0f + hMeta; }
  { int f, cru[EX_NFONTES];
    unsigned char querer[EX_NFONTES];
    float disp = PAUSAO_LARG;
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
        const CatEp *ep = cat_episodio(idxItem, k);
        if (ep && ep->temporada == epTemp && ep->episodio == epEp) {
          cru[EX_IMDB] = ep->notaImdb;      // x10, como o IMDb do titulo
          cru[EX_TMDB] = ep->nota * 10;     // a escala do site (79 = 7,9 -> 790)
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
    } while (notas.n > 0 && notasui_plano_largura(&notas, PAUSAO_NOTAS_VAO) > PAUSAO_LARG);
    notasui_modo_icone(0);
    if (notas.n > 0) alt += 14.0f + PAUSAO_NOTAS_H; }
  sin = epSinopse[0] ? epSinopse : c->sinopse;
  if (sin[0]) {
    hSin = sinopse_bloco_corta(TXT_DET_META2, sin, 0, 0, 0, -1.0f, 0.0f,
                           PAUSAO_LARG, PAUSAO_LD_SIN, 0.0f, PAUSAO_SIN_LINHAS);
    alt += 16.0f + hSin;
  }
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
      pessoas[nPessoas].papel = nel.p[i].personagem[0] ? nel.p[i].personagem : i18n("Convidado");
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
  senseVisivel = senseui_disponivel_pausa ? senseui_disponivel_pausa() : 1;
  if (!senseVisivel) senseFoco = 0;
  if (senseVisivel) alt += 16.0f + PAUSAO_SENSE_H;
  if (nCom > 0) alt += 16.0f + PAUSAO_COM_H;
  if (temCast) alt += 28.0f + 18.0f + 14.0f + PAUSAO_CARTA_H;
  // Escala de interface/texto grande encolhe a tela virtual (escala.h): a ficha
  // REFLUI em vez de sair pelo topo — primeiro cai o comentario, depois o elenco.
  { float teto = NV_TELA_H - PAUSAO_BASE - 24.0f;
    if (alt > teto && nCom > 0) { alt -= 16.0f + PAUSAO_COM_H; nCom = 0; comFoco = 0; }
    if (alt > teto && temCast) { alt -= 28.0f + 18.0f + 14.0f + PAUSAO_CARTA_H; temCast = 0; } }

  // Sobe 24px entrando. E o unico movimento do painel.
  sobe = (1.0f - a) * 24.0f;
  y = NV_TELA_H - PAUSAO_BASE - alt + sobe;

  plrui_kicker("Você está assistindo", PAUSAO_X, y, 243, 242, 239, a * 0.62f);
  y += 18.0f + 18.0f;
  if (logo) {
    gfx_rect((GfxRect){ PAUSAO_X, y, lw, lh }, logo,
             tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, .95f, .95f, .97f, a);
  } else txt_desenhar_alpha(txt_linha_corta(TXT_TITULO2, c->titulo, 255, 255, 255, 255, PAUSAO_LARG), PAUSAO_X, y, a);
  y += lh;
  if (temEp) { y += 20.0f; txt_desenhar_alpha(lEp, PAUSAO_X, y, a); y += lEp.h; }
  if (hMeta > 0.0f) { y += 12.0f; metaPontos(c->meta, PAUSAO_X, y, PAUSAO_LARG, a); y += hMeta; }
  if (notas.n > 0) {
    y += 14.0f;
    notasui_modo_icone(1);
    notasui_desenhar_linha_vao(&notas, PAUSAO_X, y + PAUSAO_NOTAS_H * 0.5f, PAUSAO_NOTAS_VAO, a);
    notasui_modo_icone(0);
    y += PAUSAO_NOTAS_H;
  }
  if (hSin > 0.0f) {
    y += 16.0f;
    sinopse_bloco_corta(TXT_DET_META2, sin, 243, 242, 239, PAUSAO_X, y, PAUSAO_LARG,
                    PAUSAO_LD_SIN, a * 0.78f, PAUSAO_SIN_LINHAS);
    y += hSin;
  }

  // NUVIO SENSE (V-20): pilula de 728 x 52 com o orbe, a marca, o contexto
  // (ponto ambar quando ha engasgo) e o chevron. Foco = preenchimento claro;
  // o aro so com Contorno do vidro (plrui_pilula_foco ja segue o ajuste).
  if (senseVisivel) {
    GfxRect sp;
    char ctx[160];
    int fo = visivel && senseFoco;
    if (!senseLidoT || agora - senseLidoT > 1000u) {
      FarolFatos ff;
      memset(&ff, 0, sizeof ff);
      farol_fatos_ler(&ff);
      senseParadas = ff.paradas5min;
      senseLidoT = agora ? agora : 1;
    }
    if (senseParadas >= 2)
      snprintf(ctx, sizeof ctx, i18n("A reprodução engasgou %d vezes em 5 minutos"), senseParadas);
    else snprintf(ctx, sizeof ctx, "%s", i18n("Pergunte sobre este episódio"));
    y += 16.0f;
    sp = (GfxRect){ PAUSAO_X, y, PAUSAO_SENSE_W, PAUSAO_SENSE_H };
    if (fo) plrui_pilula_foco(sp, a);
    else {
      gfx_cor(sp, 0.5f, 0x0E / 255.0f, 0x14 / 255.0f, 0x2A / 255.0f, 0.62f * a);
      gfx_anel(sp, 0.5f, 1.0f, 0xA4 / 255.0f, 0xBB / 255.0f, 1.0f, 0.28f * a);
    }
    // Viva: a luz do Sense corre no pe da pilula (o mesmo veu de 12 px da
    // escuta no relogio) e o orbe gira a cor. Reduzido: tudo parado.
    { int red = ajustes_animacoes_reduzidas();
      float fase = red ? 0.0f : (float)agora * 0.0011f;
      GfxRect orbe = { sp.x + 18.0f, sp.y + (sp.h - 28.0f) * 0.5f, 28.0f, 28.0f };
      gfx_sense_fluxo(sp, sp.h * 0.5f, fase, 3, (fo ? 0.55f : 0.42f) * a);
      if (!gfx_sense_fluxo(orbe, 14.0f, fase * 2.2f, 1, a))
        gfx_cor(orbe, 0.5f, 0.42f, 0.50f, 0.98f, a);
      if (!red) {
        float br = 0.5f + 0.5f * sinf((float)agora * 0.0035f);
        gfx_anel(orbe, 0.5f, 1.5f, 0xA4 / 255.0f, 0xBB / 255.0f, 1.0f, (0.15f + 0.35f * br) * a);
      } }
    { int tinta = fo ? plrui_tinta() : 243;
      TxtLinha lm = txt_linha(TXT_G21B, i18n(FT_SENSE_MARCA), tinta, tinta, tinta, 255);
      float x = sp.x + 18.0f + 28.0f + 12.0f;
      txt_desenhar_alpha(lm, x, sp.y + (sp.h - (float)lm.h) * 0.5f, a);
      x += (float)lm.w + 14.0f;
      if (senseParadas >= 2) {
        gfx_cor((GfxRect){ x, sp.y + sp.h * 0.5f - 3.0f, 6.0f, 6.0f }, 0.5f, 0.98f, 0.66f, 0.25f, a);
        x += 6.0f + 10.0f;
      }
      { TxtLinha lc = txt_linha_corta(TXT_G18R, ctx, tinta, tinta, tinta, 255, sp.x + sp.w - 52.0f - x);
        txt_desenhar_alpha(lc, x, sp.y + (sp.h - (float)lc.h) * 0.5f, a * (fo ? 1.0f : 0.82f)); }
      gfx_icone((GfxRect){ sp.x + sp.w - 38.0f, sp.y + (sp.h - 18.0f) * 0.5f, 18.0f, 18.0f },
                "pl_chevron-right", tinta / 255.0f, tinta / 255.0f, tinta / 255.0f, a * 0.9f); }
    if (visivel) ponteiro_alvo(sp.x, sp.y, sp.w, sp.h, ponteiroSenseFocar, ponteiroSenseAtivar, 0, 0);
    y += PAUSAO_SENSE_H;
  }

  // COMENTARIO DO TRAKT: um por vez, o cartao tem altura fixa (duas linhas) para
  // o painel nao pular a cada troca. Com mais de 1 comentario, permite navegar
  // com CIMA -> ESQUERDA/DIREITA ou pelas setas do ponteiro.
  if (nCom > 0) {
    Uint32 t = agora - comT0;
    int k = (comManual >= 0 && comManual < nCom) ? comManual : (int)((t / PAUSAO_COM_MS) % (Uint32)nCom);
    float fase = (float)(t % PAUSAO_COM_MS), af = 1.0f;
    PcComentario cm;
    comAtualVisivel = k;
    if (comManual < 0 && nCom > 1 && fase < PAUSAO_COM_FADE) af = fase / PAUSAO_COM_FADE;
    else if (comManual < 0 && nCom > 1 && fase > (float)PAUSAO_COM_MS - PAUSAO_COM_FADE)
      af = ((float)PAUSAO_COM_MS - fase) / PAUSAO_COM_FADE;
    y += 16.0f;
    if (comFoco) plrui_linha_foco((GfxRect){ PAUSAO_X, y, PAUSAO_LARG, PAUSAO_COM_H }, 20.0f, a);
    else plrui_cartao((GfxRect){ PAUSAO_X, y, PAUSAO_LARG, PAUSAO_COM_H }, 20.0f, a);
    if (pausacom_obter(k, &cm)) {
      char rodape[64], autor[96];
      float px = PAUSAO_X + PAUSAO_COM_PAD, larg = PAUSAO_LARG - 2.0f * PAUSAO_COM_PAD;
      float disco = 44.0f, x0 = px + disco + 20.0f, tx = x0 + 28.0f, tw = larg - (tx - px) - 36.0f;
      float ca = a * af;
      notasui_modo_icone(1);
      notasui_marca(EX_TRAKT, px, y + PAUSAO_COM_H * 0.5f, disco, ca);   // o logotipo do Trakt
      notasui_modo_icone(0);
      { TxtLinha lq = txt_linha(TXT_TITULO3, "\xE2\x80\x9C", 132, 138, 150, 255);
        txt_desenhar_alpha(lq, x0, y + PAUSAO_COM_PAD - 2.0f, ca * 0.9f); }
      { TxtLinha lq = txt_linha(TXT_TITULO3, "\xE2\x80\x9D", 132, 138, 150, 255);
        txt_desenhar_alpha(lq, px + larg - (float)lq.w, y + PAUSAO_COM_PAD + 26.0f, ca * 0.9f); }
      agendaui_sinopse(TXT_DET_META2, cm.texto, tx, y + PAUSAO_COM_PAD, tw, 30.0f,
                       PAUSAO_COM_LINHAS, 215, 219, 228, ca * 0.95f);
      snprintf(autor, sizeof autor, "\xE2\x80\x94 %s", cm.autor);
      if (cm.nota > 0) snprintf(rodape, sizeof rodape, i18n("%d/10   %d curtidas"), cm.nota, cm.curtidas);
      else snprintf(rodape, sizeof rodape, i18n("%d curtidas"), cm.curtidas);
      { TxtLinha la = txt_linha_corta(TXT_CAPTION2, autor, 190, 195, 205, 255, 280.0f);
        TxtLinha lr = txt_linha(TXT_CAPTION2, rodape, 150, 156, 168, 255);
        float yr = y + PAUSAO_COM_H - PAUSAO_COM_PAD - (float)lr.h, fx = x0, navW = 0.0f;
        txt_desenhar_alpha(la, fx, yr, ca * 0.95f);
        fx += (float)la.w + 18.0f;
        if (cm.nota > 0) {
          gfx_icone((GfxRect){ fx, yr + ((float)lr.h - 18.0f) * 0.5f, 18.0f, 18.0f }, "aj_star", 0.96f, 0.77f, 0.09f, ca);
          fx += 24.0f;
        }
        txt_desenhar_alpha(lr, fx, yr, ca * 0.9f);
        if (nCom > 1) navW = 24.0f + (float)nCom * 14.0f + 22.0f;
        // Idioma do comentario quando difere do da interface: o texto e de uma
        // pessoa e nao se traduz, mas se diz por que esta em outra lingua.
        if (cm.lingua[0] && !coment_mesmo_idioma(cm.lingua, idioma_iso(ajustes_idioma()))) {
          char tag[8]; size_t q;
          for (q = 0; q < sizeof tag - 1 && cm.lingua[q]; q++)
            tag[q] = (char)((cm.lingua[q] >= 'a' && cm.lingua[q] <= 'z') ? cm.lingua[q] - 32 : cm.lingua[q]);
          tag[q] = 0;
          { TxtLinha lt = txt_linha(TXT_CAPTION2, tag, 132, 138, 150, 255);
            txt_desenhar_alpha(lt, px + larg - navW - (float)lt.w - (navW > 0.0f ? 8.0f : 0.0f), yr, ca * 0.9f); }
        }
        if (nCom > 1) {
          float yc = yr + (float)lr.h * 0.5f;
          float sxE = px + larg - navW, sxD = px + larg - 18.0f;
          float dx0 = sxE + 24.0f;
          GfxRect rAnt = { sxE, yc - 9.0f, 18.0f, 18.0f };
          GfxRect rProx = { sxD, yc - 9.0f, 18.0f, 18.0f };
          gfx_icone(rAnt, "pl_chevron-left", 0.95f, 0.95f, 0.97f, a * (comFoco ? 0.90f : 0.55f));
          for (i = 0; i < nCom; i++)
            gfx_cor((GfxRect){ dx0 + (float)i * 14.0f + 3.0f, yc - 4.0f, 8.0f, 8.0f },
                    0.5f, .95f, .95f, .97f, a * (i == k ? 0.95f : 0.30f));
          gfx_icone(rProx, "pl_chevron-right", 0.95f, 0.95f, 0.97f, a * (comFoco ? 0.90f : 0.55f));
          if (visivel) {
            ponteiro_alvo(rAnt.x - 6.0f, rAnt.y - 6.0f, rAnt.w + 12.0f, rAnt.h + 12.0f, NULL, ponteiroComPasso, -1, 0);
            ponteiro_alvo(rProx.x - 6.0f, rProx.y - 6.0f, rProx.w + 12.0f, rProx.h + 12.0f, NULL, ponteiroComPasso, 1, 0);
          }
        } }
    }
    y += PAUSAO_COM_H;
  }

  // ELENCO + CONVIDADOS: avatar redondo (GFX_AVATAR), nome e papel/tag centralizados.
  if (temCast) {
    float x = PAUSAO_X;
    y += 28.0f;
    plrui_kicker(temConvidado ? "Elenco + convidados deste episódio" : "Elenco",
                 PAUSAO_X, y, 243, 242, 239, a * 0.45f);
    y += 18.0f + 14.0f;
    for (i = 0; i < nPessoas; i++) {
      const char *nome = pessoas[i].nome, *foto = pessoas[i].foto, *papel = pessoas[i].papel;
      float cw = PAUSAO_FOTO + PAUSAO_FOTO_VAO - 6.0f;
      GfxRect av = { x + (PAUSAO_FOTO + PAUSAO_FOTO_VAO - 6.0f - PAUSAO_FOTO) * 0.5f, y, PAUSAO_FOTO, PAUSAO_FOTO };
      GLuint tf;
      if (!nome[0]) continue;
      if (x + cw > NV_TELA_W - PAUSAO_X) break;   // uma fileira so
      tf = foto[0] ? tex_obter_larg(foto, PAUSAO_FOTO) : 0;
      if (tf) {
        gfx_tex_aspect_atual = tex_aspecto(foto);
        gfx_rect(av, tf, GFX_AVATAR, 0, 0, 0, 0.0f, 0, 0, 0, a);
        gfx_tex_aspect_atual = 0.0f;
      } else {
        char ini[5] = {0};
        if (pessoas[i].convidado) gfx_cor(av, 0.5f, 0.125f, 0.141f, 0.196f, a);
        else gfx_cor(av, 0.5f, 0.133f, 0.133f, 0.133f, a);
        for (int q = 0; q < 4 && nome[q] && (unsigned char)nome[q] >= 0x20; q++) {
          ini[q] = nome[q];
          if ((nome[q] & 0xC0) != 0x80) { if (q) { ini[q] = 0; break; } }
        }
        { TxtLinha li = txt_linha(TXT_TITULO3, ini,
                                  pessoas[i].convidado ? 215 : 210,
                                  pessoas[i].convidado ? 224 : 212,
                                  pessoas[i].convidado ? 245 : 220, 255);
          txt_desenhar_alpha(li, av.x + (av.w - li.w) * 0.5f, av.y + (av.h - li.h) * 0.5f, a * 0.9f); }
      }
      { TxtLinha ln = txt_linha_corta(TXT_G19M, nome, 240, 240, 240, 255, cw);
        txt_desenhar_alpha(ln, x + (cw - (float)ln.w) * 0.5f, y + PAUSAO_FOTO + 10.0f, a); }
      if (papel && papel[0]) {
        TxtLinha lp = txt_linha_corta(TXT_CAPTION2, papel,
                                  pessoas[i].convidado ? 224 : 196,
                                  pessoas[i].convidado ? 196 : 196,
                                  pessoas[i].convidado ? 138 : 196, 255, cw);
        txt_desenhar_alpha(lp, x + (cw - (float)lp.w) * 0.5f, y + PAUSAO_FOTO + 10.0f + 26.0f, a * 0.95f);
      }
      x += PAUSAO_FOTO + PAUSAO_FOTO_VAO;
    }
  }

  // --- FILEIRA DE ACOES DISCRETAS NA BASE DA FICHA ---------------------------
  nAcoes = 0;
  acaoLista[nAcoes++] = PAC_RETOMAR;
  if (cena && cena->temPerdi) acaoLista[nAcoes++] = PAC_PERDI;
  if (cena && cena->temMarcar) acaoLista[nAcoes++] = PAC_MARCAR;
  if (cena && cena->nCenas > 0) acaoLista[nAcoes++] = PAC_CENAS;
  if (ajustes_pausa_ambiente() && c->backdrop[0]) acaoLista[nAcoes++] = PAC_AMBIENTE;
  if (acaoIdx < 0) acaoIdx = 0;
  if (acaoIdx >= nAcoes) acaoIdx = nAcoes - 1;
  { float ax = PAUSAO_X, maxAx = NV_TELA_W - PAUSAO_X - 280.0f;
    float yA = PAUSAO_ACOES_Y + sobe;
    // Fileira medida ANTES de desenhar: sem largura para os rotulos, todas as
    // pilulas encolhem para so o icone em vez de cortar o rabo da lista — o
    // botao cortado ficava fora da tela mas continuava na navegacao do
    // controle, disparando uma acao invisivel e sumindo do toque.
    char lbls[PAC_N][64];
    const char *ics[PAC_N];
    float pws[PAC_N], tot = 0.0f;
    int soIcones;
    for (i = 0; i < nAcoes; i++) {
      int ac = acaoLista[i];
      const char *ic = "pl_play-f";
      switch (ac) {
        case PAC_PERDI:
          ic = "aj_sparkles";
          snprintf(lbls[i], sizeof lbls[i], "%s", i18n("O que eu perdi?"));
          break;
        case PAC_MARCAR:
          ic = (cena && cena->cenaMarcada) ? "pl_star-f" : "pl_star";
          snprintf(lbls[i], sizeof lbls[i], "%s", i18n((cena && cena->cenaMarcada) ? "Cena marcada" : "Marcar cena"));
          break;
        case PAC_CENAS:
          ic = "pl_bookmark";
          snprintf(lbls[i], sizeof lbls[i], "%s (%d)", i18n("Cenas"), cena ? cena->nCenas : 0);
          break;
        case PAC_AMBIENTE:
          ic = (ambAlfa > 0.5f) ? "aj_eye" : "aj_image";
          snprintf(lbls[i], sizeof lbls[i], "%s", i18n(ambAlfa > 0.5f ? "Ver quadro" : "Ambiente"));
          break;
        case PAC_RETOMAR:
        default:
          ic = "pl_play-f";
          snprintf(lbls[i], sizeof lbls[i], "%s", i18n("Retomar"));
          break;
      }
      ics[i] = ic;
      pws[i] = 18.0f + 20.0f + 10.0f + (float)txt_linha(TXT_G19M, lbls[i], 0, 0, 0, 255).w + 20.0f;
      tot += pws[i] + (i ? 12.0f : 0.0f);
    }
    soIcones = tot > maxAx - PAUSAO_X;
    for (i = 0; i < nAcoes; i++) {
      int ac = acaoLista[i], focado = visivel && !comFoco && !senseFoco && i == acaoIdx;
      int tinta = focado ? plrui_tinta() : 243;
      float pw = soIcones ? (18.0f + 20.0f + 18.0f) : pws[i];
      GfxRect rp = { ax, yA, pw, PAUSAO_ACOES_H };
      if (focado) plrui_pilula_foco(rp, a);
      else plrui_botao_repouso_video(rp, a);
      { float ir = (ac == PAC_MARCAR && cena && cena->cenaMarcada && !focado) ? 0.96f : tinta / 255.0f;
        float ig = (ac == PAC_MARCAR && cena && cena->cenaMarcada && !focado) ? 0.77f : tinta / 255.0f;
        float ib = (ac == PAC_MARCAR && cena && cena->cenaMarcada && !focado) ? 0.25f : tinta / 255.0f;
        gfx_icone((GfxRect){ ax + (soIcones ? (pw - 20.0f) * 0.5f : 18.0f), yA + (PAUSAO_ACOES_H - 20.0f) * 0.5f, 20.0f, 20.0f },
                  ics[i], ir, ig, ib, a * 0.95f); }
      if (!soIcones) {
        TxtLinha tl = txt_linha(TXT_G19M, lbls[i], tinta, tinta, tinta, 255);
        txt_desenhar_alpha(tl, ax + 18.0f + 20.0f + 10.0f, yA + (PAUSAO_ACOES_H - (float)tl.h) * 0.5f, a);
      }
      if (visivel) ponteiro_alvo(rp.x, rp.y, rp.w, rp.h, ponteiroAcaoFocar, ponteiroAcaoAtivar, i, 0);
      ax += pw + 12.0f;
    } }

  // --- BARRA: a MESMA do OSD, com marcadores e tempo alinhado a direita ------
  if (cena && cena->dur > 0.0f) {
    char t1[24], t2[32], d[24];
    plrui_tempo(t1, sizeof t1, cena->pos);
    plrui_tempo(d, sizeof d, cena->dur);
    snprintf(t2, sizeof t2, "/ %s", d);
    plrui_barra(PAUSAO_X, PAUSAO_BARRA_Y, NV_TELA_W - 2.0f * PAUSAO_X, cena->pos / cena->dur, 0.0f, 0, NULL, 0, a);
    if (cena->marcas && cena->nMarcas > 0)
      plrui_barra_marcas(PAUSAO_X, PAUSAO_BARRA_Y, NV_TELA_W - 2.0f * PAUSAO_X, 0, cena->marcas, cena->nMarcas, a);
    { TxtLinha l2 = txt_linha(TXT_ILHA_NOME, t2, 243, 242, 239, 128);
      TxtLinha l1 = txt_linha(TXT_ILHA_NOME, t1, 243, 242, 239, 235);
      float xr = NV_TELA_W - PAUSAO_X - l2.w;
      float timeY = PAUSAO_ACOES_Y + sobe + (PAUSAO_ACOES_H - (float)l1.h) * 0.5f;
      txt_desenhar_alpha(l2, xr, timeY, a);
      txt_desenhar_alpha(l1, xr - 8.0f - l1.w, timeY, a); }
  }
}
