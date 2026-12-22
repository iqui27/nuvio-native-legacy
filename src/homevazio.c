#include <stdlib.h>
#include <string.h>
#include "homevazio.h"
#include "addons.h"
#include "sessao.h"
#include "sync.h"
#include "gfx.h"
#include "text.h"
#include "idioma.h"
#include "layout.h"
#include "qrtex.h"
#include "descoberta.h"
#include "ponteiro.h"
#include "ajustes.h"
#include "nv_tokens.h"

#define HV_W 1240.0f
#define HV_H 520.0f
#define HV_PLACA 368.0f    // a placa branca do QR (ZM1Ie)
#define HV_QR_MARGEM 14.0f // da placa ate o primeiro modulo
int homevazio_ativo(int fileiras) {
  if (sessao_logada() && sync_estado() != SYNC_PRONTO && !sync_ultimo_ok()) return 0;
  if (fileiras || desc_montando()) return 0;
  if (!addons_n()) return 1;
  for (int i = 0; i < addons_n(); i++)
    if (addons_tem_catalogo(i)) return 0;
  return 1;
}

static GLuint texQr;
static int qrLado;   // modulos do simbolo, sem a margem de 4 que a textura traz
static GLuint qrTextura(void) {
  Qr q;
  if (!texQr && qr_gerar(&q, HOMEVAZIO_URL) && qr_textura_q(&texQr, &q)) qrLado = q.lado;
  return texQr;
}

static void ok(int a, int b) { (void)a; (void)b; sync_manual_addons(); }

static float token(TxtEstilo e, const char *t, unsigned cor, float x, float y, float w, float lh, int linhas, float a) {
  return txt_bloco(e, t, GFX_TOK_BYTES(cor), x, y, w, lh, GFX_TOK_A(cor) * a, linhas);
}

// ZM1Ie: cartao de 1240 x 520, o texto a esquerda, o botao embaixo e a placa do
// QR a direita. A margem do simbolo e a da placa: a branca que vem na textura
// fica fora do recorte.
void homevazio_desenhar(float alfa) {
  GfxRect p = { (NV_TELA_W - HV_W) * 0.5f, (NV_TELA_H - HV_H) * 0.5f + 40.0f, HV_W, HV_H };
  GfxRect placa = { p.x + p.w - HV_PLACA - 56.0f, p.y + (p.h - HV_PLACA) * 0.5f + 4.0f, HV_PLACA, HV_PLACA };
  float tx = p.x + 64.0f, tw = placa.x - tx - 64.0f, y = p.y + 70.0f, ar, ag, ab;
  unsigned tinta = (ajustes_tinta_sobre_acento() << 8) | 255u, brilho;
  GfxRect b;
  GLuint t;
  TxtLinha l;
  if (alfa <= 0.003f) return;
  gfx_vidro_ou_solido(p, (float)NV_R_PANEL_LG / p.h, GFX_VIDRO_DENS, 1.0f, GFX_TOK_RGB(NV_C_GLASS_SOLID), alfa);
  gfx_anel(p, (float)NV_R_PANEL_LG / p.h, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * alfa);
  l = txt_linha_corta(TXT_PAPEL_DISPLAY, "Sua Home está vazia", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
  txt_desenhar_alpha(l, tx, y, alfa);
  y += (float)l.h + 20.0f;
  y += token(TXT_PAPEL_BODY, "Configure seus add-ons no celular, na sua conta Nuvio. A TV acompanha sozinha.",
             NV_C_GLASS_FG_2, tx, y, tw, 28.0f, 3, alfa) + 20.0f;
  token(TXT_PAPEL_CAPTION, "Aponte a câmera do celular para o QR code e siga o guia.",
        NV_C_GLASS_FG_5, tx, y, tw, 22.0f, 2, alfa);
  // O botao e o unico alvo: sempre em foco, cheio no acento com o brilho dele.
  ajustes_acento(&ar, &ag, &ab);
  brilho = ((unsigned)(ar * 255.0f + 0.5f) << 24) | ((unsigned)(ag * 255.0f + 0.5f) << 16) |
           ((unsigned)(ab * 255.0f + 0.5f) << 8) | (unsigned)(72.0f * alfa);
  l = txt_linha(TXT_PAPEL_BODY_L_STRONG, "Sincronizar addons", GFX_TOK_BYTES(tinta), 255);
  b = (GfxRect){ tx, p.y + p.h - 64.0f - 76.0f, (float)l.w + 64.0f, 76.0f };
  gfx_sombra_caixa(b, b.h * 0.5f, 0.0f, (float)NV_SP_BUTTONS, (float)NV_SP_COLUMNS, brilho);
  gfx_cor(b, 0.5f, ar, ag, ab, alfa);
  txt_desenhar_alpha(l, b.x + (b.w - l.w) * 0.5f, b.y + (b.h - l.h) * 0.5f, alfa);
  ponteiro_alvo(b.x, b.y, b.w, b.h, NULL, ok, 0, 0);
  gfx_cor(placa, (float)NV_R_CARD / placa.h, 1, 1, 1, alfa);
  t = qrTextura();
  if (t && qrLado > 0) {
    float lado = HV_PLACA - 2.0f * HV_QR_MARGEM, folga = lado / (float)qrLado * 4.0f;
    GfxRecorteAnt rec = gfx_recorte_dentro(placa.x + HV_QR_MARGEM, placa.y + HV_QR_MARGEM, lado, lado);
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ placa.x + HV_QR_MARGEM - folga, placa.y + HV_QR_MARGEM - folga, lado + 2.0f * folga, lado + 2.0f * folga },
             t, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, alfa);
    gfx_recorte_voltar(rec);
  }
}

int homevazio_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  k = e->key.keysym.sym;
  if (k != SDLK_RETURN && k != SDLK_KP_ENTER && k != SDLK_SPACE) return 0;
  if (e->type == SDL_KEYDOWN && !e->key.repeat) ok(0, 0);
  return 1;
}
