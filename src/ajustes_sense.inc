// PERGUNTE AO SENSE, a pagina: a barra em cima da grade "O que o Nuvio faz?" e, no lugar da
// grade, a resposta feita dos proprios controles. A esquerda o que ele diz e o que da para
// mexer; a direita a previa viva da opcao, ou o que esta TV toca.
#include "sensetv.h"
#include "senseluz.h"
#include "streams.h"
#include "ajustes_sense_motor.inc"
enum { SI_DESFAZER = 0, SI_VALOR, SI_LIGA, SI_PASSO, SI_LINHA, SI_IR, SI_SUG };
#define SE_X   96.0f
#define SE_Y  206.0f
#define SE_W 1728.0f
#define SE_H  850.0f
#define SE_LE 812.0f
#define SE_FOLGA 28.0f
#define SE_DX 868.0f
#define SE_DW 860.0f
#define SE_BARRA_Y 104.0f
#define SE_BARRA_H  72.0f
static struct { GfxRect r; short t, p; } seIt[28];
static int seN, seFoco, seFT = -1, seFP, seOn, seDigita, seSujo, seQ;
static float seA, seT, sePensa, seCK;   // a pagina, o tempo da resposta, o "pensando", a troca da previa
static char seFrase[140];
static Folha seF;
static SenseLuz seLuz;
static NvMola seBarraM;
static PvCena seC[2];
static int seCx, seCop = -1, seCv, tourPerg;
static int seCaps[SC_N];
static SenseTvMatriz *seM;

static char sePedido[140];   // para o Sense completo: quem abre e o app.c
int ajustes_pediu_sense(char *b, size_t n) { if (!sePedido[0]) return 0; snprintf(b, n, "%s", sePedido); sePedido[0] = 0; return 1; }

static void seLer(void) {
  int h = -1, d = -1, e = -1, a = -1, t = -1, s = -1, sh = -1, e3 = -1, a3 = -1;
  stream_capacidades(&h, &d, &e, &a); stream_audio_capacidades(&t, &s, &sh, &e3, &a3);
  seCaps[SC_4K] = painel4k() ? 1 : -1; seCaps[SC_HDR] = h; seCaps[SC_DV] = d; seCaps[SC_HEVC] = e; seCaps[SC_AV1] = a;
  seCaps[SC_TRUEHD] = t; seCaps[SC_DTS] = s; seCaps[SC_DTSHD] = sh;
  if (seR.tipo == SE_TV && (seM || (seM = calloc(1, sizeof *seM)))) sensetv_avaliar(seM);
}
static void seMostrar(void) {   // a resposta pronta em seR entra em cena
  seOn = 1; seT = 0; seSujo = 1; seFoco = 0; seFT = -1; tourPerg = 0;
  sePensa = ajustes_animacoes_reduzidas() ? 0 : 0.42f;
  seLer();
  sense_luz_estado(&seLuz, sePensa > 0 ? SL_PENSANDO : seR.feito == 1 ? SL_FEITO : SL_PRONTO, 0);
}
static void sePerguntar(const char *s) { snprintf(seFrase, sizeof seFrase, "%s", s); seEntender(seFrase); seMostrar(); }
static void seSugerir(int k) {
  snprintf(seFrase, sizeof seFrase, "%s", i18n(SE_SUG[k].pt));
  if (SE_SUG[k].tipo == SE_TV) seTv(SE_SUG[k].k); else seReceita(SE_SUG[k].k);
  seMostrar();
}
static void seDigitar(void) {
  seDigita = 1;
  teclado_abrir_com("Pergunte ao Sense", "Diga o que você quer mudar ou saber", 120, AF_ALFA_FRASE, seOn ? seFrase : NULL);
  teclado_aceitar_utf8(1);
}
static int seTeclado(int r) {
  if (!seDigita || r == TECLADO_NADA) return 0;
  seDigita = 0;
  if (r == TECLADO_PRONTO && teclado_texto()[0]) sePerguntar(teclado_texto());
  teclado_esquecer(); afSujo = 1;
  return 1;
}
static void seFechar(void) { seOn = 0; tourPerg = 1; sense_luz_estado(&seLuz, SL_REPOUSO, 0); }
static void seVoltarAqui(void) { tourAbrir(); tourVis = 1; seOn = 1; seA = 1; seT = 9; seSujo = 1; }   // de um ajuste aberto pela resposta
static void seIr(int op) { tourAberto = 0; afIrPara(op, 0, 4); }
static void seMexer(int op, int v) {
  int antes = uxValorAtual(op);
  if (v == antes || pfBloqueado()) return;
  if (inativa(op) || uxRiscoFinal(op, v) || !definirValorDireto(op, v)) { seIr(op); return; }   // pede algo antes: resolve na tela dele
  if (op == seR.op) seR.feito = 0;
  seSujo = 1;
}

// --- A PREVIA ------------------------------------------------------------------------------
static int seOpFoco(void) { return seFT == SI_LINHA && seFP < seR.n ? seR.ops[seFP] : seR.op >= 0 ? seR.op : seR.n ? seR.ops[0] : -1; }
static void sePreparar(void) {
  int op = seOpFoco(), v, ed = uxEditor, o0 = uxOp, p0 = uxPendente;
  PvEst e;
  unsigned ch;
  if (seOn) emPreparar();
  if (!seOn || op < 0 || seR.tipo == SE_TV) return;
  v = seFT == SI_VALOR && op == seR.op ? rpValor(op, seFP) : uxValorAtual(op);
  pgPrevia(&e, op, v, PV_H21); e.H = PV_HP;
  if (!e.peca && e.tipo == PV_NADA) return;
  ch = pvChaveDe(&e) + (unsigned)(op * 131 + v);
  if (seCop != op || seCv != v) { if (seC[seCx].pronta) { seCx ^= 1; seCK = 0; } seC[seCx].pronta = 0; seCop = op; seCv = v; }
  uxEditor = 1; uxOp = op; uxPendente = v; pvSemSelo = 1;
  pvPrepararEsc(&seC[seCx], &e, ch, SE_DW / PV_W);
  uxEditor = ed; uxOp = o0; uxPendente = p0; pvSemSelo = 0;
}
static void sePreviaDes(GfxRect r, int p, float a) {
  float k = ajustes_animacoes_reduzidas() ? 1 : pgSuave(seCK);
  (void)p;
  gfx_cor(r, 28.0f / r.h, GFX_TOK_RGB(NV_C_HOME21_C_14161A), a);
  if (k < 1 && seC[seCx ^ 1].pronta) gfx_mini_desenhar(&seC[seCx ^ 1].mini, r, 28, a);
  if (seC[seCx].pronta) gfx_mini_desenhar(&seC[seCx].mini, r, 28, k * a);
}

// --- AS PECAS ------------------------------------------------------------------------------
static void sePont(int i, int b) { (void)b; if (i < seN) { seFoco = i; seFT = seIt[i].t; seFP = seIt[i].p; tourPerg = 0; seSujo = 1; } }
static int seItem(TfCena *c, GfxRect r, int t, int p) {
  int i = seN;
  if (seN >= (int)(sizeof seIt / sizeof *seIt)) return 0;
  seIt[seN].r = r; seIt[seN].t = (short)t; seIt[seN++].p = (short)p;
  tfAlvo(c, r, sePont, NULL, i, 0);
  return !tourPerg && seFT == t && seFP == p;
}
static void seEmbDes(GfxRect r, int p, float a) {
  if (p < 10000) { emDesenhar(p, r, r.h * 0.26f, a); return; }
  gfx_cor(r, 0.26f, GFX_TOK_RGB(NV_C_AJ_EMBLEMA_1), a);
  gfx_icone((GfxRect){ r.x + r.w * 0.5f - 12, r.y + r.h * 0.5f - 12, 24, 24 }, r2Icone(p - 10000), GFX_TOK_RGB(NV_C_GLASS_FG), 0.9f * a);
}
static void seAcesoDes(GfxRect r, int p, float a) { gfx_cor(r, 18.0f / r.h, 1, 1, 1, (float)p * 0.01f * a); }
static void seReguaDes(GfxRect r, int p, float a) {
  int claro = p >= 10000 && ajustes_foco_branco();
  float k = (float)(p % 10000) / 1000.0f;
  if (claro) gfx_cor(r, 0.5f, GFX_TOK_RGB(foco_tinta()), 0.16f * a); else gfx_cor(r, 0.5f, 1, 1, 1, 0.14f * a);
  gfx_cor((GfxRect){ r.x, r.y, fmaxf(r.h, r.w * k), r.h }, 0.5f, GFX_TOK_RGB(NV_C_SKY), a);
  gfx_cor((GfxRect){ r.x + (r.w - 18) * k, r.y + r.h * 0.5f - 9, 18, 18 }, 0.5f, GFX_TOK_RGB(claro ? foco_tinta() : NV_C_GLASS_FG), a);
}
// Um formato: verde fundo = toca, cinza = nao, ponto de interrogacao = a TV nao disse.
static void seCapDes(GfxRect r, int p, float a) {
  int i = p & 15, v = seCaps[i], alvo = p & 16;
  float raio = 24.0f / r.h, al = alvo || !(p & 32) ? 1 : 0.72f;
  TxtLinha n, s;
  a *= al;
  if (v > 0) acCorFunda(r, raio, NV_C_PRESSURE_OK, alvo ? 1.0f : 0.0f, a); else acNeutraFunda(r, raio, a);
  if (alvo && v <= 0) gfx_cor(r, raio, 1, 1, 1, 0.12f * a);
  gfx_cor((GfxRect){ r.x + 24, r.y + r.h * 0.5f - 24, 48, 48 }, 0.5f, 1, 1, 1, (v > 0 ? 0.18f : 0.08f) * a);
  gfx_icone((GfxRect){ r.x + 36, r.y + r.h * 0.5f - 12, 24, 24 }, v > 0 ? "aj_check" : v == 0 ? "aj_x" : "aj_circle-help", GFX_TOK_RGB(NV_C_GLASS_FG), (v > 0 ? 1.0f : 0.66f) * a);
  n = txt_linha_corta_bruta(TXT_G26B, SE_CAPS[i].nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - 116);
  s = txt_linha_corta_bruta(TXT_AJ_18, i18n(v > 0 ? "Esta TV toca" : v == 0 ? "Esta TV não toca" : "A TV não informou"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - 116);
  txt_desenhar_alpha(n, r.x + 92, r.y + r.h * 0.5f - 16 - n.h * 0.5f, a);
  txt_desenhar_alpha(s, r.x + 92, r.y + r.h * 0.5f + 17 - s.h * 0.5f, 0.72f * a);
}
static float seLinha(TfCena *c, float y, int k) {   // um ajuste da lista: muda aqui mesmo se for interruptor
  int op = seR.ops[k], f;
  GfxRect r = { 0, y, SE_LE, 84 };
  char v[160], p[260];
  const char *b = uxBloco(op);
  f = seItem(c, r, SI_LINHA, k);
  if (f) tfFoco(c, TFF_PLACA, r, 20); else tfLivre(c, acLinhaDes, r, 0);
  { int i, em = 0; for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) { int d = triDono(i); if (d >= 0) em = emDoItem(d); break; }
    tfLivre(c, seEmbDes, (GfxRect){ 18, y + 23, 61, 38 }, em ? em : 10000 + op); }
  snprintf(p, sizeof p, "%s%s%s", i18n(uxCaminho(op)), b[0] ? " › " : "", b[0] ? i18n(b) : "");
  tfTexto(c, TXT_G23B, seNome(op), 98, y + 29, 470, AC_FG, TF_ESQ);
  tfTexto(c, TXT_AJ_18, p, 98, y + 58, 470, f ? AC_88 : AC_66, TF_ESQ);
  if (ehInterruptor(op)) tfLivre(c, acChaveDes, (GfxRect){ SE_LE - 88, y + 24, PN_CHAVE_W, PN_CHAVE_H }, (uxValorAtual(op) == 0) | (f ? 2 : 0));
  else {
    uxValorTexto(op, uxValorAtual(op), v, sizeof v);
    tfTexto(c, TXT_AJ_ITEM, v, SE_LE - 56, y + 42, 190, AC_88, TF_DIR);
    tfIcone(c, "aj_chevron-right", SE_LE - 32, y + 42, 22, f ? AC_FG : AC_66);
  }
  return y + 92;
}
static float seControle(TfCena *c, float y) {   // o ajuste, inteiro, aqui
  int op = seR.op, k, n, ini, v = uxValorAtual(op), f;
  char b[160];
  if (OPCOES[op].tipo != OP_ESCOLHA && OPCOES[op].tipo != OP_NUMERO) return y;
  if (inativa(op) || soLeitura(op) || uxDepOculta(op)) return y;
  if (ehInterruptor(op)) {
    GfxRect r = { 0, y, SE_LE, 84 };
    f = seItem(c, r, SI_LIGA, 0);
    if (f) tfFoco(c, TFF_PLACA, r, 20); else tfLivre(c, acLinhaDes, r, 0);
    tfTexto(c, TXT_G26B, i18n(v == 0 ? "Ligado" : "Desligado"), 28, y + 42, 500, AC_FG, TF_ESQ);
    tfLivre(c, acChaveDes, (GfxRect){ SE_LE - 88, y + 24, PN_CHAVE_W, PN_CHAVE_H }, (v == 0) | (f ? 2 : 0));
    return y + 100;
  }
  if (OPCOES[op].tipo == OP_NUMERO) {
    GfxRect r = { 0, y, SE_LE, 116 };
    const Opcao *o = &OPCOES[op];
    f = seItem(c, r, SI_PASSO, 0);
    if (f) tfFoco(c, TFF_PLACA, r, 22); else tfLivre(c, acLinhaDes, r, 0);
    uxValorTexto(op, v, b, sizeof b);
    tfIcone(c, "aj_chevron-left", 40, y + 46, 28, v > o->min ? AC_FG : AC_38);
    tfTexto(c, TXT_G30B, b, SE_LE * 0.5f, y + 46, 500, AC_FG, TF_CEN);
    tfIcone(c, "aj_chevron-right", SE_LE - 40, y + 46, 28, v < o->max ? AC_FG : AC_38);
    tfLivre(c, seReguaDes, (GfxRect){ 40, y + 90, SE_LE - 80, 6 }, o->max > o->min ? (int)(1000.0f * (float)(v - o->min) / (float)(o->max - o->min)) + (f ? 10000 : 0) : 0);
    return y + 132;
  }
  n = rpN(op);
  for (k = 0; k < n && rpValor(op, k) != v; k++) { }
  if (seFT == SI_VALOR) k = seFP;
  ini = n > 8 ? (k / 2 - 1) * 2 : 0;   // janela de quatro linhas em volta do foco
  if (ini > (n + 1) / 2 * 2 - 8) ini = (n + 1) / 2 * 2 - 8;
  if (ini < 0) ini = 0;
  for (k = ini; k < n && k < ini + 8; k++) {
    GfxRect r = { (float)((k - ini) % 2) * 412.0f, y + (float)((k - ini) / 2) * 72.0f, 400, 64 };
    int val = rpValor(op, k), em = rpEhFonte(op) ? 0 : rpEmblema(op, k), on = val == v;
    float x = r.x + 22;
    f = seItem(c, r, SI_VALOR, k);
    if (f) tfFoco(c, TFF_PLACA, r, 18); else tfLivre(c, on ? seAcesoDes : acLinhaDes, r, 13);
    if (em) { tfLivre(c, seEmbDes, (GfxRect){ r.x + 14, r.y + 13.25f, 60, 37.5f }, em); x = r.x + 92; }
    uxValorTexto(op, val, b, sizeof b);
    tfTexto(c, on ? TXT_G23B : TXT_AJ_ITEM, b, x, r.y + 32, r.x + r.w - x - (on ? 54 : 18), AC_FG, TF_ESQ);
    if (on) tfIcone(c, "aj_check", r.x + r.w - 32, r.y + 32, 24, AC_FG);
  }
  n = n - ini > 8 ? 8 : n - ini;
  return y + (float)((n + 1) / 2) * 72.0f + 14;
}
static void seMontar(void) {
  TfCena *c;
  GfxRect pag = { 0, 0, SE_W, SE_H };
  char s[600], a[160], b[160];
  const char *tit = "", *txt = "";
  float y = 26, x;
  int i, n, f, etapa = seR.tipo * 1000 + (seR.op + 1) + seR.receita * 97 + seR.cap * 13, volta;
  for (volta = 0; volta < 2; volta++) {   // a segunda volta ja sabe quem esta em foco
    c = acMontar(&seF, 77, etapa, pag);
    c->h = SE_H; seN = 0; y = 26; tit = txt = "";
    s[0] = 0;
    switch (seR.tipo) {
      case SE_AJUSTE: tit = seNome(seR.op); txt = i18n(ajudaOpcao(seR.op)); break;
      case SE_LISTA:
        if (seR.receita) { tit = i18n(SE_RECEITAS[seR.receita - 1].tit); txt = i18n(SE_RECEITAS[seR.receita - 1].txt); }
        else { tit = i18n("Qual destes você quer?"); txt = i18n("Achei mais de um ajuste parecido. Nada mudou."); }
        break;
      case SE_TV:
        if (seR.cap == SC_TODAS) { tit = i18n("O que esta TV aguenta"); int k, sabe = 0; for (k = 0; k < SC_N; k++) sabe += seCaps[k] >= 0;
          txt = i18n(sabe ? "Medi nesta TV, agora. O Nuvio usa isto para escolher a fonte certa." : "Este aparelho não conta quais formatos toca. O Nuvio descobre tocando."); }
        else {
          int v = seCaps[seR.cap];
          snprintf(s, sizeof s, i18n(v > 0 ? "Sim, esta TV toca %s" : v == 0 ? "Esta TV não toca %s" : "Esta TV não informou %s"), SE_CAPS[seR.cap].nome); tit = s;
          txt = i18n(v > 0 ? "Quando a fonte tiver, o Nuvio aproveita. O som também depende da sua caixa ou receiver." : v == 0 ? "O Nuvio procura outra fonte, ou converte quando dá." : "Só dá para saber tocando. Abra um título com esse formato e veja o que aparece nas estatísticas do player.");
        }
        break;
      default: tit = i18n("Isso não parece um ajuste"); txt = i18n(seR.n ? "Achei estes nomes parecidos. Você também pode levar a pergunta ao Sense completo." : "Tente dizer o que incomoda, como “a legenda está pequena”. Ou leve a pergunta ao Sense completo."); break;
    }
    n = tfBloco(c, TXT_VOD_38B, tit, 0, y, SE_LE, 46, AC_FG, 2);
    y += 46.0f * (float)(n - 1) + 48;
    if (seR.tipo == SE_AJUSTE && seR.feito) {   // o que mudou, antes de tudo
      uxValorTexto(seR.op, seR.antes, a, sizeof a); uxValorTexto(seR.op, seR.depois, b, sizeof b);
      x = 0;
      tfIcone(c, seR.feito == 3 ? "aj_lock" : "aj_circle-check-big", 13, y + 14, 26, seR.feito == 3 ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_OK); x = 40;
      if (seR.feito == 1) {
        tfTexto(c, TXT_G26B, a, x, y + 14, 230, AC_66, TF_ESQ); x += fminf(230, tfLargura(TXT_G26B, a)) + 14;
        tfIcone(c, "aj_arrow-right", x + 12, y + 14, 24, AC_66); x += 38;
        tfTexto(c, TXT_G26B, b, x, y + 14, 260, AC_FG, TF_ESQ); x += fminf(260, tfLargura(TXT_G26B, b)) + 26;
        { float w = acBotaoLarg("aj_undo-2", i18n("Desfazer")); GfxRect r = { fminf(x, SE_LE - w), y - 14, w, AC_BT };
          f = seItem(c, r, SI_DESFAZER, 0);
          acBotao(c, r.x, r.y, 0, "aj_undo-2", i18n("Desfazer"), f, 1, sePont, NULL, seN - 1); }
      } else tfTexto(c, TXT_G23B, i18n(seR.feito == 2 ? "Já estava assim" : "Este eu não mudo sozinho. Abra para mudar."), x, y + 14, SE_LE - x, AC_FG, TF_ESQ);
      y += 76;
    }
    n = tfBloco(c, TXT_AJ_TEXTO, txt, 0, y, SE_LE - 20, 32, AC_88, 3);
    y += 32.0f * (float)n + 14;
    if (seR.tipo == SE_AJUSTE) y = seControle(c, y);
    else if (seR.tipo == SE_TV && seR.cap == SC_TODAS && seM) {
      static const int L[3] = { 4, 5, 6 };
      for (i = 0; i < 3; i++) if (L[i] < seM->nLinhas && seM->linhas[L[i]].valor[0]) y = acDado(c, 0, y, SE_LE, seM->linhas[L[i]].nome, seM->linhas[L[i]].valor);
      y += 14;
    }
    for (i = 0; i < seR.n; i++) y = seLinha(c, y, i);
    if (seR.tipo == SE_AJUSTE || seR.tipo == SE_NADA) {
      GfxRect r = { 0, y, SE_LE, 72 };
      const char *bl = seR.tipo == SE_AJUSTE ? uxBloco(seR.op) : "";
      f = seItem(c, r, SI_IR, 0);
      if (seR.tipo == SE_AJUSTE) snprintf(s, sizeof s, "%s%s%s", i18n(uxCaminho(seR.op)), bl[0] ? " › " : "", bl[0] ? i18n(bl) : "");
      acLinha(c, r, seR.tipo == SE_AJUSTE ? "aj_corner-down-right" : "aj_sparkles", i18n(seR.tipo == SE_AJUSTE ? "Abrir em Ajustes" : "Perguntar ao Sense completo"), seR.tipo == SE_AJUSTE ? s : i18n("Responde sobre filmes, séries e o resto do app"), f, sePont, NULL, seN - 1);
    }
    // A direita: a previa viva, ou os formatos.
    if (seR.tipo == SE_TV) for (i = 0; i < SC_N; i++)
      tfLivre(c, seCapDes, (GfxRect){ SE_DX + (float)(i % 2) * 436.0f, 26 + (float)(i / 2) * 134.0f, 424, 122 }, i | (i == seR.cap ? 16 : 0) | (seR.cap < SC_N ? 32 : 0));
    else if (seOpFoco() >= 0) {
      int op = seOpFoco();
      tfLivre(c, sePreviaDes, (GfxRect){ SE_DX, 26, SE_DW, SE_DW * 0.625f }, 0);
      tfTexto(c, TXT_G23B, seNome(op), SE_DX + 6, 26 + SE_DW * 0.625f + 36, SE_DW * 0.5f, AC_FG, TF_ESQ);
      tfTexto(c, TXT_AJ_18, pgEscopo(uxEscopo(op)), SE_DX + SE_DW - 6, 26 + SE_DW * 0.625f + 36, SE_DW * 0.45f, AC_66, TF_DIR);
    }
    // Embaixo: por onde continuar.
    tfTexto(c, TXT_AJ_18, i18n("Pergunte também"), 0, 760, 500, AC_66, TF_ESQ);
    for (i = 0, x = 0; i < SE_NSUG; i++) {
      const char *t = i18n(SE_SUG[i].pt);
      float w = acBotaoLarg(NULL, t);
      if (!strcmp(t, seFrase) || (seR.tipo == SE_SUG[i].tipo && (seR.tipo == SE_TV ? seR.cap : seR.receita - 1) == SE_SUG[i].k) || x + w > SE_W) continue;
      f = seItem(c, (GfxRect){ x, 784, w, AC_BT }, SI_SUG, i);
      acBotao(c, x, 784, 0, NULL, t, f, 1, sePont, NULL, seN - 1);
      x += w + 14;
    }
    for (i = 0; i < seN && !(seIt[i].t == seFT && seIt[i].p == seFP); i++) { }
    if (i < seN) { seFoco = i; break; }
    // Foco novo: o valor de agora, ou o primeiro.
    seFoco = 0;
    if (seFT < 0 && seR.tipo == SE_AJUSTE && seR.feito != 1) for (i = 0; i < seN; i++) if (seIt[i].t == SI_VALOR && rpValor(seR.op, seIt[i].p) == uxValorAtual(seR.op)) seFoco = i;
    if (!seN) break;
    seFT = seIt[seFoco].t; seFP = seIt[seFoco].p;
  }
  for (i = 0; i < c->n; i++) c->c[i].r.x += SE_FOLGA;   // o item em foco cresce sem encostar no recorte
  for (i = 0; i < seN; i++) seIt[i].r.x += SE_FOLGA;
  c->f.x += SE_FOLGA;
  tfPainelPronto(&seF, SE_H);
}

// --- AS TECLAS -----------------------------------------------------------------------------
static void seAndar(int dx, int dy) {   // o vizinho mais perto naquela direcao
  GfxRect a = seIt[seFoco].r;
  float ax = a.x + a.w * 0.5f, ay = a.y + a.h * 0.5f, melhor = 1e9f;
  int i, q = -1;
  for (i = 0; i < seN; i++) {
    GfxRect b = seIt[i].r;
    float bx = b.x + b.w * 0.5f, by = b.y + b.h * 0.5f, d;
    if (i == seFoco) continue;
    if (dx) { if ((bx - ax) * (float)dx < 8 || fabsf(by - ay) > (a.h + b.h) * 0.5f - 4) continue; d = fabsf(bx - ax); }
    else {
      float fora = fmaxf(0, fmaxf(b.x - (a.x + a.w), a.x - (b.x + b.w)));
      if ((by - ay) * (float)dy < 8) continue;
      d = fabsf(by - ay) * 4 + fora * 2 + fabsf(b.x - a.x) * 0.3f;
    }
    if (d < melhor) { melhor = d; q = i; }
  }
  if (q >= 0) { seFoco = q; seFT = seIt[q].t; seFP = seIt[q].p; }
  else if (dy < 0) tourPerg = 1;
}
static void seEvento(SDL_Keycode k) {
  seSujo = 1;
  if (uxVoltar(k)) { seFechar(); return; }
  if (sePensa > 0) return;
  if (tourPerg) {
    if (uxOk(k)) seDigitar();
    else if (k == SDLK_DOWN) tourPerg = 0;
    return;
  }
  if (!seN) { tourPerg = 1; return; }
  if (seFT == SI_PASSO && (k == SDLK_LEFT || k == SDLK_RIGHT)) { seMexer(seR.op, limita(seR.op, uxValorAtual(seR.op) + (k == SDLK_RIGHT ? 1 : -1) * (OPCOES[seR.op].passo > 0 ? OPCOES[seR.op].passo : 1))); return; }
  if (k == SDLK_LEFT) seAndar(-1, 0);
  else if (k == SDLK_RIGHT) seAndar(1, 0);
  else if (k == SDLK_UP) seAndar(0, -1);
  else if (k == SDLK_DOWN) seAndar(0, 1);
  else if (uxOk(k)) {
    tfTocar(&seF);
    switch (seFT) {
      case SI_DESFAZER: if (seDesfazer()) { seFT = -1; sense_luz_estado(&seLuz, SL_DESFEITO, 0); } break;
      case SI_VALOR: seMexer(seR.op, rpValor(seR.op, seFP)); break;
      case SI_LIGA: seMexer(seR.op, uxValorAtual(seR.op) == 0 ? 1 : 0); break;
      case SI_LINHA: if (ehInterruptor(seR.ops[seFP])) seMexer(seR.ops[seFP], uxValorAtual(seR.ops[seFP]) == 0 ? 1 : 0); else { int op = seR.ops[seFP]; if (OPCOES[op].tipo == OP_ESCOLHA || OPCOES[op].tipo == OP_NUMERO) { memset(&seR, 0, sizeof seR); seR.tipo = SE_AJUSTE; seR.op = op; seFT = -1; } else seIr(op); } break;
      case SI_IR: if (seR.tipo == SE_AJUSTE) seIr(seR.op); else { snprintf(sePedido, sizeof sePedido, "%s", seFrase); } break;
      case SI_SUG: seSugerir(seFP); break;
    }
  }
}

static void sePontBarra(int i, int b) { (void)i; (void)b; tourPerg = 1; }
static void seReset(int naBarra) { seOn = 0; seA = 0; seT = 0; sePensa = 0; tourPerg = naBarra; sense_luz_zera(&seLuz); seBarraM = nv_mola(naBarra, NV_MV_FOCO); }
static void seEsquecer(void) {   // nada da pergunta passa para outra visita, nem o teclado dela
  if (seDigita) { teclado_fechar_imediato(); teclado_resultado(); teclado_esquecer(); }
  if (uxBuscaLocal == 4) uxVeioBusca = uxBuscaLocal = 0;   // o Voltar de um ajuste nao reabre a resposta
  seDigita = 0; seFT = -1; seFrase[0] = sePedido[0] = 0;
  memset(&seR, 0, sizeof seR); seR.op = -1;
  seReset(0);
}
// As teclas do tour que sao do Sense; 0 = segue para a grade.
static int seTourEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (teclado_aberto()) { teclado_evento(e); return 1; }
  if (!triBladeLayout() || e->type != SDL_KEYDOWN) return 0;
  k = guiaVoltar(e->key.keysym.sym, e) ? SDLK_ESCAPE : e->key.keysym.sym;
  if (seOn) { seEvento(k); return 1; }
  if (tourPerg) {
    if (k == SDLK_ESCAPE) return 0;
    if (uxOk(k)) seDigitar(); else if (k == SDLK_DOWN) tourPerg = 0;
    return 1;
  }
  if (k == SDLK_UP && tourFoco < TOUR_COLS) { tourPerg = 1; return 1; }
  return 0;
}

// --- DESENHO E TEMPO -----------------------------------------------------------------------
static void seBarraDes(float a) {
  GfxRect r = { pgDx() + SE_X, SE_BARRA_Y, SE_W, SE_BARRA_H }, m = { r.x + 22, r.y + 18, 36, 36 };
  int red = ajustes_animacoes_reduzidas(), dica = !seOn || !seFrase[0], i;
  float v = triClamp(seBarraM.x, 0, 1), x = r.x + r.w - 26, e = 1 + 0.008f * seBarraM.x;
  if (a <= 0.004f) return;
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, e, 0, -NV_MV_FOCO_LIFT * v);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_AJ_PECA_101116), 0.88f * a);
  gfx_cor(r, 0.5f, 1, 1, 1, (0.05f + 0.09f * v) * a);
  sense_luz_desenhar(&seLuz, r, 36, red, a);
  if (!sense_marca_desenhar(&seLuz, m, red, a)) gfx_icone(m, "aj_sparkles", GFX_TOK_RGB(NV_C_GLASS_FG), a);
  { int cel = celb_digitar_disponivel(), voz = teclado_voz_disponivel();
    const char *const ic[3] = { "aj_keyboard", cel ? "aj_smartphone" : NULL, voz ? "aj_mic" : NULL };
    for (i = 0; i < 3; i++) if (ic[i]) { x -= 24; gfx_icone((GfxRect){ x, r.y + 24, 24, 24 }, ic[i], GFX_TOK_RGB(NV_C_GLASS_FG), (0.55f + 0.45f * v) * a); x -= 20; } }
  if (dica) {   // um exemplo por vez, trocando devagar
    float t = red ? 1 : fmodf(seT, 4.2f), k = red ? 1 : fminf(1, t / 0.35f) * fminf(1, (4.2f - t) / 0.35f);
    int q = red ? 0 : (int)(seT / 4.2f) % SE_NSUG;
    float w = pgTx(TXT_G26B, i18n("Pergunte ao Sense"), r.x + 78, r.y + 36, PG_FG, 520, a);
    pgTx(TXT_AJ_TEXTO, i18n(SE_SUG[q].pt), r.x + 78 + w + 24, r.y + 37, PG_FG, x - r.x - w - 130, 0.62f * k * a);
  } else pgTx(TXT_G26B, seFrase, r.x + 78, r.y + 36, PG_FG, x - r.x - 110, a);
  gfx_sem_transformar();
  if (tourAberto && a > 0.9f) ponteiro_alvo(r.x, r.y, r.w, r.h, sePontBarra, NULL, 0, 0);
}
static void seDesenhar(float a) {
  GfxRect pag = { pgDx() + SE_X - SE_FOLGA, SE_Y, SE_W + 2 * SE_FOLGA, SE_H };
  if (seA <= 0.004f || !seF.montou) return;
  if (sePensa > 0) { pgTx(TXT_G26B, i18n("Olhando os ajustes desta TV…"), pag.x + SE_FOLGA, pag.y + 40, PG_FG, 900, 0.7f * a * seA); return; }
  tfPainelDesenhar(&seF, pag, a * seA, seOn && !teclado_aberto());
}
static void seAtualizar(float dt) {
  int red = ajustes_animacoes_reduzidas(), i;
  if (!tourAberto && tourVis <= 0) {
    if (seF.aberta || seC[0].pronta || seC[1].pronta) { tfSumir(&seF); for (i = 0; i < 2; i++) { gfx_mini_liberar(&seC[i].mini); memset(&seC[i], 0, sizeof seC[i]); } seCop = -1; seA = 0; }
    return;
  }
  dt = fminf(dt, 0.05f);
  seT += dt;
  seA = pgRampa(seA, (float)seOn, dt, red ? 120.0f : 220.0f);
  seCK = red ? 1 : fminf(1, seCK + dt / 0.22f);
  for (i = 0; i < 2; i++) seC[i].idade += dt;
  nv_mola_vai(&seBarraM, tourPerg && !teclado_aberto(), tourPerg ? NV_MV_FOCO : NV_MV_DESFOCO); nv_mola_anda(&seBarraM, dt, red);
  if (sePensa > 0) {
    sePensa -= dt;
    if (sePensa <= 0) { sePensa = 0; seF.aberta = 0; seF.montou = 0; seSujo = 1; sense_luz_estado(&seLuz, seR.feito == 1 ? SL_FEITO : seR.tipo == SE_NADA ? SL_ERRO : SL_PRONTO, 0); }
  } else if (!seOn) sense_luz_estado(&seLuz, tourPerg ? SL_PRONTO : SL_REPOUSO, 0);
  sense_luz_passo(&seLuz, dt, 0, red);
  if (seOn && (seSujo || !seF.montou || ++seQ % 12 == 0)) {
    int nova = !seF.aberta;
    seSujo = 0; seMontar();
    if (nova && !red) { seF.troca = 0; seF.cena[seF.at ^ 1].n = 0; }   // a resposta chega em cascata
  }
  tfPainelAtualizar(&seF, dt);
}

// --- PARA O SENSE COMPLETO (ajustes.h) ------------------------------------------------------
static void seValorCurto(int op, int v, char *b, size_t n) { uxValorTexto(op, v, b, n); }
int ajustes_sense_entender(const char *frase, AjSenseEntendido *out) {
  SeResp guarda = seR, r;
  int i, caps[SC_N];
  memset(out, 0, sizeof *out); out->op = -1;
  if (!frase || !frase[0]) return AJ_ENT_NADA;
  montarTela();
  seSeco = 1; seEntender(frase); seSeco = 0;
  r = seR;
  out->op = r.op;
  if (r.tipo == SE_AJUSTE) {
    out->tipo = r.feito == 2 ? AJ_ENT_IGUAL : r.feito == 3 ? AJ_ENT_NAO_PODE : r.antes != r.depois ? AJ_ENT_MUDAR : AJ_ENT_AJUSTE;
    out->de = r.antes; out->para = r.depois;
    snprintf(out->titulo, sizeof out->titulo, "%s", seNome(r.op));
    seValorCurto(r.op, out->tipo == AJ_ENT_AJUSTE ? uxValorAtual(r.op) : r.antes, out->valDe, sizeof out->valDe);
    seValorCurto(r.op, r.depois, out->valPara, sizeof out->valPara);
  } else if (r.tipo == SE_LISTA) {
    out->tipo = r.receita ? AJ_ENT_PROBLEMA : AJ_ENT_OPCOES;
    out->receita = r.receita - 1;
    if (r.receita) { snprintf(out->titulo, sizeof out->titulo, "%s", i18n(SE_RECEITAS[r.receita - 1].tit)); snprintf(out->texto, sizeof out->texto, "%s", i18n(SE_RECEITAS[r.receita - 1].txt)); }
    for (i = 0; i < r.n && out->n < 8; i++, out->n++) {
      snprintf(out->linha[out->n][0], sizeof out->linha[0][0], "%s", seNome(r.ops[i]));
      if (OPCOES[r.ops[i]].tipo == OP_ACAO) snprintf(out->linha[out->n][1], sizeof out->linha[0][1], "%s", i18n("Abrir"));
      else seValorCurto(r.ops[i], uxValorAtual(r.ops[i]), out->linha[out->n][1], sizeof out->linha[0][1]);
    }
  } else if (r.tipo == SE_TV) {
    out->tipo = AJ_ENT_TV; out->receita = r.cap;
    memcpy(caps, seCaps, sizeof caps);
    seLer();
    for (i = 0; i < SC_N && out->n < 8; i++) if (r.cap == SC_TODAS || r.cap == i) {
      snprintf(out->linha[out->n][0], sizeof out->linha[0][0], "%s", SE_CAPS[i].nome);
      snprintf(out->linha[out->n++][1], sizeof out->linha[0][1], "%s", i18n(seCaps[i] > 0 ? "Toca" : seCaps[i] == 0 ? "Não toca" : "A TV não informou"));
    }
    memcpy(seCaps, caps, sizeof caps);
    snprintf(out->titulo, sizeof out->titulo, "%s", r.cap == SC_TODAS ? i18n("O que esta TV aguenta") : SE_CAPS[r.cap].nome);
  }
  seR = guarda;
  return out->tipo;
}
int ajustes_sense_mudar(int op, int de, int para, int desfazendo) {
  if (op < 0 || op >= AJ_N || uxValorAtual(op) != de || de == para || !seMutavel(op) || uxRiscoFinal(op, para) || !definirValorDireto(op, para)) return 0;
  ajSensePediu[op] = desfazendo ? 0 : uxValorAtual(op) + 1; ajSenseGen++;
  return 1;
}
