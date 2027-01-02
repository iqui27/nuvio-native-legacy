// OK NO BOTAO DO CELULAR (Busca e Spotlight), um caminho so:
//   1. ja ha celular pareado: chama ele e a ilha diz o que fazer;
//   2. nao ha: a folha de conectar (companionui_digitar.inc). Ao conectar, volta ao 1;
//   3. sem o servico de pareamento: o cartao com o QR da rede local, como antes.
// OK de novo logo depois do aviso abre a folha: e a saida de quem quer outro celular
// ou esta com o pareado longe.
#ifndef NV_DIGITARCEL_H
#define NV_DIGITARCEL_H
#include "celbotao.h"
#include "companion.h"
#include "companionui.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "ajustes.h"
#include "motbusca.h"
#include "perfilinfantil.h"
#include "ponteiro.h"
#include "text.h"

#define DIGITARCEL_AVISO "digitar-celular"
#define DIGITARCEL_DENOVO_MS 12000u

// O aviso curto da ilha do relogio; aberto (AZUL ou CH+), diz quem e o aparelho e traz
// "Chamar de novo" e "Teclado da TV" (ilhasinais_pediu_digitar).
static inline const char *digitarcel_nome(char *dst, size_t n) {
  CompDispositivo d[COMP_MAX_DISPOSITIVOS];
  int q = companion_dispositivos(d, COMP_MAX_DISPOSITIVOS), k = 0;
  for (int i = 0; i < q; i++) if (d[i].online) { k = i; break; }
  snprintf(dst, n, "%s", q > 0 ? d[k].nome : "");
  return dst;
}
static inline void digitarcel_avisar(void) {
  const int liga = companion_conectado_n() > 0;
  IlhaAvisoEx e;
  IlhaModal m;
  memset(&e, 0, sizeof e); memset(&m, 0, sizeof m);
  char nome[COMP_NOME_MAX];
  digitarcel_nome(nome, sizeof nome);
  snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Digitar no celular"));
  snprintf(m.texto, sizeof m.texto, "%s", i18n(liga ? "O que você escrever no celular aparece aqui." : "Abra o Nuvio no celular para digitar"));
  // A propria ilha cresce no canto dela (a Folha de 640 do "Onde o + salva?"), sem
  // pergunta no meio da tela: uma linha com o aparelho e o botao do teclado.
  m.opcoes = 1; m.nBotoes = 2; m.tipo = liga ? ILHA_OK : ILHA_INFO;
  snprintf(m.botaoIcone[0], sizeof m.botaoIcone[0], "aj_smartphone");
  snprintf(m.opcaoNota[0], sizeof m.opcaoNota[0], "%.40s%s%s", nome, nome[0] ? " \xc2\xb7 " : "",
           i18n(liga ? "Celular conectado" : "Esperando o celular"));
  snprintf(m.botao[0], sizeof m.botao[0], "%s", i18n("Chamar de novo"));
  snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Teclado da TV"));
  if (layout_tv_ativo()) {   // o aparelho e as duas saidas, lado a lado
    m.opcoes = 0;
    snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Digitar no celular"));
    snprintf(m.cabIcone, sizeof m.cabIcone, "%s", liga ? "aj_check" : "aj_smartphone");
    snprintf(m.icone, sizeof m.icone, "aj_smartphone");
    snprintf(m.titulo, sizeof m.titulo, "%s", nome[0] ? nome : i18n("Celular"));
    snprintf(m.linha, sizeof m.linha, "%s", m.texto);
    snprintf(m.estado, sizeof m.estado, "%s", i18n(liga ? "Celular conectado" : "Esperando o celular"));
    m.texto[0] = 0;
    snprintf(m.botaoIcone[0], sizeof m.botaoIcone[0], "aj_refresh-cw");
    snprintf(m.botaoIcone[1], sizeof m.botaoIcone[1], "aj_keyboard");
  }
  if (celb_digitar_disponivel()) {   // quem esta de visita digita sem parear
    m.nBotoes = 3;
    snprintf(m.botao[2], sizeof m.botao[2], "%s", i18n("Celular de visita"));
    snprintf(m.botaoIcone[2], sizeof m.botaoIcone[2], "aj_qr-code");
  }
  e.chave = DIGITARCEL_AVISO; e.tipo = m.tipo; e.icone = "aj_smartphone";
  e.texto = i18n(liga ? "Digitar no celular" : "Esperando o celular");   // curto: a barra da Busca esta ao lado
  e.ms = 8000u; e.modal = &m; e.comHora = 1;
  ilha_avisar_ex(&e);
}
static inline int digitarcel_chamar(void) {
  CompDispositivo d[COMP_MAX_DISPOSITIVOS];
  if (companion_dispositivos(d, COMP_MAX_DISPOSITIVOS) <= 0 && companion_conectado_n() <= 0) return 0;
  if (!companion_chamar_celular("", COMP_MOTIVO_BUSCA)) return 0;
  digitarcel_avisar();
  return 1;
}
// "Celular de visita": encerra o chamado ao celular da casa e abre o QR. O campo fica como esta.
static inline void digitarcel_visita(int dono, const char *tituloQr) {
  companion_chamar_celular("", "cancelado");
  celb_abrir_visita(dono, tituloQr);
}
static inline void digitarcel_ok(int dono, const char *onde, const char *tituloQr) {
  static Uint32 chamou;
  Uint32 agora = SDL_GetTicks();
  if (!(chamou && agora - chamou < DIGITARCEL_DENOVO_MS) && digitarcel_chamar()) { chamou = agora ? agora : 1u; return; }
  chamou = 0;
  if (companion_disponivel()) {
    if (layout_tv_ativo()) companionui_abrir_digitar(i18n(onde)); else companionui_abrir_parear();
  } else if (celb_digitar_disponivel()) celb_abrir(dono, tituloQr);
}

// O CELULAR NO LUGAR DO TECLADO (dono, 25/12/2026). Ja pareado: na primeira vez a ilha
// do teclado pergunta se e para digitar sempre por ele. Com "Sempre" nao ha mais teclado
// nem cartao: a tela inteira e da busca e a ilha do relogio avisa ao abrir. OK no campo
// traz o teclado da TV so daquela vez. O modo so muda antes da primeira tecla: a lista
// de pareados pode chegar depois, e trocar o teclado sob o dedo perderia a letra.
enum { DC_TECLADO = 0, DC_PERGUNTA, DC_CELULAR };
typedef struct {
  int modo, foco, tocado, teclado, chamou;   // `teclado` = quer o da TV nesta abertura
  NvMola f[2];
  MotFoco mot;
} DcPainel;
typedef struct { float u; TxtEstilo tit, corpo, botao; } DcMedida;

static inline int digitarcel_modo(void) {
  CompDispositivo d[COMP_MAX_DISPOSITIVOS];
  static Uint32 visto;
  static int pareado;
  Uint32 agora = SDL_GetTicks();
  int v = ajustes_busca_celular();
  if (!layout_tv_ativo() || v == 2 || perfil_infantil_ativo() || !companion_disponivel()) return DC_TECLADO;
  if (!visto || agora - visto > 500u) {
    visto = agora ? agora : 1u;
    pareado = companion_conectado_n() > 0 || companion_dispositivos(d, COMP_MAX_DISPOSITIVOS) > 0;
  }
  return !pareado ? DC_TECLADO : v == 1 ? DC_CELULAR : DC_PERGUNTA;
}
static inline void dc_abrir(DcPainel *p) { memset(p, 0, sizeof *p); p->modo = digitarcel_modo(); }
static inline void dc_passo(DcPainel *p, int focado, float dt) {
  int m = p->teclado ? DC_TECLADO : digitarcel_modo();
  if (m != p->modo && (!p->tocado || !m)) p->modo = m;
  if (p->modo == DC_CELULAR && !p->chamou) { p->chamou = 1; digitarcel_chamar(); }
  for (int i = 0; i < 2; i++) {
    nv_mola_vai(&p->f[i], focado && p->foco == i ? 1.0f : 0.0f, focado && p->foco == i ? NV_MV_FOCO : NV_MV_DESFOCO);
    nv_mola_anda(&p->f[i], dt, anim_politica_reduzida);
  }
  motfoco_anda(&p->mot, dt);
}
// Cima/Baixo entre os dois botoes. 0 = nao tinha para onde ir.
static inline int dc_mover(DcPainel *p, int dy) {
  int f = p->foco + dy;
  if (f < 0 || f > 1) return 0;
  p->foco = f; motfoco_andou(&p->mot, 0, dy);
  return 1;
}
static inline void dc_teclado(DcPainel *p) { p->teclado = 1; p->modo = DC_TECLADO; }
// OK na pergunta: 1 = teclado da TV, 2 = sempre o celular.
static inline int dc_ok(DcPainel *p) {
  motfoco_toque(&p->mot);
  if (p->foco == 1) { ajustes_definir_busca_celular(2); dc_teclado(p); return 1; }
  ajustes_definir_busca_celular(1); p->modo = DC_CELULAR; p->chamou = 1;
  digitarcel_chamar();
  return 2;
}
static inline void dc_botao(DcPainel *p, int i, GfxRect r, const char *rot, const DcMedida *m, int focado, PonteiroFn focar, float a) {
  float f = anim_clamp(p->f[i].x, 0, 1), tom = anim_mistura(243.0f, (float)ajustes_tinta_foco(), f) / 255.0f;
  TxtLinha l = txt_linha_corta(m->botao, rot, 255, 255, 255, 255, r.w - 40.0f * m->u);
  if (ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, focar, NULL, i, 0);
  int mot = mot_ini(r, &p->f[i], focado && p->foco == i ? &p->mot : NULL, 1.03f, 0.0f);
  if (ajustes_vidro()) gfx_cor(r, 20.0f * m->u / r.h, 1, 1, 1, .08f * a);
  else gfx_cor(r, 20.0f * m->u / r.h, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
  mot_brilho_s = focado && p->foco == i ? p->mot.idade : -1.0f;
  mot_pilula(r, 20.0f * m->u, f * a);
  mot_brilho_s = -1.0f;
  txt_desenhar_tom(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, tom, tom, tom, a);
  mot_fim(mot);
}
// A pergunta. `r` = o miolo da ilha, onde ficaria a grade de teclas.
static inline void dc_desenhar(DcPainel *p, GfxRect r, const DcMedida *m, int focado, PonteiroFn focar, float a) {
  const float u = m->u, disco = 96.0f * u, bh = 64.0f * u, x = r.x + 12.0f * u, w = r.w - 24.0f * u;
  const int liga = companion_conectado_n() > 0;
  float y = r.y + 12.0f * u, s = 10.0f * u;
  GfxRect c = { x, y, disco, disco };
  char nome[COMP_NOME_MAX];
  TxtLinha l;
  if (ajustes_vidro()) gfx_cor(c, .5f, 1, 1, 1, .09f * a); else gfx_cor(c, .5f, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
  gfx_icone((GfxRect){ c.x + disco * .27f, c.y + disco * .27f, disco * .46f, disco * .46f }, "aj_smartphone", GFX_TOK_RGB(NV_C_GLASS_FG), a);
  y += disco + 28.0f * u;
  y += txt_bloco_corta(m->tit, i18n("Digitar sempre pelo celular?"), GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 40.0f * u, a, 3) + 12.0f * u;
  y += txt_bloco_corta(m->corpo, i18n("O teclado sai daqui e você escreve no Nuvio do celular. Dá para mudar em Ajustes."),
                       GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 31.0f * u, GFX_TOK_A(NV_C_GLASS_FG_88) * a, 4) + 18.0f * u;
  if (digitarcel_nome(nome, sizeof nome)[0]) {
    l = txt_linha_corta_bruta(m->corpo, nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 24.0f * u);
    if (liga) gfx_cor((GfxRect){ x, y + (l.h - s) * .5f, s, s }, .5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
    else gfx_cor((GfxRect){ x, y + (l.h - s) * .5f, s, s }, .5f, 1, 1, 1, .5f * a);
    txt_desenhar_alpha(l, x + 22.0f * u, y, GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  }
  dc_botao(p, 0, (GfxRect){ r.x, r.y + r.h - 2.0f * bh - 12.0f * u, r.w, bh }, i18n("Sim, sempre"), m, focado, focar, a);
  dc_botao(p, 1, (GfxRect){ r.x, r.y + r.h - bh, r.w, bh }, i18n("Teclado da TV"), m, focado, focar, a);
}
#endif
