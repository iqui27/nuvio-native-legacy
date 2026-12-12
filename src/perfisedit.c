// Gerenciar perfis — ver perfisedit.h para o porquê do modal.
#include "perfisedit.h"
#include "perfis.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "idioma.h"
#include "ajustes.h"
#include "ponteiro.h"
#include "sessao.h"
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include <stdlib.h>
#include "perfis_ui.h"
#include "modal21.h"
#include "modal21_topo.h"

// A paleta e os valores gravados na conta sao os mesmos do app oficial.
static const unsigned CORES[] = {
  NV_C_PROFILE_PICKER_1, NV_C_PROFILE_PICKER_2, NV_C_PROFILE_PICKER_3, NV_C_PROFILE_PICKER_4,
  NV_C_PROFILE_PICKER_5, NV_C_PROFILE_PICKER_6, NV_C_PROFILE_PICKER_7, NV_C_PROFILE_PICKER_8,
  NV_C_PROFILE_PICKER_9, NV_C_PROFILE_PICKER_10, NV_C_PROFILE_PICKER_11, NV_C_PROFILE_PICKER_12,
  NV_C_PROFILE_PICKER_13, NV_C_PROFILE_PICKER_14, NV_C_PROFILE_PICKER_15, NV_C_PROFILE_PICKER_16,
};

#define PEX_LARG      820.0f
#define PEX_PAD       NV_SP_FLOW00_PANEL
#define PEX_LINHA_Y   102.0f
#define PEX_LINHA_H   80.0f
#define PEX_COR_LADO  60.0f
#define PEX_COR_GAP   NV_SP_ITEMS
#define PEX_AVATAR    NV_SP_TV_SAFE

enum { PEX_COR_COLS = 8, PEX_COR_TOTAL = 16, PEX_NOME_MAX = 24 };
enum { PEX_RENOMEAR, PEX_MUDAR_COR, PEX_REMOVER };
typedef enum { PEX_LISTA, PEX_ACAO, PEX_COR, PEX_CONFIRMA, PEX_SALVANDO, PEX_ERRO } PEXEstado;

static PEXEstado est;
static int aberto, foco;
static int alvo;             // identidade da conta, -1 para um novo perfil
static int focoLista, direto;
static char nomeNovo[64];
static int tecladoPara, corNova;
static float anim, animFocoCor[PEX_COR_TOTAL];
static float nivelP, nivelV;
static int nivelSentido, desenhaAntigo;
static struct { PEXEstado est; int foco, alvo, cor; } nivelAtual, nivelAnterior;

typedef struct {
  PerfisPush lista[CONTA_PERFIL_MAX];
  int n, apagar;
  unsigned geracao;
  uint64_t identidade;
  char usuario[80], jwt[3000];
} PexTarefa;
static _Atomic int pexResultado;
static _Atomic unsigned pexGeracao;
static uint64_t pexIdentidade;
static pthread_mutex_t pexTrava = PTHREAD_MUTEX_INITIALIZER;
#ifdef AJUSTES_TESTE
static int pexAdiarTeste;
static _Atomic int pexFiosEmVoo;
#endif

static int podeAdicionar(void) { return perfis_n() < CONTA_PERFIL_MAX && perfis_indice_livre() > 0; }
static int podeRemover(void) { return perfis_n() > 1; }

static const ContaPerfil *perfilAlvo(void) {
  for (int i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && p->indice == alvo) return p;
  }
  return NULL;
}

static int corSelecionada(void) {
  const ContaPerfil *p = perfilAlvo();
  if (!p || !p->corHex[0]) return 0;
  unsigned rgb;
  if (p->corHex[0] != '#' || sscanf(p->corHex + 1, "%6x", &rgb) != 1) return -1;
  for (int i = 0; i < PEX_COR_TOTAL; i++)
    if (rgb == CORES[i] >> 8) return i;
  return -1;
}

static void invalidar(void) {
  pthread_mutex_lock(&pexTrava);
  atomic_fetch_add(&pexGeracao, 1);
  atomic_store(&pexResultado, 0);
  pexIdentidade = 0;
  pthread_mutex_unlock(&pexTrava);
}

static void abrirNome(const char *nome) {
  tecladoPara = 1;
  teclado_perfis_abrir(nome, PEX_NOME_MAX, alvo < 0);
}

void perfisedit_abrir(int adicionar) {
  invalidar();
  est = PEX_LISTA;
  aberto = 1;
  foco = focoLista = 0;
  alvo = -1;
  tecladoPara = 0;
  anim = 0;
  nivelP = 1; nivelV = 0;
  nivelAtual.est = PEX_LISTA;
  corNova = 0;
  nomeNovo[0] = 0;
  memset(animFocoCor, 0, sizeof animFocoCor);
  direto = adicionar && podeAdicionar();
  if (direto) abrirNome(NULL);
}

int perfisedit_aberto(void) { return aberto; }
int perfisedit_foco(void) { return foco; }

void perfisedit_fechar(void) {
  if (!aberto) return;
  invalidar();
  aberto = 0;
  if (tecladoPara) teclado_fechar_imediato();
  tecladoPara = 0;
}

static void voltarLista(void) {
  est = PEX_LISTA;
  int total = perfis_n() + podeAdicionar();
  foco = total > 0 && focoLista >= total ? total - 1 : focoLista;
  alvo = -1;
}

static void *fioTarefa(void *u) {
  PexTarefa *t = u;
  int ok = perfis_editar_sessao(t->identidade, t->usuario, t->jwt, t->lista, t->n, t->apagar,
                                &pexGeracao, t->geracao, &pexTrava);
  pthread_mutex_lock(&pexTrava);
  if (t->geracao == atomic_load(&pexGeracao)) {
    if (perfis_identidade_atual(t->identidade) && !strcmp(t->usuario, sessao_usuario()))
      atomic_store(&pexResultado, ok ? 1 : -1);
    else
      atomic_store(&pexResultado, -2);
  }
  pthread_mutex_unlock(&pexTrava);
  memset(t->jwt, 0, sizeof t->jwt);
  free(t);
#ifdef AJUSTES_TESTE
  atomic_fetch_sub(&pexFiosEmVoo, 1);
#endif
  return NULL;
}

static void salvar(const char *nome, const char *cor, int remover) {
  PexTarefa *t = calloc(1, sizeof *t);
  if (!t) { est = PEX_ERRO; return; }
  if (remover) t->apagar = alvo;
  else {
    t->n = perfis_push_atuais(t->lista, CONTA_PERFIL_MAX);
    int slot = 0;
    for (; slot < t->n && t->lista[slot].indice != alvo; slot++) {}
    if (alvo < 0 && podeAdicionar()) {
      t->lista[slot].indice = perfis_indice_livre();
      t->n++;
    }
    if (slot >= t->n) { free(t); est = PEX_ERRO; return; }
    if (nome) snprintf(t->lista[slot].nome, sizeof t->lista[slot].nome, "%s", nome);
    if (cor) snprintf(t->lista[slot].corHex, sizeof t->lista[slot].corHex, "%s", cor);
  }
  invalidar();
  est = PEX_SALVANDO;
  t->identidade = perfis_identidade_geracao();
  pexIdentidade = t->identidade;
#ifdef AJUSTES_TESTE
  if (pexAdiarTeste) { free(t); return; }
#endif
  t->geracao = atomic_load(&pexGeracao);
  pthread_t fio;
  if (sessao_identidade_local_copiar(t->usuario, sizeof t->usuario, t->jwt, sizeof t->jwt)) {
#ifdef AJUSTES_TESTE
    atomic_fetch_add(&pexFiosEmVoo, 1);
#endif
    if (pthread_create(&fio, NULL, fioTarefa, t) == 0) pthread_detach(fio);
    else {
#ifdef AJUSTES_TESTE
      atomic_fetch_sub(&pexFiosEmVoo, 1);
#endif
      memset(t->jwt, 0, sizeof t->jwt); free(t); pexIdentidade = 0; est = PEX_ERRO;
    }
  } else { memset(t->jwt, 0, sizeof t->jwt); free(t); pexIdentidade = 0; est = PEX_ERRO; }
}

static void atenderTeclado(void) {
  if (!tecladoPara || teclado_aberto()) return;
  tecladoPara = 0;
  int r = teclado_resultado();
  const char *nome = teclado_texto();
  if (r != TECLADO_PRONTO || !nome || !nome[strspn(nome, " \t\r\n")]) {
    if (alvo < 0) {
      if (direto) perfisedit_fechar();
      else voltarLista();
    }
    return;
  }
  if (alvo >= 0) salvar(nome, NULL, 0);
  else {
    snprintf(nomeNovo, sizeof nomeNovo, "%s", nome);
    foco = corNova;
    est = PEX_COR;
  }
}

static void focarLista(int i, int b) {
  (void)b;
  if (aberto && est == PEX_LISTA && !tecladoPara && i >= 0 && i < perfis_n() + podeAdicionar()) foco = i;
}
static void focarAcao(int i, int b) {
  (void)b;
  if (aberto && est == PEX_ACAO && !tecladoPara && i >= 0 && i < (podeRemover() ? 3 : 2)) foco = i;
}
static void focarCor(int i, int b) {
  (void)b;
  if (aberto && est == PEX_COR && i >= 0 && i < PEX_COR_TOTAL) foco = i;
}
static void focarConfirma(int i, int b) {
  (void)b;
  if (aberto && est == PEX_CONFIRMA && i >= 0 && i < 2) foco = i;
}

static void voltar(void) {
  switch (est) {
    case PEX_COR:
      if (alvo >= 0) { est = PEX_ACAO; foco = PEX_MUDAR_COR; }
      else { corNova = foco; abrirNome(nomeNovo); }
      break;
    case PEX_CONFIRMA: est = PEX_ACAO; foco = PEX_REMOVER; break;
    case PEX_ERRO:
    case PEX_ACAO: voltarLista(); break;
    case PEX_LISTA: perfisedit_fechar(); break;
    case PEX_SALVANDO: break;
  }
}

static void ativarConfirma(int i, int b) {
  (void)b;
  if (!aberto || est != PEX_CONFIRMA || (i != 0 && i != 1)) return;
  foco = i;
  if (i && perfilAlvo() && podeRemover()) salvar(NULL, NULL, 1);
  else voltar();
}

void perfisedit_evento(const SDL_Event *e) {
  if (!aberto) return;
  if (tecladoPara) { if (teclado_aberto()) teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN || est == PEX_SALVANDO) return;
  SDL_Keycode k = e->key.keysym.sym;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  int back = nv_tecla_voltar(e);
  if (e->key.repeat && (ok || back || est == PEX_CONFIRMA)) return;
  if (back) { voltar(); return; }

  switch (est) {
    case PEX_LISTA:
      if (k == SDLK_UP && foco > 0) foco--;
      if (k == SDLK_DOWN && foco + 1 < perfis_n() + podeAdicionar()) foco++;
      if (ok) {
        const ContaPerfil *p = perfis_item(foco);
        focoLista = foco;
        if (p) { alvo = p->indice; foco = PEX_RENOMEAR; est = PEX_ACAO; }
        else if (podeAdicionar()) {
          alvo = -1;
          corNova = 0;
          nomeNovo[0] = 0;
          abrirNome(NULL);
        }
      }
      break;
    case PEX_ACAO:
      if (k == SDLK_UP && foco > 0) foco--;
      if (k == SDLK_DOWN && foco + 1 < (podeRemover() ? 3 : 2)) foco++;
      if (ok) {
        const ContaPerfil *p = perfilAlvo();
        if (!p) { voltarLista(); break; }
        if (foco == PEX_RENOMEAR) abrirNome(p->nome);
        else if (foco == PEX_MUDAR_COR) {
          int selecionada = corSelecionada();
          foco = selecionada < 0 ? 0 : selecionada;
          est = PEX_COR;
        } else if (podeRemover()) { est = PEX_CONFIRMA; foco = 0; }
      }
      break;
    case PEX_COR:
      if (k == SDLK_LEFT && foco % PEX_COR_COLS > 0) foco--;
      if (k == SDLK_RIGHT && foco % PEX_COR_COLS < PEX_COR_COLS - 1) foco++;
      if (k == SDLK_UP && foco >= PEX_COR_COLS) foco -= PEX_COR_COLS;
      if (k == SDLK_DOWN && foco < PEX_COR_COLS) foco += PEX_COR_COLS;
      if (ok) {
        char cor[8];
        snprintf(cor, sizeof cor, "#%06X", CORES[foco] >> 8);
        salvar(alvo < 0 ? nomeNovo : NULL, cor, 0);
      }
      break;
    case PEX_CONFIRMA:
      if (k == SDLK_LEFT) foco = 0;
      if (k == SDLK_RIGHT) foco = 1;
      if (ok) {
        if (foco && perfilAlvo() && podeRemover()) salvar(NULL, NULL, 1);
        else voltar();
      }
      break;
    case PEX_ERRO: if (ok) voltarLista(); break;
    case PEX_SALVANDO: break;
  }
}

void perfisedit_atualizar(float dt, Uint32 agora) {
  if (!aberto) return;
  if (tecladoPara && teclado_aberto()) teclado_atualizar(dt, agora);
  atenderTeclado();
  if (!aberto) return;
  int reduzida = ajustes_animacoes_reduzidas();
  if (nivelAtual.est != est) {
    nivelAnterior = nivelAtual;
    nivelSentido = est > nivelAtual.est ? 1 : -1;
    nivelP = nivelV = 0;
  }
  nivelAtual.est = est;
  nivelAtual.foco = foco; nivelAtual.alvo = alvo; nivelAtual.cor = corNova;
  float fade = fmaxf(0, dt) * 1000 / NV_MOTION_FADE_REDUCED_MS;
  nivelP = reduzida ? fminf(1, nivelP + fade) : anim_mola2(&nivelV, nivelP, 1, dt, NV_MOTION_GLIDE_W);
  anim = reduzida ? fminf(1, anim + fade) : anim_mola(anim, 1, dt, NV_MOTION_VEIL_K);
  for (int i = 0; i < PEX_COR_TOTAL; i++) {
    float destino = est == PEX_COR && foco == i ? 1 : 0;
    animFocoCor[i] = anim_reduzida(anim_mola(animFocoCor[i], destino, dt, NV_MOTION_FOCUS_K), destino, reduzida);
  }
  if (est != PEX_SALVANDO) return;
  if (pexIdentidade && !perfis_identidade_atual(pexIdentidade)) {
    perfisedit_fechar();
    return;
  }
  int resultado = atomic_exchange(&pexResultado, 0);
  if (resultado == -2) { perfisedit_fechar(); return; }
  if (resultado < 0) { pexIdentidade = 0; est = PEX_ERRO; return; }
  if (!resultado) return;
  pexIdentidade = 0;
  if (!perfis_item_ativo() && perfis_n() > 0) {
    if (perfis_acao(0) == PERFIL_ACAO_ENTRAR) perfis_definir_ativo(perfis_item(0)->indice);
    else perfis_exigir_escolha();
  }
  direto = 0;
  voltarLista();
}

#ifdef AJUSTES_TESTE
void perfisedit_teste_adiar(int ligado) { pexAdiarTeste = ligado; }
void perfisedit_teste_resultado(int resultado) { atomic_store(&pexResultado, resultado); }
int perfisedit_teste_camada(void) { return est; }
#endif

static void tituloPainel(GfxRect painel, const char *titulo, float a) {
  TxtLinha t = txt_linha_corta_bruta(PERFIS_TXT(TITLE), titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                    painel.w - 2 * PEX_PAD);
  txt_desenhar_alpha(t, painel.x + PEX_PAD, painel.y + PEX_PAD, a);
}

static void linhaDe(GfxRect r, int focada, float a) {
  unsigned cor = ajustes_vidro() ? (focada ? NV_C_GLASS_SEG_ON : NV_C_GLASS_KEY) :
                                   (focada ? NV_C_SOLID_SEG_ON : NV_C_SOLID_KEY);
  perfis_ui_cor(r, NV_R_TILE, cor, a);
  if (focada) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_anel(r, (float)NV_R_TILE / r.h, NV_FOCUS_RING_W, ar, ag, ab, a);
  }
}

static void desenharLinhas(GfxRect painel, int linhas, float linhaH, float gap, float a) {
  static const char *const rotulos[] = { "Renomear", "Cor", "Remover" };
  static const char *const icones[] = { "aj_pencil", "aj_palette", "aj_trash-2" };
  int lista = est == PEX_LISTA;
  for (int i = 0; i < linhas; i++) {
    GfxRect r = { painel.x + PEX_PAD, painel.y + PEX_LINHA_Y + i * (linhaH + gap),
                  painel.w - 2 * PEX_PAD, linhaH };
    const ContaPerfil *p = lista ? perfis_item(i) : NULL;
    const char *rotulo = lista ? p ? p->nome : i18n("Adicionar perfil") : i18n(rotulos[i]);
    unsigned tinta = i == foco ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
    TxtEstilo estilo = txt_papel(NV_TXT_ROW_SIZE, i == foco ? NV_TXT_ROW_FOCUS_WEIGHT : NV_TXT_ROW_WEIGHT);
    float lado = fminf(PEX_AVATAR, r.h - 2 * NV_SP_IN_BADGE);
    linhaDe(r, i == foco, a);
    GfxRect av = { r.x + NV_SP_ITEMS, r.y + (r.h - lado) * 0.5f, lado, lado };
    int remover = !lista && i == PEX_REMOVER;
    perfis_ui_cor(av, NV_R_COMPACT, remover ? NV_C_STATUS_RED_TINT : NV_C_SURFACE_ACTIVE, a);
    if (p) {
      char ini[5];
      size_t bytes = 1;
      while (bytes < sizeof ini - 1 && (p->nome[bytes] & 0xc0) == 0x80) bytes++;
      snprintf(ini, sizeof ini, "%.*s", (int)bytes, p->nome);
      perfis_ui_texto(txt_linha_bruta(PERFIS_TXT(LABEL_S), ini, GFX_TOK_BYTES(tinta), 255), av, a);
    } else {
      const float ladoIcone = NV_TXT_SECTION_SIZE;
      perfis_ui_icone((GfxRect){ av.x + (av.w - ladoIcone) * 0.5f, av.y + (av.h - ladoIcone) * 0.5f,
                                 ladoIcone, ladoIcone }, lista ? "aj_plus" : icones[i],
                       remover ? NV_C_STATUS_RED : tinta, a);
    }
    int protegido = p && perfis_acesso_protegido(p);
    float tx = av.x + av.w + NV_SP_FLOW00_COMPACT;
    TxtLinha t = txt_linha_corta_bruta(estilo, rotulo, GFX_TOK_BYTES(tinta), 255,
                                      r.x + r.w - tx - (protegido ? 2 * NV_SP_TV_SAFE : NV_SP_ITEMS));
    txt_desenhar_alpha(t, tx, r.y + (r.h - t.h) * 0.5f, a);
    if (protegido)
      perfis_ui_selo_pin(tx + t.w + NV_SP_ITEMS, r.y + r.h * 0.5f, 1, a);
    if (!desenhaAntigo && !gfx_transformado()) ponteiro_alvo(r.x, r.y, r.w, r.h, lista ? focarLista : focarAcao, NULL, i, 0);
  }
}

static void desenharCores(GfxRect painel, float a) {
  tituloPainel(painel, i18n("Cor"), a);
  float x = painel.x + PEX_PAD, y = painel.y + PEX_LINHA_Y;
  if (alvo < 0) {
    TxtLinha t = txt_linha_bruta(PERFIS_TXT(BODY), i18n("Novo perfil · próximo: salvar"),
                                 GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
    txt_desenhar_alpha(t, x, y, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    y += t.h + NV_SP_BLOCKS;
  }
  int selecionada = corSelecionada();
  float lado = fminf(PEX_COR_LADO, (painel.w - 2 * PEX_PAD - (PEX_COR_COLS - 1) * PEX_COR_GAP) / PEX_COR_COLS);
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  for (int i = 0; i < PEX_COR_TOTAL; i++) {
    GfxRect r = { x + (i % PEX_COR_COLS) * (lado + PEX_COR_GAP),
                  y + (i / PEX_COR_COLS) * (lado + PEX_COR_GAP + NV_SP_ICON_LABEL), lado, lado };
    float f = animFocoCor[i];
    float e = NV_BORDER_FLOW00_EMPHASIS * f * 0.5f;
    GfxRect c = { r.x - e, r.y - e, r.w + 2 * e, r.h + 2 * e };
    if (f > 0.01f) perfis_ui_brilho(c, NV_R_TILE, NV_BLUR_CAPSULE, NV_SP_FLOW00_CAPTION, a * f);
    perfis_ui_cor(c, NV_R_TILE, CORES[i], a);
    if (f > 0.01f) {
      float raio = (float)NV_R_TILE / c.h;
      // O aro de foco sempre toca o mesmo material, mesmo sobre a cor roxa.
      gfx_anel(c, raio, NV_BORDER_FLOW00_FIELD, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a * f);
      gfx_anel_fora(c, raio, 0, NV_BORDER_FLOW00_EMPHASIS, ar, ag, ab, a * f);
    }
    if (i == selecionada) {
      const float marca = NV_SP_FLOW00_INSET, glifo = NV_SP_ITEMS;
      float cx = c.x + c.w * 0.5f, cy = c.y + c.h * 0.5f;
      perfis_ui_cor((GfxRect){ cx - marca * 0.5f, cy - marca * 0.5f, marca, marca },
                    marca * 0.5f, NV_C_GLASS_BG, a * 0.8f);
      perfis_ui_icone((GfxRect){ cx - glifo * 0.5f, cy - glifo * 0.5f, glifo, glifo },
                       "aj_check", NV_C_GLASS_FG, a);
    }
    if (!desenhaAntigo && !gfx_transformado()) ponteiro_alvo(r.x, r.y, r.w, r.h, focarCor, NULL, i, 0);
  }
  perfis_ui_hint(x, painel.y + painel.h - PEX_PAD - NV_TXT_BODY_SIZE, "Voltar", "Voltar", 0, a);
}

static void desenharConfirma(GfxRect painel, float a) {
  const ContaPerfil *p = perfilAlvo();
  char tit[128];
  float pad = 32.0f, x = painel.x + pad, w = painel.w - 2.0f * pad;
  snprintf(tit, sizeof tit, i18n("Remover o perfil “%s”?"), p ? p->nome : i18n("perfil"));
  float y = modal21_cabecalho_relogio(painel, pad, painel.y + pad, tit, a);
  txt_bloco_corta(TXT_PAPEL_BODY_L,
                  i18n("O progresso, listas e ajustes deste perfil saem da conta. Não dá para desfazer."),
                  GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 28.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  const char *r0 = i18n("Cancelar");
  const char *r1 = i18n("Remover perfil");
  float natW[2] = { modal21_botao_largura(r0, NULL), modal21_botao_largura(r1, NULL) };
  float outW[2] = { natW[0], natW[1] };
  modal21_botoes_dividir(w, 2, natW, outW);
  float by = painel.y + painel.h - pad - MODAL21_BOTAO_H;
  GfxRect b0 = { x, by, outW[0], MODAL21_BOTAO_H };
  GfxRect b1 = { x + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H };
  modal21_botao(b0, r0, NULL, foco == 0, MODAL21_BTN_NORMAL, a);
  modal21_botao(b1, r1, NULL, foco == 1, MODAL21_BTN_PERIGO, a);
  if (!desenhaAntigo && !gfx_transformado()) {
    ponteiro_alvo(b0.x, b0.y, b0.w, b0.h, focarConfirma, ativarConfirma, 0, 0);
    ponteiro_alvo(b1.x, b1.y, b1.w, b1.h, focarConfirma, ativarConfirma, 1, 0);
  }
}

static void desenharNivel(Uint32 agora, float a, int fundoModal) {
  float w = (est == PEX_CONFIRMA) ? MODAL21_PERGUNTA_W : fminf(PEX_LARG, NV_TELA_W - 2 * NV_SP_ITEMS);
  int linhas = est == PEX_ACAO ? (podeRemover() ? 3 : 2) : perfis_n() + podeAdicionar();
  float gap = NV_SP_BLOCKS, linhaH = PEX_LINHA_H;
  float h = PEX_LINHA_Y + linhas * (linhaH + gap) + NV_TXT_BODY_SIZE + PEX_PAD;
  if (est == PEX_COR) h = alvo < 0 ? 380 : 331;
  else if (est == PEX_CONFIRMA) h = 256.0f;
  else if (est == PEX_SALVANDO) h = 346;
  else if (est == PEX_ERRO) h = 391;
  else if (linhas > 0 && h > NV_TELA_H - 2 * NV_SP_TV_SAFE) {
    h = NV_TELA_H - 2 * NV_SP_TV_SAFE;
    gap = NV_SP_BUTTONS;
    linhaH = (h - PEX_LINHA_Y - NV_TXT_BODY_SIZE - PEX_PAD) / linhas - gap;
  }
  GfxRect painel = { (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
  if (est == PEX_CONFIRMA && fundoModal)
    modal21_desenhar_fundo((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, painel, (float)NV_R_ISLAND_MODAL, a);
  else if (est == PEX_CONFIRMA && !ajustes_vidro())
    gfx_material_tv(painel, (float)NV_R_ISLAND_MODAL / painel.h, GFX_MAT_MODAL, a);
  else
    perfis_ui_painel(painel, a);
  if (est == PEX_COR) desenharCores(painel, a);
  else if (est == PEX_CONFIRMA) desenharConfirma(painel, a);
  else if (est == PEX_SALVANDO || est == PEX_ERRO) {
    int erro = est == PEX_ERRO;
    tituloPainel(painel, i18n("Gerenciar perfis"), a);
    float cx = NV_TELA_W * 0.5f;
    const float lado = NV_SP_FLOW00_PANEL;
    if (erro) perfis_ui_icone((GfxRect){ cx - lado * 0.5f, painel.y + 158.5f, lado, lado },
                               "aj_wifi-off", NV_C_STATUS_RED, a);
    else perfis_ui_spinner(cx, painel.y + 158.5f, agora, ajustes_animacoes_reduzidas(), a);
    unsigned cor = erro ? NV_C_STATUS_RED : NV_C_GLASS_FG_88;
    TxtLinha t = txt_linha_corta_bruta(PERFIS_TXT(BODY_L_STRONG), i18n(erro ?
        "Sem conexão. Suas alterações não foram salvas." : "Salvando..."),
        GFX_TOK_BYTES(cor), 255, w - 2 * PEX_PAD);
    txt_desenhar_alpha(t, cx - t.w * 0.5f, painel.y + 218.5f, a);
    if (erro) {
      float x = painel.x + PEX_PAD, y = painel.y + h - PEX_PAD - NV_TXT_BODY_SIZE;
      x = perfis_ui_hint(x, y, "OK", "Voltar à lista", 0, a) + NV_SP_ITEMS;
      perfis_ui_hint(x, y, "Voltar", "Voltar à lista", 0, a);
    }
  } else {
    const ContaPerfil *p = perfilAlvo();
    tituloPainel(painel, est == PEX_LISTA ? i18n("Gerenciar perfis") : p ? p->nome : "", a);
    desenharLinhas(painel, linhas, linhaH, gap, a);
    perfis_ui_hint(painel.x + PEX_PAD, painel.y + h - PEX_PAD - NV_TXT_BODY_SIZE,
                  "Voltar", est == PEX_LISTA ? "Fechar" : "Voltar à lista", 0, a);
  }
}

void perfisedit_desenhar(Uint32 agora) {
  if (!aberto || anim < 0.004f) return;
  int tecAberto = teclado_aberto();
  if (tecAberto && (teclado_fluxo00_ativo() || (direto && est == PEX_LISTA))) {
    teclado_desenhar(agora);
    return;
  }
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  int red = ajustes_animacoes_reduzidas();
  float old = red ? 1 - nivelP : fmaxf(0, 1 - 2.5f * nivelP);
  float op = red ? nivelP : anim_clamp((nivelP - 0.25f) / 0.75f, 0, 1);
  int temAntigo = old > 0.001f && nivelAnterior.est != est;
  float dx = red ? 0 : nivelSentido * NV_MOTION_ENTER_DY * (1 - nivelP);
  int fundoModalDireto = est == PEX_CONFIRMA && !temAntigo && fabsf(dx) <= 0.05f;
  if (!fundoModalDireto) {
    unsigned vtok = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    perfis_ui_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, vtok, anim);
  }
  if (temAntigo) {
    PEXEstado e = est;
    int f = foco, d = alvo, c = corNova;
    est = nivelAnterior.est; foco = nivelAnterior.foco;
    alvo = nivelAnterior.alvo; corNova = nivelAnterior.cor;
    desenhaAntigo = 1;
    desenharNivel(agora, anim * old, 0);
    desenhaAntigo = 0;
    est = e; foco = f; alvo = d; corNova = c;
  }
  if (fabsf(dx) > 0.05f) gfx_transformar(0, 0, 1, dx, 0);
  desenharNivel(agora, anim * op, fundoModalDireto);
  if (fabsf(dx) > 0.05f) gfx_sem_transformar();
  if (tecAberto) teclado_desenhar(agora);
}

#ifdef AJUSTES_TESTE
void perfisedit_teste_motion(float *a, float *np, int *dir) {
  if (a) *a = anim;
  if (np) *np = nivelP;
  if (dir) *dir = nivelSentido;
}
#endif
