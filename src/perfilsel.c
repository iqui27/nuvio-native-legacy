#include "perfilsel.h"
#include "login.h"
#include "idioma.h"
#include "perfis.h"
#include "sync.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "gif.h"
#include "anim.h"
#include "layout.h"
#include "ajustes.h"
#include "sessao.h"
#include "catalogo.h"
#include "iconeapp.h"
#include "cachearte.h"
#include "ponteiro.h"
#include "plrui.h"
#include "perfilcont.h"
#include "perfisedit.h"
#include "psparede.h"
#include "psestilos.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>

// --- MEDIDAS -----------------------------------------------------------------
//
// UMA FILEIRA, nunca uma grade. A grade 4x4 que estava aqui obrigava o D-pad a
// ter quatro direcoes numa tela cuja pergunta e linear ("qual destes?"), e com
// 5 perfis deixava um orfao sozinho na segunda linha. Numa fileira o CIMA e o
// BAIXO ficam livres — e e por isso que o teclado do PIN pode nascer embaixo
// sem disputar tecla com nada.
//
// O diametro do avatar SAI DA CONTA, nao de uma constante: com 2 perfis a tela
// tem espaco para circulos enormes e com 8 nao tem. O teto de 288 existe porque
// acima disso o nome embaixo comeca a parecer legenda de foto; o piso de 168 e
// o menor circulo em que a inicial ainda se le a 3 m.
#define PS_AV_MAX      288.0f
#define PS_AV_MIN      168.0f
#define PS_VAO_RAZAO     0.34f   // vao entre avatares, em fracao do diametro
#define PS_VAO_MIN       28.0f
// O VAO CRESCE QUANDO SOBRA LARGURA. Com dois perfis o diametro bate no teto de
// 288 e sobram mais de 1100 px de tela vazia — mas o vao continuava em 0.34*d, e
// os dois circulos ficavam encostados no meio com o halo do focado invadindo o
// vizinho. Deixar o vao usar parte da folga separa os dois sem mexer no tamanho.
// O teto de 0.62 e o ponto em que a fileira comeca a ler como dois elementos
// soltos em vez de uma lista.
#define PS_VAO_RAZAO_MAX 0.62f
#define PS_TITULO_Y     148.0f
#define PS_SUB_Y        258.0f
#define PS_FILA_Y       396.0f   // topo do avatar SEM foco
#define PS_NOME_GAP      36.0f   // base do avatar -> topo do nome
#define PS_SELO_GAP      12.0f   // base do nome -> topo do selo de PIN
#define PS_DICA_Y       948.0f
#define PS_ILHA_H        68.0f
#define PS_ILHA_PAD      30.0f
#define PS_ARTE_H       648.0f   // faixa da arte de fundo do perfil focado
// "CONTINUAR" SOB CADA AVATAR (2.0.3, variante D2; RENOVADO NA 2.1): era um
// bloco pequeno — capa 2:3, fio de 2 px — e o dono o chamou de "meio xoxo".
// Agora e o cartao DEITADO que a Home ensinou (ver PS_CONT_W abaixo). Os
// avatares continuam sendo o protagonista; nada de cartao/material por baixo.
#define PS_CONT_APAGADO  0.50f  // opacidade sem foco
// 2.1: o cartao "continuar" de cada perfil e o mesmo CARTAO DEITADO da Home
// (continuar.c, 419x236): capa em cover, veu na base, titulo, T/E e a barra de
// progresso. O dono: "renovar o continue playing, que ainda ta meio xoxo" —
// a capa 62x93 e o fio de 2 px liam como legenda, nao como um lugar para
// continuar. O deitado da Home e a linguagem que a pessoa ja conhece.
#define PS_CONT_W      252.0f
#define PS_CONT_NOME_GAP 22.0f  // base do nome -> topo do cartao
#define PS_CONT_H      142.0f   // ~16:9, como o cartao da Home
#define PS_CONT_RAIO    0.080f  // raio relativo (o shader mede pela altura)
#define PS_CONT_PAD     18.0f   // o NV_CW_PAD da Home
#define PS_CONT_BAR      4.0f   // o NV_CW_BAR_H da Home
#define PS_CONT_VEU_F    0.62f  // o veu da base cobre titulo e meta
#define PS_CONT_VEU_A     0.78f
#define PS_HALO_N            3   // poucos aneis suaves, sem efeito de alvo
#define PS_HALO_ATE      0.66f   // quanto o ultimo anel passa do avatar
#define PS_HALO_ALFA     0.040f

// MURAL DE CAPAS. A tela de perfis abre antes de a primeira fileira terminar,
// portanto isto e um efeito de passagem, nao uma nova colecao: os URLs sao
// copiados dos mesmos CatItem.poster que a Home usa e as texturas entram no
// mesmo tex_cache, no mesmo bucket de largura do cartaz vertical da Home.
// Catalogo vazio deixa os pontos e o fundo aparecerem imediatamente; as capas
// entram so quando o catalogo e a textura compartilhada estiverem prontos.
#define PS_MURAL_MAX       9
#define PS_MURAL_CARD_W_A 216.0f
#define PS_MURAL_CARD_H_A 324.0f
#define PS_MURAL_CARD_W_B 240.0f
#define PS_MURAL_CARD_H_B 360.0f
#define PS_MURAL_GAP      40.0f
#define PS_PART_MAX       32
#define PS_BURST_MAX      24
#define PS_MURAL_RAIO    0.080f

typedef struct {
  char url[512];
  float fase;
} PSMuralCapa;

typedef struct {
  float x, y, velocidade, tamanho, fase;
  float orbita, angular, profundidade;
  int cor;
} PSParticula;

typedef struct {
  float x, y, vx, vy, tamanho, cor;
} PSBurst;

static PSMuralCapa muralCapas[PS_MURAL_MAX];
static PSParticula muralParticulas[PS_PART_MAX];
static PSBurst muralBurst[PS_BURST_MAX];
static GLuint muralTexturas[PS_MURAL_MAX];
static float muralFade[PS_MURAL_MAX];
static int muralN;
// Cartao "continuar" de cada perfil: calculado UMA vez por abertura (ou quando a
// lista de perfis muda), nunca por quadro.
typedef struct {
  int tem;
  PerfilCont c;
  char meta[96];       // "T2 · E5 · 23 min" / "Filme · 47 min", ja traduzido
  GLuint tex;          // so e consultada no update
} PSCont;
static PSCont contCard[CONTA_PERFIL_MAX];
static int contQuer = 1;   // ultimo valor de ajustes_ps_continuar() visto por contAtualizar
static int contN = -1;
static int muralPartN;
static int muralBurstN;
#ifdef NV_PERFILSEL_TEST
static int muralBurstDesenhado;
#endif
static unsigned muralRevisao;
static float muralTempo;
static float muralBurstTempo;
static float muralCardW, muralCardH;
static float muralPressao;
static int muralAutoCompacto;
static float muralLuz[6]; /* cor atual RGB + vizinho RGB */
static float muralLuzAlvo[6];
static float muralLuzAlvoAnterior[6];
static float muralLuzInicio[6];
static float muralLuzTempo;

// --- PIN ---------------------------------------------------------------------
//
// Teclado 3x4, na ordem do telefone. O que havia aqui era 5 colunas com 12
// teclas: as duas ultimas (apagar e OK) sobravam sozinhas numa terceira linha
// encostada a esquerda, e o olho procurava o OK no canto errado toda vez.
// #289: profile PINs are ALWAYS 4 digits (PROFILE_PIN_LENGTH in the official
// web app, which also creates them), so the 4th digit verifies by itself and
// the OK key is gone. Bottom row is the phone's: blank, 0, delete.
#define PS_PIN_MAX       8
#define PS_PIN_LEN       4
#define PS_TECLA        96.0f
#define PS_TECLA_GAP    18.0f
#define PS_TECLA_COLS       3
#define PS_TECLA_LINS       4
#define PS_PIN_VAZIO        9   // no key: focus never lands here
#define PS_PIN_ZERO        10
#define PS_PIN_APAGAR      11
#define PS_PIN_INICIO       4   // "5", the middle of the pad
#define PS_PONTO        22.0f    // diametro do ponto que mascara um digito
#define PS_PONTO_PASSO  40.0f

static int foco;
static int concluido, sair, repetir;
// 2.1: a fileira ganhou um cartao "+" e o rodape ganhou dois botoes —
// "Adicionar perfil" e "Gerenciar perfis" (perfisedit.c). `fase` separa a
// fileira (0) dos botoes (1): BAIXO desce, CIMA volta, e o D-pad continua
// tendo uma pergunta linear por vez — a mesma regra da fileira que a cabecalho
// desta secao defende.
static int fase;              // 0 = fileira, 1 = rodape
static int botao;             // 0 = Adicionar perfil, 1 = Gerenciar perfis
static float animTile;
static float animBotao[2];
// PREPARANDO A HOME DO PERFIL ESCOLHIDO. A escolha ja foi feita (concluido), mas
// a tela fica de pe com o indicador girando no cartao escolhido enquanto app.c
// monta a home nova por tras. Ver perfilsel_preparar.
static int preparando;
static int pinDe = -1;
#ifdef NV_TOUCH_UI
static float psToqueX, psToqueMaximo, psToquePasso;
static int psToqueLivre;
static GfxRect psToqueRegiao;
static int psToqueRolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) {
    if (e->eixoY || preparando || pinDe >= 0 || psToqueMaximo <= 0.0f || e->x < psToqueRegiao.x || e->x >= psToqueRegiao.x + psToqueRegiao.w || e->y < psToqueRegiao.y || e->y >= psToqueRegiao.y + psToqueRegiao.h) return 0;
    psToqueLivre = 1; return 1;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = psToqueX;
    psToqueX = anim_clamp(psToqueX - e->delta, 0.0f, psToqueMaximo);
    return fabsf(psToqueX - antes) > 0.001f;
  }
  return 1;
}
#endif
static Uint32 preparandoDesde;
static float animFoco[CONTA_PERFIL_MAX];
static float animEntrada;        // 0..1: a tela sobe e aparece uma vez so
static float animPin;            // 0..1: o veu e o teclado do PIN

// Estado do PIN: -1 = nenhum perfil pedindo PIN.
static char pin[PS_PIN_MAX + 1];
static int pinFoco;              // indice na grade 3x4; ver PS_PIN_*
static int pinErrado, pinRede;
static float pinTremor;          // s left of the wrong-PIN shake (#289)
static pthread_t fioPin;
static int verificando;
static _Atomic int resultadoPin; // 0 pendente, 1 ok, -1 PIN incorreto, -2 rede
static _Atomic unsigned pinGeracao;
typedef struct { unsigned geracao; int slot, indice; char valor[PS_PIN_MAX + 1]; } PinTarefa;

static unsigned muralSorteio(unsigned *estado) {
  *estado = *estado * 1664525u + 1013904223u;
  return *estado;
}

// O mural pede uma largura única, baseada no plano maior (1.22x), pelo mesmo
// caminho do poster da Home. Isso permite reaproveitar o item existente do
// tex_cache; o draw nunca promove nem decodifica uma capa.
static float muralPedidoLargura(void) { return muralCardW * 1.22f; }

static void muralConfigurar(void) {
  const char *v = getenv("NUVIO_PERFILSEL_VARIANTE");
  const char *e = getenv("NUVIO_PERFILSEL_EFEITOS");
  int varianteB = v && (!strcmp(v, "B") || !strcmp(v, "b") || !strcmp(v, "240"));
  int compacto = e && (!strcmp(e, "compacto") || !strcmp(e, "20"));
  muralCardW = varianteB ? PS_MURAL_CARD_W_B : PS_MURAL_CARD_W_A;
  muralCardH = varianteB ? PS_MURAL_CARD_H_B : PS_MURAL_CARD_H_A;
  muralPartN = compacto ? 20 : PS_PART_MAX;
  muralBurstN = compacto ? 18 : PS_BURST_MAX;
  muralAutoCompacto = compacto;
}

static int muralTemUrl(const char *url) {
  int i;
  for (i = 0; i < muralN; i++)
    if (!strcmp(muralCapas[i].url, url)) return 1;
  return 0;
}

static int corDe(const char *hex, float *r, float *g, float *b);
static void corLegivel(float *r, float *g, float *b);

static void muralRecriar(void) {
  unsigned rev = cat_revisao();
  PSMuralCapa anteriores[PS_MURAL_MAX];
  float fades[PS_MURAL_MAX];
  int anteriorN = muralN, total, i, mesmoConjunto;
  if (muralRevisao == rev) return;
  memcpy(anteriores, muralCapas, sizeof anteriores);
  memcpy(fades, muralFade, sizeof fades);
  muralRevisao = rev;
  muralN = 0;
  memset(muralTexturas, 0, sizeof muralTexturas);
  memset(muralFade, 0, sizeof muralFade);
  total = cat_n();
  for (i = 0; i < total && muralN < PS_MURAL_MAX; i++) {
    const CatItem *item = cat_item(i);
    if (!item || !item->poster[0] || muralTemUrl(item->poster)) continue;
    snprintf(muralCapas[muralN].url, sizeof muralCapas[muralN].url, "%s",
             item->poster);
    muralCapas[muralN].fase = (float)muralN * 0.83f;
    { int j;
      for (j = 0; j < anteriorN; j++) {
        if (!strcmp(anteriores[j].url, muralCapas[muralN].url)) {
          muralCapas[muralN].fase = anteriores[j].fase;
          muralFade[muralN] = fades[j];
          break;
        }
      }
    }
    muralN++;
  }
  mesmoConjunto = muralN == anteriorN;
  if (mesmoConjunto) {
    for (i = 0; i < muralN; i++) {
      int j, achou = 0;
      for (j = 0; j < anteriorN; j++)
        if (!strcmp(muralCapas[i].url, anteriores[j].url)) { achou = 1; break; }
      if (!achou) { mesmoConjunto = 0; break; }
    }
  }
  if (!mesmoConjunto) {
    cachearte_limpar_referencias_grupo(NV_CACHE_ARTE_GRUPO_PERFIL);
    for (i = 0; i < muralN; i++) {
      // Reter a variante realmente solicitada, incluindo escala/qualidade.
      // O mural integra o conjunto essencial mesmo fora desta tela.
      tex_cache_marcar_larg(NV_CACHE_ARTE_GRUPO_PERFIL, muralCapas[i].url,
                           muralPedidoLargura(), 1, 0);
    }
  }
}

static void muralAtualizarAlvosLuz(void) {
  int m = perfis_n();
  int idx = foco >= 0 && foco < m ? foco : 0;
  int vizinho = m > 1 ? (idx + 1) % m : idx;
  const ContaPerfil *p = m > 0 ? perfis_item(idx) : NULL;
  const ContaPerfil *q = m > 0 ? perfis_item(vizinho) : NULL;
  float cr = 0.43f, cg = 0.18f, cb = 0.92f;
  float vr = cr, vg = cg, vb = cb;
  if (p && corDe(p->corHex, &cr, &cg, &cb)) corLegivel(&cr, &cg, &cb);
  if (q && corDe(q->corHex, &vr, &vg, &vb)) corLegivel(&vr, &vg, &vb);
  muralLuzAlvo[0] = cr; muralLuzAlvo[1] = cg; muralLuzAlvo[2] = cb;
  muralLuzAlvo[3] = vr; muralLuzAlvo[4] = vg; muralLuzAlvo[5] = vb;
}

static void muralParticulasIniciar(void) {
  unsigned estado = 0x1c7a3d29u;
  int i;
  for (i = 0; i < muralPartN; i++) {
    unsigned r = muralSorteio(&estado);
    muralParticulas[i].x = (float)(r % 1920u);
    muralParticulas[i].y = 96.0f + (float)((r >> 8) % 846u);
    muralParticulas[i].profundidade = 0.34f + (float)((r >> 16) % 67u) * 0.01f;
    muralParticulas[i].velocidade = 9.0f + muralParticulas[i].profundidade * 25.0f;
    muralParticulas[i].tamanho = 2.2f + muralParticulas[i].profundidade * 4.8f;
    muralParticulas[i].fase = (float)(r % 1000u) * 0.001f;
    muralParticulas[i].orbita = 18.0f + (float)((r >> 20) % 72u);
    muralParticulas[i].angular = 0.18f + muralParticulas[i].profundidade * 0.24f;
    muralParticulas[i].cor = (int)((r >> 27) % 4u);
  }
}

static void muralBurstIniciar(void) {
  unsigned estado = 0x7d4a12c3u;
  int i;
  for (i = 0; i < muralBurstN; i++) {
    unsigned r = muralSorteio(&estado);
    float angulo = (float)i * 6.2831853f / (float)muralBurstN
                 + (float)(r % 100u) * 0.0062831853f;
    float velocidade = 150.0f + (float)((r >> 8) % 190u);
    muralBurst[i].x = NV_TELA_W * 0.5f + cosf(angulo) * 8.0f;
    muralBurst[i].y = 332.0f + sinf(angulo) * 8.0f;
    muralBurst[i].vx = cosf(angulo) * velocidade;
    muralBurst[i].vy = sinf(angulo) * velocidade * 0.68f;
    muralBurst[i].tamanho = 3.0f + (float)((r >> 20) % 4u);
    muralBurst[i].cor = (float)((r >> 26) % 4u);
  }
}

static void muralParticulaCor(int cor, float *r, float *g, float *b) {
  static const float paleta[][3] = {
    { 0.43f, 0.18f, 0.92f }, // violeta profundo
    { 0.68f, 0.30f, 1.00f }, // ametista
    { 0.86f, 0.43f, 1.00f }, // lilas
    { 0.31f, 0.12f, 0.66f }  // anil
  };
  *r = paleta[cor & 3][0];
  *g = paleta[cor & 3][1];
  *b = paleta[cor & 3][2];
}

static void muralDesenharParticulas(float alfa, int reduzida) {
  int i;
  for (i = 0; i < muralPartN; i++) {
    const PSParticula *p = &muralParticulas[i];
    float t = reduzida ? 0.0f : muralTempo;
    float angulo = p->fase * 6.2831853f + t * p->angular;
    float ciclo = NV_TELA_W + p->orbita * 2.0f;
    float deriva = fmodf(p->velocidade * t, ciclo);
    float x = p->x + deriva - p->orbita;
    float y;
    float campo;
    float r, g, b;
    x += cosf(angulo) * p->orbita;
    y = p->y + sinf(angulo * 0.91f) * p->orbita * 0.72f
            + cosf(t * 0.24f + p->fase * 6.2831853f) * 18.0f;
    while (x < -p->orbita) x += ciclo;
    while (x > NV_TELA_W + p->orbita) x -= ciclo;
    // O campo continua presente sobre as capas, mas se afasta do scrim onde
    // vivem titulo, subtitulo e avatares para o texto continuar dominante.
    campo = 1.0f;
    if (fabsf(x - NV_TELA_W * 0.5f) < 500.0f && y > 112.0f && y < 714.0f)
      campo = 0.30f;
    muralParticulaCor(p->cor, &r, &g, &b);
    // O rastro acompanha a curva orbital com uma ponta mais baixa; continua
    // vetorial e barato, sem blur, textura ou render target.
    {
      float rastro = 22.0f + p->profundidade * 42.0f;
      float inicio = x - rastro;
      float curva = y + sinf(angulo - 0.55f) * p->orbita * 0.18f;
      while (inicio < -rastro) inicio += ciclo;
      gfx_cor((GfxRect){ inicio, curva, rastro, 1.2f + p->profundidade * 1.8f },
              0.28f, r, g, b, alfa * campo * (0.12f + p->profundidade * 0.10f));
    }
    // Um halo so, amplo e translucido, da profundidade sem transformar o
    // campo em manchas. O nucleo permanece uma forma pequena e nitida.
    gfx_cor((GfxRect){ x - p->tamanho * 0.85f, y - p->tamanho * 0.85f,
                       p->tamanho * 1.7f, p->tamanho * 1.7f },
            0.46f, r, g, b, alfa * campo * (0.06f + p->profundidade * 0.08f));
    gfx_cor((GfxRect){ x, y, p->tamanho, p->tamanho * 0.68f },
            0.38f, r, g, b, alfa * campo * (0.42f + p->profundidade * 0.30f));
  }
}

static void muralDesenharBurst(float alfa, int reduzida) {
  float t = reduzida ? 0.0f : muralBurstTempo;
  int i;
  if (!reduzida && t > 2.6f) return;
  if (t > 2.6f) t = 2.6f;
  for (i = 0; i < muralBurstN; i++) {
    const PSBurst *p = &muralBurst[i];
    float x = p->x + p->vx * t;
    float y = p->y + p->vy * t + 42.0f * t * t;
    float r, g, b;
    float fade = reduzida ? 0.58f : 1.0f - t / 2.6f;
    muralParticulaCor((int)p->cor, &r, &g, &b);
    if (x < -24.0f || x > NV_TELA_W + 24.0f || y < -24.0f || y > NV_TELA_H + 24.0f)
      continue;
    // Boom curto, vetorial e sem FBO: halo leve mais nucleo nitido. Depois de
    // 2.6 s some para o campo orbital assumir a tela.
    gfx_cor((GfxRect){ x - p->tamanho * 0.95f, y - p->tamanho * 0.95f,
                       p->tamanho * 1.9f, p->tamanho * 1.9f },
            0.46f, r, g, b, alfa * fade * 0.13f);
    gfx_cor((GfxRect){ x, y, p->tamanho, p->tamanho * 0.74f },
            0.38f, r, g, b, alfa * fade * 0.84f);
  }
}

// `escala` e `veloc` dao a PROFUNDIDADE: a faixa de baixo e maior, mais
// clara e anda mais rapido (perto), a de cima e menor, mais apagada e lenta
// (longe). Sem isso as tres faixas liam como um papel de parede plano —
// "dar mais o impacto de espaco" (dono, 21/09/2026).
static void muralDesenharFaixa(float alfa, int reduzida, float y, int sentido,
                               float desvio, float escala, float veloc) {
  float cw = muralCardW * escala, ch = muralCardH * escala;
  float passo = cw + PS_MURAL_GAP * escala;
  float ciclo = passo * (float)muralN;
  float deslocamento = fmodf((reduzida ? 0.0f : muralTempo * veloc) + desvio, ciclo);
  int i;
  // As duas faixas repetem as MESMAS capas, em sentidos opostos. O limite
  // fixo cobre 1920 sem criar um vetor novo ou pedir outro item ao catalogo.
  for (i = -2; i < 16; i++) {
    int pos = i % muralN;
    float x, yy;
    GLuint tex;
    GfxRect card;
    if (pos < 0) pos += muralN;
    x = sentido > 0 ? (float)i * passo - deslocamento
                    : NV_TELA_W - (float)(i + 1) * passo + deslocamento;
    if (x > NV_TELA_W + cw || x < -cw) continue;
    yy = y + sinf(muralTempo * 0.45f + muralCapas[pos].fase) * 3.0f * escala;
    tex = muralTexturas[pos];
    if (!tex || muralFade[pos] <= 0.001f) continue;
    card = (GfxRect){ x, yy, cw, ch };
    gfx_tex_aspect_atual = tex_aspecto(muralCapas[pos].url);
    // O SDF do GFX_CARD recorta os quatro cantos sem uma textura ou mascara
    // extra. O raio acompanha o brilho/sombra para nao deixar quinas vivas.
    // O brilho da capa e o `alfa` da faixa: quem chama decide quao perto ela
    // esta (era 0,52 fixo, e a tela inteira lia como apagada).
    gfx_rect(card, tex, GFX_CARD, 0, 0, 0, PS_MURAL_RAIO, 1, 1, 1,
             alfa * muralFade[pos]);
    gfx_tex_aspect_atual = 0;
  }
}

static void muralDesenharCapas(float alfa, int reduzida) {
  if (muralN <= 0) return;
  // Tres planos, do fundo para a frente: capas menores, apagadas e lentas
  // atras; maiores, claras e rapidas na frente. As tres passagens repetem as
  // mesmas capas com desvios diferentes para nao empilharem em colunas.
  muralDesenharFaixa(alfa * 0.55f, reduzida,  64.0f,  1,   0.0f, 0.78f, 13.0f);
  // O plano do meio passa por tras dos avatares: fica o mais apagado, para o
  // nome e o disco continuarem sendo a primeira coisa que o olho encontra.
  muralDesenharFaixa(alfa * 0.30f, reduzida,
                     64.0f + muralCardH * 0.78f + 74.0f,
                     -1, 118.0f, 1.00f, 20.0f);
  muralDesenharFaixa(alfa * 0.92f, reduzida,
                     NV_TELA_H - muralCardH * 1.22f - 15.0f,
                     1, 244.0f, 1.22f, 31.0f);
}

// LUZ AMBIENTE E PROFUNDIDADE por cima das capas e por baixo de tudo o mais:
// dois brilhos difusos na cor dos perfis (o em foco a esquerda do centro, o
// vizinho a direita) tingem o mural — "mais colorido" — e as duas rampas
// escuras no topo e na base fazem as capas sumirem para o preto nas bordas,
// que e o que da a sensacao de espaco em vez de papel de parede.
static void muralDesenharLuz(float alfa) {
  float cr = muralLuz[0], cg = muralLuz[1], cb = muralLuz[2];
  float vr = muralLuz[3], vg = muralLuz[4], vb = muralLuz[5];
  { GfxRect a = { -380.0f, 120.0f, 1500.0f, 1500.0f };
    GfxRect b = {  800.0f, -520.0f, 1500.0f, 1500.0f };
    gfx_rect(a, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, cr, cg, cb, 0.55f * alfa);
    gfx_rect(b, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, vr, vg, vb, 0.38f * alfa); }
  { GfxRect topo = { 0, 0, NV_TELA_W, 250.0f };
    GfxRect base = { 0, NV_TELA_H - 230.0f, NV_TELA_W, 230.0f };
    gfx_rect(topo, 0, GFX_VEU_TOPO,  0, 0, 0, 0, 0, 0, 0, 0.90f * alfa);
    gfx_rect(base, 0, GFX_VEU_BAIXO, 0, 0, 0, 0, 0, 0, 0, 0.90f * alfa); }
  // Sem mancha escura no meio: o dono tirou ("tira esse overlay em volta dos
  // perfis", 21/09/2026). A sombra do titulo e o disco cheio do avatar ja
  // garantem a leitura sobre as capas.
}

static void muralDesenhar(float alfa, int reduzida) {
#ifdef NV_PERFILSEL_TEST
  muralBurstDesenhado = 0;
#endif
  muralDesenharCapas(alfa, reduzida);
  muralDesenharLuz(alfa);
  // As particulas ficam acima do mural e abaixo do texto/avatares, para que
  // o preto continue imersivo mesmo quando os posters estao em movimento.
  muralDesenharParticulas(alfa, reduzida);
  if (!reduzida) {
    muralDesenharBurst(alfa, 0);
#ifdef NV_PERFILSEL_TEST
    muralBurstDesenhado = 1;
#endif
  }
}

static int corDe(const char *hex, float *r, float *g, float *b) {
  unsigned v = 0;
  if (!hex || hex[0] != '#' || strlen(hex) < 7) return 0;
  if (sscanf(hex + 1, "%6x", &v) != 1) return 0;
  *r = ((v >> 16) & 255) / 255.0f;
  *g = ((v >> 8) & 255) / 255.0f;
  *b = (v & 255) / 255.0f;
  return 1;
}

// A cor da conta pode vir escura demais para ser vista contra o #0D0D0D do
// fundo (MEDIDO: ha perfis com #1A1A1A no servidor). Sem um piso de
// luminancia, o avatar desses perfis some e a tela mostra um buraco no lugar
// da pessoa. Clareia proporcionalmente, preservando o matiz.
static void corLegivel(float *r, float *g, float *b) {
  float lum = 0.2126f * *r + 0.7152f * *g + 0.0722f * *b;
  if (lum >= 0.16f) return;
  { float k = lum > 0.001f ? 0.16f / lum : 0.0f;
    if (k > 6.0f) k = 6.0f;
    *r = anim_clamp(*r * k + 0.10f, 0.0f, 1.0f);
    *g = anim_clamp(*g * k + 0.10f, 0.0f, 1.0f);
    *b = anim_clamp(*b * k + 0.10f, 0.0f, 1.0f); }
}

// Primeiro CARACTERE, nao primeiro byte: "Álvaro" tem dois bytes na primeira
// letra e cortar no byte produz um glifo invalido.
static void inicialDe(const char *nome, char *dst, size_t tam) {
  size_t z = 1;
  if (tam < 5) { if (tam) dst[0] = 0; return; }
  if (!nome || !nome[0]) { dst[0] = '?'; dst[1] = 0; return; }
  while (z < 4 && (nome[z] & 0xc0) == 0x80) z++;
  memcpy(dst, nome, z);
  dst[z] = 0;
}

// TAMANHO DOS AVATARES (2.1, Ajustes › Home › "Tamanho dos perfis"): o PISO e
// o TETO da conta andam juntos — com dois perfis, "Grande" da circulos que a
// tela inteira, e com oito, "Pequeno" e o que cabe sem apertar o vao. Medio e
// a conta de sempre (168..288) e o padrao: quem nunca mexeu no ajuste nao ve
// a tela mudar.
#define PS_TAM_P   0.78f
#define PS_TAM_M   1.00f
#define PS_TAM_G   1.22f
static float fatorTamanho(void) {
  switch (ajustes_ps_tamanho()) {
    case 0:  return PS_TAM_P;
    default: return PS_TAM_M;
    case 2:  return PS_TAM_G;
  }
}

// A FILEIRA SOBE no Grande para o nome e o cartao "continuar" caberem embaixo
// (medido: 344 + 352 de diametro + nome + cartao 142 = 935, ainda a 13 px do
// rodape de acoes). Pequeno e Medio ficam onde sempre estiveram.
static float filaY(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return NV_TELA_H * (352.0f / 900.0f);
#endif
  return ajustes_ps_tamanho() == 2 ? PS_FILA_Y - 52.0f : PS_FILA_Y;
}

static float diametro(int m) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) {
    float k = NV_TELA_W / 1440.0f;
    return fminf(140.0f * k * fatorTamanho(), (NV_TELA_W - 96.0f * k) / fmaxf(1, m) / 1.4f);
  }
#endif
  float util = NV_TELA_W - 2.0f * NV_MARGEM_X;
  float f = fatorTamanho();
  float d;
  if (m <= 0) return PS_AV_MAX * f;
  d = util / ((float)m + PS_VAO_RAZAO * (float)(m - 1));
  return anim_clamp(d, PS_AV_MIN * f, PS_AV_MAX * f);
}

static float vaoDe(int m, float d) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return fminf(76.0f * NV_TELA_W / 1440.0f,
    (NV_TELA_W - 96.0f * NV_TELA_W / 1440.0f - m * d) / fmaxf(1, m - 1));
#endif
  float util = NV_TELA_W - 2.0f * NV_MARGEM_X;
  float g = d * PS_VAO_RAZAO;
  if (m <= 1) return g;
  { float sobra = (util - (float)m * d) / (float)(m - 1);
    // Sobrando espaco, o vao se estica ate PS_VAO_RAZAO_MAX; faltando, ele
    // encolhe ate PS_VAO_MIN. E a mesma conta nos dois sentidos.
    float teto = d * PS_VAO_RAZAO_MAX;
    if (sobra > g) g = sobra > teto ? teto : sobra;
    else g = sobra; }
  return g < PS_VAO_MIN ? PS_VAO_MIN : g;
}

// --- O CARTAO "+" E O RODAPE (2.1) -------------------------------------------
// O dono: "podemos colocar no painel de quick switch profile o botao de
// gerenciar e adicionar. Assim como adicionar no profile picker". O cartao
// "+" e o fim da fileira (o padrao de quem escolhe perfil em TV); os botoes
// ficam no rodape, para quem prefere a palavra ao simbolo.
static int podeAdicionar(void) {
  int m = perfis_n();
  return m > 0 && m < CONTA_PERFIL_MAX && perfis_indice_livre() > 0;
}
static int nFila(void) {
  int m = perfis_n();
  return m + (podeAdicionar() ? 1 : 0);
}
// O RODAPE aparece com a lista na tela (sem lista nao ha nada para gerenciar
// e o adicionar morreria sem conta viva).
static int rodapeVisivel(void) {
  return perfis_n() > 0 && !preparando;
}

// --- FUNDOS NOVOS (2.0): Filmes, Luz, Projetor (psestilos.h) -----------------
// Keep the selected background when automatic GPU adaptation changes effects.
// psestilos already omits decorative light and extra veils on lighter tiers.
static int modoFundo(void) {
  return ajustes_ps_fundo();
}

static const char *muralUrls[PS_MURAL_MAX];
static void montarCena(PSCena *c, int reduzida) {
  int m = perfis_n(), i;
  const ContaPerfil *p = m > 0 && foco >= 0 && foco < m ? perfis_item(foco) : NULL;
  memcpy(c->luz, muralLuz, sizeof c->luz);
  { int nf = nFila();
    float d = diametro(nf), vao = vaoDe(nf, d), larg = (float)nf * d + (float)(nf - 1) * vao;
    c->xFoco = m > 0 ? (NV_TELA_W - larg) * 0.5f + (float)foco * (d + vao) + d * 0.5f
                     : NV_TELA_W * 0.5f; }
  c->perfil = p ? p->indice : 0;
  c->semParede = p ? p->temPin : 1;
  for (i = 0; i < muralN && i < PS_MURAL_MAX; i++) muralUrls[i] = muralCapas[i].url;
  c->mural = muralUrls;
  c->muralN = muralN;
  c->reduzida = reduzida;
  c->parado = pinDe >= 0;
}

// --- CONTINUAR SOB O AVATAR (2.0.3, variante D2) -----------------------------
static void contMontar(PSCont *k) {
  const PerfilCont *c = &k->c;
  char tempo[32];
  int mi = c->restanteMin < 1 ? 1 : c->restanteMin;
  if (mi >= 60) snprintf(tempo, sizeof tempo, i18n("%d h %02d"), mi / 60, mi % 60);
  else snprintf(tempo, sizeof tempo, i18n("%d min"), mi);
  if (c->serie && c->t > 0 && c->e > 0)
    snprintf(k->meta, sizeof k->meta, i18n("T%d \xc2\xb7 E%d \xc2\xb7 %s"), c->t, c->e, tempo);
  else snprintf(k->meta, sizeof k->meta, i18n("Filme \xc2\xb7 %s"), tempo);
}

static void contAtualizar(void) {
  int i, m = perfis_n(), quer = ajustes_ps_continuar();
  // #303: "Continuar na escolha de perfil" desligado = nenhum cartao montado
  // (nem a textura do cartaz pedida). O aviso discreto de trava (T4) continua
  // sendo preenchido respeitando p->temPin.
  if (contN != m || quer != contQuer) {
    memset(contCard, 0, sizeof contCard);
    if (quer) perfilcont_registrar();
    for (i = 0; i < m && i < CONTA_PERFIL_MAX; i++) {
      int tem = perfilcont_de(perfis_item(i), &contCard[i].c);
      contCard[i].tem = quer ? tem : 0;
      if (contCard[i].tem) contMontar(&contCard[i]);
    }
    contN = m;
    contQuer = quer;
  }
  // O pedido de textura fica aqui (o desenho so le GLuint). Agora todo perfil
  // com item mostra a capa (apagada), e o cartaz vem do mesmo tex_cache.
  for (i = 0; i < m && i < CONTA_PERFIL_MAX; i++)
    contCard[i].tex = contCard[i].tem && contCard[i].c.poster[0]
      ? tex_obter_larg(contCard[i].c.poster, PS_CONT_W) : 0;
}

// Altura do bloco, para o alvo de toque.
static float contAltura(void) { return PS_CONT_H; }

// Desenha o cartao do perfil i centrado em cx, com o topo em yTopo. `f` e o foco
// (0..1): apagado a PS_CONT_APAGADO sem foco, cheio com foco. `larg` e a largura
// da coluna do perfil (diametro + vao), o teto do texto.
static void travaAvisoDesenhar(const char *aviso, float cx, float y, float af, float larg) {
  float ic = 14.0f, gap = 6.0f, maxTxt, totW, lx;
  TxtLinha l;
  if (!aviso || !aviso[0] || af < 0.01f) return;
  maxTxt = (larg > 64.0f ? larg - 16.0f : 240.0f) - ic - gap;
  if (maxTxt < 60.0f) maxTxt = 60.0f;
  l = txt_linha_corta(TXT_MINI, aviso, 196, 202, 216, 255, maxTxt);
  totW = ic + gap + (float)l.w;
  lx = cx - totW * 0.5f;
  gfx_icone((GfxRect){ lx, y + ((float)l.h - ic) * 0.5f, ic, ic },
            "aj_lock", 0.77f, 0.79f, 0.85f, 0.90f * af);
  txt_desenhar_alpha(l, lx + ic + gap, y, 0.90f * af);
}

static void contDesenhar(int i, float cx, float yTopo, float f, float a, float larg,
                         int nada) {
  const PSCont *k = &contCard[i];
  float af = a * (PS_CONT_APAGADO + (1.0f - PS_CONT_APAGADO) * (f > 1.0f ? 1.0f : f));
  float w = PS_CONT_W, ch = PS_CONT_H, x, y, livre;
  TxtLinha tit, meta;
  if (af < 0.01f) return;
  if (!k->tem) {
    if (nada) {
      TxtLinha l = txt_linha(TXT_CAPTION, "Nada a continuar", 160, 163, 174, 255);
      if (k->c.travaAviso[0]) {
        float yn = yTopo + PS_CONT_H * 0.25f;
        txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, yn, af);
        travaAvisoDesenhar(k->c.travaAviso, cx, yn + (float)l.h + 10.0f, af, larg);
      } else {
        txt_desenhar_alpha(l, cx - (float)l.w * 0.5f,
                           yTopo + (PS_CONT_H - (float)l.h) * 0.5f, af);
      }
    }
    return;
  }
  // O CARTAO DEITADO DA HOME (continuar.c): capa em cover, veu so na base,
  // titulo, meta e a barra de progresso. Nada de material embaixo — o que o
  // dono reprovou no cartao antigo era ele parecer legenda; agora ele parece
  // o que a Home ja ensinou a pessoa a clicar.
  if (larg - 24.0f < w) w = larg - 24.0f;
  if (k->c.travaAviso[0] && rodapeVisivel() && yTopo + ch + 30.0f > PS_DICA_Y - 4.0f) {
    float sobra = (yTopo + ch + 30.0f) - (PS_DICA_Y - 4.0f);
    if (sobra > 26.0f) sobra = 26.0f;
    ch -= sobra;
    if (ch < 112.0f) ch = 112.0f;
  }
  x = cx - w * 0.5f;
  { GfxRect card = { x, yTopo, w, ch };
    GfxRect sombra = { x - 16.0f, yTopo - 8.0f, w + 32.0f, ch + 32.0f };
    gfx_rect(sombra, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.55f * af);
    if (k->tex) {
      gfx_tex_aspect_atual = tex_aspecto(k->c.poster);
      gfx_card_forcar_cover_atual = 1.0f;
      gfx_rect(card, k->tex, GFX_CARD, 0.0f, 0.0f, 0.0f, PS_CONT_RAIO, 0, 0, 0, af);
      gfx_card_forcar_cover_atual = 0.0f;
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(card, PS_CONT_RAIO, NV_COR_ESQUELETO_R,
                   NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, af);
    gfx_veu_base(card, PS_CONT_RAIO, PS_CONT_VEU_F, PS_CONT_VEU_A * af); }
  // O TEXTO NA BASE, como no cartao da Home: titulo em cima da meta, a barra
  // embaixo dos dois.
  livre = w - PS_CONT_PAD * 2.0f;
  tit = txt_linha_corta(TXT_ILHA_NOME, k->c.titulo, 247, 248, 250, 255, livre);
  meta = txt_linha_corta(TXT_MINI, k->meta, 214, 216, 224, 255, livre);
  y = yTopo + ch - PS_CONT_PAD - PS_CONT_BAR - 6.0f
      - (float)meta.h - 4.0f - (float)tit.h;
  txt_desenhar_alpha(tit, x + PS_CONT_PAD, y, af);
  y += (float)tit.h + 4.0f;
  txt_desenhar_alpha(meta, x + PS_CONT_PAD, y, af);
  { float pr = k->c.progresso > 1.0f ? 1.0f : (k->c.progresso < 0.0f ? 0.0f : k->c.progresso);
    float h = PS_CONT_BAR, bh = yTopo + ch - PS_CONT_PAD - h;
    gfx_cor((GfxRect){ x + PS_CONT_PAD, bh, livre, h }, 0.5f, 1, 1, 1, 0.25f * af);
    if (pr > 0.0f) {
      float cheio = livre * pr;
      if (cheio < h) cheio = h;
      gfx_cor((GfxRect){ x + PS_CONT_PAD, bh, cheio, h }, 0.5f, 1, 1, 1, 0.98f * af); } }
  if (k->c.travaAviso[0])
    travaAvisoDesenhar(k->c.travaAviso, cx, yTopo + ch + 8.0f, af, larg);
}

// --- AMBIENTE DO PERFIL (2.0, variante A) ------------------------------------
//
// Com AJ_PS_FUNDO = 2 o fundo e a arte propria do perfil em foco
// (ContaPerfil.fundoUrl), desfocada e com veu, e a troca de foco e um
// cross-fade de 0,45 s. O desfoque vem de gfx_desfocado (copia 96x54 guardada
// por arte), entao o quadro nao aloca nem refaz nada: so desenha duas texturas.
// #295: a profile WITHOUT background art used to fall back to the poster wall,
// which is exactly the "Filmes" screen — the setting looked broken. The art
// now falls back to the profile's own AVATAR, blurred and enlarged through the
// same gfx_desfocado copy, under a wash of the profile colour; with no avatar
// either, the uncovered part is the "Luz" style (the profile colour as light),
// never the movie wall.
#define PS_AMB_FADE_S  0.45f
#define PS_AMB_VEU     0.55f   // brilho .6 + veu .34 do mockup, num so preto
// A blurred avatar is a saturated colour field, much brighter than a backdrop:
// it gets a darker veil and a wash of the profile colour on top.
#define PS_AMB_VEU_AV  0.62f
#define PS_AMB_COR_AV  0.22f
#define PS_AMB_LARG    480.0f
static int   ambAtual = -1, ambAnt = -1;
static float ambT = 1.0f;                       // 0..1: de ambAnt para ambAtual
static GLuint ambFonte[CONTA_PERFIL_MAX];       // textura nitida (pedida no update)
static int   ambAtualPronto;                    // o desenho conseguiu a copia desfocada

// The image behind profile i: its background art, else its avatar (#295).
static const char *ambUrl(int i) {
  const ContaPerfil *p = i >= 0 && i < CONTA_PERFIL_MAX ? perfis_item(i) : NULL;
  if (!p) return NULL;
  if (p->fundoUrl[0]) return p->fundoUrl;
  if (p->avatarUrl[0]) return p->avatarUrl;
  return NULL;
}
static int ambEhAvatar(int i) {
  const ContaPerfil *p = i >= 0 && i < CONTA_PERFIL_MAX ? perfis_item(i) : NULL;
  return p && !p->fundoUrl[0] && p->avatarUrl[0];
}

static int ambTemUrl(int i) { return ambUrl(i) != NULL; }

// Copia desfocada pronta de um perfil, ou 0 (sem arte, ainda baixando, ou o
// limite de geracoes por quadro do gfx_desfocado).
static GLuint ambDesfocada(int i) {
  const char *u = ambUrl(i);
  if (!u || !ambFonte[i]) return 0;
  return gfx_desfocado(ambFonte[i], u);
}

// One profile's layer: the blurred image, plus the colour wash on an avatar.
static void ambCamada(int i, GLuint t, float alfa) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float r, g, b;
  const ContaPerfil *p = perfis_item(i);
  // A square (or portrait) avatar would be letterboxed by GFX_CARD's contain
  // rule; the ambient must fill the screen, so it is forced to cover.
  gfx_tex_aspect_atual = tex_aspecto(ambUrl(i));
  gfx_card_forcar_cover_atual = ambEhAvatar(i) ? 1.0f : 0.0f;
  gfx_rect(tela, t, GFX_CARD, 0, 0, 0, 0.0f, 1, 1, 1, alfa);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0;
  if (ambEhAvatar(i) && p && corDe(p->corHex, &r, &g, &b)) {
    corLegivel(&r, &g, &b);
    gfx_cor(tela, 0.0f, r, g, b, PS_AMB_COR_AV * alfa);
  }
}

static void ambTrocar(int novo) {
  if (novo == ambAtual) return;
  ambAnt = ambAtual;
  ambAtual = novo;
  ambT = 0.0f;
}

static void ambAtualizar(float dt, int reduzida) {
  int i, m = perfis_n();
  if (ajustes_ps_fundo() != 2) { ambAtual = ambAnt = -1; ambT = 1.0f; return; }
  // O pedido fica no update, como o do mural: o desenho so consulta GLuint.
  for (i = 0; i < CONTA_PERFIL_MAX; i++) {
    const ContaPerfil *p = i < m ? perfis_item(i) : NULL;
    const char *u = p ? ambUrl(i) : NULL;
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo()) { ambFonte[i] = u ? tex_obter_larg_qualquer(u, NV_TELA_W) : 0; continue; }
#endif
    ambFonte[i] = u ? tex_obter_larg_qualquer(u, PS_AMB_LARG) : 0;
  }
  if (ambAtual < 0) { ambAtual = ambAnt = foco; ambT = 1.0f; }
  else ambTrocar(foco);
  if (reduzida) { ambT = 1.0f; return; }
  // O relogio so anda com a arte nova pronta: sem isso o fade gastaria os
  // 0,45 s baixando e a arte entraria de repente no fim.
  if (ambT < 1.0f && (!ambTemUrl(ambAtual) || ambAtualPronto)) {
    ambT += dt / PS_AMB_FADE_S;
    if (ambT > 1.0f) ambT = 1.0f;
  }
}

// Desenha a camada de arte e devolve o quanto dela cobre a tela (0..1), para o
// mural preencher o resto.
static float ambDesenhar(float a) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float te = ambT < 1.0f ? ambT * ambT * (3.0f - 2.0f * ambT) : 1.0f;
  GLuint ta = ambAnt != ambAtual ? ambDesfocada(ambAnt) : 0;
  GLuint tn = ambDesfocada(ambAtual);
  // A anterior fica por baixo, cheia, quando a nova a cobre; se a nova nao tem
  // arte a anterior SAI (e o mural entra no lugar).
  float pa = ta && te < 1.0f ? (tn ? 1.0f : 1.0f - te) : 0.0f;
  float na = tn ? te : 0.0f;
  float cob = 1.0f - (1.0f - pa) * (1.0f - na);
  ambAtualPronto = tn != 0 || !ambTemUrl(ambAtual);
  if (pa > 0.0f) ambCamada(ambAnt, ta, a * pa);
  if (na > 0.0f) ambCamada(ambAtual, tn, a * na);
  if (cob > 0.0f) {
    // The veil follows whichever layer dominates, so the cross-fade between a
    // backdrop and an avatar does not pump in brightness.
    float vAt = ambEhAvatar(ambAtual) ? PS_AMB_VEU_AV : PS_AMB_VEU;
    float vAn = ambEhAvatar(ambAnt) ? PS_AMB_VEU_AV : PS_AMB_VEU;
    float veu = (pa > 0.0f && na > 0.0f) ? vAn + (vAt - vAn) * te
              : (na > 0.0f ? vAt : vAn);
    gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, veu * a * cob);
  }
  return cob;
}

static void gifReset(void);

void perfilsel_iniciar(void) {
  int i;
  gifReset();
#ifdef NV_TOUCH_UI
  psToqueX = 0.0f; psToqueLivre = 0;
#endif
  concluido = sair = repetir = 0;
  preparando = 0;
  pinDe = -1;
  pin[0] = 0;
  pinFoco = PS_PIN_INICIO;
  pinErrado = 0;
  pinRede = 0;
  verificando = 0;
  animEntrada = 0.0f;
  animPin = 0.0f;
  fase = 0;
  botao = 0;
  animTile = 0.0f;
  animBotao[0] = animBotao[1] = 0.0f;
  perfisedit_fechar();
  cachearte_limpar_referencias_grupo(NV_CACHE_ARTE_GRUPO_PERFIL);
  muralN = 0;
  muralConfigurar();
  muralRevisao = ~0u;
  muralTempo = 0.0f;
  muralBurstTempo = 0.0f;
  muralPressao = 0.0f;
  muralParticulasIniciar();
  muralBurstIniciar();
  atomic_fetch_add(&pinGeracao, 1);
  atomic_store(&resultadoPin, 0);
  // O cursor nasce no perfil ativo. A regra vive em perfis.c porque e ela que
  // um teste sem SDL consegue provar.
  foco = perfis_indice_sugerido();
  contN = -1;
  ambAtual = ambAnt = -1; ambT = 1.0f; ambAtualPronto = 0;
  // A parede do perfil que estava ativo vai para o disco agora, com o catalogo
  // dele em memoria (psparede.h).
  psparede_registrar();
  psestilos_iniciar();
  for (i = 0; i < CONTA_PERFIL_MAX; i++) animFoco[i] = (i == foco) ? 1.0f : 0.0f;
  muralAtualizarAlvosLuz();
  memcpy(muralLuz, muralLuzAlvo, sizeof muralLuz);
  memcpy(muralLuzInicio, muralLuzAlvo, sizeof muralLuzInicio);
  memcpy(muralLuzAlvoAnterior, muralLuzAlvo, sizeof muralLuzAlvoAnterior);
  muralLuzTempo = 0.30f;
}

static void *fioVerificar(void *u) {
  PinTarefa *t = u;
  // A verificacao mora em perfis.c, que e o unico lugar que monta o corpo da
  // RPC. Aqui havia uma segunda copia com snprintf, e ela nao escapava o PIN:
  // uma aspa digitada quebrava o JSON e o servidor recusava tudo.
  // Tres respostas: 1 aceitou, 0 recusou, -1 nao deu para perguntar. O ultimo
  // caso vira -2 aqui (o codigo de "sem conexao" desta tela), e nao -1: dizer
  // "PIN incorreto" a quem esta sem rede e acusar a pessoa do erro do aparelho.
  int v = perfis_verificar_pin(t->indice, t->valor);
  // O PIN sai da memoria assim que deixa de ser necessario. Nao ha log dele em
  // lugar nenhum deste arquivo, e nao pode passar a haver.
  memset(t->valor, 0, sizeof t->valor);
  if (t->geracao == atomic_load(&pinGeracao) && pinDe == t->slot && verificando)
    atomic_store(&resultadoPin, v > 0 ? 1 : (v < 0 ? -2 : -1));
  free(t);
  return NULL;
}

static void escolher(int i) {
  const ContaPerfil *p = perfis_item(i);
  switch (perfis_acao(i)) {
    case PERFIL_ACAO_PIN:
      pinDe = i; pin[0] = 0; pinFoco = PS_PIN_INICIO; pinErrado = pinRede = 0;
      return;
    case PERFIL_ACAO_ENTRAR:
      if (p) perfis_definir_ativo(p->indice);
      concluido = 1;
      return;
    default:
      return;
  }
}

// Starts the async check of the typed PIN (one server round trip, in a thread
// so the screen does not freeze).
static void pinVerificar(void) {
  PinTarefa *t;
  const ContaPerfil *p = perfis_item(pinDe);
  if (!pin[0]) return;
  t = malloc(sizeof *t);
  if (!t || !p) { free(t); pinRede = 1; return; }
  t->geracao = atomic_load(&pinGeracao); t->slot = pinDe; t->indice = p->indice;
  snprintf(t->valor, sizeof t->valor, "%s", pin);
  verificando = 1;
  pinErrado = pinRede = 0;
  atomic_store(&resultadoPin, 0);
  if (pthread_create(&fioPin, NULL, fioVerificar, t) == 0) pthread_detach(fioPin);
  else { memset(t->valor, 0, sizeof t->valor); free(t); verificando = 0; pinRede = 1; }
}

// One digit, from the pad or the remote's number keys. The 4th one verifies.
static void pinDigito(int digito) {
  size_t z = strlen(pin);
  if (z >= PS_PIN_LEN) return;
  pin[z] = (char)('0' + digito); pin[z + 1] = 0;
  pinErrado = pinRede = 0;
  if (z + 1 == PS_PIN_LEN) pinVerificar();
}

static void eventoPin(SDL_Keycode k) {
  if (verificando) {
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE) {
      atomic_fetch_add(&pinGeracao, 1); atomic_store(&resultadoPin, 0);
      verificando = 0; pinRede = 0; pinErrado = 0;
    }
    return;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE) {
    if (pin[0]) { pin[strlen(pin) - 1] = 0; pinErrado = pinRede = 0; }
    else pinDe = -1;
    return;
  }
  // The remote's number keys type straight in, wherever the focus is.
  if (k >= SDLK_0 && k <= SDLK_9) { pinDigito((int)(k - SDLK_0)); return; }
  if (k >= SDLK_KP_1 && k <= SDLK_KP_9) { pinDigito((int)(k - SDLK_KP_1) + 1); return; }
  if (k == SDLK_KP_0) { pinDigito(0); return; }
  if (k == SDLK_BACKSPACE) { if (pin[0]) { pin[strlen(pin) - 1] = 0; pinErrado = pinRede = 0; } return; }
  if (k == SDLK_LEFT) {
    if (pinFoco % PS_TECLA_COLS > 0 && pinFoco - 1 != PS_PIN_VAZIO) pinFoco--;
    return;
  }
  if (k == SDLK_RIGHT) { if (pinFoco % PS_TECLA_COLS < PS_TECLA_COLS - 1) pinFoco++; return; }
  if (k == SDLK_UP)    { if (pinFoco >= PS_TECLA_COLS) pinFoco -= PS_TECLA_COLS; return; }
  if (k == SDLK_DOWN)  {
    if (pinFoco + PS_TECLA_COLS < PS_TECLA_COLS * PS_TECLA_LINS) {
      pinFoco += PS_TECLA_COLS;
      if (pinFoco == PS_PIN_VAZIO) pinFoco = PS_PIN_ZERO;   // "7" goes down to "0"
    }
    return;
  }
  if (k != SDLK_RETURN && k != SDLK_KP_ENTER) return;

  if (pinFoco == PS_PIN_APAGAR) { if (pin[0]) pin[strlen(pin) - 1] = 0; return; }
  if (pinFoco == PS_PIN_VAZIO) return;
  pinDigito(pinFoco == PS_PIN_ZERO ? 0 : pinFoco + 1);
}

static void perfilFocar(int slot, int indice) {
  const ContaPerfil *p = perfis_item(slot);
  if (!preparando && pinDe < 0 && p && p->indice == indice) {
#ifdef NV_TOUCH_UI
    psToqueLivre = 0;
#endif
    foco = slot;
  }
}
static void perfilAtivar(int slot, int indice) {
  const ContaPerfil *p = perfis_item(slot);
  if (!preparando && pinDe < 0 && p && p->indice == indice) {
    foco = slot;
    escolher(slot);
  }
}
static void pinFocar(int tecla, int b) {
  (void)b;
  if (pinDe >= 0 && !verificando && !preparando &&
      tecla >= 0 && tecla < PS_TECLA_COLS * PS_TECLA_LINS && tecla != PS_PIN_VAZIO)
    pinFoco = tecla;
}
static void perfisRetentar(int a, int b) {
  (void)a; (void)b;
  if (!preparando && !perfis_n() && sync_estado() == SYNC_FALHOU) repetir = 1;
}

// O "+" da fileira e os dois botoes do rodape, para o toque.
static void tileFocar(int a, int b) {
  (void)b;
  if (!preparando && pinDe < 0 && a == perfis_n()) foco = a;
}
static void tileAtivar(int a, int b) {
  (void)b;
  if (!preparando && pinDe < 0 && a == perfis_n() && podeAdicionar()) {
    foco = a;
    perfisedit_abrir(1);
  }
}
static void botaoFocar(int i, int b) {
  (void)b;
  if (!preparando && pinDe < 0 && rodapeVisivel()) { fase = 1; botao = i; }
}
static void botaoAtivar(int i, int b) {
  (void)b;
  if (!preparando && pinDe < 0 && rodapeVisivel()) {
    fase = 1;
    if (i == 0 && !podeAdicionar()) return;   // lista cheia: o botao e mudo
    botao = i;
    perfisedit_abrir(i == 0);
  }
}

void perfilsel_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int m = perfis_n();
  int total;
  if (e->type != SDL_KEYDOWN) return;
  // O MODAL DE GERENCIAR/ADICIONAR e dono do teclado enquanto existe (o
  // teclado.c dele incluido) — o mesmo molde de biblioteca.c e ajustes.c.
  if (perfisedit_aberto()) { perfisedit_evento(e); return; }
#ifdef NV_TOUCH_UI
  if (psToqueLivre && psToquePasso > 0.0f && m > 0) {
    foco = (int)((psToqueX + (NV_TELA_W - 2.0f * NV_MARGEM_X) * 0.35f) / psToquePasso);
    if (foco >= nFila()) foco = nFila() - 1;
  }
  psToqueLivre = 0;
#endif
  // A escolha ja foi feita: tecla nenhuma muda o cartao enquanto a home do
  // perfil e preparada. O teto de tempo em app.c garante que isto acaba.
  if (preparando) return;
  k = e->key.keysym.sym;
  if (pinDe >= 0) { eventoPin(k); return; }

  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) { sair = 1; return; }
  // Com a lista na tela, o OK escolhe. Sem ela (rede caida), o OK e a unica
  // acao que faz sentido: tentar de novo.
  if (m == 0 && sync_estado() == SYNC_FALHOU &&
      (k == SDLK_RETURN || k == SDLK_KP_ENTER)) { repetir = 1; return; }
  total = nFila();
  if (fase) {
    // O RODAPE: dois botoes, CIMA volta `a fileira. O de adicionar fica mudo
    // quando a conta encheu (CONTA_PERFIL_MAX): o foco pula direto ao gerenciar.
    if (k == SDLK_LEFT)       { if (podeAdicionar() && botao > 0) botao--; }
    else if (k == SDLK_RIGHT) { if (podeAdicionar() && botao < 1) botao++; }
    else if (k == SDLK_UP)     { fase = 0; }
    else if (k == SDLK_DOWN)   { }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) botaoAtivar(botao, 0);
    return;
  }
  if (k == SDLK_RIGHT) { if (foco < total - 1) foco++; }
  else if (k == SDLK_LEFT) { if (foco > 0) foco--; }
  else if (k == SDLK_DOWN) {
    if (rodapeVisivel()) { fase = 1; if (!podeAdicionar() && botao == 0) botao = 1; }
  }
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (foco >= m) tileAtivar(foco, 0);
    else escolher(foco);
  }
}

void perfilsel_atualizar(float dt, Uint32 agora) {
  int i, reduzida = ajustes_animacoes_reduzidas();
  float dtCru = dt;
  (void)agora;

  // O MODAL DE GERENCIAR/ADICIONAR atualiza antes de qualquer guarda abaixo:
  // a mola dele e o fio da rede tem de andar mesmo com a tela "segurando"
  // (SYNC_RODANDO, lista vazia).
  if (perfisedit_aberto()) perfisedit_atualizar(dt, agora);

  // Medir antes do limite para detectar lentidao real. Um intervalo longo e
  // uma pausa/resume, nao pressao sustentada; ele limpa o acumulador.
  if (dtCru < 0.0f || dtCru >= 0.25f) muralPressao = 0.0f;
  else if (!reduzida && dtCru > (1.0f / 30.0f)) {
    muralPressao += dtCru;
    if (muralPressao >= 1.0f && !muralAutoCompacto) {
      muralAutoCompacto = 1;
      muralPartN = 20;
      muralBurstN = 18;
      muralParticulasIniciar();
      muralBurstIniciar();
    }
  } else {
    muralPressao -= dtCru * 2.0f;
    if (muralPressao < 0.0f) muralPressao = 0.0f;
  }
  // O mesmo dt limitado governa fade, mola, foco, PIN e efeitos. Limitar uma
  // vez na entrada evita que o ramo do teclado receba um salto ao retomar.
  if (dt < 0.0f) dt = 0.0f;
  if (dt > 0.05f) dt = 0.05f;

  ambAtualizar(dt, reduzida);
  muralRecriar();
  contAtualizar();
  // O pedido acontece no ciclo de atualização, nunca no draw. Assim a capa
  // compartilha o tex_cache da Home e o quadro só consulta GLuint pronto.
  for (i = 0; i < muralN; i++) {
    // Revalidar em todo update marca o item como quente no LRU e substitui o
    // GLuint se o cache o despejou. `qualquer` mantém uma versão menor durante
    // a promoção; o hit não aloca nem baixa e a promoção ocorre uma vez.
    muralTexturas[i] = tex_obter_larg_qualquer(muralCapas[i].url,
                                               muralPedidoLargura());
    if (muralTexturas[i]) {
      if (reduzida) muralFade[i] = 1.0f;
      else if (muralFade[i] < 1.0f) {
        muralFade[i] += dt / 0.30f;
        if (muralFade[i] > 1.0f) muralFade[i] = 1.0f;
      }
    }
  }
  // O visual anda apenas enquanto a tela de escolha esta viva e nao ha PIN na
  // frente. Ao sair, app.c deixa de chamar este ciclo; ao entrar de novo,
  // perfilsel_iniciar zera o relogio. Reduced motion conserva mural e pontos
  // visiveis, mas estaticos.
  if (reduzida) {
    muralTempo = 0.0f;
    muralBurstTempo = 0.0f;
    muralPressao = 0.0f;
  }
  else if (pinDe < 0) {
    muralTempo += dt;
    muralBurstTempo += dt;
  }

  muralAtualizarAlvosLuz();
  { PSCena cena;
    int modo = modoFundo();
    if (modo == PS_FUNDO_FILMES || modo == PS_FUNDO_LUZ || modo == PS_FUNDO_PROJETOR) {
      montarCena(&cena, reduzida);
      psestilos_atualizar(dt, &cena, modo);
    } else if (modo == PS_FUNDO_ARTE) {
      // The light behind a profile with no art and no avatar (#295).
      montarCena(&cena, reduzida);
      psestilos_atualizar(dt, &cena, PS_FUNDO_LUZ);
    } }
  { int mudou = 0;
    for (i = 0; i < 6; i++)
      if (fabsf(muralLuzAlvo[i] - muralLuzAlvoAnterior[i]) > 0.0001f) { mudou = 1; break; }
    if (mudou) {
      memcpy(muralLuzInicio, muralLuz, sizeof muralLuzInicio);
      memcpy(muralLuzAlvoAnterior, muralLuzAlvo, sizeof muralLuzAlvoAnterior);
      muralLuzTempo = 0.0f;
    }
  }
  if (reduzida) {
    memcpy(muralLuz, muralLuzAlvo, sizeof muralLuz);
    memcpy(muralLuzInicio, muralLuzAlvo, sizeof muralLuzInicio);
    memcpy(muralLuzAlvoAnterior, muralLuzAlvo, sizeof muralLuzAlvoAnterior);
    muralLuzTempo = 0.30f;
  } else {
    float t;
    muralLuzTempo += dt;
    t = anim_clamp(muralLuzTempo / 0.30f, 0.0f, 1.0f);
    for (i = 0; i < 6; i++)
      muralLuz[i] = muralLuzInicio[i] + (muralLuzAlvo[i] - muralLuzInicio[i]) * t;
  }

  animEntrada = anim_reduzida(anim_mola(animEntrada, 1.0f, dt, NV_MOLA_TELA),
                              1.0f, reduzida);
  animPin = anim_reduzida(anim_mola(animPin, pinDe >= 0 ? 1.0f : 0.0f, dt, NV_MOLA_TELA),
                          pinDe >= 0 ? 1.0f : 0.0f, reduzida);
  for (i = 0; i < CONTA_PERFIL_MAX; i++) {
    float alvo = (i == foco && pinDe < 0 && !fase) ? 1.0f : 0.0f;
    animFoco[i] = anim_mola(animFoco[i], alvo, dt,
                            alvo > animFoco[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    if (reduzida) animFoco[i] = alvo;
  }
  // O "+" e os dois botoes do rodape tem as mesmas molas do foco da fileira.
  { float alvo = (foco == perfis_n() && podeAdicionar() && pinDe < 0 && !fase) ? 1.0f : 0.0f;
    animTile = anim_mola(animTile, alvo, dt,
                         alvo > animTile ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    if (reduzida) animTile = alvo; }
  for (i = 0; i < 2; i++) {
    int vivo = rodapeVisivel() && (i == 1 || podeAdicionar());
    float alvo = (fase && i == botao && vivo) ? 1.0f : 0.0f;
    animBotao[i] = anim_mola(animBotao[i], alvo, dt,
                             alvo > animBotao[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    if (reduzida) animBotao[i] = alvo;
  }

  if (pinTremor > 0.0f) { pinTremor -= dt; if (pinTremor < 0.0f) pinTremor = 0.0f; }
  { int resultado = atomic_load(&resultadoPin);
  if (verificando && resultado) {
    atomic_store(&resultadoPin, 0);
    verificando = 0;
    if (resultado == 1) {
      const ContaPerfil *p = perfis_item(pinDe);
      // Gravar o perfil ativo e do fio de desenho, nunca do fio da rede: e ele
      // que escreve em disco e que o resto do app le todo quadro.
      if (p) perfis_definir_ativo(p->indice);
      memset(pin, 0, sizeof pin);
      pinDe = -1;
      concluido = 1;
    } else if (resultado == -2) {
      pinRede = 1;
      memset(pin, 0, sizeof pin);
    } else {
      pinErrado = 1;
      memset(pin, 0, sizeof pin);
      pinTremor = reduzida ? 0.0f : 0.40f;
    }
  }
  }
  // O foco clampa na FILEIRA inteira (perfis + o "+"), e o rodape so volta
  // a aparecer quando a fileira existe.
  { int total = nFila();
    if (foco >= total) foco = total > 0 ? total - 1 : 0; }
  if (perfis_n() <= 0) fase = 0;

  // NAO concluir enquanto o ciclo que BUSCA os perfis ainda esta rodando E a
  // lista ainda esta vazia.
  //
  // O defeito que isto conserta: app.c troca para esta tela logo depois de
  // chamar sync_iniciar(), que e assincrono. No primeiro quadro perfis_n() e 0
  // porque a resposta nao chegou — e "0 perfis" e indistinguivel de "conta de
  // uma pessoa so". A tela se dispensava sozinha ANTES de existir, e uma conta
  // de duas pessoas caia no perfil 1 em silencio: o app sincronizava e
  // ESCREVIA progresso no perfil errado, sem nunca perguntar.
  //
  // Com o cache em disco a lista costuma existir no primeiro quadro, e ai a
  // tela ja e util enquanto o ciclo confirma — por isso a guarda olha tambem o
  // perfis_n(), e nao so o estado do sync.
  if (sync_estado() == SYNC_RODANDO && perfis_n() == 0) return;
  // Terminado o ciclo, "nenhum ou um destravado" e resposta de verdade: seguir
  // direto. Um erro de rede nunca equivale a "uma conta sem perfis", entao so
  // com SYNC_PRONTO. A pergunta e perfis_sem_escolha() e nao
  // perfis_precisa_escolher(): esta tela tambem e aberta DE PROPOSITO pelo
  // "trocar de perfil" do menu, e ali a bandeira de sessao ja esta ligada — a
  // tela se fecharia sozinha no quadro seguinte.
  // O MODAL ABERTO SEGURA A TELA: dispensa-la por cima dele fecharia a
  // pergunta com a edicao ainda no ar — e o "sem escolha" de um perfil so
  // dispensava a tela exatamente quando quem ia adicionar o segundo chegava.
  if (!perfisedit_aberto() &&
      sync_estado() == SYNC_PRONTO && perfis_sem_escolha() && pinDe < 0) concluido = 1;
}

void perfilsel_preparar(int ligado, Uint32 agora) {
  preparando = ligado;
  preparandoDesde = agora;
}
int perfilsel_preparando(void) { return preparando; }

int perfilsel_quer_sair(void) { int v=sair; sair=0; return v; }
int perfilsel_pediu_repetir(void) { int v=repetir; repetir=0; return v; }
void perfilsel_continuar_ativo(void) {
  // O Voltar so chega aqui depois de perfis_pode_dispensar(): ha um perfil
  // gravado e ele nao esta protegido por PIN. E a mesma conclusao de uma
  // escolha explicita, para que a Home e o trailer nao fiquem em estado
  // intermediario depois de manter o perfil anterior.
  concluido = 1;
}

// --- DESENHO -----------------------------------------------------------------

// GIF NO AVATAR (issue #45). A foto de perfil pode ser um .gif subido pela
// conta, e ate aqui ele virava a primeira imagem parada — todo arquivo passa
// pelo decodificador de UM quadro. So o perfil em foco anima (gif.c segura
// UMA animacao por vez) e so no Tizen: no webOS gif_textura devolve 0 e fica
// a foto parada, a mesma regra das capas de colecao (#29).
static const ContaPerfil *gifDono;
static int    gifAnima = -1;
static GLuint gifTex;

static void gifReset(void) {
  gifDono = NULL;
  gifAnima = -1;
  gifTex = 0;
  gif_parar();
}

// O circulo do perfil: soquete escuro, cor da conta por cima e, quando ha,
// a foto. Tres camadas e nao uma porque a cor precisa DIMINUIR fora do foco
// sem virar um buraco preto sobre a arte de fundo — o soquete e o que garante
// que o dimming seja igual com arte e sem arte.
static void disco(GfxRect a, const ContaPerfil *p, float f, float alfa,
                  int focado) {
  float cr = 0.12f, cg = 0.53f, cb = 0.90f;
  float vivo = 0.55f + 0.45f * f;
  GLuint foto;
  corDe(p->corHex, &cr, &cg, &cb);
  corLegivel(&cr, &cg, &cb);
  gfx_rect(a, 0, GFX_DISCO, 0, 0, 0, 0, 0.09f, 0.09f, 0.10f, alfa);
  gfx_rect(a, 0, GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, vivo * alfa);
  foto = p->avatarUrl[0] ? tex_obter_larg(p->avatarUrl, a.w) : 0;
  // Static avatars also end the previous focus session (#660).
  if (focado && gifDono != p) { gifReset(); gifDono = p; }
  if (focado && gif_pode_animar() && !ajustes_animacoes_reduzidas()
      && p->avatarUrl[0] && strstr(p->avatarUrl, ".gif")) {
    // O arquivo e pedido a cada quadro em que este perfil e o foco — fora
    // dele nenhum download comeca (ver a nota de gif_pode_animar em gif.h).
    const char *arq = tex_arquivo(p->avatarUrl);
    if (gifAnima < 0 && arq) gifAnima = gif_animado(arq);
    if (arq && gifAnima > 0) {
      // A cada desenho: o relogio e de gif.c, e sem quadro vencido a chamada
      // nao sobe nada (1.4.7; o passo de 67 ms prendia o GIF a 15 fps).
      GLuint m = gif_textura(arq, (int)a.w);
      if (m) gifTex = m;
      if (gifTex) foto = gifTex;
    }
  }
  if (foto) {
    // Both decoders preserve the source aspect; share the static cover crop (#621).
    gfx_tex_aspect_atual = tex_aspecto(p->avatarUrl);
    gfx_rect(a, foto, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, vivo * alfa);
    gfx_tex_aspect_atual = 0;
  } else {
    char ini[8];
    TxtLinha l;
    inicialDe(p->nome, ini, sizeof ini);
    l = txt_linha(a.w >= 230.0f ? TXT_TITULO1 : TXT_TITULO2, ini, 255, 255, 255, 255);
    txt_desenhar_alpha(l, a.x + (a.w - l.w) * 0.5f, a.y + (a.h - l.h) * 0.5f,
                       (0.80f + 0.20f * f) * alfa);
  }
}

// Brilho da cor do perfil atras do circulo focado. Aneis concentricos de alpha
// baixo em vez de um degrade: o shader nao tem um, e a alternativa (um disco
// grande e translucido) mostra a propria borda. Com PS_HALO_ALFA por anel o
// degrau entre um e o outro fica abaixo do que se ve numa TV.
static void halo(GfxRect a, const ContaPerfil *p, float f) {
  float cr = 0.12f, cg = 0.53f, cb = 0.90f;
  int i;
  if (f <= 0.02f) return;
  corDe(p->corHex, &cr, &cg, &cb);
  corLegivel(&cr, &cg, &cb);
  // UMA LUZ DIFUSA na cor do perfil, e nao os aneis concentricos ("tira esse
  // overlay em volta dos perfis", dono, 21/09/2026): a mancha de queda radial
  // do GFX_SOMBRA, do dobro do avatar, so acende com o foco.
  { float cresce = a.w * 1.1f;
    GfxRect r = { a.x - cresce * 0.5f, a.y - cresce * 0.5f, a.w + cresce, a.h + cresce };
    gfx_rect(r, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, cr, cg, cb, 0.45f * f);
    return; }
  for (i = PS_HALO_N; i >= 1; i--) {
    float k = PS_HALO_ATE * (float)i / (float)PS_HALO_N * f;
    float cresce = a.w * k;
    GfxRect r = { a.x - cresce * 0.5f, a.y - cresce * 0.5f, a.w + cresce, a.h + cresce };
    gfx_rect(r, 0, GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, PS_HALO_ALFA * f);
  }
}

// O INDICADOR DE CARREGAMENTO sobre o avatar escolhido: o mesmo anel de doze
// pontos do player (anelCarregando), num veu escuro para ler sobre qualquer
// foto. Com animacoes reduzidas os pontos ficam parados e so o brilho pulsa —
// continua dizendo "esperando" sem movimento de giro.
static void giro(GfxRect av, Uint32 agora, float alfa, int reduzida) {
  float cx = av.x + av.w * 0.5f, cy = av.y + av.h * 0.5f;
  float raio = av.w * 0.24f, ponto = av.w * 0.05f;
  float t = (float)(agora - preparandoDesde);
  float giroAng = reduzida ? 0.0f : t * 0.006f;
  float pulso = reduzida ? 0.75f + 0.25f * sinf(t * 0.004f) : 1.0f;
  float ar, ag, ab;
  int k;
  if (ponto < 6.0f) ponto = 6.0f;
  gfx_rect(av, 0, GFX_DISCO, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.70f * alfa);
  ajustes_acento(&ar, &ag, &ab);
  for (k = 0; k < 12; k++) {
    float ang = k * 6.2831853f / 12.0f + giroAng;
    float br = .18f + .82f * k / 11.0f;
    GfxRect pt = { cx + cosf(ang) * raio - ponto * 0.5f,
                   cy + sinf(ang) * raio - ponto * 0.5f, ponto, ponto };
    gfx_cor(pt, .5f, ar, ag, ab, br * pulso * alfa);
  }
}

static void desenhaFundo(void) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  // Com o mural (Ajustes, AJ_PS_FUNDO ligado) a tela e preto real e o mural e
  // o unico fundo; perfis sem catalogo ainda recebem particulas. Desligado, o
  // fundo e o das listras do login (1.7.2) — a mesma familia da abertura.
  if (ajustes_ps_fundo() == 1 && login_fundo_desenhar(1.0f)) return;
  gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}

static TxtLinha pinTitulo(const char *nome) {
  char t[128];
  snprintf(t, sizeof t, i18n("PIN de %s"), nome && nome[0] ? nome : i18n("perfil"));
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) return txt_linha_corta(TXT_TITULO3, t, 255, 255, 255, 255, fmaxf(1.0f, NV_TELA_W - 96.0f));
#endif
  return txt_linha(TXT_TITULO3, t, 255, 255, 255, 255);
}

static void desenhaPin(void) {
  static const char *ROT[PS_TECLA_COLS * PS_TECLA_LINS] =
    { "1","2","3", "4","5","6", "7","8","9", "","0","←" };
  const ContaPerfil *p = perfis_item(pinDe);
  float largura = PS_TECLA_COLS * PS_TECLA + (PS_TECLA_COLS - 1) * PS_TECLA_GAP;
  float x0 = (NV_TELA_W - largura) * 0.5f;
  float y0 = 540.0f;
  float a = animPin;
  int i;
  size_t n = strlen(pin), mostrar;
  // PIN e uma camada modal: toque no fundo nao pode escolher outro perfil.
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);

  { GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_cor(tela, 0.0f, 0.02f, 0.02f, 0.025f, 0.88f * a); }
  if (!p) return;

  // Quem esta sendo destravado, com a cara dele. Sem o avatar aqui o teclado
  // pode ser o de qualquer perfil, e num teclado numerico nao ha nada na tela
  // que diga de quem e a fechadura.
  { GfxRect av = { (NV_TELA_W - 132.0f) * 0.5f, 176.0f, 132.0f, 132.0f };
    disco(av, p, 1.0f, a, 1); }

  { TxtLinha l = pinTitulo(p->nome);
    txt_desenhar_alpha(l, (NV_TELA_W - l.w) * 0.5f, 344.0f, a); }

  // Pontos, nunca os digitos: alguem passando na sala nao precisa ler o PIN.
  // Discos e nao asteriscos — o '*' da fonte fica na ALTURA DAS MAIUSCULAS, ou
  // seja flutuando no alto da linha, e a fila lia como sujeira em vez de senha.
  mostrar = n > 4 ? n : 4;
  if (mostrar > PS_PIN_MAX) mostrar = PS_PIN_MAX;
  { float total = (float)mostrar * PS_PONTO_PASSO - (PS_PONTO_PASSO - PS_PONTO);
    float px = (NV_TELA_W - total) * 0.5f;
    // Wrong PIN: the dots shake sideways and settle (decaying sine, 0.4 s).
    if (pinTremor > 0.0f) px += sinf(pinTremor * 50.0f) * 18.0f * (pinTremor / 0.40f);
    size_t k;
    for (k = 0; k < mostrar; k++) {
      GfxRect d = { px + (float)k * PS_PONTO_PASSO, 434.0f, PS_PONTO, PS_PONTO };
      gfx_rect(d, 0, GFX_DISCO, 0, 0, 0, 0, 1, 1, 1, (k < n ? 0.96f : 0.20f) * a);
    } }

  { const char *aviso = NULL;
    int cr = 236, cg = 108, cb = 108;
    if (verificando)   { aviso = "verificando…"; cr = 200; cg = 202; cb = 210; }
    else if (pinRede)  { aviso = "Sem conexão. Tente novamente."; cg = 150; cb = 150; }
    else if (pinErrado){ aviso = "PIN incorreto"; }
    if (aviso) {
      TxtLinha l = txt_linha(TXT_BODY, aviso, cr, cg, cb, 255);
      txt_desenhar_alpha(l, (NV_TELA_W - l.w) * 0.5f, 486.0f, a);
    } }

  for (i = 0; i < PS_TECLA_COLS * PS_TECLA_LINS; i++) {
    int col = i % PS_TECLA_COLS, lin = i / PS_TECLA_COLS;
    GfxRect r = { x0 + col * (PS_TECLA + PS_TECLA_GAP),
                  y0 + lin * (PS_TECLA + PS_TECLA_GAP), PS_TECLA, PS_TECLA };
    int f = (i == pinFoco && !verificando);
    if (i == PS_PIN_VAZIO) continue;
    if (pinDe >= 0 && !verificando && !preparando)
      ponteiro_alvo(r.x, r.y, r.w, r.h, pinFocar, NULL, i, pinDe);
    TxtLinha l;
    // FOCO EM SUPERFICIE: fundo ESCURO (--focus-bg #303030) com texto branco e
    // o anel de 4px por fora. Esta tela fazia o contrario — pilula branca com
    // texto preto —, que e exatamente o padrao que a nota de NV_COR_FOCO em
    // layout.h descreve como o errado e manda nao repetir.
    if (f) {
      gfx_cor(r, NV_RAIO_PILL, NV_COR_FOCO_RGB, a);
      float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
      gfx_anel_fora(r, NV_RAIO_PILL, 0.0f, NV_ANEL_FOCO, ar, ag, ab, a);
    } else {
      gfx_cor(r, NV_RAIO_PILL, 1.0f, 1.0f, 1.0f, 0.09f * a);
    }
    l = txt_linha(TXT_TITULO3, ROT[i], f ? 255 : 214, f ? 255 : 216, f ? 255 : 224, 255);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, a);
  }
}

#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
#include "perfilsel_desktop.inc"
#endif

void perfilsel_desenhar(Uint32 agora) {
  int i, m = perfis_n();
  float d, vao, largura, x, subida, a;
  int reduzida = ajustes_animacoes_reduzidas();

  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);

  // Filmes/Luz/Projetor (psestilos) abrem pintando a tela inteira opaca: o
  // preto daqui seria um glClear coberto por outro, sem mudar um pixel.
  { int m0 = modoFundo();
    if (m0 != PS_FUNDO_FILMES && m0 != PS_FUNDO_LUZ && m0 != PS_FUNDO_PROJETOR) desenhaFundo(); }

  // A tela inteira SOBE alguns pixels ao aparecer. E o mesmo gesto do resto do
  // app (mola NV_MOLA_TELA) e o que impede a troca de login/home para esta tela
  // de ler como corte de video.
  subida = (1.0f - animEntrada) * 28.0f;
  a = animEntrada;

  // As capas sao contexto em baixa opacidade; a fileira de perfis continua
  // sendo a primeira coisa que o olhar encontra e recebe toda a legibilidade.
  // AJ_PS_FUNDO desligado: sem mural. O ajuste existia e nao era lido.
  { int modo = modoFundo();
    if (modo == PS_FUNDO_FILMES || modo == PS_FUNDO_LUZ || modo == PS_FUNDO_PROJETOR) {
      PSCena cena;
      montarCena(&cena, reduzida);
      psestilos_desenhar(&cena, modo, a * (pinDe >= 0 ? 0.30f : 1.0f));
    } else {
      float cob = modo == PS_FUNDO_ARTE ? ambDesenhar(a) : 0.0f;
      // "Profile art": where the art does not cover (no art and no avatar, or
      // still downloading) the profile's colour light shows — never the movie
      // wall, which made this option look identical to "Filmes" (#295).
      if (modo == PS_FUNDO_ARTE && cob < 0.999f) {
        PSCena cena;
        montarCena(&cena, reduzida);
        psestilos_desenhar(&cena, PS_FUNDO_LUZ,
                           a * (1.0f - cob) * (pinDe >= 0 ? 0.30f : 1.0f));
      } else if (modo != PS_FUNDO_LISTRAS && modo != PS_FUNDO_ARTE && cob < 0.999f)
        muralDesenhar(a * (1.0f - cob) * (pinDe >= 0 ? 0.30f : 1.0f), reduzida);
    } }

#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  if (layout_desktop_ativo()) { psDesktopDesenhar(agora, a, subida); return; }
#endif

  { TxtLinha t = txt_linha(TXT_TITULO1, "Quem está assistindo?", 255, 255, 255, 255);
    TxtLinha sombra = txt_linha(TXT_TITULO1, "Quem está assistindo?", 0, 0, 0, 230);
    txt_desenhar_alpha(sombra, (NV_TELA_W - sombra.w) * 0.5f + 2.0f,
                       PS_TITULO_Y + subida + 3.0f, a * 0.78f);
    txt_desenhar_alpha(t, (NV_TELA_W - t.w) * 0.5f, PS_TITULO_Y + subida, a); }

  // Sem a marca no canto (dono, 05/10): a tela e so a pergunta e as pessoas.

  // Enquanto a lista nao chega, dizer isso. Uma tela com titulo e nada abaixo
  // le como travamento.
  if (m == 0) {
    const char *msg = sync_estado() == SYNC_FALHOU
      ? "Não foi possível carregar os perfis. OK: tentar novamente"
      : "Carregando os perfis da sua conta…";
    TxtLinha e = txt_linha(TXT_BODY, msg, 176, 179, 190, 255);
    if (!preparando && sync_estado() == SYNC_FALHOU)
      ponteiro_alvo((NV_TELA_W - e.w) * 0.5f, 450.0f + subida,
                    (float)e.w, (float)e.h + 40.0f, NULL, perfisRetentar, 0, 0);
    txt_desenhar_alpha(e, (NV_TELA_W - e.w) * 0.5f, 470.0f + subida, a);
    return;
  }

  { TxtLinha s = txt_linha(TXT_CALLOUT,
                           "Cada perfil tem sua própria lista e seu progresso.",
                           166, 169, 180, 255);
    TxtLinha sombra = txt_linha(TXT_CALLOUT,
                                "Cada perfil tem sua própria lista e seu progresso.",
                                0, 0, 0, 230);
    txt_desenhar_alpha(sombra, (NV_TELA_W - sombra.w) * 0.5f + 2.0f,
                       PS_SUB_Y + subida + 3.0f, a * 0.78f);
    txt_desenhar_alpha(s, (NV_TELA_W - s.w) * 0.5f, PS_SUB_Y + subida, a); }

  d = diametro(nFila());
  vao = vaoDe(nFila(), d);
  { int total = nFila();
    largura = (float)total * d + (float)(total - 1) * vao; }
  x = (NV_TELA_W - largura) * 0.5f;
#ifdef NV_TOUCH_UI
  psToqueMaximo = fmaxf(0.0f, largura - (NV_TELA_W - 2.0f * NV_MARGEM_X));
  psToquePasso = d + vao;
  psToqueX = anim_clamp(psToqueX, 0.0f, psToqueMaximo);
  if (psToqueMaximo > 0.0f) {
    if (!psToqueLivre) {
      float esq = foco * psToquePasso, dir = esq + d, util = NV_TELA_W - 2.0f * NV_MARGEM_X;
      if (dir - psToqueX > util) psToqueX = dir - util;
      if (esq - psToqueX < 0.0f) psToqueX = esq;
    }
    x = NV_MARGEM_X - psToqueX;
    psToqueRegiao = (GfxRect){NV_MARGEM_X, filaY() - 40.0f, NV_TELA_W - 2.0f * NV_MARGEM_X, 560.0f};
    if (!preparando && pinDe < 0) ponteiro_rolagem(psToqueRolar);
  }
#endif

  for (i = 0; i < m; i++) {
    const ContaPerfil *p = perfis_item(i);
    float f = animFoco[i];
    float px = x + (float)i * (d + vao);
    float cresce = d * NV_FOCO_ESCALA_P * f;
    float y = filaY() + subida;
    GfxRect av = { px - cresce * 0.5f, y - cresce * 0.5f - NV_FOCO_LIFT * f,
                   d + cresce, d + cresce };
    TxtLinha nome, sombra;
    int c;
    if (!p) continue;

    halo(av, p, f);
    // ANEL CONCENTRICO, e nao um contorno pintado por cima: um disco branco
    // atras, ligeiramente maior. E o padrao que a home ja usa no avatar social,
    // e e o unico que mantem a espessura uniforme em qualquer tamanho.
    if (f > 0.02f) {
      float e = NV_ANEL_FOCO * f;
      gfx_rect((GfxRect){ av.x - e, av.y - e, av.w + e * 2, av.h + e * 2 },
               0, GFX_DISCO, 0, 0, 0, 0, 0.97f, 0.97f, 0.99f, f * a);
    }
    // So anima o avatar em foco, e nao quando o teclado do PIN esta por cima:
    // gif.c segura uma animacao por vez e os dois discos disputariam a textura.
    disco(av, p, f, a, i == foco && pinDe < 0);
    if (preparando && i == foco) giro(av, agora, a, reduzida);

    // 176 e nao 140 no estado sem foco: a nota de contraste vale a 3 m, e
    // cinza-escuro sobre quase-preto e ilegivel do sofa.
    c = 176 + (int)(79.0f * f);
    nome = txt_linha_corta(d >= 230.0f ? TXT_TITULO3 : TXT_HEADLINE, p->nome,
                           c, c, c + 6 > 255 ? 255 : c + 6, 255, d + vao * 0.9f);
    if (!preparando && pinDe < 0) {
      float alt = av.h + PS_NOME_GAP + (float)nome.h;
      if (contQuer) {
        alt += PS_CONT_NOME_GAP + contAltura();
        if (!p->temPin && contCard[i].c.travaAviso[0] && contCard[i].tem) alt += 28.0f;
      } else if (!p->temPin && contCard[i].c.travaAviso[0]) {
        alt += PS_SELO_GAP + 28.0f;
      }
      if (rodapeVisivel() && av.y + alt > PS_DICA_Y - 4.0f) alt = PS_DICA_Y - 4.0f - av.y;
      if (alt < av.h) alt = av.h;
      ponteiro_alvo(av.x, av.y, av.w, alt, perfilFocar, perfilAtivar, i, p->indice);
    }
    sombra = txt_linha_corta(d >= 230.0f ? TXT_TITULO3 : TXT_HEADLINE, p->nome,
                             0, 0, 0, 220, d + vao * 0.9f);
    txt_desenhar_alpha(sombra, px + (d - sombra.w) * 0.5f + 2.0f,
                       y + d + PS_NOME_GAP + 3.0f - NV_FOCO_LIFT * f * 0.5f,
                       a * 0.90f);
    txt_desenhar_alpha(nome, px + (d - nome.w) * 0.5f,
                       y + d + PS_NOME_GAP - NV_FOCO_LIFT * f * 0.5f, a);

    if (p->temPin) {
      // A PALAVRA numa pilula, nao um cadeado. O emoji U+1F512 nao existe na
      // fonte embarcada e sai como retangulo vazio — a mesma armadilha que
      // gfx.h ja registra sobre o U+25B6 ("depender do glifo da fonte e
      // loteria"). Texto que a fonte tem sempre desenha.
      TxtLinha sel = txt_linha(TXT_CAPTION, "PIN", 226, 228, 236, 255);
      float sy = y + d + PS_NOME_GAP + (float)nome.h + PS_SELO_GAP
                 - NV_FOCO_LIFT * f * 0.5f;
      GfxRect pilula = { px + (d - ((float)sel.w + 32.0f)) * 0.5f, sy,
                         (float)sel.w + 32.0f, (float)sel.h + 10.0f };
      gfx_cor(pilula, NV_RAIO_PILL, 1.0f, 1.0f, 1.0f, (0.10f + 0.10f * f) * a);
      txt_desenhar_alpha(sel, pilula.x + 16.0f, pilula.y + 5.0f, a);
    }
    // O bloco "continuar" so existe para perfil sem PIN (perfilcont_de: o que
    // alguem viu e conteudo do perfil). "Nada a continuar" so quando o ajuste
    // esta ligado e o perfil e aberto.
    if (!preparando && pinDe < 0) {
      if (contQuer) {
        float cy = y + d + PS_NOME_GAP + (float)nome.h + PS_CONT_NOME_GAP
                   - NV_FOCO_LIFT * f * 0.5f;
        contDesenhar(i, px + d * 0.5f, cy, f, a, d + vao, !p->temPin);
      } else if (!p->temPin && contCard[i].c.travaAviso[0]) {
        float af = a * (PS_CONT_APAGADO + (1.0f - PS_CONT_APAGADO) * (f > 1.0f ? 1.0f : f));
        float sy = y + d + PS_NOME_GAP + (float)nome.h + PS_SELO_GAP
                   - NV_FOCO_LIFT * f * 0.5f;
        travaAvisoDesenhar(contCard[i].c.travaAviso, px + d * 0.5f, sy, af, d + vao);
      }
    }
  }

  // O CARTAO "+" DEPOIS DO ULTIMO PERFIL (2.1): o mesmo circulo, o mesmo
  // tamanho, so o sinal em vez da foto — quem varre a fileira com a seta
  // encontra o adicionar sem procurar o rodape.
  if (podeAdicionar()) {
    float f = animTile;
    float px = x + (float)m * (d + vao);
    float cresce = d * NV_FOCO_ESCALA_P * f;
    float y = filaY() + subida;
    GfxRect av = { px - cresce * 0.5f, y - cresce * 0.5f - NV_FOCO_LIFT * f,
                   d + cresce, d + cresce };
    float ar, ag, ab;
    TxtLinha rot, sombra;
    int c = 176 + (int)(79.0f * f);
    ajustes_acento(&ar, &ag, &ab);
    if (f > 0.02f) {
      float e = NV_ANEL_FOCO * f;
      gfx_rect((GfxRect){ av.x - e, av.y - e, av.w + e * 2, av.h + e * 2 },
               0, GFX_DISCO, 0, 0, 0, 0, 0.97f, 0.97f, 0.99f, f * a);
    }
    gfx_rect(av, 0, GFX_DISCO, 0, 0, 0, 0, 0.15f, 0.16f, 0.18f, (0.80f + 0.20f * f) * a);
    gfx_cor((GfxRect){ av.x + av.w * 0.5f - d * 0.10f, av.y + av.h * 0.5f - 2.5f,
                       d * 0.20f, 5.0f }, 0.5f, ar, ag, ab, (0.80f + 0.20f * f) * a);
    gfx_cor((GfxRect){ av.x + av.w * 0.5f - 2.5f, av.y + av.h * 0.5f - d * 0.10f,
                       5.0f, d * 0.20f }, 2.5f / (d * 0.20f), ar, ag, ab, (0.80f + 0.20f * f) * a);
    rot = txt_linha_corta(d >= 230.0f ? TXT_TITULO3 : TXT_HEADLINE, "Adicionar perfil",
                          c, c, c + 6 > 255 ? 255 : c + 6, 255, d + vao * 0.9f);
    sombra = txt_linha_corta(d >= 230.0f ? TXT_TITULO3 : TXT_HEADLINE, "Adicionar perfil",
                             0, 0, 0, 220, d + vao * 0.9f);
    if (!preparando && pinDe < 0)
      ponteiro_alvo(av.x, av.y, av.w, av.h + PS_NOME_GAP + (float)rot.h,
                    tileFocar, tileAtivar, m, 0);
    txt_desenhar_alpha(sombra, px + (d - sombra.w) * 0.5f + 2.0f,
                       y + d + PS_NOME_GAP + 3.0f - NV_FOCO_LIFT * f * 0.5f, a * 0.90f);
    txt_desenhar_alpha(rot, px + (d - rot.w) * 0.5f,
                      y + d + PS_NOME_GAP - NV_FOCO_LIFT * f * 0.5f, a);
  }

  // O RODAPE COM OS DOIS BOTOES (2.1): "Adicionar perfil" e "Gerenciar
  // perfis", no lugar da ilha de dicas que o dono tirou (05/10). Onde a
  // palavra vale mais que o simbolo do cartao "+".
  if (rodapeVisivel()) {
    static const char *ROT[2] = { "Adicionar perfil", "Gerenciar perfis" };
    TxtLinha l[2];
    float bw = 0.0f, bx;
    int b;
    for (b = 0; b < 2; b++) {
      l[b] = txt_linha(TXT_ILHA_NOME, ROT[b], 247, 248, 250, 255);
      bw += (float)l[b].w + 76.0f;
    }
    bw += 24.0f;   // o vao entre os dois
    bx = (NV_TELA_W - bw) * 0.5f;
    for (b = 0; b < 2; b++) {
      int vivo = b == 1 || podeAdicionar();
      float f = animBotao[b];
      float w = (float)l[b].w + 76.0f;
      GfxRect r = { bx, PS_DICA_Y, w, PS_ILHA_H };
      if (vivo && f > 0.02f) {
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        gfx_cor(r, NV_RAIO_PILL, ar, ag, ab, f * a);
      } else gfx_cor(r, NV_RAIO_PILL, 1.0f, 1.0f, 1.0f,
                     (vivo ? 0.10f : 0.05f) * a);
      { unsigned tinta = vivo && f > 0.5f ? ajustes_tinta_preenchimento(18, 255) : GFX_CINZA_RGB(vivo ? 224 : 140);
        TxtLinha t = txt_linha(TXT_ILHA_NOME, ROT[b], GFX_RGB_BYTES(tinta), 255);
        txt_desenhar_alpha(t, r.x + (r.w - (float)t.w) * 0.5f,
                           r.y + (r.h - (float)t.h) * 0.5f, a); }
      if (vivo && !preparando && pinDe < 0)
        ponteiro_alvo(r.x, r.y, r.w, r.h, botaoFocar, botaoAtivar, b, 0);
      bx += w + 24.0f;
    }
  }

  // SEM ILHA DE DICAS NO RODAPE (dono, 05/10). So o "Preparando o perfil…"
  // continua, porque e estado e nao instrucao.
  if (preparando) {
    TxtLinha l = txt_linha(TXT_ILHA_APOIO, i18n("Preparando o perfil…"), 209, 207, 204, 255);
    float ilhaW = (float)l.w + PS_ILHA_PAD * 2.0f;
    GfxRect ilha = { (NV_TELA_W - ilhaW) * 0.5f, PS_DICA_Y, ilhaW, PS_ILHA_H };
    plrui_material(ilha, PS_ILHA_H * 0.5f, 0, a);
    txt_desenhar_alpha(l, ilha.x + PS_ILHA_PAD, ilha.y + (ilha.h - (float)l.h) * 0.5f, a);
  }

  if (animPin > 0.004f) desenhaPin();

  // O MODAL DE GERENCIAR/ADICIONAR por cima de tudo, como o teclado do PIN.
  if (perfisedit_aberto()) perfisedit_desenhar(agora);
}

#ifdef NV_PERFILSEL_TEST
void perfilsel_teste_estado(PerfilSelTesteEstado *e) {
  int i;
  if (!e) return;
  memset(e, 0, sizeof *e);
  for (i = 0; i < 8; i++) e->foco[i] = animFoco[i];
  e->pin = animPin;
  memcpy(e->luz, muralLuz, sizeof e->luz);
  memcpy(e->luz_alvo, muralLuzAlvo, sizeof e->luz_alvo);
  memcpy(e->fade, muralFade, sizeof e->fade);
  e->mural_tempo = muralTempo;
  e->burst_tempo = muralBurstTempo;
  e->mural_n = muralN;
  e->particulas = muralPartN;
  e->burst = muralBurstN;
#ifdef NV_PERFILSEL_TEST
  e->burst_desenhado = muralBurstDesenhado;
#endif
  for (i = 0; i < 8; i++) e->cont_tem[i] = contCard[i].tem;
  e->amb_t = ambT; e->amb_atual = ambAtual; e->amb_ant = ambAnt;
  e->amb_fonte = !ambTemUrl(ambAtual) ? 0 : ambEhAvatar(ambAtual) ? 2 : 1;
}
#endif

int perfilsel_concluido(void) { return concluido; }
