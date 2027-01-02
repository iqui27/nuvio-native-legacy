// "Mais opcoes" da pagina do titulo — ver detmais.h.
#include "detmais.h"
#include "catalogo.h"
#include "faroltexto.h"
#include "desktop_native.h"
#include "detail.h"
#include "detail_acoes.h"
#include "travaui.h"
#include "ajustes.h"
#include "anim.h"
#include "focovivo.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "text.h"
#include "nv_tokens.h"
#include "tintafoco.h"
#include "okgesto.h"
// A ilha nasce na camada de quem chama: a tela e a da escala ATIVA.
#define NV_ESCALA_TELA_ATIVA
#include "escala.h"
#include <stdio.h>
#include <string.h>

// A ILHA E A DO MENU DO CARTAZ (ctxmenu.c, CTX_*): 420 de largura, linhas de
// 60 com 4 de vao, 14 de respiro, raio 32, icone de 24 a 20 da borda e 18 ate
// o rotulo. Mesma medida para a pessoa reconhecer a peca de outra tela.
#define DM_W      420.0f
#define DM_LINHA   60.0f
#define DM_GAP      4.0f
#define DM_PAD     14.0f
#define DM_RAIO    32.0f
#define DM_ICONE   24.0f
#define DM_BORDA   40.0f    // margem minima da tela
#define DM_ICONE_X     20.0f   // icone a 20 da borda da linha
#define DM_ICONE_ROTULO 18.0f  // e 18 ate o rotulo
#define DM_ICONE_MAIS  (26.0f / 64.0f)  // o glifo 26 do circular de 64 (KvIBz)
#define DM_SOMBRA_DY   24.0f   // $flow00-shadow da ilha (YZKiZ)
#define DM_SOMBRA_BLUR 60.0f
#define DM_SOLTA        0.08f   // fechando: daqui para baixo o circular ja e o da pagina
#define DM_CASCATA_MS   160.0f  // da primeira a ultima linha, no fim da abertura
#define DM_CONTEUDO_EM  0.6f    // o conteudo comeca com a superficie neste ponto
#define DM_MOLA_SAI    45.0f    // e sai mais rapido do que entra
// Rotulo das linhas: $txt-body-l (22/500); a cor vem do foco.
#define DM_TXT txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT)

// okArmado: a tecla fisica (okgesto_id) do OK descido na ilha; okLinha a
// linha focada nesse KEYDOWN.
static int aberto, n, foco, rol, okArmado, okLinha;
// A ACAO escolhida no menu NATIVO do macOS (detmais_escolha_nativa), entregue
// direto a quem abriu (detmais_pediu_nativa): sem par de Return sintetico, que
// o filtro de teclado/ponteiro poderia descartar. -1 = nenhuma.
static int nativaPend = -1;
static int linhas[DMAIS_N];
static float vis, visV, content, contentV;
static float rolY, rolYV;   // `rol` como a tela o ve: a lista corre, nao troca de pagina
static GfxRect origem;
static int temOrigem;
// Cinema B: menu compacto (29/12, fluxo-detalhes.pen "Mais opcoes · polimento"):
// 400 de largura, linhas de 52, letra 22 como os botoes, foco branco. `cbT` e o
// tempo desde que as linhas comecaram a entrar (cascata).
#define DM_CB_W     400.0f
#define DM_CB_LINHA  52.0f
#define DM_CB_GAP     2.0f
#define DM_CB_PAD    10.0f
#define DM_CB_RAIO   28.0f
#define DM_CB_GRUPO   9.0f   // respiro (e fio) entre os grupos
#define DM_CB_TOPO   67.0f   // a caixa sobe ate aqui (abaixo do cabecalho)
#define DM_CB_ICONE  22.0f
#define DM_CB_ROTULO 54.0f   // rotulo a 54 da borda da linha
#define DM_CB_SETA   22.0f
#define DM_L    (estiloCb ? DM_CB_LINHA : DM_LINHA)
#define DM_G    (estiloCb ? DM_CB_GAP : DM_GAP)
#define DM_P    (estiloCb ? DM_CB_PAD : DM_PAD)
static int estiloCb;
static float cbT;
void detmais_estilo_cb(int on) { estiloCb = on; }
static Uint32 tickAnt;
#ifdef NV_SHOT_HOOKS
// Capturas: a mola da superficie parada num ponto (F77sU, 50%); < 0 solta.
static float shotMola = -1.0f;
void detmais_shot_mola(float p) { shotMola = p; }
#endif

void detmais_abrir(const int disp[DMAIS_N]) {
  int i;
  n = 0;
  // Reaberta no meio do fechamento, a ilha continua da pose em que esta.
  if (vis < 0.01f) { cbT = 0.0f; rolY = rolYV = 0.0f; }
  // Os servidores moram no fim da lista de acoes (a ordem do miolo e a da
  // prancha), mas aparecem junto de Fontes.
  if (estiloCb) {
    // Tocar; descobrir e guardar; a pagina.
    static const int ORDEM[] = {
      DMAIS_INICIO, DMAIS_REWATCH, DMAIS_FONTES, DMAIS_PLEX, DMAIS_JELLYFIN, DMAIS_EMBY, DMAIS_REWATCH_FIM,
      DMAIS_VISTO, DMAIS_VISTO_SAI,
      DMAIS_EXPLORAR, DMAIS_LISTA, DMAIS_RECOMENDAR, DMAIS_TRILHA, DMAIS_MAIS_ASSIM, DMAIS_NAO_PARA_MIM,
      DMAIS_COMPARAR, DMAIS_SINOPSE, DMAIS_RESENHA_CELULAR, DMAIS_NOTA, DMAIS_TRAILER, DMAIS_LEMBRAR, DMAIS_JUNTOS,
      DMAIS_ARTE, DMAIS_ESTILO, DMAIS_TRAVAR };
    for (i = 0; i < (int)(sizeof ORDEM / sizeof *ORDEM); i++)
      if (disp && disp[ORDEM[i]]) linhas[n++] = ORDEM[i];
  } else {
    if (disp && disp[DMAIS_FONTES]) linhas[n++] = DMAIS_FONTES;
    for (i = DMAIS_PLEX; i <= DMAIS_EMBY; i++) if (disp && disp[i]) linhas[n++] = i;
    for (i = DMAIS_FONTES + 1; i < DMAIS_PLEX; i++) if (disp && disp[i]) linhas[n++] = i;
  }
  if (!n) return;
  aberto = 1; foco = 0; rol = 0; okArmado = 0; nativaPend = -1;
}
void detmais_fechar(void) { aberto = 0; okArmado = 0; }
void detmais_soltar_ok(void) { okArmado = 0; }
void detmais_zerar(void) {
  detmais_fechar(); rol = 0; rolY = rolYV = 0.0f; vis = visV = content = contentV = 0.0f;
  temOrigem = 0; tickAnt = 0;
}
int detmais_aberto(void) { return aberto; }
float detmais_visivel(void) { return vis; }
// A ilha esta no lugar do "…". No fim da volta ela ja e o circular: o botao
// acende por baixo enquanto ela se desfaz, em vez de esperar a cauda da mola.
int detmais_cobre(void) {
  // Reduzido: a caixa so acende, o circular fica por baixo ate ela cobrir.
  if (estiloCb && ajustes_animacoes_reduzidas()) return vis >= .96f;
  return vis >= (aberto ? .003f : DM_SOLTA);
}
int detmais_n(void) { return n; }
int detmais_acao(int l) { return l >= 0 && l < n ? linhas[l] : -1; }
int detmais_foco(void) { return foco; }

static char rotFontes[96];
void detmais_definir_fontes(const char *rotulo) {
  snprintf(rotFontes, sizeof rotFontes, "%s", rotulo ? rotulo : "");
}

const char *detmais_rotulo(int acao) {
  switch (acao) {
    case DMAIS_FONTES:     return rotFontes[0] ? rotFontes : "Fontes";
    case DMAIS_PLEX:       return "Plex";
    case DMAIS_JELLYFIN:   return "Jellyfin";
    case DMAIS_EMBY:       return "Emby";
    case DMAIS_LISTA:      return "Adicionar a uma lista";
    case DMAIS_VISTO:      return "Marcar como assistido";
    case DMAIS_VISTO_SAI:  return "Desmarcar como assistido";
    case DMAIS_NOTA:       return "Avaliar";
    case DMAIS_TRAILER:    return "Assistir trailer";
    case DMAIS_EXPLORAR:   return "Puxar o fio";   // abre o Explorar neste titulo
    case DMAIS_ARTE:       return "Trocar arte";
    case DMAIS_ESTILO:     return "Estilo da página";
    case DMAIS_RECOMENDAR: return "Recomendar a um amigo";
    case DMAIS_REWATCH: return "Reassistir do início";
    case DMAIS_REWATCH_FIM: return "Encerrar reassistida";
    case DMAIS_SINOPSE:    return "Ler sinopse";
    case DMAIS_TRILHA:     return "Siga esta trilha";
    case DMAIS_RESENHA_CELULAR: return "Escrever no celular";
    case DMAIS_INICIO:     return "Assistir do começo";
    case DMAIS_LEMBRAR:    return "Lembrar-me";
    case DMAIS_JUNTOS:     return "Assistir Juntos";
    case DMAIS_TRAVAR: {
      const CatItem *ci = detail_aberto() ? cat_item(detail_indice()) : NULL;
      return (ci && travaui_tem_trava(ci->imdb)) ? "Gerenciar trava" : "Travar série";
    }
    case DMAIS_COMPARAR:   return FT_COMPARAR_COM;
    case DMAIS_MAIS_ASSIM: return FT_MAIS_ASSIM;
    case DMAIS_NAO_PARA_MIM: return FT_NAO_E_PARA_MIM;
  }
  return "";
}
// Os glifos Lucide da prancha YZKiZ (layers, list-plus, rotate-ccw, repeat,
// check-check, file-text, sparkles, send, image, layout-template). As linhas
// que a prancha nao tem ficam com os de antes.
const char *detmais_icone(int acao) {
  switch (acao) {
    case DMAIS_FONTES:     return "aj_layers";
    // As marcas moram em art/marcas (gfx_icone conta de art/icones).
    case DMAIS_PLEX:       return "../marcas/plex";
    case DMAIS_JELLYFIN:   return "../marcas/jellyfin";
    case DMAIS_EMBY:       return "../marcas/emby";
    case DMAIS_LISTA:      return "aj_list-plus";
    case DMAIS_VISTO:      return "aj_check-check";
    case DMAIS_VISTO_SAI:  return "aj_x";
    case DMAIS_NOTA:       return "aj_star";
    case DMAIS_TRAILER:    return "aj_clapperboard";
    case DMAIS_EXPLORAR:   return "aj_sparkles";
    case DMAIS_ARTE:       return "aj_image";
    case DMAIS_ESTILO:     return "aj_layout-template";
    case DMAIS_RECOMENDAR: return "aj_send";
    case DMAIS_REWATCH: return "aj_repeat";
    case DMAIS_REWATCH_FIM: return "aj_x";
    case DMAIS_SINOPSE:    return "aj_file-text";
    case DMAIS_TRILHA:     return "aj_list-ordered";
    case DMAIS_RESENHA_CELULAR: return "aj_smartphone";
    case DMAIS_INICIO:     return "aj_rotate-ccw";
    case DMAIS_LEMBRAR:    return "aj_bell";
    case DMAIS_JUNTOS:     return "aj_users";
    case DMAIS_TRAVAR:     return "aj_lock";
    case DMAIS_COMPARAR:   return "aj_scale";
    case DMAIS_MAIS_ASSIM: return "aj_thumbs-up";
    case DMAIS_NAO_PARA_MIM: return "aj_x";
  }
  return "";
}

int detmais_servidor(int acao) {
  return acao >= DMAIS_PLEX && acao <= DMAIS_EMBY ? acao - DMAIS_PLEX : -1;
}

static int grupoCb(int acao);
// Os fios entre grupos acima da linha `l` (so no Cinema B).
static int fiosAte(int l) {
  int i, q = 0;
  if (!estiloCb) return 0;
  for (i = 1; i <= l && i < n; i++) q += grupoCb(linhas[i]) != grupoCb(linhas[i - 1]);
  return q;
}
static float alturaMenu(void) {
  float h = DM_P * 2.0f + (float)n * DM_L + (float)(n > 0 ? n - 1 : 0) * DM_G + (float)fiosAte(n - 1) * DM_CB_GRUPO;
  float maxH = NV_TELA_H - DM_BORDA * 2.0f;
  // Cinema B: do pe do "..." ate o cabecalho (dez linhas no Hero). Com mais
  // linhas (servidores, celular) a caixa desce alem do botao, para nenhuma
  // ficar escondida; so o que nao cabe na tela rola.
  if (estiloCb && temOrigem) maxH = NV_TELA_H - DM_BORDA - DM_CB_TOPO;
  return h < maxH ? h : maxH;
}
static int linhasVisiveis(void) {
  float livre = alturaMenu() - DM_P * 2.0f + DM_G - (float)fiosAte(n - 1) * DM_CB_GRUPO;
  int v = (int)((livre + DM_G) / (DM_L + DM_G));   // a folga absorve o arredondamento da origem (CB-22: dez linhas)
  if (v < 1) v = 1;
  return v < n ? v : n;
}
static void focoVisivel(void) {
  int v = linhasVisiveis(), maxRol = n - v;
  if (maxRol <= 0) { rol = 0; return; }
  if (foco < rol) rol = foco;
  else if (foco >= rol + v) rol = foco - v + 1;
  if (rol < 0) rol = 0;
  else if (rol > maxRol) rol = maxRol;
}

int detmais_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto) return -1;
  k = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP ? e->key.keysym.sym : 0;
  if (e->type == SDL_KEYUP && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    // So o OK descido AQUI conta: o KEYUP do OK que abriu a ilha nao escolhe.
    if (!okArmado || okgesto_id(e) != okArmado) return -1;
    okArmado = 0;
    foco = okLinha;
    // Rate opens a child island; retain this menu and its focused row.
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
    if (layout_desktop_ativo()) aberto=0;
    else
#endif
    if (detmais_acao(foco) != DMAIS_NOTA) aberto = 0;
    return detmais_acao(foco);
  }
  if (e->type != SDL_KEYDOWN) return -1;
  // ENQUANTO A ILHA NASCE (F77sU) nao ha linha visivel: Cima, Baixo e OK
  // esperam a superficie assentar (a mesma condicao do foco observado); Voltar
  // e Esquerda fecham a qualquer momento.
  if (!detmais_pronto() && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_UP || k == SDLK_DOWN))
    return -1;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!okArmado && !e->key.repeat) { okArmado = okgesto_id(e); okLinha = foco; }
    return -1;
  }
  if (okArmado && (k == SDLK_UP || k == SDLK_DOWN)) return -1;   // o OK descido segura a linha
  if (k == SDLK_UP && foco > 0) foco--;
  else if (k == SDLK_DOWN && foco + 1 < n) foco++;
  if (k == SDLK_UP || k == SDLK_DOWN) focoVisivel();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || k == SDLK_LEFT ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) detmais_fechar();
  return -1;
}

GfxRect detmais_caixa(GfxRect anc) {
  GfxRect r;
  float h = alturaMenu();
  if (estiloCb) {
    // CB-22: presa embaixo a esquerda no "...", cresce para cima e para a direita.
    r.w = floorf(DM_CB_W * txt_degrau() + 0.5f); r.h = h;   // a letra maior nao corta o rotulo
    r.x = anc.x;
    if (r.x + r.w > NV_TELA_W - DM_BORDA) r.x = NV_TELA_W - DM_BORDA - r.w;
    r.y = anc.y + anc.h - h;
    if (r.y < DM_CB_TOPO) r.y = DM_CB_TOPO;
    return r;
  }
  r.w = DM_W; r.h = h;
  r.x = anc.x;
  if (r.x + r.w > NV_TELA_W - DM_BORDA) r.x = NV_TELA_W - DM_BORDA - r.w;
  // Keep the source pill inside the final island: one surface stretches out.
  r.y = anc.y;
  if (r.y + r.h > NV_TELA_H - DM_BORDA) r.y = anc.y + anc.h - r.h;
  if (r.y < DM_BORDA) r.y = DM_BORDA;
  return r;
}

static void ptrFocar(int a, int b) { (void)b; if (aberto && a >= 0 && a < n) { foco = a; focoVisivel(); } }
static void ptrFora(int a, int b) { (void)a; (void)b; detmais_fechar(); }

static void pintar(GfxRect anc, float a, float p, float pc, int focoAnimado);

// Grupos da prancha CB-22, separados por $glass-divider: tocar e marcar;
// informacoes e recomendacoes; personalizacao.
static int grupoCb(int acao) {
  switch (acao) {
    case DMAIS_SINOPSE: case DMAIS_EXPLORAR: case DMAIS_RECOMENDAR: case DMAIS_TRILHA: case DMAIS_LISTA:
    case DMAIS_LEMBRAR: case DMAIS_JUNTOS:
    case DMAIS_MAIS_ASSIM: case DMAIS_NAO_PARA_MIM: case DMAIS_COMPARAR: case DMAIS_RESENHA_CELULAR:
    case DMAIS_NOTA: case DMAIS_TRAILER: return 1;
    case DMAIS_ARTE: case DMAIS_ESTILO: case DMAIS_TRAVAR: return 2;
    default: return 0;
  }
}
// As linhas do Cinema B: foco $accent-title com $accent-ink, aceso no lugar;
// icone 28 em $glass-fg-62, rotulo 28/600; "›" nas que abrem opcoes; as
// linhas entram em cascata ($motion-stagger-ms) quando a caixa ja tem lugar.
// f = quanto a linha esta acesa; cada linha acende e apaga no lugar.
static const char linhasFoco;
static float linhaFoco(int i, int animado) {
  return animado ? foco_vivo(&linhasFoco, linhas[i], i == foco) : (float)(i == foco);
}
// As linhas em cena enquanto a lista corre: a que sai e a que entra juntas.
static void faixaVisivel(int animado, int *ini, int *ult) {
  float y;
  focoVisivel();
  y = animado ? rolY : (float)rol;
  *ini = (int)y;
  *ult = (int)ceilf(y - 0.001f) + linhasVisiveis() - 1;
  if (*ini < 0) *ini = 0;
  if (*ult > n - 1) *ult = n - 1;
}
// A linha que passa da borda da janela some no respiro da caixa.
static float dobraRolagem(float k) {
  float fora = fmaxf(-k, k - (float)(linhasVisiveis() - 1));
  return 1.0f - anim_clamp(fora * 1.6f, 0.0f, 1.0f);
}
// A tinta multiplica uma linha BRANCA: nenhuma textura nova por quadro de foco.
#define TOM(a, b, f, r, g, bl) do { \
  (r) = anim_mistura(GFX_TOK_R(a), GFX_TOK_R(b), (f)); \
  (g) = anim_mistura(GFX_TOK_G(a), GFX_TOK_G(b), (f)); \
  (bl) = anim_mistura(GFX_TOK_B(a), GFX_TOK_B(b), (f)); } while (0)
static void linhasCb(GfxRect fim, GfxRect r, float pc, int animado) {
  int i, ini, ult;
  TxtEstilo est = TXT_CB_22B, estV = TXT_CB_19M;
  float lx = fim.x + DM_CB_PAD, lw = fim.w - DM_CB_PAD * 2.0f;
  const float ink[3] = { 0.043f, 0.047f, 0.055f };
  faixaVisivel(animado, &ini, &ult);
  gfx_recorte(r.x, r.y, r.w, r.h);
  for (i = ini; i <= ult; i++) {
    int acao = linhas[i];
    float k = (float)i - (animado ? rolY : (float)rol);
    GfxRect l = { lx, fim.y + DM_CB_PAD + k * (DM_CB_LINHA + DM_CB_GAP) + (float)(fiosAte(i) - fiosAte(ini)) * DM_CB_GRUPO, lw, DM_CB_LINHA };
    float ra = pc * dobraRolagem(k) * (ajustes_animacoes_reduzidas() ? 1.0f
                     : anim_atraso(cbT, 1, fmaxf(0, k) * fminf(DM_CASCATA_MS / (float)linhasVisiveis(), (float)NV_MOTION_STAGGER_MS), 180.0f));
    float f = linhaFoco(i, animado);
    float cr, cg, cb, ci, direita = l.x + l.w - 18.0f;
    TxtLinha t;
    cr = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), ink[0], f);
    cg = anim_mistura(GFX_TOK_G(NV_C_GLASS_FG), ink[1], f);
    cb = anim_mistura(GFX_TOK_B(NV_C_GLASS_FG), ink[2], f);
    ci = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_62), 1.0f, f);
    if (i > ini && grupoCb(acao) != grupoCb(linhas[i - 1]))
      gfx_cor((GfxRect){ l.x + 18.0f, l.y - (DM_CB_GRUPO + DM_CB_GAP) * 0.5f - 0.5f, l.w - 36.0f, 1.0f }, 0, 1, 1, 1, 0.12f * ra);
    if (ra <= 0.002f) continue;
    if (f > 0.004f) {
      const float p[2] = { 0.0f, 1.0f };
      unsigned c[2] = { NV_C_CORRIDA_C_FFFFFF_00 | (unsigned)(255.0f * f * ra), NV_C_CORRIDA_C_E9E8E4_00 | (unsigned)(255.0f * f * ra) };
      gfx_sombra_caixa(l, l.h * 0.5f, 0, 8, 20, (unsigned)(110.0f * f * ra));
      gfx_degrade(l, l.h * 0.5f, 0, 2, p, c);
    }
    gfx_icone((GfxRect){ l.x + 18.0f, l.y + (l.h - DM_CB_ICONE) * 0.5f, DM_CB_ICONE, DM_CB_ICONE },
              detmais_icone(acao), cr, cg, cb, ci * ra);
    if (acao == DMAIS_FONTES || acao == DMAIS_ESTILO || acao == DMAIS_EXPLORAR || detmais_servidor(acao) >= 0) {
      gfx_icone((GfxRect){ direita - DM_CB_SETA, l.y + (l.h - DM_CB_SETA) * 0.5f, DM_CB_SETA, DM_CB_SETA },
                "aj_chevron-right", cr, cg, cb, ci * ra);
      direita -= DM_CB_SETA + 14.0f;
    }
    // Para onde a linha leva, ou o que vale agora.
    if (acao == DMAIS_ESTILO || acao == DMAIS_EXPLORAR) {
      const char *val = acao == DMAIS_EXPLORAR ? i18n("Explorar") : i18n(ajustes_pagina_estilo_nome());
      TxtLinha v = txt_linha(estV, val, 255, 255, 255, 255);
      direita -= (float)v.w;
      txt_desenhar_tom(v, direita, l.y + (l.h - v.h) * 0.5f, cr, cg, cb, anim_mistura(0.50f, 0.60f, f) * ra);
      direita -= 14.0f;
    }
    // CB-22 (20/12): no Cinema B a reassistida aparece como "Rever do começo".
    t = txt_linha_corta(est, i18n(acao == DMAIS_REWATCH ? "Rever do começo" : detmais_rotulo(acao)), 255, 255, 255, 255,
                        direita - (l.x + DM_CB_ROTULO));
    txt_desenhar_tom(t, l.x + DM_CB_ROTULO, l.y + (l.h - t.h) * 0.5f, cr, cg, cb, ra);
    if (detmais_pronto()) ponteiro_alvo(l.x, l.y, l.w, l.h, ptrFocar, NULL, i, 0);
  }
  gfx_sem_recorte();
}

void detmais_desenhar(GfxRect anc, float a) {
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  if(layout_desktop_ativo()) {
    if(!aberto) { vis=0;return; }
    DesktopMenuItem items[DMAIS_N];
    for(int i=0;i<n;i++) {
      int action=linhas[i];
      const char *symbol=action==DMAIS_TRAILER?"film":action==DMAIS_RECOMENDAR?"person.2":action==DMAIS_VISTO||action==DMAIS_VISTO_SAI?"eye":action==DMAIS_RESENHA_CELULAR?"iphone":"ellipsis";
      items[i]=(DesktopMenuItem){i18n(detmais_rotulo(action)),symbol,action+1,action==DMAIS_VISTO_SAI,0};
    }
    SDL_Window *window=SDL_GL_GetCurrentWindow();int w=1280,h=800;
    if(window) SDL_GetWindowSize(window,&w,&h);
    detmais_resposta_nativa(desktop_native_menu(items,n,ponteiro_x()*w/NV_LAYOUT_REAL_W,ponteiro_y()*h/NV_LAYOUT_REAL_H)-1);
    return;
  }
#endif
  Uint32 agora = SDL_GetTicks();
  float dt = tickAnt ? (float)(Uint32)(agora - tickAnt) * 0.001f : 1.0f / 60.0f;
  tickAnt = agora;
  if (aberto && !temOrigem) { origem = anc; temOrigem = 1; }
  if (temOrigem) anc = origem;
  detmais_avancar(dt);
  int finishing = !aberto && vis < .003f && temOrigem;
  if (finishing) { temOrigem = 0; vis = visV = 0; }
  if ((!aberto && vis < 0.003f && !finishing) || n == 0 || a <= 0.002f) return;
  pintar(anc, a, anim_clamp(vis, 0.0f, 1.0f), content * a, 1);
}

// AS MOLAS (k22 a superficie, k26 o conteudo, que so entra com ela assentada)
// e o foco das linhas. detmais_desenhar chama a cada quadro; o teste, direto.
void detmais_avancar(float dt) {
  // Um movimento so: as linhas entram nos ultimos 40% da abertura; no Voltar a
  // superficie recolhe na hora e elas somem na frente dela.
  content = det_mola(&contentV, content, aberto && vis > DM_CONTEUDO_EM ? 1 : 0, dt,
                     aberto ? DMAIS_MOLA_CONTEUDO : DM_MOLA_SAI);
  vis = det_mola(&visV, vis, aberto ? 1 : 0, dt, DMAIS_MOLA_SUPERFICIE);
#ifdef NV_SHOT_HOOKS
  // Parada na pose do meio (F77sU), a captura mostra a superficie sem linhas.
  if (shotMola >= 0.0f) { vis = shotMola; visV = 0; if (vis <= .96f) content = contentV = 0; }
#endif
  // Cinema B: a cascata conta do momento em que o conteudo comeca a entrar.
  if (aberto && vis > DM_CONTEUDO_EM) cbT += dt;
  if (ajustes_animacoes_reduzidas()) { rolY = (float)rol; rolYV = 0.0f; }
  else rolY = anim_mola2(&rolYV, rolY, (float)rol, dt, NV_MOLA2_SCROLL);
}
// PRONTA = as linhas ja estao na tela: a superficie assentou e o conteudo esta
// pelo menos a meio caminho.
// Antes disso Cima/Baixo/OK nao andam (o foco observado tambem e vazio).
int detmais_pronto(void) { return aberto && vis > .96f && content >= .5f; }
void detmais_escolha_nativa(int linha) {
  if (!aberto || linha < 0 || linha >= n) return;
  foco = linha;
  nativaPend = linhas[linha];
  // O MENU NATIVO e modal e ja sumiu: a ilha fecha para TODA acao, Rate
  // inclusive (como o OK do teclado no layout do Mac). Aberta, o proximo
  // desenho chamaria desktop_native_menu de novo antes da reacao.
  aberto = 0;
  okArmado = 0;
}
// A RESPOSTA DO AppKit (DMAIS_* escolhido, < 0 = cancelou): o ramo nativo de
// detmais_desenhar entrega aqui. A acao sai uma vez por detmais_pediu_nativa.
void detmais_resposta_nativa(int acao) {
  int i;
  if (acao < 0) { detmais_fechar(); vis = 0; return; }
  for (i = 0; i < n; i++) if (linhas[i] == acao) { detmais_escolha_nativa(i); break; }
  if (i == n) detmais_fechar();
  vis = 0;
}
int detmais_pediu_nativa(void) { int a = nativaPend; nativaPend = -1; return a; }

// A SUPERFICIE DA PRANCHA: sombra $flow00-shadow (0, DM_SOMBRA_DY, blur
// DM_SOMBRA_BLUR), o backdrop desfocado ($blur-surface: o vidro do app, que
// le o quadro de tras desfocado; com "Vidro fosco" desligado ele sai chapado)
// e o miolo $glass-modal por cima, com o raio da ilha.
static void superficie(GfxRect r, float raio, float a) {
  if (r.h <= 0.0f || r.w <= 0.0f) return;
  gfx_sombra_caixa(r, raio, 0.0f, DM_SOMBRA_DY, DM_SOMBRA_BLUR,
                   (NV_C_FLOW00_SHADOW & NV_C_CORRIDA_C_FFFFFF_00) | (unsigned)(GFX_TOK_A(NV_C_FLOW00_SHADOW) * 255.0f * a));
  { int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    if (ajustes_vidro()) gfx_vidro_material(r, raio / r.h, 0.0f, a);
    gfx_vidro_sem_aro = rim; }
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_GLASS_MODAL), GFX_TOK_A(NV_C_GLASS_MODAL) * a);
  // CB-22 (qIBtq): o fio de 1 px na borda da caixa ($glass-seg).
  if (estiloCb) gfx_anel(r, raio / r.h, 1.0f, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * a);
}

// Num ponto FIXO da animacao o foco ja esta assentado na linha `foco`.
void detmais_pintar(GfxRect anc, float a, float p, float pc) { pintar(anc, a, p, pc, 0); }

static void pintar(GfxRect anc, float a, float p, float pc, int focoAnimado) {
  float raio;
  GfxRect fim, r;
  int i;
  // O CIRCULAR VIRA A ILHA: o retangulo sai do "..." (um disco) e cresce ate
  // a caixa final, e o raio vai de meia altura ate o da ilha. O conteudo so
  // entra na segunda metade, quando ja ha lugar para ele.
  fim = detmais_caixa(anc);
  // Movimento reduzido no Cinema B: a caixa aparece pronta, so por opacidade.
  if (estiloCb && ajustes_animacoes_reduzidas()) { a *= p; p = 1.0f; }
  r.x = anc.x + (fim.x - anc.x) * p;
  r.y = anc.y + (fim.y - anc.y) * p;
  r.w = anc.w + (fim.w - anc.w) * p;
  r.h = anc.h + (fim.h - anc.h) * p;
  raio = anc.h * 0.5f + ((estiloCb ? DM_CB_RAIO : DM_RAIO) - anc.h * 0.5f) * p;
  ponteiro_camada();
  if (aberto) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFora, 0, 0);
    // A SUPERFICIE e anteparo: um clique dentro dela (inclusive enquanto ela
    // nasce, sem linhas prontas) nao cai no "fora" e nao fecha a ilha.
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  if (focoAnimado && !aberto) a *= anim_clamp(p / DM_SOLTA, 0, 1);
  superficie(r, raio, a);
  // The original circular chip and its ellipsis dissolve into the same surface.
  float pill = 1 - anim_clamp(p * 5, 0, 1);
  if (pill > 0.002f) {
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * pill * a);
    float g = anc.w * DM_ICONE_MAIS;
    gfx_icone((GfxRect){anc.x+(anc.w-g)*.5f,anc.y+(anc.h-g)*.5f,g,g},
              "aj_ellipsis", GFX_TOK_RGB(NV_C_GLASS_FG), pill * a);
  }
  if (pc <= 0.002f) return;
  if (estiloCb) { linhasCb(fim, r, pc, focoAnimado); return; }
  gfx_recorte(r.x, r.y, r.w, r.h);
  { int ini, ult;
  faixaVisivel(focoAnimado, &ini, &ult);
  for (i = ini; i <= ult; i++) {
    float k = (float)i - (focoAnimado ? rolY : (float)rol), pl = pc * dobraRolagem(k);
    GfxRect l = { fim.x + DM_PAD, fim.y + DM_PAD + k * (DM_LINHA + DM_GAP),
                  fim.w - DM_PAD * 2.0f, DM_LINHA };
    float f = linhaFoco(i, focoAnimado);
    // FG e FG_66 sao a mesma tinta: so a opacidade anda.
    unsigned cor = NV_C_GLASS_FG;
    float ta = pl * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG), f);
    TxtLinha t;
    if (f > 0.01f && ajustes_player_foco) gfx_foco_pintar(l, 0.5f, f, pc);
    else if (f > 0.01f) gfx_cor(l, 0.5f, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * f * pl);
    gfx_icone((GfxRect){ l.x + DM_ICONE_X, l.y + (l.h - DM_ICONE) * 0.5f, DM_ICONE, DM_ICONE },
              detmais_icone(linhas[i]), GFX_TOK_RGB(cor), ta);
    t = txt_linha_corta(DM_TXT, i18n(detmais_rotulo(linhas[i])), GFX_TOK_BYTES(cor), 255,
                        l.w - DM_ICONE_X - DM_ICONE - DM_ICONE_ROTULO - DM_ICONE_X);
    txt_desenhar_alpha(t, l.x + DM_ICONE_X + DM_ICONE + DM_ICONE_ROTULO, l.y + (l.h - t.h) * 0.5f,
                       ta);
    // As linhas so recebem o ponteiro com a ilha pronta (a mesma condicao do
    // teclado e do foco observado): o primeiro foco de YZKiZ fica na 1a linha.
    if (detmais_pronto()) ponteiro_alvo(l.x, l.y, l.w, l.h, ptrFocar, NULL, i, 0);
  } }
  gfx_sem_recorte();
}
