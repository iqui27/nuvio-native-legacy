#include "grupoui.h"
#include "f07_social.h"
#include "f07_motion.h"
#include "modal21.h"
#include "okgesto.h"
#include "escala.h"
#include "anim.h"
#include "focovivo.h"
#include "movfoco.h"
#include "gfx.h"
#include "qrtex.h"
#include "svdesenho.h"
#include "tex_cache.h"
#include "text.h"
#include "ajustes.h"
#include "idioma.h"
#include "ponteiro.h"
#include "teclavoltar.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void gr_tok(GfxRect r, float raio, unsigned tok, float a) {
  gfx_cor(r, raio, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}

enum {
  Z_MONT_TIPO = 0,
  Z_MONT_DUR,
  Z_MONT_CLIMA,
  Z_MONT_ACOES,
  Z_VOT_ACOES,
  Z_VOT_EXTRA,
  Z_MATCH_ACOES,
  Z_MATCH_RUNNERS,
  Z_DES_CONT,
  Z_DES_ACOES,
  Z_MODAL_SUG,
  Z_MONT_PILHA
};

static struct {
  int       aberta;
  int       salaAoSair;
  float     prog;     /* progresso visual 0..1 (saida do relogio unico de T1) */
  GrupoProg pm;       /* relogio T1: 320 ms expo abrir / 180 ms sair / 120 ms reduzido */
  int       zona;
  int       idx;
  GrupoFase ultimaFase;

  int       modalSugerir;
  int       modalIdx;
  int       modalDesl;
  int       pilhaDesl;
  int       aceitaIdx;
  GrupoCarta aceita;   // Até o fim da saída T1, o item removido ainda ocupa a mesma linha.
  F07Folha  folha;
  float     folhaForma, folhaFormaV;   // o tamanho da folha, na mola das folhas; o alfa segue em `folha`
  GLuint    folhaBlur;       // Empréstimo do cache da GPU ao fechar a folha.
  unsigned  folhaContexto;
  OkGesto   ok;

  int       sorteando;
  float     sorteoRest;
  float     sorteoTotal;

  float     pilhaX, pilhaVel;   // rolagem da pilha em posicoes; o alvo e pilhaDesl
  float     folhaX, folhaVel;   // idem para a folha de sugestoes (modalDesl)
  int       carta, cartaSai;    // cartaz em votacao e o que esta saindo
  float     cartaT;             // 0..1 da fusao entre os dois
  float     votoY, votoVel;     // os botoes descem com a sinopse da carta nova
  GfxMini   fase;               // copia da fase que saiu, apagando por cima da nova
  float     faseT;
  int       faseViva;

  GLuint    qrTex;
  char      qrUrlCache[256];
} G;

static void gr_qr_liberar(void) {
  if (G.qrTex) {
    glDeleteTextures(1, &G.qrTex);
    G.qrTex = 0;
  }
  memset(G.qrUrlCache, 0, sizeof G.qrUrlCache);
}

static void qr_sincronizar(const GrupoMotor *m) {
  char url[256] = {0};
  if (!m) return;
  if (m->qrUrl[0]) snprintf(url, sizeof url, "%s", m->qrUrl);
  else if (m->codigo[0]) grupo_qr_url(m->codigo, url, sizeof url);
  if (!url[0]) {
    if (G.qrTex) gr_qr_liberar();
    return;
  }
  if (!G.qrTex || strcmp(G.qrUrlCache, url) != 0) {
    if (qr_textura(&G.qrTex, url))
      snprintf(G.qrUrlCache, sizeof G.qrUrlCache, "%s", url);
    else gr_qr_liberar(); // Uma URL longa não pode preservar o QR de outra sala.
  }
}

static void resetar_foco_fase(const GrupoMotor *m) {
  GrupoFase f = m ? m->fase : GR_MONTANDO;
  G.ultimaFase = f;
  if (f == GR_MONTANDO) {
    G.pilhaDesl = 0;
    if (m && m->nPilha > 0) {
      G.zona = Z_MONT_ACOES;
      G.idx = 0;
    } else {
      G.zona = Z_MONT_TIPO;
      G.idx = 0;
    }
  } else if (f == GR_VOTANDO) {
    G.zona = Z_VOT_ACOES;
    G.idx = (m && m->cartaAtual >= m->nPilha) ? 0 : 2; /* Topo por padrao */
  } else if (f == GR_MATCH) {
    G.zona = Z_MATCH_ACOES;
    G.idx = (m->semMatch || m->vencedorIdx < 0) ? 1 : 0;
  } else if (f == GR_DESEMPATE) {
    G.zona = Z_DES_CONT;
    G.idx = 0;
  }
}

static GrupoFase fase_visual_atual(const GrupoMotor *m) {
  if (!m) return GR_MONTANDO;
  if (G.sorteando) return GR_DESEMPATE;
  return m->fase;
}

static int gr_alvo_ativo(int zona) {
  // A lista do ponteiro pertence ao último quadro. Uma resposta da
  // sala ou o controle remoto podem ter mudado a fase desde então.
  if (!G.aberta || G.sorteando || G.ultimaFase != grupo_motor()->fase) return 0;
  if (G.modalSugerir) return zona == Z_MODAL_SUG;
  switch (G.ultimaFase) {
    case GR_MONTANDO: return (zona >= Z_MONT_TIPO && zona <= Z_MONT_ACOES) || zona == Z_MONT_PILHA;
    case GR_VOTANDO: return zona == Z_VOT_ACOES || zona == Z_VOT_EXTRA;
    case GR_MATCH: return zona == Z_MATCH_ACOES || zona == Z_MATCH_RUNNERS;
    case GR_DESEMPATE: return zona == Z_DES_CONT || zona == Z_DES_ACOES;
  }
  return 0;
}

static void cb_focar(int zona, int idx) {
  if (!gr_alvo_ativo(zona)) return;
  G.zona = zona;
  G.idx = idx;
  if (zona == Z_MODAL_SUG) G.modalIdx = idx;
}

static void executar_acao(int zona, int idx);

static void cb_ativar(int zona, int idx) {
  if (!gr_alvo_ativo(zona)) return;
  cb_focar(zona, idx);
  executar_acao(zona, idx);
}

static void registrar_foco_mouse(GfxRect r, int zona, int idx) {
  if (!gr_alvo_ativo(zona)) return;
  ponteiro_alvo(r.x, r.y, r.w, r.h, cb_focar, cb_ativar, zona, idx);
}

// Geometria de sXVpK, C38mN, YRGIT, vKuEu e QFEWc em 1080p.
// A grade de Grupo é full-screen e não herda o recuo do menu da Home.
enum {
  NV_GR_MARGEM = NV_SP_TV_SAFE * 2,
  NV_GR_TITULO_CY = 86, NV_GR_ETAPAS_Y = 124, NV_GR_CONTEUDO_Y = 196,
  NV_GR_PAINEL_W = 648, NV_GR_LABEL_W = 108, NV_GR_PILHA_CY = 441,
  NV_GR_PILHA_Y = 472, NV_GR_CARTAZ_W = 168, NV_GR_ACOES_Y = 896,
  NV_GR_PESSOA_D = 48, NV_GR_PESSOA_GAP = 14, NV_GR_PESSOA_LINHA = 84,
  NV_GR_QR = 200, NV_GR_QR_RECUO = 8, NV_GR_PAINEL_PAD = 32,
  NV_GR_FOLHA_Y = 140, NV_GR_FOLHA_W = 880, NV_GR_FOLHA_TOPO = 129,
  NV_GR_SUGESTAO_H = 120, NV_GR_SUGESTAO_W = 64, NV_GR_SUGESTOES_VIS = 4,
  NV_GR_VOTO_W = 440, NV_GR_VOTOS_W = 448, NV_GR_VOTOS_LINHA = 72,
  NV_GR_VOTO_TEXTO = 700, NV_GR_RODAPE_Y = 900, NV_GR_VOTO_Y = 412,
  NV_GR_RESULTADO_Y = 260, NV_GR_RESULTADO_W = 900, NV_GR_RESULTADO_ACOES_Y = 481,
  NV_GR_ALTERNATIVA_W = 120, NV_GR_ALTERNATIVAS_Y = 744,
  NV_GR_DESEMPATE_Y = 292, NV_GR_DESEMPATE_W = 300, NV_GR_DESEMPATE_PASSO = 432,
  NV_GR_LINHA = 29, NV_GR_STATUS_H = 39, NV_GR_MEMBROS_GAP = 75,
  NV_GR_VOTO_MEMBROS_Y = 71, NV_GR_VOTO_PAINEL_H = 83, NV_GR_PILHA_VIS = 6
};

// S-27, vKuEu e wbtn3. O degradê conserva o RGB do tema e só muda a
// cobertura da arte. Os três canais alfa do Pencil têm precisão de 8 bits.
enum {
  NV_GR_RESULTADO_A_TOPO = 51,
  NV_GR_RESULTADO_A_MEIO = 179,
  NV_GR_RESULTADO_A_BASE = 245
};

static unsigned gr_alpha(unsigned cor, float a) {
  return (cor & ~255u) | (unsigned)((cor & 255u) * a + .5f);
}

static float gr_medir(TxtEstilo estilo, const char *texto) {
  return (float)txt_largura_familia(estilo, texto, txt_fonte_interface());
}

static void gr_linha(TxtEstilo estilo, const char *s, float x, float cy, float w,
                     unsigned cor, float a, int centro) {
  if (!s || !*s || w <= 0) return;
  TxtLinha l = txt_linha_corta_bruta(estilo, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x + (centro ? (w - l.w) * .5f : 0), cy - l.h * .5f, a * GFX_TOK_A(cor));
}

static float gr_bloco(const char *s, float x, float y, float w, float a, int max) {
  return txt_bloco_corta_bruto(TXT_VOD_21R, s, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y,
                               w, NV_GR_LINHA, a * GFX_TOK_A(NV_C_GLASS_FG_66), max);
}

// QFEWc. Dois dados no mesmo quadrado de 24 px dos ícones de ação.
#define NV_GR_ICONE_DADOS "grupo_dados"
static void gr_dados(float x, float cy, unsigned cor, float a) {
  const float lado = NV_SP_BUTTONS, traco = NV_SP_FLOW00_HAIRLINE;
  const float y = cy - lado, cx = x + lado * 1.25f, yc = cy - lado * .25f;
  const GfxRect fundo = {cx - lado * .5f, yc - lado * .5f, lado, lado};
  // As duas tesouras preservam o espaço entre o dado inclinado e o da frente.
  for (int i = 0; i < 2; i++) {
    GfxRecorteAnt recorte = i ? gfx_recorte_dentro(x + NV_SP_ITEMS, cy - NV_SP_FLOW00_MODE, NV_SP_IN_BADGE, lado)
                              : gfx_recorte_dentro(x, y, NV_SP_BLOCKS, lado - NV_SP_FLOW00_MODE);
    gfx_girar(.78539816f, cx, yc);
    gfx_anel(fundo, .25f, traco, GFX_TOK_RGB(cor), a);
    gfx_sem_girar();
    gfx_recorte_voltar(recorte);
  }
  gfx_anel((GfxRect){x + 1, yc, lado + traco, lado + traco}, .2f, traco, GFX_TOK_RGB(cor), a);
  const int marcas[][2] = {{6,18}, {10,14}, {15,6}, {18,9}};
  for (int i = 0; i < 4; ++i)
    gr_tok((GfxRect){x + marcas[i][0] - 1, y + marcas[i][1] - 1, traco, traco}, .5f, cor, a);
}

static void gr_icone(const char *icone, float x, float cy, float d, unsigned cor, float a) {
  if (!strcmp(icone, NV_GR_ICONE_DADOS)) { gr_dados(x, cy, cor, a); return; }
  gfx_icone((GfxRect){x, cy - d * .5f, d, d}, icone, GFX_TOK_RGB(cor), a * GFX_TOK_A(cor));
}

static void gr_painel(GfxRect r, float a) {
  gr_tok(r, NV_R_PANEL / r.h, ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, a);
}

static int gr_focado(int zona, int i) {
  return G.aberta && !G.modalSugerir && G.zona == zona && G.idx == i;
}

// O mesmo foco de 0 a 1 para a placa, a tinta, o peso e o que o foco revela.
static float gr_foco(int zona, int i) {
  return foco_vivo(&G.zona, zona * 256 + i, gr_focado(zona, i));
}

// O TAMANHO sai do mesmo foco (movimento.h), com a mola que passa um pouco e volta. O
// alvo do ponteiro e sempre o do repouso.
static AnimBorda grBordaX, grBordaY;   // seta alem do ultimo item
static void gr_ceder(int focado) {
  if (focado && (grBordaX.x != 0.f || grBordaY.x != 0.f)) gfx_transformar_sobre(0, 0, 1, grBordaX.x, grBordaY.x);
}
static GfxTransforma gr_item_ini(GfxRect r, int zona, int i, int focado, float max) {
  GfxTransforma t = gfx_item_ini(r, foco_vivo_escala(&G.zona, zona * 256 + i, focado, max));
  gr_ceder(focado);
  return t;
}

static unsigned gr_meio(unsigned repouso, unsigned foco, float f) {
  unsigned r = 0;
  for (int k = 0; k < 32; k += 8)
    r |= (unsigned)(anim_mistura((float)((repouso >> k) & 255u), (float)((foco >> k) & 255u), f) + .5f) << k;
  return r;
}

static void gr_tom(TxtLinha branca, float x, float y, unsigned cor, float a) {
  txt_desenhar_tom(branca, x, y, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static unsigned gr_pilula(GfxRect r, float f, unsigned repouso, int selecionado, float a) {
  if (f < 1)
    gr_tok(r, .5f, selecionado ? ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON
                               : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  if (f > 0) {
    float rr, gg, bb;
    ajustes_acento(&rr, &gg, &bb);
    gfx_cor(r, .5f, rr, gg, bb, a * f);
  }
  return gr_meio(repouso, (ajustes_tinta_sobre_acento() << 8) | 255u, f);
}

// O que so existe com foco e divide o lugar com o do vizinho: o antigo sai na
// primeira metade e o novo entra na segunda, sem dois textos em meio-tom.
static float gr_revela(float f) { return anim_clamp((f - .4f) / .6f, 0, 1); }

typedef struct {
  const char *nome, *icone;
  int zona, idx, inativo;
  float some;   // 1 = ausente: a acao que aparece ao explorar
} GrAcao;

static int gr_acao_foco(GrAcao b) {
  return !b.inativo && gr_focado(b.zona, b.idx);
}

static float gr_acao_f(GrAcao b) {
  return foco_vivo(&G.zona, b.zona * 256 + b.idx, gr_acao_foco(b));
}

static float gr_botao_w(GrAcao b) {
  return 2 * MODAL21_BOTAO_PAD_X +
         anim_mistura(gr_medir(TXT_VOD_22M, b.nome), gr_medir(TXT_VOD_22B, b.nome), gr_acao_f(b)) +
         (b.icone ? NV_SP_BLOCKS + MODAL21_BOTAO_ICONE_GAP : 0);
}

static void gr_botao(GrAcao b, GfxRect r, float a) {
  const float f = gr_acao_f(b);
  if (b.inativo) a *= GFX_TOK_A(NV_C_GLASS_FG_38);
  else if (!b.some || gr_acao_foco(b)) registrar_foco_mouse(r, b.zona, b.idx);
  a *= 1 - b.some;
  unsigned cor = gr_pilula(r, f, NV_C_GLASS_FG, 0, a);
  float dw = b.icone ? NV_SP_BLOCKS + MODAL21_BOTAO_ICONE_GAP : 0;
  const float max = r.w - dw - 2 * NV_SP_ITEMS;
  TxtLinha m = txt_linha_corta_bruta(TXT_VOD_22M, b.nome, 255, 255, 255, 255, max);
  TxtLinha n = txt_linha_corta_bruta(TXT_VOD_22B, b.nome, 255, 255, 255, 255, max);
  float x = r.x + (r.w - dw - anim_mistura(m.w, n.w, f)) * .5f;
  if (b.icone) gr_icone(b.icone, x, r.y + r.h * .5f, NV_SP_BLOCKS, cor, a);
  // Os dois pesos cedem um ao outro no lugar.
  if (f < 1) gr_tom(m, x + dw, r.y + (r.h - m.h) * .5f, cor, a * (1 - f));
  if (f > 0) gr_tom(n, x + dw, r.y + (r.h - n.h) * .5f, cor, a * f);
}

// Ajusta somente os botões que excedem a coluna, inclusive em idiomas longos.
// `fila` separa as duas fileiras que podem estar na mesma pagina.
static void gr_acoes(int fila, const GrAcao *b, int n, float x, float y, float w, float a) {
  static MovFoco mov[2];
  int emFoco = -1;
  for (int i = 0; i < n; ++i) if (gr_acao_foco(b[i])) emFoco = i;
  movfoco_passo(&mov[fila], emFoco, 0, anim_dt_quadro);
  if (emFoco >= 0) mov[fila].toqueEsc = foco_vivo_toque(&mov[fila], emFoco, 1);
  float larg[3], limite[3], total = (n - 1) * MODAL21_BOTAO_GAP;
  for (int i = 0; i < n; ++i) {
    larg[i] = gr_botao_w(b[i]);
    total += larg[i];
  }
  if (total > w) modal21_botoes_dividir(w, n, larg, limite);
  for (int i = 0; i < n; ++i) {
    GfxRect r = {x, y, total > w ? limite[i] : larg[i], MODAL21_BOTAO_H};
    GfxTransforma t = movfoco_ini(r, movfoco_pose_faixa(&mov[fila], i, MOVF_BOTAO, 0, n - 1));
    gr_ceder(i == emFoco);
    gr_botao(b[i], r, a);
    movfoco_fim(t);
    x += r.w + MODAL21_BOTAO_GAP;
  }
}

static void desenhar_poster(GfxRect r, const GrupoCarta *c, float raio, float a) {
  GLuint tex = c->poster[0] ? tex_obter_larg(c->poster, r.w) : 0;
  if (r.w >= NV_GR_ALTERNATIVA_W && !gfx_efeitos_minimos())
    gfx_sombra_caixa(r, raio, 0, NV_SP_IN_BADGE, NV_SP_BLOCKS, gr_alpha(NV_C_FLOW00_SHADOW, a));
  if (tex) {
    gfx_arte_cover(r, tex, tex_aspecto(c->poster), raio, 0, a);
  } else {
    gr_tok(r, raio / r.h, NV_C_SOLID_INFO, a);
    float ic = fminf(NV_SP_COLUMNS, r.w * .5f);
    gr_icone("aj_film", r.x + (r.w - ic) * .5f, r.y + r.h * .4f, ic, NV_C_GLASS_FG_66, a);
    if (r.w >= NV_GR_ALTERNATIVA_W)
      txt_bloco_centro_bruto(TXT_VOD_16M, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                             r.x + NV_SP_IN_BADGE, r.y + r.h * .55f, r.w - 2 * NV_SP_IN_BADGE,
                             NV_SP_BLOCKS, a, 2);
  }
}

static int gr_vencedor(const GrupoMotor *m) {
  return !m->semMatch && m->vencedorIdx >= 0 && m->vencedorIdx < m->nPilha;
}

static void desenhar_wash(const GrupoMotor *m, GrupoFase fase, float a) {
  if (fase == GR_MATCH && gr_vencedor(m)) {
    const GrupoCarta *c = &m->pilha[m->vencedorIdx];
    const char *arte = c->backdrop[0] ? c->backdrop : c->poster;
    GLuint tex = *arte ? tex_obter_hero(arte) : 0;
    if (tex) {
      // vKuEu. Somente a arte do vencedor ocupa a tela, nos dois materiais.
      GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
      static const float pos[] = {0, .5f, 1};
      const unsigned cor[] = {
        gr_alpha(NV_C_BG, a * GFX_TOK_A(NV_GR_RESULTADO_A_TOPO)),
        gr_alpha(NV_C_BG, a * GFX_TOK_A(NV_GR_RESULTADO_A_MEIO)),
        gr_alpha(NV_C_BG, a * GFX_TOK_A(NV_GR_RESULTADO_A_BASE))
      };
      gfx_arte_cover(tela, tex, tex_aspecto(arte), 0, 0, a);
      gfx_degrade(tela, 0, 1, 3, pos, cor);
      return;
    }
  }
  f07_social_fundo(a);
}

static void desenhar_cabecalho(const GrupoMotor *m, GrupoFase fase, float x, float a) {
  const char *etapas[] = {i18n("1 · Montar"), i18n("2 · Votar"), i18n("3 · Resultado")};
  const int ativo = fase == GR_MONTANDO ? 0 : (fase == GR_VOTANDO ? 1 : 2);
  const char *titulo = NULL;
  if (fase == GR_MONTANDO) titulo = i18n("Montar rodada");
  else if (fase == GR_VOTANDO) titulo = i18n("Votação ao vivo");
  else if (fase == GR_DESEMPATE) titulo = i18n("Desempate");
  else if (!gr_vencedor(m)) titulo = i18n("Resultado");
  gr_linha(TXT_VOD_40B, titulo, x, NV_GR_TITULO_CY, NV_TELA_W - 2 * x, NV_C_GLASS_FG, a, 0);
  for (int i = 0; i < 3; ++i) {
    float w = gr_medir(TXT_VOD_16M, etapas[i]) + 2 * NV_SP_ITEMS;
    GfxRect p = {x, NV_GR_ETAPAS_Y, w, NV_SP_COLUMNS};
    if (i == ativo)
      gr_tok(p, .5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
    gr_linha(TXT_VOD_16M, etapas[i], p.x, p.y + p.h * .5f, p.w,
             i == ativo ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, a, 1);
    x += w + NV_SP_IN_BADGE;
  }
}

static void gr_avatar(GfxRect r, const GrupoMembro *mb, int i, float a) {
  static const unsigned cores[] = {NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
                                    NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6};
  if (mb->avatar[0]) {
    svd_avatar(r, mb->avatar, mb->nome, mb->id, a);
    return;
  }
  unsigned cor = cores[i % (sizeof cores / sizeof cores[0])];
  static const float pos[] = {0, 1};
  const unsigned tons[] = {gr_alpha(cor, a), gr_alpha(cor, a * .55f)};
  gfx_degrade(r, r.h * .5f, 0, 2, pos, tons);
  char ini[5] = {0};
  size_t n = 1;
  while (n < sizeof ini - 1 && ((unsigned char)mb->nome[n] & 0xc0) == 0x80) ++n;
  memcpy(ini, mb->nome, n);
  if (ini[0] >= 'a' && ini[0] <= 'z') ini[0] -= 'a' - 'A';
  gr_linha(TXT_VOD_14B, ini, r.x, r.y + r.h * .5f, r.w, NV_C_GLASS_FG, a, 1);
}

static void gr_membros(const GrupoMotor *m, float x, float y, float w, float passo, int votando, float a) {
  for (int i = 0; i < m->nMembros; ++i) {
    const GrupoMembro *mb = &m->membros[i];
    const int online = mb->eu || mb->online;
    const float tx = x + NV_GR_PESSOA_D + NV_GR_PESSOA_GAP;
    const float largura = x + w - tx;
    char progresso[64];
    const char *status;
    if (votando) {
      int pos = mb->eu && m->cartaAtual < m->nPilha ? m->cartaAtual + 1 : mb->pos;
      snprintf(progresso, sizeof progresso, i18n("%d de %d"), pos, m->nPilha);
      status = mb->pronto ? i18n("Pronto") : progresso;
    } else if (mb->eu) status = !m->conectado && m->nMembros == 1 ? i18n("Só você") : i18n("Na TV");
    else status = online ? i18n("Na sala") : i18n("Offline");
    gr_avatar((GfxRect){x, y, NV_GR_PESSOA_D, NV_GR_PESSOA_D}, mb, i, a);
    gr_linha(TXT_VOD_22M, mb->nome[0] ? mb->nome : i18n("Colega"), tx,
             y + NV_GR_PESSOA_GAP, largura, NV_C_GLASS_FG, a, 0);
    gr_tok((GfxRect){tx, y + NV_GR_PAINEL_PAD + 2, NV_SP_IN_BADGE, NV_SP_IN_BADGE}, .5f,
           online ? NV_C_STATUS_GREEN : NV_C_GLASS_FG_45, a);
    gr_linha(TXT_VOD_16M, status, tx + NV_GR_PESSOA_GAP, y + NV_GR_PESSOA_D - NV_SP_FLOW00_CAPTION,
             largura - NV_GR_PESSOA_GAP, NV_C_GLASS_FG_66, a, 0);
    y += passo;
  }
}

static void gr_painel_montagem(const GrupoMotor *m, float x, float a) {
  // S-25 não repete o status da sala atrás da folha. S-36 não exibe
  // um QR ou código para uma sala que não está conectada.
  const int aoVivo = G.aberta ? m->conectado : G.salaAoSair;
  const float statusH = aoVivo && !G.modalSugerir && !G.folha.v ? NV_GR_STATUS_H : 0;
  const float conteudo = aoVivo ? NV_GR_QR + statusH : NV_GR_PESSOA_D + NV_SP_ICON_LABEL;
  const float pad = NV_GR_PAINEL_PAD, w = NV_GR_PAINEL_W - 2 * pad;
  float y = NV_GR_CONTEUDO_Y + pad;
  float membrosY = y + conteudo + NV_GR_MEMBROS_GAP;
  float passo = NV_GR_PESSOA_LINHA;
  if (m->nMembros > 1)
    passo = fminf(passo, (NV_TELA_H - NV_SP_TV_SAFE - NV_GR_PESSOA_D - NV_SP_COLUMNS - membrosY) /
                          (m->nMembros - 1));
  float fim = membrosY + fmaxf(0, m->nMembros - 1) * passo + NV_GR_PESSOA_D + NV_SP_COLUMNS;
  gr_painel((GfxRect){x, NV_GR_CONTEUDO_Y, NV_GR_PAINEL_W, fim - NV_GR_CONTEUDO_Y}, a);
  x += pad;
  if (aoVivo) {
    if (statusH > 0) {
      gr_tok((GfxRect){x, y + NV_SP_ICON_LABEL, NV_SP_FLOW00_CAPTION, NV_SP_FLOW00_CAPTION},
             .5f, NV_C_STATUS_GREEN, a);
      gr_linha(TXT_VOD_16M, i18n("Sala ao vivo pronta"), x + NV_SP_FLOW00_CAPTION + NV_SP_IN_BADGE,
               y + NV_SP_FLOW00_CAPTION, w - NV_SP_BLOCKS, NV_C_GLASS_FG_88, a, 0);
    }
    y += statusH;
    GfxRect qr = {x, y, NV_GR_QR, NV_GR_QR};
    float rec = NV_GR_QR_RECUO;
    if (G.qrTex) {
      gr_tok(qr, NV_R_TILE / qr.h, NV_C_QR_PAPER, a);
      gfx_rect((GfxRect){x + rec, y + rec, qr.w - 2 * rec, qr.h - 2 * rec}, G.qrTex, GFX_SNAP,
               0, 0, 0, 0, 1, 1, 1, a);
    }
    char codigo[GR_CODIGO_MAX + 1];
    if (strlen(m->codigo) == 6)
      snprintf(codigo, sizeof codigo, "%.3s %.3s", m->codigo, m->codigo + 3);
    else snprintf(codigo, sizeof codigo, "%s", m->codigo);
    float tx = G.qrTex ? x + qr.w + NV_SP_BLOCKS : x, cy = y + qr.h * .5f;
    float tw = x + w - tx;
    gr_linha(TXT_VOD_16M, i18n("Entrar pelo celular"), tx, cy - NV_SP_COLUMNS, tw,
             NV_C_GLASS_FG_66, a, 0);
    gr_linha(TXT_VOD_40B, codigo, tx, cy, tw, NV_C_GLASS_FG, a, 0);
    txt_bloco_corta_bruto(TXT_VOD_16M, i18n("Votos secretos, junto com a TV."),
                          GFX_TOK_BYTES(NV_C_GLASS_FG), tx, cy + NV_SP_FLOW00_TRACKER, tw,
                          NV_SP_FLOW00_COMPACT, a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  } else {
    const float avanco = NV_SP_BLOCKS + MODAL21_BOTAO_ICONE_GAP;
    gr_icone("aj_tv", x, y + NV_GR_PESSOA_GAP, NV_SP_BLOCKS, NV_C_GLASS_FG, a);
    gr_linha(TXT_VOD_22M, i18n("Modo local nesta TV"), x + avanco, y + NV_GR_PESSOA_GAP,
             w - avanco, NV_C_GLASS_FG, a, 0);
    gr_linha(TXT_VOD_16M, i18n("Sem sala ao vivo. Os votos são dados aqui, um de cada vez."),
             x, y + NV_SP_FLOW00_PANEL, w, NV_C_GLASS_FG_66, a, 0);
  }
  gr_linha(TXT_VOD_22M, i18n("Quem está na rodada"), x, membrosY - NV_SP_COLUMNS - 2,
           w, NV_C_GLASS_FG, a, 0);
  gr_membros(m, x, membrosY, w, passo, 0, a);
}

static void gr_filtros(const GrupoMotor *m, float x, float largura, float a) {
  const char *rotulos[] = {i18n("Tipo"), i18n("Duração"), i18n("Clima")};
  const char *opcoes[][5] = {
    {i18n("Todos"), i18n("Filmes"), i18n("Séries")},
    {i18n("Qualquer"), i18n("Até 2h"), i18n("Maratona")},
    {i18n("Qualquer clima"), i18n("Para pensar"), i18n("Épico"), i18n("Tenso"), i18n("Leve")}
  };
  const unsigned climas[] = {GR_CLIMA_QUALQUER, GR_CLIMA_PENSAR, GR_CLIMA_EPICO, GR_CLIMA_TENSO, GR_CLIMA_LEVE};
  for (int zona = Z_MONT_TIPO; zona <= Z_MONT_CLIMA; ++zona) {
    int n = zona == Z_MONT_CLIMA ? 5 : 3;
    float y = NV_GR_CONTEUDO_Y + zona * (NV_SP_TV_SAFE + NV_SP_BUTTONS);
    float fx = x + NV_GR_LABEL_W;
    float larg[5], limite[5], total = (n - 1) * NV_SP_BUTTONS;
    gr_linha(TXT_VOD_16M, rotulos[zona], x, y + NV_SP_TV_SAFE * .5f,
             NV_GR_LABEL_W - NV_SP_BUTTONS, NV_C_GLASS_FG_66, a, 0);
    for (int i = 0; i < n; i++) {
      larg[i] = gr_medir(TXT_VOD_22M, opcoes[zona][i]) + NV_SP_FLOW00_QR_ROW;
      total += larg[i];
    }
    if (total > largura - NV_GR_LABEL_W)
      modal21_botoes_dividir(largura - NV_GR_LABEL_W, n, larg, limite);
    for (int i = 0; i < n; i++) {
      int sel = zona == Z_MONT_TIPO ? m->filtro.tipo == i : zona == Z_MONT_DUR ? m->filtro.dur == i :
                (i ? !!(m->filtro.climas & climas[i]) : !m->filtro.climas);
      float w = total > largura - NV_GR_LABEL_W ? limite[i] : larg[i];
      GfxRect r = {fx, y, w, NV_SP_TV_SAFE};
      GfxTransforma t = gr_item_ini(r, zona, i, gr_focado(zona, i), fminf(NV_FOCUS_SCALE, 1 + 2 * NV_SP_BUTTONS / w));
      unsigned tinta = gr_pilula(r, gr_foco(zona, i), sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_88, sel, a);
      registrar_foco_mouse(r, zona, i);
      TxtLinha l = txt_linha_corta_bruta(TXT_VOD_22M, opcoes[zona][i], 255, 255, 255, 255,
                                         w - 2 * NV_SP_IN_BADGE);
      gr_tom(l, fx + (w - l.w) * .5f, y + (r.h - l.h) * .5f, tinta, a);
      gfx_transforma_por(t);
      fx += w + NV_SP_BUTTONS;
    }
  }
}

static int gr_tem_sugestao(const GrupoMotor *m) {
  return m->nSugestoes > 0 && m->nPool < GR_MAX_CARTAS;
}

static void desenhar_montando(const GrupoMotor *m, float mar, float a) {
  float dir = NV_TELA_W - mar - NV_GR_PAINEL_W;
  float w = dir - mar - NV_SP_BLOCKS;
  gr_filtros(m, mar, w, a);
  gr_painel_montagem(m, dir, a);

  char contagem[80];
  snprintf(contagem, sizeof contagem, m->nPilha == 1 ? i18n("%d título na pilha") :
           i18n("%d títulos na pilha"), m->nPilha);
  gr_linha(TXT_VOD_28B, contagem, mar, NV_GR_PILHA_CY, w, NV_C_GLASS_FG, a, 0);

  if (!m->nPilha) {
    GfxRect vazio = {mar, NV_GR_PILHA_Y, w, NV_GR_CARTAZ_W * 2};
    gr_painel(vazio, a);
    gr_icone("aj_funnel", mar + (w - NV_SP_TV_SAFE) * .5f, vazio.y + NV_SP_TV_SAFE,
             NV_SP_TV_SAFE, NV_C_GLASS_FG_66, a);
    gr_linha(TXT_VOD_28B, i18n("Nenhum título combina com estes filtros"), mar,
             vazio.y + NV_GR_SUGESTAO_H, w, NV_C_GLASS_FG, a, 1);
    txt_bloco_centro_bruto(TXT_VOD_21R, i18n("Afrouxe os filtros acima ou sugira um título para a noite."),
                           GFX_TOK_BYTES(NV_C_GLASS_FG), mar + NV_SP_BLOCKS, vazio.y + vazio.h * .5f,
                           w - 2 * NV_SP_BLOCKS, NV_GR_LINHA, a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  } else {
    int n = m->nPilha < NV_GR_PILHA_VIS ? m->nPilha : NV_GR_PILHA_VIS;
    if (G.zona == Z_MONT_PILHA && G.idx < G.pilhaDesl) G.pilhaDesl = G.idx;
    if (G.zona == Z_MONT_PILHA && G.idx >= G.pilhaDesl + n) G.pilhaDesl = G.idx - n + 1;
    if (G.pilhaDesl > m->nPilha - n) G.pilhaDesl = m->nPilha - n;
    float cw = fminf(NV_GR_CARTAZ_W, (w - (n - 1) * NV_SP_ITEMS) / n);
    if (G.pilhaX > m->nPilha - n) G.pilhaX = m->nPilha - n;
    const float pagina = a;
    for (int item = (int)G.pilhaX; item < m->nPilha && item <= G.pilhaX + n; ++item) {
      const GrupoCarta *c = &m->pilha[item];
      const float i = item - G.pilhaX;
      // Quem entra ou sai pela borda apaga antes de tocar no painel ao lado.
      a = pagina * anim_clamp(1 - 2 * fmaxf(-i, i - (n - 1)), 0, 1);
      if (a <= 0) continue;
      GfxRect r = {mar + i * (cw + NV_SP_ITEMS), NV_GR_PILHA_Y, cw, cw * 1.5f};
      GfxRect alvo = {r.x - NV_SP_IN_BADGE, r.y - NV_SP_IN_BADGE,
                      r.w + NV_SP_ITEMS, r.h + NV_GR_VOTOS_LINHA + NV_SP_ITEMS};
      registrar_foco_mouse(alvo, Z_MONT_PILHA, item);
      const float f = gr_foco(Z_MONT_PILHA, item);
      if (f > 0)
        gr_linha(TXT_VOD_22M, c->titulo, mar, alvo.y + alvo.h + NV_SP_BLOCKS, w, NV_C_GLASS_FG,
                 pagina * gr_revela(f), 0);
      GfxTransforma t = gr_item_ini(alvo, Z_MONT_PILHA, item, gr_focado(Z_MONT_PILHA, item), NV_FOCUS_SCALE);
      if (f > 0) {
        gfx_sombra_caixa(alvo, NV_R_TILE, 0, NV_SP_IN_BADGE, NV_SP_BLOCKS, gr_alpha(NV_C_VEU_TELA_SOLIDO, a * f));
        gr_tok(alvo, NV_R_TILE / alvo.h, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, a * f);
      }
      desenhar_poster(r, c, NV_R_COMPACT, a);
      if (c->extra) {
        GfxRect selo = {r.x + NV_SP_IN_BADGE, r.y + NV_SP_IN_BADGE, cw - 2 * NV_SP_IN_BADGE, NV_SP_BLOCKS};
        gr_tok(selo, .5f, NV_C_SOLID_SEG_ON, a);
        gr_linha(TXT_VOD_16M, i18n("Extra"), selo.x, selo.y + selo.h * .5f,
                 selo.w, NV_C_GLASS_FG, a, 1);
      }
      char meta[64];
      if (c->ano > 0)
        snprintf(meta, sizeof meta, "%d%s%s", c->ano, c->durLabel[0] ? " · " : "", c->durLabel);
      else snprintf(meta, sizeof meta, "%s", c->durLabel);
      gr_linha(TXT_VOD_22M, c->titulo, r.x, r.y + r.h + NV_TXT_BODY_L_SIZE, cw, NV_C_GLASS_FG, a, 0);
      gr_linha(TXT_VOD_16M, meta, r.x, r.y + r.h + NV_TXT_HERO_SIZE, cw, NV_C_GLASS_FG_66, a, 0);
      gfx_transforma_por(t);
    }
    a = pagina;
  }
  const GrAcao botoes[] = {
    {i18n("Abrir votação"), "aj_play", Z_MONT_ACOES, 0, !m->nPilha, 0},
    {i18n("Sugerir título"), "aj_plus", Z_MONT_ACOES, 1, !gr_tem_sugestao(m), 0},
    {i18n("Limpar filtros"), "aj_rotate-ccw", Z_MONT_ACOES, 2, 0, 0}
  };
  gr_acoes(0, botoes, 3, mar, NV_GR_ACOES_Y, w, a);
}

static int gr_na_pilha(const GrupoMotor *m, int item) {
  if (item < 0 || item >= m->nSugestoes) return 0;
  for (int j = 0; j < m->nPilha; ++j)
    if (!strcmp(m->pilha[j].imdb, m->sugestoes[item].imdb)) return 1;
  return 0;
}

static void gr_fechar_sugestao(int idx) {
  G.modalSugerir = 0;
  if (grupo_motor()->fase == GR_MATCH) {
    G.zona = Z_MATCH_ACOES;
    G.idx = 2;
  } else {
    G.zona = Z_MONT_ACOES;
    G.idx = idx;
  }
  f07_folha_ir(&G.folha, 0, ajustes_animacoes_reduzidas_usuario());
}

static void gr_voltar_folha(int a, int b) {
  (void)a;
  (void)b;
  if (G.modalSugerir) gr_fechar_sugestao(1);
}

static GfxRect gr_alvo_folha(GfxRect r, GfxRect mod, float fator) {
  float cx = mod.x + mod.w * .5f, cy = mod.y + mod.h * .5f;
  return (GfxRect){cx + (r.x - cx) * fator, cy + (r.y - cy) * fator, r.w * fator, r.h * fator};
}

static void desenhar_modal_sugerir(const GrupoMotor *m, float pagina) {
  const float v = G.folha.v;
  float a = pagina * v;
  int vidro = ajustes_vidro();
  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  const float passo = NV_GR_SUGESTAO_H + NV_SP_ICON_LABEL;
  int total = m->nSugestoes + (G.aceitaIdx >= 0);
  int n = total < NV_GR_SUGESTOES_VIS ? total : NV_GR_SUGESTOES_VIS;
  if (n < 1) n = 1;
  GfxRect mod = {(tela.w - NV_GR_FOLHA_W) * .5f, NV_GR_FOLHA_Y, NV_GR_FOLHA_W,
                 NV_GR_FOLHA_TOPO + n * passo - NV_SP_ICON_LABEL + NV_SP_TV_SAFE};
  float x = mod.x + NV_SP_TV_SAFE, w = mod.w - 2 * NV_SP_TV_SAFE;
  // T1 captura no OK, inclusive quando v ainda é zero. Enquanto a folha
  // está aberta, o cache detecta troca de arte e de rolagem. Na saída,
  // voltar o foco ao botão de origem não pede outra passagem de blur.
  int fosco = vidro && !gfx_efeitos_leves() && !gfx_efeitos_minimos();
  if (G.modalSugerir || G.folhaContexto != gfx_ctx_geracao()) {
    G.folhaContexto = gfx_ctx_geracao();
    G.folhaBlur = fosco ? gfx_modal_blur_obter() : 0;
  }
  GLuint blur = fosco ? G.folhaBlur : 0;
  gr_tok(tela, 0, vidro ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a);
  int animar = !G.folha.red && (v < 1 || G.folhaForma != 1) && !gfx_transformado();
  float escala = animar ? f07_folha_escala(G.folhaForma) : 1;
  if (G.modalSugerir) {
    GfxRect area = gr_alvo_folha(mod, mod, escala);
    ponteiro_camada();
    ponteiro_alvo(tela.x, tela.y, tela.w, tela.h, NULL, gr_voltar_folha, 0, 0);
    ponteiro_alvo(area.x, area.y, area.w, area.h, NULL, NULL, 0, 0);
  }

  if (animar) gfx_transformar(mod.x + mod.w * .5f, mod.y + mod.h * .5f, escala, 0, 0);
  gfx_sombra_caixa(mod, NV_R_ISLAND, 0, NV_SP_BLOCKS, NV_SP_FLOW00_IME, gr_alpha(NV_C_VEU_MOMENTO_VIDRO, a));
  const float raio = NV_R_ISLAND / mod.h;
  if (blur) {
    // A captura é um FBO. O material de vidro usa a origem correta do
    // framebuffer e respeita a opacidade de vidro definida pelo perfil.
    gfx_vidro_cobrir();
    GLuint ant = gfx_vidro_fonte_fixa(blur);
    gfx_material_tv(mod, raio, GFX_MAT_MODAL, a);
    gfx_vidro_fonte_fixa(ant);
    gr_tok(mod, raio, NV_C_VEU_TELA_VIDRO, a);
    gr_tok(mod, raio, NV_C_GLASS_MODAL, a * .5f);
  } else gr_tok(mod, raio, vidro ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID, a);
  if (vidro)
    gfx_brilho_topo(mod, raio, NV_SP_FLOW00_HAIRLINE / mod.h, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT),
                    a * GFX_TOK_A(NV_C_GLASS_HIGHLIGHT));

  gr_linha(TXT_VOD_28B, i18n("Sugerir título"), x, mod.y + NV_SP_FLOW00_IME, w, NV_C_GLASS_FG, a, 0);
  gr_linha(TXT_VOD_16M, i18n("Escolha um título extra para entrar na pilha da rodada"),
           x, mod.y + 2 * NV_SP_TV_SAFE, w, NV_C_GLASS_FG_66, a, 0);
  if (G.modalIdx > total) G.modalIdx = total;
  if (G.modalIdx < G.modalDesl) G.modalDesl = G.modalIdx;
  if (G.modalIdx >= G.modalDesl + n) G.modalDesl = G.modalIdx - n + 1;
  const float folhaA = a;
  for (int i = (int)G.folhaX; i <= G.folhaX + n && i <= total; ++i) {
    const float pos = i - G.folhaX;
    // A linha que cruza a borda apaga antes de sair do miolo da folha.
    const float borda = anim_clamp(1 - 2 * fmaxf(-pos, pos - (n - 1)), 0, 1);
    a = folhaA * borda;
    if (borda <= 0) continue;
    GfxRect linha = {x, mod.y + NV_GR_FOLHA_TOPO + pos * passo, w, NV_GR_SUGESTAO_H};
    static const char focoFolha;
    const float f = foco_vivo(&focoFolha, i, G.modalSugerir && G.modalIdx == i);
    int indice = G.aceitaIdx >= 0 && i > G.aceitaIdx ? i - 1 : i;
    int inativo = i != G.aceitaIdx && gr_na_pilha(m, indice);
    if (G.modalSugerir && !inativo)
      registrar_foco_mouse(gr_alvo_folha(linha, mod, escala), Z_MODAL_SUG, i);
    // A linha em foco recebe o gesto no mesmo quadro do OK.
    // Linha larga nao cresce: acende e afunda no OK.
    GfxTransforma t = gfx_item_ini(linha, foco_vivo_escala(&focoFolha, i, G.modalSugerir && G.modalIdx == i, 1.f));
    gr_ceder(G.modalSugerir && G.modalIdx == i);
    float itemA = anim_mistura(inativo ? a * GFX_TOK_A(NV_C_GLASS_FG_45) : a, pagina * borda, f);
    if (f > 0) {
      gfx_sombra_caixa(linha, NV_R_TILE, 0, NV_SP_IN_BADGE, NV_SP_BLOCKS, gr_alpha(NV_C_VEU_TELA_SOLIDO, itemA * f));
      // No primeiro quadro a folha ainda é transparente. O foco começa
      // com a superfície opaca da linha e acompanha a entrada do vidro.
      F07Cor foco = f07_cor_tok(NV_C_SOLID_ROW_FOCUS);
      if (vidro) foco = f07_cor_lerp_premul(foco, f07_cor_tok(NV_C_GLASS_ROW_FOCUS), v);
      gfx_cor(linha, NV_R_TILE / linha.h, foco.r, foco.g, foco.b, foco.a * itemA * f);
      if (vidro)
        gfx_brilho_topo(linha, NV_R_TILE / linha.h, NV_SP_FLOW00_HAIRLINE / linha.h, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT),
                        itemA * f * GFX_TOK_A(NV_C_GLASS_HIGHLIGHT));
    }
    float cy = linha.y + linha.h * .5f;
    if (i == total) {
      gr_linha(TXT_VOD_22M, i18n("Fechar"), x, cy, w, NV_C_GLASS_FG, itemA, 1);
      gfx_transforma_por(t);
      break;
    }
    const GrupoCarta *s = i == G.aceitaIdx ? &G.aceita : &m->sugestoes[indice];
    GfxRect mini = {x + NV_SP_BLOCKS, linha.y + NV_SP_BUTTONS, NV_GR_SUGESTAO_W, NV_GR_SUGESTAO_W * 1.5f};
    desenhar_poster(mini, s, NV_R_COMPACT, itemA);
    float tx = mini.x + mini.w + NV_SP_ITEMS;
    float tw = x + w - tx - NV_SP_BLOCKS;
    char meta[128];
    if (inativo) snprintf(meta, sizeof meta, "%s", i18n("Já na pilha"));
    else if (s->ano > 0) snprintf(meta, sizeof meta, "%s · %d%s%s", i18n("Sua fila"), s->ano,
                                  s->durLabel[0] ? " · " : "", s->durLabel);
    else snprintf(meta, sizeof meta, "%s%s%s", i18n("Sua fila"), s->durLabel[0] ? " · " : "", s->durLabel);
    TxtLinha nome = txt_linha_corta_bruta(TXT_VOD_22M, s->titulo, 255, 255, 255, 255, tw);
    gr_tom(nome, tx, cy - NV_SP_FLOW00_CAPTION - nome.h * .5f,
           gr_meio(NV_C_GLASS_FG_88, NV_C_GLASS_FG, f), itemA);
    gr_linha(TXT_VOD_16M, meta, tx, cy + NV_SP_ITEMS, tw, NV_C_GLASS_FG_66, itemA, 0);
    gfx_transforma_por(t);
  }
  if (animar) gfx_sem_transformar();
}

static const char *gr_voto(int voto) {
  if (voto == GR_VOTO_SUPER) return i18n("Super");
  if (voto == GR_VOTO_TOPO) return i18n("Topo");
  if (voto == GR_VOTO_PASSO) return i18n("Passar");
  return i18n("Na fila");
}

// O detalhe da fila continua acessível ao descer até as ações adicionais.
static void gr_fila(const GrupoMotor *m, float x, float y, float w, float a) {
  gr_linha(TXT_VOD_22M, i18n("Sua fila"), x, y, w, NV_C_GLASS_FG, a, 0);
  int inicio = m->cartaAtual > 4 ? m->cartaAtual - 4 : 0;
  for (int i = inicio; i < m->nPilha; ++i) {
    y += NV_SP_COLUMNS;
    if (y + NV_SP_BLOCKS >= NV_GR_RODAPE_Y) break;
    int voto = m->pilha[i].meuVoto;
    const char *texto = gr_voto(voto);
    if (i == m->cartaAtual)
      gr_tok((GfxRect){x, y - NV_SP_ITEMS, w, 2 * NV_SP_ITEMS}, .5f,
             ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
    gr_linha(TXT_VOD_16M, m->pilha[i].titulo, x + NV_SP_ITEMS, y,
             w * .65f - NV_SP_ITEMS, NV_C_GLASS_FG, a, 0);
    gr_linha(TXT_VOD_16M, texto, x + w * .65f, y, w * .35f - NV_SP_ITEMS, NV_C_GLASS_FG_66, a, 0);
  }
}

// O texto da carta em votação; devolve a altura da sinopse.
static float gr_carta_texto(const GrupoMotor *m, int i, float x, float topo, float w, float a) {
  const GrupoCarta *c = &m->pilha[i];
  char cont[64], ano[24] = {0}, meta[512] = {0};
  snprintf(cont, sizeof cont, i18n("Carta %d de %d"), i + 1, m->nPilha);
  gr_linha(TXT_VOD_16M, cont, x, topo + NV_SP_FLOW00_CAPTION, w, NV_C_GLASS_FG_66, a, 0);
  gr_linha(TXT_VOD_40B, c->titulo, x, topo + MODAL21_BOTAO_H, w, NV_C_GLASS_FG, a, 0);
  if (c->ano > 0) snprintf(ano, sizeof ano, "%d", c->ano);
  const char *campos[] = {ano, c->durLabel, c->generos, c->motivo, c->notaStr};
  for (size_t k = 0; k < sizeof campos / sizeof campos[0]; ++k) {
    if (!*campos[k]) continue;
    size_t n = strlen(meta);
    snprintf(meta + n, sizeof meta - n, "%s%s", n ? " · " : "", campos[k]);
  }
  gr_linha(TXT_VOD_16M, meta, x, topo + NV_GR_MARGEM + NV_SP_FLOW00_MODE,
           w, NV_C_GLASS_FG_66, a, 0);
  return gr_bloco(c->pitch, x, topo + NV_GR_SUGESTAO_H + NV_SP_ICON_LABEL, w, a, 5);
}

static void desenhar_votando(const GrupoMotor *m, float mar, float a) {
  float dir = NV_TELA_W - mar - NV_GR_VOTOS_W;
  float topo = NV_GR_CONTEUDO_Y, pad = NV_SP_FLOW00_ROW;
  float h = NV_GR_VOTO_PAINEL_H + m->nMembros * NV_GR_VOTOS_LINHA;
  gr_painel((GfxRect){dir, topo, NV_GR_VOTOS_W, h}, a);
  gr_linha(TXT_VOD_22M, i18n("Votos em segredo"), dir + pad, topo + NV_SP_COLUMNS,
           NV_GR_VOTOS_W - 2 * pad, NV_C_GLASS_FG, a, 0);
  gr_membros(m, dir + pad, topo + NV_GR_VOTO_MEMBROS_Y,
             NV_GR_VOTOS_W - 2 * pad, NV_GR_VOTOS_LINHA, 1, a);

  if (m->cartaAtual < 0 || m->cartaAtual >= m->nPilha) {
    float w = dir - mar - NV_SP_TV_SAFE;
    gr_linha(TXT_VOD_28B, i18n("Suas escolhas estão fechadas!"), mar, NV_GR_RESULTADO_Y, w,
             NV_C_GLASS_FG, a, 0);
    gr_bloco(i18n("Aguardando os colegas terminarem para revelar os votos."), mar,
             NV_GR_RESULTADO_Y + NV_SP_COLUMNS, w, a, 3);
    const GrAcao fim[] = {
      {i18n("Fechar e revelar agora"), "aj_circle-check", Z_VOT_ACOES, 0, 0, 0},
      {i18n("Voltar última carta"), "aj_undo-2", Z_VOT_ACOES, 1, 0, 0}
    };
    gr_acoes(0, fim, 2, mar, NV_GR_VOTO_Y, w, a);
    gr_fila(m, mar, NV_GR_VOTO_Y + NV_GR_SUGESTAO_H, w, a);
    return;
  }

  const int super = grupo_motor_super_disponivel(m);
  GfxRect poster = {mar, topo, NV_GR_VOTO_W, NV_GR_VOTO_W * 1.5f};
  float x = poster.x + poster.w + NV_SP_TV_SAFE;
  float w = fminf(dir - NV_SP_TV_SAFE - x, NV_GR_VOTO_TEXTO);
  // A carta que saiu fica por baixo até a nova cobrir; o texto dela sai antes.
  const int trocando = G.cartaT < 1 && G.cartaSai >= 0 && G.cartaSai < m->nPilha;
  if (trocando) {
    desenhar_poster(poster, &m->pilha[G.cartaSai], NV_R_TILE, a);
    gr_carta_texto(m, G.cartaSai, x, topo, w, a * anim_clamp(1 - G.cartaT / .4f, 0, 1));
  }
  desenhar_poster(poster, &m->pilha[m->cartaAtual], NV_R_TILE, trocando ? a * G.cartaT : a);
  // O texto novo chega subindo, depois que o antigo saiu.
  const float seg = (G.cartaT - .3f) * NV_MOTION_SETTINGS_SCENE_MS / 1000.f;
  const float sobe = trocando && !anim_politica_reduzida ? NV_MOTION_TEXT_DY * (1 - anim_curva_mola(seg > 0 ? seg : 0, NV_MOTION_TEXT_W)) : 0;
  float usado = gr_carta_texto(m, m->cartaAtual, x, topo + sobe, w,
                               trocando ? a * anim_clamp((G.cartaT - .3f) / .7f, 0, 1) : a);
  float y = fmaxf(NV_GR_VOTO_Y, topo + NV_GR_SUGESTAO_H + NV_SP_ICON_LABEL + usado + NV_GR_PAINEL_PAD);
  if (G.votoY <= 0) G.votoY = y;
  y = G.votoY = anim_mola2_reduzida(&G.votoVel, G.votoY, y, anim_dt_quadro, NV_MOLA2_SCROLL,
                                    anim_politica_reduzida || anim_dt_quadro <= 0);
  const GrAcao votos[] = {
    {i18n("Super"), "aj_sparkles", Z_VOT_ACOES, 1, !super, 0},
    {i18n("Topo"), "aj_thumbs-up", Z_VOT_ACOES, 2, 0, 0},
    {i18n("Passar"), "aj_x", Z_VOT_ACOES, 0, 0, 0}
  };
  if (super) gr_acoes(0, votos, 3, x, y, w, a);
  else {
    const GrAcao restantes[] = {votos[2], votos[1]};
    gr_acoes(0, restantes, 2, x, y, w, a);
  }
  char sigilo[512];
  snprintf(sigilo, sizeof sigilo, "%s · %s", super ? i18n("Super-voto disponível") : i18n("Super-voto usado"),
           i18n("Ninguém vê as preferências antes da rodada fechar."));
  txt_bloco_corta_bruto(TXT_VOD_16M, sigilo, GFX_TOK_BYTES(NV_C_GLASS_FG), x,
                        y + MODAL21_BOTAO_H + NV_SP_BUTTONS, w, NV_SP_FLOW00_COMPACT,
                        a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  int extras = G.zona == Z_VOT_EXTRA || G.idx == 3 || ponteiro_mouse();
  static const char focoExtras;
  const float vis = foco_vivo(&focoExtras, 0, extras);
  if (vis > 0) gr_fila(m, x, y + MODAL21_BOTAO_H + NV_GR_MARGEM, w, a * vis);
  const GrAcao rodape[] = {
    {i18n("Voltar última carta"), "aj_undo-2", Z_VOT_ACOES, 3, 0, 0},
    {i18n("Encerrar votação"), "aj_circle-check", Z_VOT_EXTRA, 0, 0, extras ? 0 : 1 - vis}
  };
  gr_acoes(1, rodape, vis > 0 && m->nMembros > 1 ? 2 : 1, mar, NV_GR_RODAPE_Y, dir - mar, a);
}

static void gr_pontos(char *dst, size_t tam, const GrupoMotor *m, int idx) {
  int n = grupo_motor_pontos_carta(m, idx);
  snprintf(dst, tam, n == 1 ? i18n("%d ponto") : i18n("%d pontos"), n);
}

// O detalhamento aparece ao explorar as opções do resultado. Nunca lemos
// privVotos diretamente, inclusive se a fase mudar durante um sorteio.
static void gr_detalhe_resultado(const GrupoMotor *m, int idx, float y, float a, int dupla) {
  if (!grupo_motor_votos_revelados(m) || idx < 0 || idx >= m->nPilha) return;
  const GrupoCarta *c = &m->pilha[idx];
  float x = NV_TELA_W - NV_GR_MARGEM - NV_GR_PAINEL_W, w = NV_GR_PAINEL_W;
  if (dupla) {
    w = (w - NV_SP_BLOCKS) * .5f;
    if (idx == m->desempate.idxB) x += w + NV_SP_BLOCKS;
  }
  gr_linha(TXT_VOD_28B, c->titulo, x, y, w, NV_C_GLASS_FG, a, 0);
  y += NV_SP_BLOCKS;
  y += gr_bloco(c->pitch, x, y, w, a, 3);
  y += NV_SP_BLOCKS;
  gr_linha(TXT_VOD_22M, i18n("Votos revelados"), x, y, w, NV_C_GLASS_FG_88, a, 0);
  for (int i = 0; i < m->nMembros; i++) {
    int voto = grupo_motor_voto_membro_visivel(m, i, idx);
    if (voto == GR_VOTO_NENHUM) continue;
    y += NV_GR_LINHA;
    gr_linha(TXT_VOD_16M, m->membros[i].nome[0] ? m->membros[i].nome : i18n("Colega"),
             x, y, w * .65f, NV_C_GLASS_FG, a, 0);
    gr_linha(TXT_VOD_16M, gr_voto(voto), x + w * .65f, y, w * .35f, NV_C_GLASS_FG_88, a, 0);
  }
}

static void gr_sem_consenso(const GrupoMotor *m, float mar, float a) {
  float topo = NV_GR_RESULTADO_Y;
  gr_icone("aj_users", mar, topo + NV_SP_FLOW00_COMPACT, NV_SP_COLUMNS, NV_C_GLASS_FG_66, a);
  gr_linha(TXT_VOD_28B, i18n("Sem consenso ainda"), mar, topo + NV_GR_VOTOS_LINHA,
           NV_GR_RESULTADO_W, NV_C_GLASS_FG, a, 0);
  float y = topo + NV_GR_MARGEM + NV_SP_IN_BADGE;
  float h = gr_bloco(i18n("Nenhum título ganhou votos hoje. Todos passaram os títulos desta rodada. Tente ampliar os filtros ou sugerir algo novo."),
                     mar, y, NV_GR_RESULTADO_W, a, 5);
  const GrAcao botoes[] = {
    {i18n("Nova rodada"), "aj_rotate-ccw", Z_MATCH_ACOES, 1, 0, 0},
    {i18n("Sugerir título"), "aj_plus", Z_MATCH_ACOES, 2, !gr_tem_sugestao(m), 0}
  };
  gr_acoes(0, botoes, 2, mar, y + h + NV_SP_BLOCKS, NV_GR_RESULTADO_W, a);
}

static void desenhar_match(const GrupoMotor *m, float mar, float a) {
  if (!gr_vencedor(m)) {
    gr_sem_consenso(m, mar, a);
    return;
  }
  int idx = m->vencedorIdx, super = 0;
  for (int i = 0; i < m->nMembros; ++i)
    if (grupo_motor_voto_membro_visivel(m, i, idx) == GR_VOTO_SUPER) ++super;
  char pontos[96];
  gr_pontos(pontos, sizeof pontos, m, idx);
  if (super) {
    size_t n = strlen(pontos);
    snprintf(pontos + n, sizeof pontos - n, " · %d %s", super, i18n("Super"));
  }
  float y = NV_GR_RESULTADO_Y;
  gr_linha(TXT_VOD_16M, m->unanime ? i18n("Grupo unânime") : i18n("Resultado"),
           mar, y + NV_SP_FLOW00_CAPTION, NV_GR_RESULTADO_W, NV_C_GLASS_FG_88, a, 0);
  gr_linha(TXT_VOD_52B, i18n("Deu match!"), mar, y + NV_SP_FLOW00_IME, NV_GR_RESULTADO_W,
           NV_C_GLASS_FG, a, 0);
  gr_linha(TXT_VOD_40B, m->pilha[idx].titulo, mar, y + NV_GR_SUGESTAO_H + NV_GR_PESSOA_GAP,
           NV_GR_RESULTADO_W, NV_C_GLASS_FG, a, 0);
  gr_linha(TXT_VOD_16M, pontos, mar, NV_GR_RESULTADO_ACOES_Y - NV_SP_COLUMNS, NV_GR_RESULTADO_W,
           NV_C_GLASS_FG_88, a, 0);
  const GrAcao botoes[] = {
    {i18n("Assistir agora juntos"), "aj_play", Z_MATCH_ACOES, 0, 0, 0},
    {i18n("Nova rodada"), "aj_rotate-ccw", Z_MATCH_ACOES, 1, 0, 0}
  };
  gr_acoes(0, botoes, 2, mar, NV_GR_RESULTADO_ACOES_Y, NV_GR_RESULTADO_W, a);
  float rev = gr_revela(gr_foco(Z_MATCH_ACOES, 1));
  if (rev > 0) gr_detalhe_resultado(m, idx, NV_GR_RESULTADO_Y, a * rev, 0);
  if (m->nRunners <= 0) return;
  gr_linha(TXT_VOD_22M, i18n("Também passaram perto"), mar, NV_GR_ALTERNATIVAS_Y - NV_SP_FLOW00_TRACKER,
           NV_GR_RESULTADO_W, NV_C_GLASS_FG, a, 0);
  for (int i = 0; i < m->nRunners && i < 2; ++i) {
    int k = m->runners[i];
    if (k < 0 || k >= m->nPilha) continue;
    GfxRect r = {mar + (NV_GR_ALTERNATIVA_W + NV_SP_ITEMS) * i, NV_GR_ALTERNATIVAS_Y,
                 NV_GR_ALTERNATIVA_W, NV_GR_ALTERNATIVA_W * 1.5f};
    registrar_foco_mouse(r, Z_MATCH_RUNNERS, i);
    GfxTransforma t = gr_item_ini(r, Z_MATCH_RUNNERS, i, gr_focado(Z_MATCH_RUNNERS, i), NV_FOCUS_SCALE);
    desenhar_poster(r, &m->pilha[k], NV_R_COMPACT, a);
    gfx_transforma_por(t);
    gr_pontos(pontos, sizeof pontos, m, k);
    gr_linha(TXT_VOD_16M, pontos, r.x, r.y + r.h + NV_SP_ITEMS, r.w, NV_C_GLASS_FG_88, a, 0);
    rev = gr_revela(gr_foco(Z_MATCH_RUNNERS, i));
    if (rev > 0) {
      gr_detalhe_resultado(m, k, NV_GR_RESULTADO_Y, a * rev, 0);
      GrAcao promover = {i18n("Promover"), "aj_chevron-right", Z_MATCH_RUNNERS, i, 0, 1 - rev};
      gr_linha(TXT_VOD_22M, m->pilha[k].titulo, mar + 2 * (r.w + NV_SP_ITEMS),
               r.y + NV_SP_ITEMS, NV_GR_RESULTADO_W, NV_C_GLASS_FG, a * rev, 0);
      gr_acoes(1, &promover, 1, mar + 2 * (r.w + NV_SP_ITEMS), r.y + NV_SP_TV_SAFE, NV_GR_RESULTADO_W, a);
    }
  }
}

static void desenhar_desempate(const GrupoMotor *m, float mar, float a) {
  const int indices[] = {m->desempate.idxA, m->desempate.idxB};
  char banner[384];
  if (m->desempate.votosA == 1)
    snprintf(banner, sizeof banner, "%s", i18n("Empate no topo com 1 ponto. Escolham juntos ou girem o sorteio justo."));
  else
    snprintf(banner, sizeof banner, i18n("Empate no topo com %d pontos. Escolham juntos ou girem o sorteio justo."),
             m->desempate.votosA);
  gr_bloco(banner, mar, NV_GR_CONTEUDO_Y, NV_TELA_W - 2 * mar, a, 2);

  const float x = mar + NV_SP_ITEMS;
  static const char focoSorteio, focoAcoes;
  int sorteado = G.sorteando && G.sorteoTotal > 0 ? ((int)((1 - G.sorteoRest / G.sorteoTotal) * 12) & 1) : -1;
  for (int i = 0; i < 2; ++i) {
    int k = indices[i];
    if (k < 0 || k >= m->nPilha) continue;
    const GrupoCarta *c = &m->pilha[k];
    GfxRect r = {x + i * NV_GR_DESEMPATE_PASSO, NV_GR_DESEMPATE_Y, NV_GR_DESEMPATE_W, NV_GR_DESEMPATE_W * 1.5f};
    if (!G.sorteando) registrar_foco_mouse(r, Z_DES_CONT, i);
    GfxTransforma t = gr_item_ini(r, Z_DES_CONT, i, gr_focado(Z_DES_CONT, i) && !G.sorteando, NV_FOCUS_SCALE);
    desenhar_poster(r, c, NV_R_TILE, a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_45), 1, foco_vivo(&focoSorteio, i, !G.sorteando || i == sorteado)));
    gfx_transforma_por(t);
    gr_linha(TXT_VOD_22M, c->titulo, r.x, r.y + r.h + NV_SP_FLOW00_ROW, r.w, NV_C_GLASS_FG, a, 1);
    GrAcao b = {i18n("Escolher este"), NULL, Z_DES_CONT, i, G.sorteando, 0};
    float w = fminf(gr_botao_w(b), r.w);
    GfxRect rb = {r.x + (r.w - w) * .5f, r.y + r.h + MODAL21_BOTAO_H - 1, w, MODAL21_BOTAO_H};
    t = gr_item_ini(rb, Z_DES_CONT, i, gr_focado(Z_DES_CONT, i) && !G.sorteando, NV_FOCUS_SCALE);
    gr_botao(b, rb, a);
    gfx_transforma_por(t);
  }
  const float visAcoes = foco_vivo(&focoAcoes, 1, G.zona == Z_DES_ACOES || ponteiro_mouse());
  const float vis = foco_vivo(&focoAcoes, 0, G.zona == Z_DES_ACOES && !G.sorteando);
  if (vis > 0)
    for (int i = 0; i < 2; i++) gr_detalhe_resultado(m, indices[i], NV_GR_RESULTADO_Y, a * vis, 1);
  float centro = x + (NV_GR_DESEMPATE_W + NV_GR_DESEMPATE_PASSO) * .5f;
  gr_icone("aj_x", centro - NV_SP_BUTTONS, NV_GR_DESEMPATE_Y + NV_GR_DESEMPATE_W - NV_SP_FLOW00_COMPACT,
           NV_SP_BLOCKS, NV_C_GLASS_FG_66, a);
  const GrAcao botoes[] = {
    {G.sorteando ? i18n("Sorteando com justiça...") : i18n("Girar sorteio justo"),
     NV_GR_ICONE_DADOS, Z_DES_ACOES, 0, G.sorteando, 0},
    {i18n("Nova rodada"), "aj_rotate-ccw", Z_DES_ACOES, 1, G.sorteando, 1 - visAcoes}
  };
  gr_acoes(0, botoes, visAcoes > 0 ? 2 : 1, mar, NV_GR_RODAPE_Y,
           NV_GR_RESULTADO_W, a);
}


static void gr_cena(const GrupoMotor *m, GrupoFase fase, float a) {
  const float mar = NV_GR_MARGEM;
  desenhar_wash(m, fase, a);
  desenhar_cabecalho(m, fase, mar, a);
  if (fase == GR_MONTANDO) desenhar_montando(m, mar, a);
  else if (fase == GR_VOTANDO) desenhar_votando(m, mar, a);
  else if (fase == GR_DESEMPATE) desenhar_desempate(m, mar, a);
  else desenhar_match(m, mar, a);
}

// Montar, votar e resultado trocam a página inteira. A página que sai é copiada
// uma vez, antes da ação, e se apaga por cima da nova.
static void gr_fase_copiar(GrupoFase fase) {
  GfxMini novo = {0};
  const float esc = gfx_px_por_unidade(), grupo = gfx_opacidade_grupo;
  if (!G.faseViva || G.prog < 1 || gfx_mini_ativo() || gfx_snap_ativo()) return;
  if (!gfx_mini_alvo(&novo, (int)(NV_TELA_W * esc + .5f), (int)(NV_TELA_H * esc + .5f))) return;
  gfx_mini_comecar(&novo, 0, 0, esc);
  gfx_opacidade_grupo = 1;
  { ESCALA_REAL_INI(); gr_cena(grupo_motor(), fase, 1); ESCALA_REAL_FIM(); }
  gfx_mini_terminar();
  gfx_opacidade_grupo = grupo;
  gfx_mini_liberar(&G.fase);
  G.fase = novo;
  G.faseT = 0;
}

static void gr_abrir_sugestao(const GrupoMotor *m) {
  if (!gr_tem_sugestao(m)) return;
  G.modalIdx = 0;
  while (G.modalIdx < m->nSugestoes && gr_na_pilha(m, G.modalIdx)) ++G.modalIdx;
  G.modalDesl = 0;
  if (G.folha.v <= 0) G.folhaX = G.folhaVel = 0;
  G.aceitaIdx = -1;
  G.modalSugerir = 1;
  G.zona = Z_MODAL_SUG;
  if (G.folha.v <= 0) {
    G.folhaBlur = 0;
    gfx_modal_blur_invalidar();
  }
  f07_folha_ir(&G.folha, 1, ajustes_animacoes_reduzidas_usuario());
}

static void acao_direta(int zona, int idx) {
  const GrupoMotor *m = grupo_motor();
  GrupoFiltro f = m->filtro;

  if (zona == Z_MODAL_SUG) {
    if (idx == m->nSugestoes) gr_fechar_sugestao(1);
    else if (gr_tem_sugestao(m) && !gr_na_pilha(m, idx) && idx >= 0 && idx < m->nSugestoes) {
      // Em S-35, só descarta o resultado quando a escolha for confirmada.
      if (m->fase == GR_MATCH && m->semMatch) {
        grupo_nova_rodada();
        resetar_foco_fase(grupo_motor());
      }
      G.aceita = m->sugestoes[idx];
      if (grupo_sugerir(idx)) {
        G.aceitaIdx = idx;
        G.pilhaDesl = m->nPilha > NV_GR_PILHA_VIS ? m->nPilha - NV_GR_PILHA_VIS : 0;
        gr_fechar_sugestao(0);
      }
    }
    return;
  }

  if (zona >= Z_MONT_TIPO && zona <= Z_MONT_CLIMA) G.pilhaDesl = 0;
  if (zona == Z_MONT_PILHA) {
    if (m->nPilha > 0) { G.zona = Z_MONT_ACOES; G.idx = 0; }
  } else if (zona == Z_MONT_TIPO) {
    f.tipo = idx;
    grupo_aplicar_filtro(f);
  } else if (zona == Z_MONT_DUR) {
    f.dur = idx;
    grupo_aplicar_filtro(f);
  } else if (zona == Z_MONT_CLIMA) {
    static const unsigned bits[5] = {
      GR_CLIMA_QUALQUER, GR_CLIMA_PENSAR, GR_CLIMA_EPICO, GR_CLIMA_TENSO, GR_CLIMA_LEVE
    };
    if (idx == 0) f.climas = GR_CLIMA_QUALQUER;
    else {
      f.climas ^= bits[idx];
      if (f.climas == 0u) f.climas = GR_CLIMA_QUALQUER;
    }
    grupo_aplicar_filtro(f);
  } else if (zona == Z_MONT_ACOES) {
    if (idx == 0) {
      if (m->nPilha > 0) grupo_abrir_votacao();
      else { G.idx = 2; }
    } else if (idx == 1) {
      gr_abrir_sugestao(m);
    } else if (idx == 2) {
      grupo_limpar_filtros();
      G.pilhaDesl = 0;
    }
  } else if (zona == Z_VOT_ACOES) {
    if (m->cartaAtual >= m->nPilha) {
      if (idx == 0) grupo_fechar_votacao();
      else if (grupo_voltar_voto()) G.idx = 2;
    } else {
      if (idx == 0) grupo_votar(GR_VOTO_PASSO);
      else if (idx == 1) {
        if (grupo_votar(GR_VOTO_SUPER)) G.idx = 2; /* foco nao fica preso em botao desabilitado */
      }
      else if (idx == 2) grupo_votar(GR_VOTO_TOPO);
      else if (idx == 3) grupo_voltar_voto();
      if (grupo_motor()->fase == GR_VOTANDO &&
          grupo_motor()->cartaAtual >= grupo_motor()->nPilha)
        G.idx = 0;
    }
  } else if (zona == Z_VOT_EXTRA) {
    grupo_fechar_votacao();
  } else if (zona == Z_MATCH_ACOES) {
    if (idx == 0) grupo_pedir_assistir();
    else if (idx == 1) grupo_nova_rodada();
    else if (idx == 2 && m->semMatch) {
      gr_abrir_sugestao(m);
    }
  } else if (zona == Z_MATCH_RUNNERS) {
    if (idx >= 0 && idx < m->nRunners) {
      if (grupo_promover(m->runners[idx])) {
        G.zona = Z_MATCH_ACOES;
        G.idx = 0;
      }
    }
  } else if (zona == Z_DES_CONT) {
    grupo_desempate_escolher(idx);
  } else if (zona == Z_DES_ACOES) {
    if (idx == 0) {
      if (grupo_desempate_sortear()) {
        if (!ajustes_animacoes_reduzidas_usuario()) {
          G.sorteando = 1;
          G.sorteoTotal = 0.95f;
          G.sorteoRest = 0.95f;
          G.ultimaFase = GR_DESEMPATE;
        }
      }
    } else if (idx == 1) {
      grupo_nova_rodada();
    }
  }

  m = grupo_motor();
  if (!G.sorteando && m->fase != G.ultimaFase) resetar_foco_fase(m);
}

static int gr_pagina(void) {
  const GrupoMotor *m = grupo_motor();
  GrupoFase f = fase_visual_atual(m);
  return f == GR_VOTANDO && m->cartaAtual >= m->nPilha ? -1 : (int)f;
}

static void executar_acao(int zona, int idx) {
  const GrupoMotor *m = grupo_motor();
  const int antes = gr_pagina();
  // Só o que pode trocar de página paga a cópia; dentro dela nada muda de lugar.
  int pode = (zona == Z_MONT_ACOES && !idx) || zona == Z_VOT_EXTRA || zona >= Z_MATCH_ACOES ||
             (zona == Z_VOT_ACOES && m->cartaAtual >= m->nPilha - 1);
  if (zona == Z_MODAL_SUG || zona == Z_MONT_PILHA) pode = 0;
  if (pode) gr_fase_copiar(fase_visual_atual(m));
  acao_direta(zona, idx);
  if (pode && gr_pagina() == antes) gfx_mini_liberar(&G.fase);
}

static void gr_fim_sorteio(void) {
  gr_fase_copiar(GR_DESEMPATE);
  G.sorteando = 0;
  G.sorteoRest = 0.0f;
  resetar_foco_fase(grupo_motor());
}

static int lidar_dpad_(SDL_Keycode k);
// A seta que nao muda nada encontra a ponta: o item em foco cede e volta.
static int lidar_dpad(SDL_Keycode k) {
  const int z = G.zona, i = G.idx, mo = G.modalIdx, r = lidar_dpad_(k);
  const int dx = (k == SDLK_RIGHT) - (k == SDLK_LEFT), dy = (k == SDLK_DOWN) - (k == SDLK_UP);
  if (!G.sorteando && z == G.zona && i == G.idx && mo == G.modalIdx) {
    if (dx) anim_borda_bater(&grBordaX, (float)dx);
    if (dy) anim_borda_bater(&grBordaY, (float)dy);
  }
  return r;
}
static int lidar_dpad_(SDL_Keycode k) {
  const GrupoMotor *m = grupo_motor();
  GrupoFase f = fase_visual_atual(m);

  if (G.sorteando) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      gr_fim_sorteio();
    }
    return 1;
  }

  if (G.modalSugerir) {
    if (k == SDLK_UP || k == SDLK_DOWN) {
      int passo = k == SDLK_UP ? -1 : 1;
      int i = G.modalIdx + passo;
      while (gr_na_pilha(m, i)) i += passo;
      if (i >= 0 && i <= m->nSugestoes) G.modalIdx = i;
    } else if (okgesto_tecla_ok(k)) {
      executar_acao(Z_MODAL_SUG, G.modalIdx);
    }
    return 1;
  }

  if (f == GR_MONTANDO) {
    if (k == SDLK_DOWN) {
      if (G.zona == Z_MONT_TIPO) { G.zona = Z_MONT_DUR; if (G.idx > 2) G.idx = 2; }
      else if (G.zona == Z_MONT_DUR) { G.zona = Z_MONT_CLIMA; }
      else if (G.zona == Z_MONT_CLIMA && m->nPilha > 0) {
        G.zona = Z_MONT_PILHA;
        G.idx = G.pilhaDesl;
      } else if (G.zona == Z_MONT_CLIMA || G.zona == Z_MONT_PILHA) {
        G.zona = Z_MONT_ACOES;
        G.idx = m->nPilha > 0 ? 0 : 2;
      }
    } else if (k == SDLK_UP) {
      if (G.zona == Z_MONT_ACOES && m->nPilha > 0) {
        G.zona = Z_MONT_PILHA;
        G.idx = G.pilhaDesl;
      } else if (G.zona == Z_MONT_ACOES || G.zona == Z_MONT_PILHA) {
        G.zona = Z_MONT_CLIMA;
        if (G.idx > 4) G.idx = 4;
      }
      else if (G.zona == Z_MONT_CLIMA) { G.zona = Z_MONT_DUR; if (G.idx > 2) G.idx = 2; }
      else if (G.zona == Z_MONT_DUR) { G.zona = Z_MONT_TIPO; if (G.idx > 2) G.idx = 2; }
    } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int passo = k == SDLK_LEFT ? -1 : 1;
      int lim = G.zona == Z_MONT_PILHA ? m->nPilha - 1 : G.zona == Z_MONT_CLIMA ? 4 : 2;
      int i = G.idx + passo;
      if (G.zona == Z_MONT_ACOES) {
        if (i == 1 && !gr_tem_sugestao(m)) i += passo;
        if (i == 0 && !m->nPilha) return 1;
      }
      if (i >= 0 && i <= lim) G.idx = i;
    } else if (okgesto_tecla_ok(k)) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  if (f == GR_VOTANDO) {
    if (m->cartaAtual >= m->nPilha) {
      if (k == SDLK_LEFT && G.idx > 0) G.idx--;
      else if (k == SDLK_RIGHT && G.idx < 1) G.idx++;
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)
        executar_acao(Z_VOT_ACOES, G.idx);
      return 1;
    }
    if (G.zona == Z_VOT_EXTRA || G.idx == 3) {
      if (k == SDLK_UP) { G.zona = Z_VOT_ACOES; G.idx = 2; }
      else if (k == SDLK_LEFT) { G.zona = Z_VOT_ACOES; G.idx = 3; }
      else if (k == SDLK_RIGHT && m->nMembros > 1) { G.zona = Z_VOT_EXTRA; G.idx = 0; }
      else if (okgesto_tecla_ok(k)) executar_acao(G.zona, G.idx);
    } else if (k == SDLK_LEFT) {
      if (!grupo_motor_super_disponivel(m)) G.idx = 0;
      else if (G.idx == 2) G.idx = 1;
      else if (G.idx == 0) G.idx = 2;
    } else if (k == SDLK_RIGHT) {
      if (!grupo_motor_super_disponivel(m) || G.idx == 1) G.idx = 2;
      else if (G.idx == 2) G.idx = 0;
    } else if (k == SDLK_DOWN) {
      G.idx = 3;
    } else if (okgesto_tecla_ok(k)) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  if (f == GR_MATCH) {
    if (m->semMatch || m->vencedorIdx < 0) {
      if (k == SDLK_RIGHT && gr_tem_sugestao(m)) G.idx = 2;
      else if (k == SDLK_LEFT) G.idx = 1;
      else if (okgesto_tecla_ok(k)) executar_acao(Z_MATCH_ACOES, G.idx);
      return 1;
    }
    if (G.zona == Z_MATCH_RUNNERS) {
      if (k == SDLK_LEFT && G.idx > 0) G.idx--;
      else if (k == SDLK_UP || k == SDLK_LEFT) { G.zona = Z_MATCH_ACOES; G.idx = 0; }
      else if (k == SDLK_RIGHT && G.idx + 1 < m->nRunners) G.idx++;
      else if (okgesto_tecla_ok(k)) executar_acao(G.zona, G.idx);
    } else if (k == SDLK_LEFT) G.idx = 0;
    else if (k == SDLK_RIGHT && !G.idx) G.idx = 1;
    else if ((k == SDLK_DOWN || k == SDLK_RIGHT) && m->nRunners > 0) {
      G.zona = Z_MATCH_RUNNERS;
      G.idx = 0;
    } else if (okgesto_tecla_ok(k)) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  if (f == GR_DESEMPATE) {
    if (k == SDLK_DOWN && G.zona == Z_DES_CONT) {
      G.zona = Z_DES_ACOES;
      G.idx = 0;
    } else if (k == SDLK_UP && G.zona == Z_DES_ACOES) {
      G.zona = Z_DES_CONT;
      G.idx = 0;
    } else if (k == SDLK_LEFT) {
      if (G.idx > 0) G.idx--;
    } else if (k == SDLK_RIGHT) {
      if (G.idx < 1) G.idx++;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  return 1;
}

static void gr_abrir_tela(void) {
  G.ok = (OkGesto){0};
  G.aceitaIdx = -1;
  G.folha = (F07Folha){0};
  G.aberta = 1;
  G.modalSugerir = 0;
  G.modalIdx = 0;
  G.modalDesl = 0;
  G.sorteando = 0;
  G.sorteoRest = 0.0f;
  G.votoY = 0;
  G.carta = G.cartaSai = -1;
  G.cartaT = 1;
  resetar_foco_fase(grupo_motor());
}

void grupoui_abrir(void) {
  grupo_abrir_sessao();
  gr_abrir_tela();
}

void grupoui_fechar(void) {
  if (!G.aberta) return;
  G.salaAoSair = grupo_motor()->conectado;
  G.aberta = 0;
  G.modalSugerir = 0;
  G.sorteando = 0;
  G.folha = (F07Folha){0};
  grupo_fechar_sessao();
}

int grupoui_visivel(void) {
  return G.aberta || G.prog > 0;
}

void grupoui_fechar_imediato(void) {
  grupoui_fechar();
  gr_qr_liberar();
  gfx_mini_liberar(&G.fase);
  memset(&G, 0, sizeof G);
}

int grupoui_aberta(void) {
  return G.aberta;
}

int grupoui_evento_sdl(const SDL_Event *e) {
  const GrupoMotor *m;
  if (!G.aberta || !e) return 0;
  if (e->type == SDL_KEYDOWN && e->key.repeat && (okgesto_tecla_ok(e->key.keysym.sym) || nv_tecla_voltar(e))) return 1;
  // Um OK físico mantido não pode votar duas vezes nem aceitar a primeira sugestão.
  if (okgesto_filtrar(&G.ok, e, 0, 0)) return 1;
  if (e->type == SDL_KEYUP && okgesto_tecla_ok(e->key.keysym.sym)) return 1;

  if (nv_tecla_voltar(e)) {
    if (e->type != SDL_KEYDOWN) return 1;
    if (G.sorteando) {
      gr_fim_sorteio();
      return 1;
    }
    if (G.modalSugerir) {
      gr_fechar_sugestao(1);
      return 1;
    }
    m = grupo_motor();
    if (m->fase == GR_VOTANDO) {
      const int fim = gr_pagina() < 0;
      if (fim) gr_fase_copiar(GR_VOTANDO);
      if (grupo_voltar_voto()) resetar_foco_fase(grupo_motor());
      return 1;
    }
    grupoui_fechar();
    return 1;
  }

  if (e->type == SDL_KEYDOWN) {
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN ||
        k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      ponteiro_ocultar();
      return lidar_dpad(k);
    }
  }
  return 0;
}

void grupoui_atualizar(float dt, Uint32 agora) {
  const GrupoMotor *m;
  if (G.aberta) grupo_atualizar((uint32_t)agora);
  f07_folha_passo(&G.folha, dt);
  if (G.folha.v <= 0) G.folhaForma = G.folhaFormaV = 0;
  else if (G.modalSugerir) G.folhaForma = mov_mola_assenta(&G.folhaFormaV, G.folhaForma, 1, dt, MOV_FOLHA);
  else G.folhaForma = mov_mola_assenta(&G.folhaFormaV, G.folhaForma, 0, dt, MOV_SAIR);
  anim_borda_passo(&grBordaX, dt, ajustes_animacoes_reduzidas_usuario());
  anim_borda_passo(&grBordaY, dt, ajustes_animacoes_reduzidas_usuario());
  if (!G.folha.v && G.aceitaIdx >= 0) {
    G.aceitaIdx = -1;
    memset(&G.aceita, 0, sizeof G.aceita);
  }
  /* UMA curva so em G.prog (T1): antes uma rampa linear e uma mola brigavam
   * pela mesma variavel no mesmo quadro (entrada nao-monotonica). */
  G.prog = grupoui_prog_passo(&G.pm, G.aberta, dt * 1000.0f, ajustes_animacoes_reduzidas_usuario());
  if (!grupoui_visivel()) {
    if (G.qrTex) gr_qr_liberar();
    return;
  }

  if (G.sorteando) {
    G.sorteoRest -= dt;
    if (G.sorteoRest <= 0.0f || ajustes_animacoes_reduzidas_usuario()) gr_fim_sorteio();
  }

  m = grupo_motor();
  const int red = ajustes_animacoes_reduzidas_usuario();
  G.pilhaX = anim_mola2_reduzida(&G.pilhaVel, G.pilhaX, (float)G.pilhaDesl, dt, NV_MOLA2_SCROLL, red);
  G.folhaX = anim_mola2_reduzida(&G.folhaVel, G.folhaX, (float)G.modalDesl, dt, NV_MOLA2_SCROLL, red);
  if (m->cartaAtual != G.carta) {
    G.cartaSai = m->fase == GR_VOTANDO ? G.carta : -1;
    G.carta = m->cartaAtual;
    G.cartaT = 0;
  } else G.cartaT = fminf(1, G.cartaT + dt * 1000 / (red ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_SETTINGS_SCENE_MS));
  if (G.aberta && !G.sorteando && m->fase != G.ultimaFase) {
    G.modalSugerir = 0;
    G.folha = (F07Folha){0};
    resetar_foco_fase(m);
  }
  if (G.aberta && m->fase == GR_MONTANDO && !gr_tem_sugestao(m)) {
    if (G.modalSugerir) gr_fechar_sugestao(m->nPilha ? 0 : 2);
    if (G.zona == Z_MONT_ACOES && G.idx == 1) G.idx = m->nPilha ? 0 : 2;
  }
}

void grupoui_desenhar(Uint32 agora) {
  const GrupoMotor *m;
  GrupoFase fase;
  float alpha;
  (void)agora;

  if (G.prog <= 0.0f) return;

  m = grupo_motor();
  fase = fase_visual_atual(m);
  alpha = G.prog;
  if (alpha > 1.0f) alpha = 1.0f;

  if (G.aberta) qr_sincronizar(m);
  ESCALA_REAL_INI();
  if (G.aberta) ponteiro_camada();
  gr_cena(m, fase, alpha);
  G.faseViva = 1;
  if (G.fase.tex) {
    const float falta = 1 - G.faseT;
    if (falta > 0) gfx_mini_desenhar(&G.fase, (GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, alpha * falta * falta);
    else gfx_mini_liberar(&G.fase);
    G.faseT = fminf(1, G.faseT + anim_dt_quadro * 1000 /
                    (anim_politica_reduzida ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_SETTINGS_SCENE_MS));
    if (anim_dt_quadro <= 0) G.faseT = 1;
  }

  if (G.modalSugerir || G.folha.v > 0) desenhar_modal_sugerir(m, alpha);

  ESCALA_REAL_FIM();
}

int grupoui_pediu_assistir_juntos(char *imdbOut, size_t nImdb,
                                  char *tituloOut, size_t nTit) {
  return G.aberta && grupo_consumir_assistir(imdbOut, nImdb, tituloOut, nTit);
}

int grupoui_codigo_ativo(char *cod, size_t n) {
  const GrupoMotor *m;
  if (!cod || n == 0) return 0;
  cod[0] = '\0';
  if (!G.aberta) return 0;
  m = grupo_motor();
  if (!m->codigo[0]) return 0;
  snprintf(cod, n, "%s", m->codigo);
  return 1;
}

GrupoFase grupoui_fase_atual(void) {
  return grupo_motor()->fase;
}

void grupoui_teste_esquecer(void) {
  grupoui_fechar_imediato();
  grupo_encerrar();
}

GrupoMotor *grupoui_teste_motor_mut(void) {
  return grupo_motor_mut();
}

void grupoui_teste_foco(int *zona, int *idx) {
  if (zona) *zona = G.zona;
  if (idx) *idx = G.idx;
}

void grupoui_teste_modal_sugerir(int *aberta, int *idx) {
  if (aberta) *aberta = G.modalSugerir;
  if (idx) *idx = G.modalIdx;
}

int grupoui_teste_sorteando(void) {
  return G.sorteando;
}

unsigned grupoui_teste_qr_tex(void) {
  return (unsigned)G.qrTex;
}

int grupoui_teste_ultimo_qr_url(char *dst, size_t n) {
  if (!dst || n == 0) return 0;
  dst[0] = '\0';
  if (!G.qrUrlCache[0]) return 0;
  snprintf(dst, n, "%s", G.qrUrlCache);
  return 1;
}
