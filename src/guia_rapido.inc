#include "f05_mov.h"

// GUIA RAPIDO SOBRE O VIDEO (O-04), a cara de TV: tres canais, um bloco por
// programa e o cartao claro no foco. Teclas, tempo e foco sao os mesmos da
// banda antiga (desenharBanda), que segue no celular e no desktop.
// A superficie vai de borda a borda e segue para fora da tela embaixo, como a do
// Guia: programas saem pela direita e o quarto canal aparece cortado.
// O que a tela virtual (escala.h) passa da real, e o que a margem da esquerda
// anda para ficar no mesmo pixel. Zero em 100%.
#define GR_DX    (NV_TELA_W - NV_LAYOUT_REAL_W)
#define GR_DY    (NV_TELA_H - NV_LAYOUT_REAL_H)
#define GR_ESQ   (ANC(76.0f) - 76.0f)
#define GR_Y     (716.0f + GR_DY)
#define GR_H     400.0f            // 36 px depois da borda: os cantos de baixo nao aparecem
#define GR_SEG  (1880.0f + GR_DX + 40.0f - ANC(40.0f))   // o texto para aqui
#define GR_FX   (386.0f + GR_ESQ)  // comeco da faixa de tempo
#define GR_FW   (1555.0f + GR_DX - GR_ESQ)   // ate depois da borda direita
#define GR_MIN  (192.0f + (GR_DX - GR_ESQ) / GR_PPM)   // minutos na faixa
#define GR_PPM     8.1f            // 486 px por hora
#define GR_PASSO  85.0f
#define GR_CRESCE 29.0f            // o que o cartao em foco tem a mais que os outros
#define GR_N       3

static float grTopo, grTopoV, grTopoAlvo;   // primeira linha a vista, em posicao na lista (mola da rolagem)
static float grMinAlvo, grMinAnt;           // rolagem no tempo: o alvo de agora e o anterior (minutos)

static float grTx(TxtEstilo e, const char *s, unsigned tok, float x, float y, float max, float a) {
  TxtLinha l = txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(tok), 255, max);
  txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(tok));
  return (float)l.w;
}
static void grHoras(char *b, size_t n, const EpgProg *p) {
  char i[12], f[12];
  fmtHora(p->ini, i, sizeof i); fmtHora(p->fim, f, sizeof f);
  snprintf(b, n, "%s \xe2\x80\x93 %s", i, f);
}
static int grPosicao(void) {
  int i, n = focoCol;
  for (i = 0; i < focoLin; i++) n += linhaN(i);
  return n;
}
static int grTotal(void) {
  int i, n = 0, l = nLinhas();
  for (i = 0; i < l; i++) n += linhaN(i);
  return n;
}
static unsigned grHash(const char *t) {
  unsigned h = 2166136261u;
  for (; t && *t; t++) h = (h ^ (unsigned char)*t) * 16777619u;
  return h;
}
// Mistura de uma cor de texto com a tinta do cartao em foco, so no tom (sem
// textura nova por quadro).
static void grTom(TxtLinha l, unsigned tok, float tinta, float v, float x, float y, float a) {
  float r = anim_mistura(GFX_TOK_R(tok), tinta, v), g = anim_mistura(GFX_TOK_G(tok), tinta, v), b = anim_mistura(GFX_TOK_B(tok), tinta, v);
  txt_desenhar_tom(l, x, y, r, g, b, a * anim_mistura(GFX_TOK_A(tok), 1.0f, v));
}
// Titulo que cresce de 22/500 para 24/700 junto com o foco, como na grade.
static void grTitulo(const char *s, float f, unsigned tok, float tinta, float v, float x, float y, float mx, float a) {
  TxtLinha p = txt_linha_corta_bruta(txt_papel_vod(22, 500), s, 255, 255, 255, 255, mx);
  if (f <= 0.0f) { grTom(p, tok, tinta, v, x, y, a); return; }
  TxtLinha q = txt_linha_corta_bruta(txt_papel_vod(24, 700), s, 255, 255, 255, 255, mx);
  if (f >= 1.0f) { grTom(q, tok, tinta, v, x, y, a); return; }
  TxtLinha l = f > 0.5f ? q : p;
  float w = anim_mistura((float)p.w, (float)q.w, f), h = anim_mistura((float)p.h, (float)q.h, f);
  float r = anim_mistura(GFX_TOK_R(tok), tinta, v), g = anim_mistura(GFX_TOK_G(tok), tinta, v), b = anim_mistura(GFX_TOK_B(tok), tinta, v);
  txt_desenhar_rect(l, (GfxRect){ x, y, w, h }, r, g, b, a * anim_mistura(GFX_TOK_A(tok), 1.0f, v));
}
// Um programa. `h` e a altura da linha agora; `f` e o foco vivo do bloco: a
// placa acende no lugar (papel claro, ou o acento da pessoa) e o bloco cresce
// de 77 ate a linha. `vago` e o vao sem grade: o comeco e o fim dele sao as
// bordas da janela, entao nao mostra horario nem quanto falta.
// `rola` e a rolagem no tempo em curso, e `mxf` a largura do texto quando ela
// assentar. `mxp` e a largura antes da tecla. O titulo passa entre esses dois
// cortes sem recalcular as reticencias a cada quadro.
static void grCelula(const EpgProg *p, float x0, float x1, float y, float h, float f, time_t agoraT, float a, float texto, int vago,
                     int rola, float mxf, float mxp) {
  float hb = anim_mistura(77.0f, h, f), top = y + (h - hb) * 0.5f;
  GfxRect r = { x0, top, x1 - x0, hb };
  char s[80];
  float tinta = ajustes_foco_acento() ? (float)plrui_tinta() / 255.0f : 0.045f, mxa = fminf(x1, GR_SEG + 20.0f) - x0 - 40.0f;
  float mx = mxa, sai = 1.0f, minimo = f > 0.0f ? 30.0f : 60.0f;
  float v = anim_clamp((f - 0.42f) * 8.0f, 0.0f, 1.0f);
  if (r.w < 12.0f) return;
  // Encerrado e sem largura para o titulo (o texto pede 100): fica so a caixa
  // apagada, como na grade. Sumindo o bloco, a linha ficava com um buraco.
  float cabe = p->fim <= agoraT && f <= 0.0f ? anim_clamp((r.w - 100.0f) / 40.0f, 0.0f, 1.0f) : 1.0f;
  if (f < 1.0f) gfx_cor(r, 14.0f / hb, 1, 1, 1, (p->fim <= agoraT ? 0.028f : 0.05f) * a * (1.0f - f));
  if (f > 0.0f) {
    if (ajustes_foco_acento()) plrui_linha_foco(r, 16.0f, a * f);
    else {
      gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 36.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.4f * a * f);
      gfx_cor(r, 16.0f / hb, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), a * f);
    }
  }
  if (rola) {
    if (mxf >= minimo) mx = mxf;
    else {   // vai sair da faixa: apaga junto com o bloco
      mx = mxp >= minimo ? mxp : fminf((float)(p->fim - p->ini) / 60.0f * GR_PPM - 50.0f, GR_SEG + 20.0f - x0 - 40.0f);
      sai = anim_clamp((mxa - 20.0f) / 60.0f, 0.0f, 1.0f);
    }
  }
  if (mx < minimo) return;
  a *= texto * sai * cabe;
  if (a <= 0.002f) return;
  GfxRecorteAnt corte = { 0 };
  if (rola) corte = gfx_recorte_dentro(x0, top - 2.0f, fmaxf(0.0f, fminf(x1, GR_SEG + 20.0f) - x0), hb + 4.0f);
  // O que ja acabou recua, como na grade.
  unsigned ttl = p->fim <= agoraT ? NV_C_GLASS_FG_66 : NV_C_TEXT_PRIMARY;
  float ant = 0.0f;
  if (rola && mxp >= minimo && fabsf(mxp - mx) >= 1.0f) {
    TxtEstilo e = f > 0.5f ? txt_papel_vod(24, 700) : txt_papel_vod(22, 500);
    TxtLinha longa = txt_linha_corta_bruta(e, p->titulo, 255, 255, 255, 255, fmaxf(mxp, mx));
    ant = (float)f05_titulo_anterior(mxp, mxa, mx, longa.w);
  }
  if (ant > 0.0f) grTitulo(p->titulo, f, ttl, tinta, v, x0 + 20.0f, top + 12.0f, mxp, a * ant);
  if (ant < 1.0f) grTitulo(p->titulo, f, ttl, tinta, v, x0 + 20.0f, top + 12.0f, mx, a * (1.0f - ant));
  float fora = anim_clamp((0.48f - f) / 0.15f, 0.0f, 1.0f), em = anim_clamp((f - 0.42f) / 0.25f, 0.0f, 1.0f);
  if (!vago) grHoras(s, sizeof s, p);
  if (!vago && fora > 0.0f && mx > 100.0f) {
    // Bloco estreito: so o comeco, em vez de «18:47 –…».
    char ci[12];
    int longo = (float)txt_largura(txt_papel_vod(16, 500), s) > mx;
    if (longo) fmtHora(p->ini, ci, sizeof ci);
    grTx(txt_papel_vod(16, 500), longo ? ci : s, NV_C_GLASS_FG_66, x0 + 20.0f, top + 44.0f, mx, a * fora);
  }
  if (em > 0.0f) {
    float b = a * em * anim_clamp((hb - 96.0f) / 10.0f, 0.0f, 1.0f);   // a terceira linha so quando a caixa cobre
    float usado = 0.0f;
    if (!vago) {
      TxtLinha l = txt_linha_corta_bruta(txt_papel_vod(18, 500), s, 255, 255, 255, 255, mx);
      txt_desenhar_tom(l, x0 + 20.0f, top + 45.0f, tinta, tinta, tinta, a * em * 0.82f);
      if (agoraT >= p->ini && agoraT < p->fim) {
        char m[48];
        int falta = (int)((p->fim - agoraT + 59) / 60);
        snprintf(m, sizeof m, i18n("faltam %d min"), falta);
        snprintf(s, sizeof s, "%s \xc2\xb7 %s", i18n("Ao vivo"), m);
        // Bloco estreito: a forma curta, em vez de cortar o numero.
        if ((float)txt_largura(txt_papel_vod(18, 500), s) > mx) snprintf(s, sizeof s, i18n("Faltam %d min"), falta);
      } else if (p->ini > agoraT) snprintf(s, sizeof s, i18n("Começa em %d min"), (int)((p->ini - agoraT + 59) / 60));
      else snprintf(s, sizeof s, "%s", i18n("Já passou"));
      l = txt_linha_corta_bruta(txt_papel_vod(18, 500), s, 255, 255, 255, 255, mx);
      txt_desenhar_tom(l, x0 + 20.0f, top + 71.0f, tinta, tinta, tinta, b * 0.82f);
      usado = (float)l.w;
    }
    if (mx > usado + 170.0f) {
      TxtLinha as = txt_linha(txt_papel_vod(18, 600), i18n("Assistir"), 255, 255, 255, 255);
      TxtLinha ok = txt_linha_bruta(txt_papel_vod(18, 700), "OK", 255, 255, 255, 255);
      float xv = fminf(x1, GR_SEG + 20.0f) - 20.0f - (float)as.w;
      // Rolando, a caixa pode estar mais estreita que a final: entra quando cabe.
      float cabe = rola ? anim_clamp((mxa - usado - 130.0f) / 40.0f, 0.0f, 1.0f) : 1.0f;
      txt_desenhar_tom(as, xv, top + 71.0f, tinta, tinta, tinta, b * cabe);
      txt_desenhar_tom(ok, xv - 8.0f - (float)ok.w, top + 71.0f, tinta, tinta, tinta, b * cabe);
    }
  }
  if (rola) gfx_recorte_voltar(corte);
}
static void grLinha(GCanal *c, float y, float cresce, int foc, time_t ini, time_t tFoco, time_t agoraT, float a) {
  static char donoCel, donoVao;
  EpgProg pr[16];
  char s[120], fn[48];
  float h = 77.0f + GR_CRESCE * cresce, yc = y + GR_CRESCE * 0.5f * cresce;   // o canal fica no meio
  time_t fim = ini + (time_t)(GR_MIN * 60.0f);
  int i, n, tier = guia_canal_epg_tier(c->id, fn, sizeof fn);
  const char *logo = logoDe(c);
  unsigned canal = grHash(c->id);
  GfxRect pl = { 92.0f + GR_ESQ, yc + 17.0f, 44.0f, 44.0f };
  guia_logo_placa(logo, canalNome(c), pl, 12.0f, 0.0f, 0.0f, a);
  grTx(txt_papel_vod(22, 500), canalNome(c), NV_C_GLASS_FG, 150.0f + GR_ESQ, yc + 15.0f, c->fav ? 184.0f : 214.0f,
       a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), 1.0f, cresce));
  { const char *t = tier == EPG_TIER_PROVEDOR ? "Provedor" : tier == EPG_TIER_PUBLICO ? "Público (guia)" : tier == EPG_TIER_MANUAL ? "Manual" : "Sem grade";
    char k[32];
    snprintf(k, sizeof k, i18n("Canal %d"), c->numero);
    if (c->numero > 0) snprintf(s, sizeof s, "%s \xc2\xb7 %s", k, i18n(t)); else snprintf(s, sizeof s, "%s", i18n(t));
    { char *ctx = strstr(s, " (guia)"); if (ctx) *ctx = 0; }   // a chave traz o contexto para a traducao
    grTx(txt_papel_vod(16, 500), s, NV_C_GLASS_FG_66, 150.0f + GR_ESQ, yc + 44.0f, 214.0f, a); }
  if (c->fav) gfx_icone((GfxRect){ 340.0f + GR_ESQ, yc + 28.0f, 22.0f, 22.0f }, "pl_star-f", GFX_TOK_RGB(NV_C_GOLD), a);
  n = gFaixa(c, ini, fim, pr, 16);
  // O que falta andar ate a rolagem no tempo assentar (bandaMin chega em
  // tempoDesloc), e o quanto ja andou desde o alvo anterior.
  float desl = (bandaMin - tempoDesloc()) * GR_PPM, desp = (bandaMin - grMinAnt) * GR_PPM;
  int rola = fabsf(desl) > 0.5f;
  { float xl = GR_FX; int focado = 0;
    for (i = 0; i <= n; i++) {
      EpgProg v;
      float x0, x1, f;
      int alvo;
      // Vao sem programa (e o canal sem grade nenhuma): um bloco que diz isso.
      time_t de = i ? pr[i - 1].fim : ini, ate = i < n ? pr[i].ini : fim;
      if (de < ini) de = ini;
      if (ate > de + 5 * 60) {
        memset(&v, 0, sizeof v);
        x0 = GR_FX + (float)(de - ini) / 60.0f * GR_PPM; x1 = GR_FX + (float)(ate - ini) / 60.0f * GR_PPM - (i < n ? 10.0f : 0.0f);
        alvo = foc && !focado && tFoco >= de && tFoco < ate;
        focado |= alvo;
        v.titulo = i18n("Sem programação"); v.ini = de; v.fim = ate;
        // A chave sai de um programa vizinho, nunca de `de`: ele pode ser a
        // borda da janela, que anda a cada quadro da rolagem.
        int chave = (int)(canal ^ (unsigned)(i < n ? pr[i].ini : n ? pr[n - 1].fim : 0) * 2654435761u ^ 1u);
        f = foco_vivo(&donoCel, chave, alvo);
        // Vao estreito fora do foco fica so com o bloco: «Sem…» parece defeito.
        // Vale a largura de quando a rolagem assenta, e o texto acende no lugar.
        float s0 = i ? fmaxf(GR_FX, x0 + desl) : GR_FX, s1 = i < n ? x1 + desl : x1;
        float cabe = foco_vivo(&donoVao, chave, fminf(s1, GR_SEG) - s0 >= 220.0f);
        grCelula(&v, x0, x1, y, h, f, agoraT, a * anim_mistura(0.6f, 1.0f, f),
                 fmaxf(cabe, f), 1, rola, fminf(s1, GR_SEG + 20.0f) - s0 - 40.0f,
                 fminf(i < n ? x1 + desp : x1, GR_SEG + 20.0f) - (i ? fmaxf(GR_FX, x0 + desp) : GR_FX) - 40.0f);
      }
      if (i == n) break;
      x0 = fmaxf(xl, GR_FX + (float)(pr[i].ini - ini) / 60.0f * GR_PPM);
      x1 = GR_FX + (float)(pr[i].fim - ini) / 60.0f * GR_PPM;
      // Largura do texto do programa com a faixa deslocada de `d` pixels.
      float xi = GR_FX + (float)(pr[i].ini - ini) / 60.0f * GR_PPM, mxd[2];
      for (int j = 0; j < 2; j++) {
        float d = j ? desp : desl, s0 = fmaxf(GR_FX, xi + d), s1 = x1 + d;
        s1 = s1 >= GR_FX + GR_FW ? GR_FX + GR_FW : s1 - 10.0f;
        mxd[j] = fminf(s1, GR_SEG + 20.0f) - s0 - 40.0f;
      }
      if (x1 >= GR_FX + GR_FW) x1 = GR_FX + GR_FW; else x1 -= 10.0f;
      alvo = foc && !focado && tFoco >= pr[i].ini && tFoco < pr[i].fim;
      focado |= alvo;
      f = foco_vivo(&donoCel, (int)(canal ^ (unsigned)pr[i].ini * 2654435761u), alvo);
      grCelula(&pr[i], x0, x1, y, h, f, agoraT, a, 1.0f, 0, rola, mxd[0], mxd[1]);
      xl = x1 + 10.0f;
    } }
}
static void grDesenhar(float a, Uint32 agora) {
  static Uint32 tick;
  static char donoLin;
  time_t agoraT = time(NULL), iniAlvo = janelaIni(agoraT), ini, t;
  time_t tFoco = tempoDesloc() > 0 ? iniAlvo + 10 * 60 : agoraT;
  int direto = anim_politica_reduzida || anim_dt_quadro <= 0.0f, nasce = !tick || agora - tick > 200u;
  int ll[GR_N + 2], cc[GR_N + 2], n = 0, k, pos, total, i0, l, c;
  float g[GR_N + 2], dy = direto ? 0.0f : 40.0f * (1.0f - a), y, alvoTopo;
  char s[120], q[24];
  if (nLinhas() < 1 || !linhaItem(focoLin, focoCol)) return;
  tick = agora ? agora : 1;
  pos = grPosicao(); total = grTotal();
  // O foco fica na primeira linha; no fim da lista a janela para e ele desce.
  alvoTopo = (float)(total - GR_N < pos ? (total > GR_N ? total - GR_N : 0) : pos);
  if (nasce || direto) { bandaMin = grMinAlvo = grMinAnt = tempoDesloc(); bandaMinV = 0.0f; grTopo = grTopoAlvo = alvoTopo; grTopoV = 0.0f; }
  else {
    if (tempoDesloc() != grMinAlvo) { grMinAnt = grMinAlvo; grMinAlvo = tempoDesloc(); }
    bandaMin = bandaRolar(&bandaMinV, bandaMin / (float)G_L_PASSO_MIN, tempoDesloc() / (float)G_L_PASSO_MIN) * (float)G_L_PASSO_MIN;
    // Salto longo (categoria, volta ao inicio): anda so a ultima linha.
    if (fabsf(alvoTopo - grTopo) > 1.5f) grTopo = alvoTopo + (grTopo < alvoTopo ? -1.0f : 1.0f);
    // Tecla com a lista parada ou voltando: anda ja no primeiro quadro. Subindo,
    // a linha nova vem de baixo da regua e a mola parada a mostrava tarde.
    // Com a tecla presa a velocidade segue.
    if (alvoTopo != grTopoAlvo && grTopoV * (alvoTopo - grTopo) <= 0.0f)
      grTopoV = (alvoTopo - grTopo) * NV_MOLA2_SCROLL;
    grTopoAlvo = alvoTopo;
    grTopo = anim_mola2(&grTopoV, grTopo, alvoTopo, anim_dt_quadro, NV_MOLA2_SCROLL);
    if (fabsf(alvoTopo - grTopo) < 0.002f && fabsf(grTopoV) < 0.02f) { grTopo = alvoTopo; grTopoV = 0.0f; }
  }
  // Como a grade: pelo menos 20 min de passado a vista, para quem esta no ar
  // nunca virar uma sobra ilegivel depois da hora cheia.
  ini = iniAlvo - (agoraT % 1800 < 20 * 60 ? 30 * 60 : 0) + (time_t)lroundf((bandaMin - tempoDesloc()) * 60.0f);
  gfx_veu_css((GfxRect){ 0, 480.0f + GR_DY, NV_TELA_W, NV_TELA_H - 480.0f - GR_DY }, 0, 0.0f, 1.0f, 0.86f * a);
  { GfxRect p = { 0.0f, GR_Y + dy, NV_TELA_W, GR_H };
    const float gp[2] = { 0.0f, 1.0f };
    const unsigned k0 = (unsigned)((ajustes_vidro() ? 0.88f : 1.0f) * a * 255.0f + 0.5f), k1 = (unsigned)((ajustes_vidro() ? 0.95f : 1.0f) * a * 255.0f + 0.5f);
    const unsigned gc[2] = { (NV_C_HOME21_C_1B2029 & ~255u) | k0, (NV_C_GLASS_TINTA & ~255u) | k1 };
    gfx_degrade(p, 32.0f, 0, 2, gp, gc); }
  plrilha_relogio(a, -1.0);
  // A superficie acende primeiro e o conteudo entra por cima dela (MOVIMENTO 6):
  // os controles do player ja sairam e dois textos nao dividem o mesmo lugar.
  // No reduzido nada anda: o conteudo funde junto com a superficie.
  float ac = anim_politica_reduzida ? a : anim_clamp((a - 0.4f) / 0.6f, 0.0f, 1.0f);
  // Regua: horas cheias, e o "Agora" por cima da que estiver embaixo dele.
  y = GR_Y + dy;
  { int de = (int)alvoTopo + 1, ate = de + GR_N - 1 > total ? total : de + GR_N - 1;
    snprintf(s, sizeof s, i18n("Canais · %d–%d de %d"), de, ate, total);
    grTx(txt_papel_vod(16, 500), s, NV_C_GLASS_FG_66, 76.0f + GR_ESQ, y + 18.0f, 300.0f, ac); }
  { float xa = agoraT >= ini && agoraT < ini + (time_t)(GR_MIN * 60.0f) ? GR_FX + (float)(agoraT - ini) / 60.0f * GR_PPM : -1.0f, wa = 0.0f;
    if (xa >= 0.0f) {
      fmtHora(agoraT, q, sizeof q);
      snprintf(s, sizeof s, i18n("Agora %s"), q);
      wa = (float)txt_largura(txt_papel_vod(21, 700), s);
      xa = anim_clamp(xa, GR_FX + 5.0f, GR_SEG - wa - 14.0f);
      gfx_cor((GfxRect){ xa - 4.0f, y + 21.0f, 9.0f, 9.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), ac);
      grTx(txt_papel_vod(21, 700), s, NV_C_GLASS_FG, xa + 12.0f, y + 12.0f, 400.0f, ac);
    }
    for (t = ini - ini % 1800 + (ini % 1800 ? 1800 : 0); t < ini + (time_t)(GR_MIN * 60.0f) - 900; t += 1800) {
      float x = GR_FX + (float)(t - ini) / 60.0f * GR_PPM;
      struct tm lt;
      localtime_r(&t, &lt);
      if (lt.tm_min && t != ini) continue;
      if (xa >= 0.0f && x + 90.0f > xa - 8.0f && x < xa + wa + 30.0f) continue;
      fmtHora(t, q, sizeof q);
      grTx(txt_papel_vod(22, 500), q, NV_C_GLASS_FG_88, x, y + 13.0f, 140.0f, ac);
    } }
  // Linhas a vista: da primeira (parcial, se rolando) ate passar da borda.
  i0 = (int)floorf(grTopo);
  l = focoLin; c = focoCol;
  for (k = pos; k > i0 && vizinhoLista(&l, &c, -1); k--) {}
  for (k = pos; k < i0 && vizinhoLista(&l, &c, 1); k++) {}
  do { ll[n] = l; cc[n] = c; n++; } while (n < GR_N + 2 && i0 + n < total && vizinhoLista(&l, &c, 1));
  { float w = FOCO_MOLA_W + 12.0f * fmaxf(0.0f, fabsf(alvoTopo - grTopo) - 1.0f);
    for (k = 0; k < n; k++)
      g[k] = foco_mola(&donoLin, (int)grHash(linhaItem(ll[k], cc[k])->id), i0 + k == pos, w); }
  y += 50.0f - (grTopo - (float)i0) * (GR_PASSO + GR_CRESCE * g[0]);
  { GfxRecorteAnt clip = gfx_recorte_dentro(0.0f, GR_Y + dy + 42.0f, NV_TELA_W, NV_TELA_H - GR_Y - dy - 42.0f);
    for (k = 0; k < n; k++) {
      if (y > NV_TELA_H) break;
      grLinha(linhaItem(ll[k], cc[k]), y, g[k], i0 + k == pos, ini, tFoco, agoraT,
              // A que passa sob a regua (recorte em 42) apaga antes de o corte
              // fatiar as letras; cheia na posicao de repouso (50).
              ac * anim_clamp((y - GR_Y - dy - 16.0f) / 28.0f, 0.0f, 1.0f));
      y += GR_PASSO + GR_CRESCE * g[k];
    }
    { const float p[2] = { 0.0f, 1.0f };
      const unsigned v[2] = { NV_C_GLASS_TINTA & ~255u, (NV_C_GLASS_TINTA & ~255u) | (unsigned)(180.0f * a) };
      gfx_degrade((GfxRect){ 0.0f, 1020.0f + GR_DY, NV_TELA_W, 60.0f }, 0.0f, 0, 2, p, v); }
    gfx_recorte_voltar(clip); }
}
