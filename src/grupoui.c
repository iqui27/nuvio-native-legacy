#include "grupoui.h"
#include "f07_fita.h"
#include "f07_social.h"
#include "f07_motion.h"
#include "modal21.h"
#include "okgesto.h"
#include "escala.h"
#include "anim.h"
#include "focovivo.h"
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
  Z_MONT_TIPO = 0,        // tipo, duracao, clima e embaralhar, nesta ordem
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
    case GR_MONTANDO: return (zona == Z_MONT_TIPO || zona == Z_MONT_ACOES) || zona == Z_MONT_PILHA;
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
  NV_GR_VOTO_MEMBROS_Y = 71, NV_GR_VOTO_PAINEL_H = 83, NV_GR_PILHA_VIS = 5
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
  int cresce = f > .002f && !gfx_transformado();
  if (cresce) gfx_transformar(r.x + r.w * .5f, r.y + r.h * .5f, 1 + .06f * f, 0, 0);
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
  if (cresce) gfx_sem_transformar();
}

// Ajusta somente os botões que excedem a coluna, inclusive em idiomas longos.
static void gr_acoes(const GrAcao *b, int n, float x, float y, float w, float a) {
  float larg[3], limite[3], total = (n - 1) * MODAL21_BOTAO_GAP;
  for (int i = 0; i < n; ++i) {
    larg[i] = gr_botao_w(b[i]);
    total += larg[i];
  }
  if (total > w) modal21_botoes_dividir(w, n, larg, limite);
  for (int i = 0; i < n; ++i) {
    GfxRect r = {x, y, total > w ? limite[i] : larg[i], MODAL21_BOTAO_H};
    gr_botao(b[i], r, a);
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

static void gr_avatar(GfxRect r, const GrupoMembro *mb, int i, float a) {
  static const unsigned cores[] = {NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
                                    NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6};
  if (mb->avatar[0]) {
    svd_avatar(r, mb->avatar, mb->nome, mb->id, a);
    return;
  }
  unsigned cor = cores[i % (sizeof cores / sizeof cores[0])];
  gfx_rect(r, 0, GFX_DISCO, 0, 0, 0, 0, GFX_TOK_RGB(cor), a);
  gfx_rect(r, 0, GFX_BRILHO_TOPO, 0, 1, 0, .5f, 1, 1, 1, .14f * a);
  char ini[5] = {0};
  size_t n = 1;
  while (n < sizeof ini - 1 && ((unsigned char)mb->nome[n] & 0xc0) == 0x80) ++n;
  memcpy(ini, mb->nome, n);
  if (ini[0] >= 'a' && ini[0] <= 'z') ini[0] -= 'a' - 'A';
  gr_linha(TXT_VOD_22B, ini, r.x, r.y + r.h * .5f, r.w, NV_C_GLASS_FG, a, 1);
}

static int gr_clima(unsigned c) {
  return c & GR_CLIMA_PENSAR ? 1 : c & GR_CLIMA_EPICO ? 2 : c & GR_CLIMA_TENSO ? 3 : c & GR_CLIMA_LEVE ? 4 : 0;
}
static int gr_tem_filtro(const GrupoMotor *m) { return m->filtro.tipo || m->filtro.dur || m->filtro.climas; }

static int gr_tem_sugestao(const GrupoMotor *m) {
  return m->nSugestoes > 0 && m->nPool < GR_MAX_CARTAS;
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

#include "gruponovo.inc"

static void gr_cena(const GrupoMotor *m, GrupoFase fase, float a) {
  desenhar_wash(m, fase, a);
  if (fase == GR_MONTANDO) desenhar_montando(m, a);
  else if (fase == GR_VOTANDO) desenhar_votando(m, a);
  else if (fase == GR_DESEMPATE) desenhar_desempate(m, a);
  else desenhar_match(m, a);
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

  if (zona == Z_MONT_TIPO) G.pilhaDesl = 0;
  if (zona == Z_MONT_PILHA) {
    if (m->nPilha > 0) { G.zona = Z_MONT_ACOES; G.idx = 0; }
  } else if (zona == Z_MONT_TIPO) {        // cada OK passa para o valor seguinte
    static const unsigned bits[] = { GR_CLIMA_QUALQUER, GR_CLIMA_PENSAR, GR_CLIMA_EPICO, GR_CLIMA_TENSO, GR_CLIMA_LEVE };
    if (idx == 0) f.tipo = (f.tipo + 1) % 3;
    else if (idx == 1) f.dur = (f.dur + 1) % 3;
    else if (idx == 2) f.climas = bits[(gr_clima(f.climas) + 1) % 5];
    if (idx == 3) grupo_embaralhar(); else grupo_aplicar_filtro(f);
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
    else if (idx == 2 && m->semMatch) gr_abrir_sugestao(m);
    else {                                 // sem vencedor: outra rodada mexendo em uma coisa so
      const int sem = m->semMatch;
      grupo_nova_rodada();
      if (sem && idx == 1) { f.dur = GR_DUR_CURTO; grupo_aplicar_filtro(f); }
      if (sem && idx == 3) { resetar_foco_fase(grupo_motor()); G.zona = Z_MONT_TIPO; G.idx = 2; }
    }
  } else if (zona == Z_MATCH_RUNNERS) {
    if (idx >= 0 && idx < m->nRunners) {
      if (grupo_promover(m->runners[idx])) {
        G.zona = Z_MATCH_ACOES;
        G.idx = 0;
      }
    }
  } else if (zona == Z_DES_CONT) {
    if (grupo_desempate_escolher(idx)) grupo_pedir_assistir();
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

static int lidar_dpad(SDL_Keycode k) {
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
      if (G.zona == Z_MONT_TIPO && m->nPilha) { G.zona = Z_MONT_PILHA; G.idx = G.pilhaDesl; }
      else if (G.zona != Z_MONT_ACOES) { G.zona = Z_MONT_ACOES; G.idx = m->nPilha ? 0 : 2; }
    } else if (k == SDLK_UP) {
      if (G.zona == Z_MONT_ACOES && m->nPilha) { G.zona = Z_MONT_PILHA; G.idx = G.pilhaDesl; }
      else if (G.zona != Z_MONT_TIPO) { G.zona = Z_MONT_TIPO; G.idx = 0; }
    } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int passo = k == SDLK_LEFT ? -1 : 1;
      int lim = G.zona == Z_MONT_PILHA ? m->nPilha - 1 : G.zona == Z_MONT_TIPO ? 3 : gr_tem_filtro(m) ? 2 : 1;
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
      G.idx = G.idx == 1 ? 2 : 0;          // Passar, Topo, Quero muito
    } else if (k == SDLK_RIGHT) {
      G.idx = G.idx == 0 || !grupo_motor_super_disponivel(m) ? 2 : 1;
    } else if (k == SDLK_DOWN) {
      G.idx = 3;
    } else if (okgesto_tecla_ok(k)) {
      executar_acao(G.zona, G.idx);
    }
    return 1;
  }

  if (f == GR_MATCH) {
    if (m->semMatch || m->vencedorIdx < 0) {
      if (k == SDLK_RIGHT) G.idx = G.idx == 1 ? 3 : gr_tem_sugestao(m) ? 2 : 3;
      else if (k == SDLK_LEFT) G.idx = G.idx == 2 ? 3 : 1;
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
  // Limpar filtros some quando nao ha o que limpar: o foco vai para a votacao.
  if (G.aberta && m->fase == GR_MONTANDO && G.zona == Z_MONT_ACOES && G.idx == 2 && m->nPilha && !gr_tem_filtro(m)) G.idx = 0;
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
