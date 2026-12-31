// Consentimento do Sense: Pergunta (P2a) e Folha de opções (P2c/P2d).
#include "farolconsentui.h"
#include "farolconsent.h"
#include "faroltexto.h"
#include "farolrelatoriovisual.h"
#include "anim.h"
#include "ponteiro.h"
#include <stdio.h>

extern int ajustes_vaitocar(void) __attribute__((weak));
extern void ajustes_definir_vaitocar(int ligado) __attribute__((weak));

#define FCUI_ABRIR_MS 320.0f
#define FCUI_OPCOES "Opções do Sense"
#define FCUI_VER_OPCOES "Ver opções"
#define FCUI_PERGUNTA "Você escolhe se o Sense pode montar fileiras e dicas usando o servidor do Nuvio. Nada muda até você escolher."
#define FCUI_LOCAL "Fileiras e dicas são montadas só nesta TV. Nada vai ao servidor e o Sense não pergunta de novo."
#define FCUI_COMPAT "Compartilhar compatibilidade"
#define FCUI_COMPAT_SUB "Também informa ao Nuvio se cada vídeo tocou nesta TV, sem o título nem o endereço."
#define FCUI_ENVIO "Envia um resumo do seu gosto ao servidor."
#define FCUI_NUNCA "Nunca vai: seu perfil, amigos, endereços de fontes, senhas, IP e histórico."

typedef enum { FCUI_FECHADO, FCUI_PERGUNTA_ATIVA, FCUI_FOLHA } FcuiTela;
static FcuiTela tela, telaSaindo;
static int focoAtual = FCUI_B_AGORA_NAO;
static int vtPendente;
static float entrada;

static int vt_presente(void) { return ajustes_vaitocar && ajustes_definir_vaitocar; }

int farolconsentui_presente(void) { return 1; }
int farolconsentui_aberto(void) { return tela != FCUI_FECHADO; }
int farolconsentui_visivel(void) { return farolconsentui_aberto() || entrada > .002f; }
int farolconsentui_foco(void) { return focoAtual; }
int farolconsentui_vaitocar_pendente(void) { return vtPendente; }

void farolconsentui_abrir(void) {
  tela = FCUI_PERGUNTA_ATIVA;
  focoAtual = FCUI_B_AGORA_NAO;
  vtPendente = vt_presente() && ajustes_vaitocar();
  entrada = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
}

void farolconsentui_fechar(void) {
  if (tela != FCUI_FECHADO) telaSaindo = tela;
  tela = FCUI_FECHADO;
  if (ajustes_animacoes_reduzidas()) entrada = 0;
}

void farolconsentui_esquecer(void) {
  tela = FCUI_FECHADO;
  focoAtual = FCUI_B_AGORA_NAO;
  vtPendente = 0;
  entrada = 0;
}

static void confirmar(void) {
  if (tela == FCUI_PERGUNTA_ATIVA && focoAtual == FCUI_B_OPCOES) {
    tela = FCUI_FOLHA;
    focoAtual = FCUI_B_AGORA_NAO;
  } else if (focoAtual == FCUI_B_VAITOCAR) {
    vtPendente = !vtPendente;
  } else if (focoAtual == FCUI_B_SO_TV || focoAtual == FCUI_B_PERMITIR) {
    int permitir = focoAtual == FCUI_B_PERMITIR;
    if (!farolconsent_definir(permitir ? FAROL_CONSENT_SIM : FAROL_CONSENT_SO_TV)) return;
    if (vt_presente() && (ajustes_vaitocar() != 0) != vtPendente)
      ajustes_definir_vaitocar(vtPendente);
    farolconsentui_fechar();
  } else if (focoAtual == FCUI_B_AGORA_NAO) {
    farolconsentui_fechar();
  }
}

static void mover_folha(int passo) {
  int ordem[] = { FCUI_B_SO_TV, FCUI_B_PERMITIR, FCUI_B_AGORA_NAO, FCUI_B_AGORA_NAO };
  int n = 3;
  if (vt_presente()) { ordem[2] = FCUI_B_VAITOCAR; n = 4; }
  for (int i = 0; i < n; i++) {
    if (ordem[i] != focoAtual) continue;
    int p = i + passo;
    if (p >= 0 && p < n) focoAtual = ordem[p];
    break;
  }
}

void farolconsentui_evento(const SDL_Event *e) {
  if (!farolconsentui_aberto() || !e || e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (e->key.repeat) return;
    if (tela == FCUI_FOLHA) {
      tela = FCUI_PERGUNTA_ATIVA;
      focoAtual = FCUI_B_OPCOES;
      vtPendente = vt_presente() && ajustes_vaitocar();
    } else farolconsentui_fechar();
  } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (!e->key.repeat) confirmar();
  } else if (tela == FCUI_PERGUNTA_ATIVA) {
    if (k == SDLK_LEFT) focoAtual = FCUI_B_AGORA_NAO;
    if (k == SDLK_RIGHT) focoAtual = FCUI_B_OPCOES;
  } else {
    if (k == SDLK_UP) mover_folha(-1);
    if (k == SDLK_DOWN) mover_folha(1);
  }
}

void farolconsentui_atualizar(float dt) {
  int aberta = farolconsentui_aberto();
  if (ajustes_animacoes_reduzidas()) entrada = aberta ? 1 : 0;
  else entrada = anim_rampa(entrada, aberta ? 1 : 0, dt, aberta ? FCUI_ABRIR_MS : NV_MOTION_EXIT_MS);
}

static void pt_foco(int id, int nada) { (void)nada; focoAtual = id; }

static void alvo(GfxRect r, int id) {
  if (farolconsentui_aberto()) ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco, NULL, id, 0);
}

static void botao(GfxRect r, const char *rotulo, int id, float alfa) {
  fr_botao(r, i18n(rotulo), focoAtual == id, FR_TEXTO, alfa);
  alvo(r, id);
}

static void pergunta(float ox, float oy, float alfa) {
  const float pad = NV_SP_TV_SAFE, w = 840.0f - 2 * pad;
  const char *corpo = i18n(FCUI_PERGUNTA), *nota = i18n(FT_GOSTO_CONSENT_RODAPE);
  float corpo_h = fr_bloco(corpo, (GfxRect){ 0, 0, w, 0 }, FR_SUAVE, 0, 4);
  float nota_h = fr_bloco(nota, (GfxRect){ 0, 0, w, 0 }, FR_SUAVE, 0, 3);
  float h = 2 * pad + 36.0f + 3 * NV_SP_BLOCKS + corpo_h + nota_h + NV_SP_ITEMS + MODAL21_BOTAO_H;
  GfxRect r = { ox + 540, oy + (NV_TELA_H - h) * .5f, 840, h };
  float x = r.x + pad, y = r.y + pad + 36 + NV_SP_BLOCKS;
  fr_painel(r, 0, alfa);
  fr_topo(r, pad, r.y + pad, i18n(FT_GOSTO_CONSENT_TITULO), alfa);
  fr_bloco(corpo, (GfxRect){ x, y, w, 0 }, FR_SUAVE, alfa, 4);
  y += corpo_h + NV_SP_BLOCKS;
  fr_bloco(nota, (GfxRect){ x, y, w, 0 }, FR_SUAVE, alfa, 3);
  y += nota_h + NV_SP_BLOCKS + NV_SP_ITEMS;
  float bw = (w - NV_SP_BUTTONS) * .5f;
  botao((GfxRect){ x, y, bw, MODAL21_BOTAO_H }, FT_ACAO_AGORA_NAO, FCUI_B_AGORA_NAO, alfa);
  botao((GfxRect){ x + bw + NV_SP_BUTTONS, y, bw, MODAL21_BOTAO_H }, FCUI_VER_OPCOES, FCUI_B_OPCOES, alfa);
}

static float escolha(GfxRect r, int id, const char *icone, const char *titulo,
                     const char *corpo, float alfa) {
  const float borda = NV_SP_ITEMS, tx = r.x + 2 * borda + 24, tw = r.w - 3 * borda - 24;
  GfxRect texto = { tx, r.y + borda + 34, tw, 0 };
  int maxLinhas = id == FCUI_B_PERMITIR ? 7 : 4;
  float h = fr_bloco(corpo, texto, FR_SUAVE, 0, maxLinhas);
  r.h = h + 34 + 2 * borda;
  if (alfa <= .002f) return r.h;
  int emFoco = focoAtual == id;
  if (emFoco) fr_cor(r, NV_R_TILE, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_ROW_FOCUS, alfa);
  gfx_icone((GfxRect){ r.x + borda, r.y + borda, 24, 24 }, icone,
            GFX_TOK_RGB(NV_C_GLASS_FG), (emFoco ? 1.0f : .66f) * alfa);
  fr_texto(TXT_PAPEL_BODY_L, titulo, tx, r.y + borda, tw, FR_TEXTO, alfa);
  fr_bloco(corpo, texto, FR_SUAVE, alfa, maxLinhas);
  alvo(r, id);
  return r.h;
}

static void folha(float ox, float oy, float alfa) {
  char permitir[1440];
  size_t n = 0;
  const char *const *vai = farolconsent_vai_junto(&n);
  int usados = snprintf(permitir, sizeof permitir, "%s", i18n(FCUI_ENVIO));
  for (size_t i = 0; i < n && usados >= 0 && (size_t)usados < sizeof permitir; i++) {
    const char *separador = i == 0 || i + 1 == n ? "\n" : " · ";
    usados += snprintf(permitir + usados, sizeof permitir - (size_t)usados, "%s%s",
                       separador, i18n(vai[i]));
  }
  const char *local = i18n(FCUI_LOCAL), *compat = i18n(FCUI_COMPAT_SUB), *nunca = i18n(FCUI_NUNCA);
  const float w = 576, x = ox + 1264;
  GfxRect r = { ox + 1232, oy + 31, 640, 0 };
  GfxRect linha = { x, r.y + NV_SP_BUTTONS + 40 + NV_SP_BLOCKS, w, 0 };
  const char *rotCompat = i18n(FCUI_COMPAT);
  float hLocal = escolha(linha, FCUI_B_SO_TV, "aj_house", i18n(FT_GOSTO_LLM_SO_ESTA_TV), local, 0);
  float hPerm = escolha(linha, FCUI_B_PERMITIR, "aj_cloud", i18n(FT_GOSTO_CONSENT_PERMITIR), permitir, 0);
  float hCompat = vt_presente() ? escolha(linha, FCUI_B_VAITOCAR, "aj_activity", rotCompat, compat, 0) + 4 : 0;
  float hNota = fr_bloco(nunca, linha, FR_SUAVE, 0, 4);
  r.h = linha.y - r.y + hLocal + 4 + hPerm + hCompat + hNota + 2 * NV_SP_BLOCKS +
        NV_SP_IN_BADGE + MODAL21_BOTAO_H + NV_R_PANEL_LG;
  fr_painel(r, 1, alfa);
  fr_topo(r, NV_R_PANEL_LG, r.y + NV_SP_BUTTONS + 3, i18n(FCUI_OPCOES), alfa);
  escolha(linha, FCUI_B_SO_TV, "aj_house", i18n(FT_GOSTO_LLM_SO_ESTA_TV), local, alfa);
  linha.y += hLocal + 4;
  escolha(linha, FCUI_B_PERMITIR, "aj_cloud", i18n(FT_GOSTO_CONSENT_PERMITIR), permitir, alfa);
  linha.y += hPerm;
  if (hCompat > 0) {
    linha.y += 4;
    escolha(linha, FCUI_B_VAITOCAR, vtPendente ? "aj_check" : "aj_activity", rotCompat, compat, alfa);
    linha.y += hCompat - 4;
  }
  linha.y += NV_SP_BLOCKS;
  fr_bloco(nunca, linha, FR_SUAVE, alfa, 4);
  linha.y += hNota + NV_SP_BLOCKS + NV_SP_IN_BADGE;
  botao((GfxRect){ x, linha.y, 282, MODAL21_BOTAO_H }, FT_ACAO_AGORA_NAO, FCUI_B_AGORA_NAO, alfa);
}

// `oyPergunta` separado: em retrato a Pergunta centra na altura real (uma vez)
// e a Folha fica na grade 1920x1080 centrada. `veu` 0 quando quem chama ja
// cobriu a tela real.
static void desenhar_partes(float ox, float oyFolha, float oyPergunta, float a, int veu) {
  if (!farolconsentui_visivel()) return;
  float alfa = a * anim_suave(entrada);
  if (alfa <= .002f) return;
  if (veu) fr_veu(alfa);
  if ((tela == FCUI_FECHADO ? telaSaindo : tela) == FCUI_FOLHA) {
    float fx = ox, fy = oyFolha;
    if (ox > 0.0f && gfx_escala() < 1.0f) { fx = 1872.0f / gfx_escala() - 1872.0f; fy = 31.0f / gfx_escala() - 31.0f; }   // o canto real da pilula
    folha(fx, fy, alfa);
  } else pergunta(ox, oyPergunta, alfa);
}

void farolconsentui_desenhar(float ox, float oy, float a) {
  desenhar_partes(ox, oy, oy, a, 1);
}

// Para quem desenha direto na tela real (Explorar): no celular em retrato a
// grade 1920x1080 encolhe ate caber na largura, centrada como no Resolver, e os
// alvos do ponteiro seguem a mesma escala. O veu cobre a tela real inteira
// antes de encolher. Na TV e o desenho de sempre.
void farolconsentui_desenhar_tela(float a) {
  float fit = NV_TELA_W / NV_TELA_BASE_W, ant, alto;
  if (fit >= 1.0f) {
    farolconsentui_desenhar(0.0f, 0.0f, a);
    return;
  }
  if (!farolconsentui_visivel() || a * anim_suave(entrada) <= .002f) return;
  fr_veu(a * anim_suave(entrada));
  alto = NV_TELA_H / fit;
  ant = gfx_escala();
  gfx_escala_sair(fit);
  desenhar_partes(0.0f, (alto - NV_TELA_BASE_H) * 0.5f, (alto - NV_TELA_H) * 0.5f, a, 0);
  gfx_escala_sair(ant);
}
