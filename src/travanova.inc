// Fluxo 07 · NOVA TRAVA e GERENCIAR (pranchas ULZGU e f9Lrz0). Incluido por
// src/travaui.c. Tres perguntas numa pagina so: com quem, como e se pede PIN.
// A frase ao lado do botao repete a escolha em palavras.
#define TN_X    530.0f
#define TN_W   1294.0f
#define TN_D    110.0f        // rosto
#define TN_PASSO 146.0f

static void alvoTrava(GfxRect r, int l, int c, int ptr) {
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ptrModalAlvo, NULL, l, c);
}

static void tnPlaca(GfxRect r, float raio, float f, int marcado, float a) {
  unsigned cor = ajustes_vidro() ? marcado ? NV_C_GLASS_SEG_ON : NV_C_GLASS_CHIP : marcado ? NV_C_SOLID_SEG_ON : NV_C_SOLID_CHIP;
  float red, green, blue;
  if (f < 1.f) tuCorTok(r, raio / r.h, cor, (1.f - f) * a);
  if (f <= 0.f) return;
  acentoRGB(&red, &green, &blue);
  gfx_cor(r, raio / r.h, red, green, blue, a * f);
}
static unsigned tnTinta(float f) {
  return tuMisturaTok(NV_C_GLASS_FG, plrui_tinta() > 127 ? NV_C_GLASS_FG : NV_C_GLASS_TINTA, plrui_tinta_f(f));
}

static void tnGente(float y, float a, int ptr) {
  static float rol, vel;
  int n = genteN(), foco = linha == R_PESSOAS || linha == R_AMIGOS ? genteIndice() : -1;
  float vis = floorf(TN_W / TN_PASSO), max = fmaxf(0.f, ((float)n - vis) * TN_PASSO);
  static float alvo;
  if (foco >= 0) alvo = fmaxf(0.f, fminf(max, ((float)foco - vis + 2.f) * TN_PASSO));
  if (alvo > max) alvo = max;
  rol = anim_mola2_reduzida(&vel, rol, alvo, anim_dt_quadro, NV_MOLA2_SCROLL, anim_politica_reduzida || anim_dt_quadro <= 0);
  for (int g = 0; g < n; g++) {
    int l, c;
    genteDe(g, &l, &c);
    int amigo = l == R_AMIGOS;
    const TuAmigo *am = amigo ? &modalAmigos[c] : NULL;
    const TravaPerfil *p = amigo ? NULL : trava_perfil(c);
    static const char donoSel[2];
    float on = foco_vivo(&donoSel[amigo], c, amigo ? selAmigos[c] : sel[c]), f = focoAnim[l][c < 16 ? c : 15];
    float x = TN_X + TN_PASSO * (float)g - rol, borda = tuClamp01((TN_X + TN_W + 20.f - x - TN_D) / 60.f) * tuClamp01((x - TN_X + 60.f) / 60.f);
    if (borda <= 0.f || (!amigo && !p)) continue;
    float ia = a * borda, k = 1.f + .12f * f, d = TN_D * k;
    GfxRect av = { x + (TN_D - d) * .5f, y + (TN_D - d) * .5f, d, d };
    if (f > .01f) gfx_sombra_caixa_sob(av, d * .5f, 0, 14, 30, NV_C_FLOW00_SHADOW, ia * f);
    tuCorTok(av, .5f, NV_C_GLASS_SOLID, ia);      // a cena nao vaza pelo rosto apagado
    float ra = ia * anim_mistura(.55f + .35f * f, 1.f, on);
    if (amigo) rec_avatar_estilo(av, am->avatar, am->nome, am->id, ra, -1);
    else rostoPerfil(av, p->indice, ra);
    const char *nome = amigo ? am->nome : p->nome;
    TxtLinha nl = txt_linha_corta(f > .5f ? TU_TXT_T22B : TU_TXT_BODY_L, nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, TN_PASSO - 8.f);
    txt_desenhar_alpha(nl, x + (TN_D - nl.w) * .5f, y + TN_D + 22.f - nl.h * .5f + 6.f * f, ia);
    char sub[96];
    int t, e;
    if (amigo) { t = am->t; e = am->e; } else posicaoConhecida(p->indice, &t, &e);
    if (amigo && am->convidado) snprintf(sub, sizeof sub, "%s", i18n("Convidado"));
    else if (t && e) snprintf(sub, sizeof sub, i18n("T%d · E%d"), t, e);
    else snprintf(sub, sizeof sub, "%s", amigo ? i18n("outra casa") : i18n("não começou"));
    TxtLinha sl = txt_linha_corta(TU_TXT_CAPTION, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, TN_PASSO - 8.f);
    txt_desenhar_alpha(sl, x + (TN_D - sl.w) * .5f, y + TN_D + 50.f - sl.h * .5f, GFX_TOK_A(NV_C_GLASS_FG_66) * ia);
    // O marcado tem um certo verde no pe do rosto; os outros, um circulo vazio.
    GfxRect ck = { av.x + av.w - 34.f, av.y + av.h - 34.f, 36, 36 };
    if (on < 1.f) { gfx_cor(ck, .5f, 0, 0, 0, .45f * ia * (1 - on)); gfx_anel(ck, .5f, 2, 1, 1, 1, .5f * ia * (1 - on)); }
    if (on > 0.f) {
      tuCorTok(ck, .5f, NV_C_STATUS_GREEN, ia * on);
      gfx_icone((GfxRect){ ck.x + 8, ck.y + 8, 20, 20 }, "aj_check", GFX_TOK_RGB(NV_C_BG), ia * on);
    }
    alvoTrava((GfxRect){ x, y, TN_D, TN_D + 64 }, l, c, ptr && borda > .9f);
  }
}

static void tnModos(float y, float a, int ptr) {
  static const char *const TIT[] = { "Mesma TV", "Cada um na sua hora" };
  static const char *const SUB[] = { "Um play conta para todos", "Ninguém passa na frente" };
  static const char dono;
  int fora = temAmigoSel();
  for (int i = 0; i < 2; i++) {
    GfxRect r = { TN_X + 456.f * (float)i, y, 440, 112 };
    int marcado = fora ? i == 1 : (i == 0) == (escModo == TRAVA_JUNTOS);
    float f = focoAnim[R_MODO][i], on = foco_vivo(&dono, i, marcado), ia = a * (fora && !i ? .38f : 1.f), k = 1.f + .03f * f;
    int cresce = f > .002f && !gfx_transformado();
    if (cresce) gfx_transformar(r.x + r.w * .5f, r.y + r.h * .5f, k, 0, 0);
    tnPlaca(r, 24, f, marcado, ia);
    unsigned tinta = tnTinta(f);
    linhaTrava(TU_TXT_T22B, i18n(TIT[i]), r.x + 26, r.y + 40, r.w - 90, tinta, ia);
    linhaTrava(TU_TXT_BODY, i18n(SUB[i]), r.x + 26, r.y + 74, r.w - 52, tinta, ia * .8f);
    if (on > .005f) gfx_icone((GfxRect){ r.x + r.w - 52, r.y + 28, 24, 24 }, "aj_check", GFX_TOK_RGB(tinta), ia * on);
    if (cresce) gfx_sem_transformar();
    if (!(fora && !i)) alvoTrava(r, R_MODO, i, ptr);
  }
}

static void tnPin(float y, float a, int ptr) {
  static const char vis, chave;
  float v = foco_vivo(&vis, 0, pinVisivel()), on = foco_vivo(&chave, 0, escPin), f = focoAnim[R_PIN][0], red, green, blue;
  if (v <= .01f) return;
  a *= v;
  const char *rot = i18n("Pedir PIN para passar na frente");
  float tw = txt_largura(TU_TXT_BODY_L, rot);
  GfxRect r = { TN_X - 20, y, tw + 180, 64 }, pista = { TN_X + tw + 60, y + 16, 58, 32 };
  tnPlaca(r, 32, f, 0, a * f);
  unsigned tinta = tnTinta(f);
  gfx_icone((GfxRect){ TN_X + 4, y + 20, 24, 24 }, "aj_key-round", GFX_TOK_RGB(tinta), a);
  linhaTrava(TU_TXT_BODY_L, rot, TN_X + 42, y + 32, tw + 8, tinta, a);
  acentoRGB(&red, &green, &blue);
  tuCorTok(pista, .5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_ROW_FOCUS, a * (1.f - on));
  if (f > .01f) gfx_cor(pista, .5f, 0, 0, 0, .35f * f * a);
  gfx_cor(pista, .5f, red, green, blue, a * on * (1.f - f));
  tuCorTok((GfxRect){ anim_mistura(pista.x + 4, pista.x + pista.w - 28, on), pista.y + 4, 24, 24 }, .5f, NV_C_GLASS_FG, a);
  if (pinVisivel()) alvoTrava(r, R_PIN, 0, ptr);
}

static void desenhaTravaPagina(float a, int ptr) {
  static F07Cena cena;
  char cab[384], nota[384];
  int novo = tela == TU_CRIAR;
  genteAjeitar();
  if (a <= .002f) return;
  if (ptr) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFechar, 0, 0); }
  f07_social_fundo(a);
  f07_cena_desenhar(&cena, strcmp(arte, poster) ? arte : "", 1.1f, anim_dt_quadro, a);
  float dy = (1.f - a) * NV_MOTION_ENTER_DY;
  fita_cartaz((GfxRect){ 96, 226 + dy, 360, 540 }, poster, 1, 1, a);
  if (novo) snprintf(cab, sizeof cab, i18n("Assistir %s com quem?"), titulo);
  else snprintf(cab, sizeof cab, "%s", titulo);
  linhaTrava(TXT_VOD_52B, cab, TN_X, 172 + dy, TN_W, NV_C_GLASS_FG, a);
  if (genteN()) tnGente(232 + dy, a, ptr);
  else linhaTrava(TU_TXT_BODY, i18n("Escolha com quem travar."), TN_X, 290 + dy, TN_W, NV_C_GLASS_FG_66, a);
  linhaTrava(TU_TXT_TITLE, i18n("Como?"), TN_X, 468 + dy, TN_W, NV_C_GLASS_FG, a);
  tnModos(502 + dy, a, ptr);
  tnPin(640 + dy, a, ptr);

  if (aviso[0]) snprintf(nota, sizeof nota, "%s", aviso);
  else {
    Trava t;
    int eu, ordem[TRAVA_MEMBROS];
    travaDaEscolha(&t, &eu, ordem);
    if (t.n >= 2 && novo) {                // repete a escolha, em palavras
      char nomes[192];
      int o[TRAVA_MEMBROS], k = 0;
      for (int i = 0; i < t.n; i++) if (i != eu) o[k++] = ordem[i];
      if (k == 1) snprintf(nomes, sizeof nomes, "%s", nomeModalIdx(o, 0));
      else if (k == 2) snprintf(nomes, sizeof nomes, i18n("%s e %s"), nomeModalIdx(o, 0), nomeModalIdx(o, 1));
      else snprintf(nomes, sizeof nomes, i18n("%s e mais %d"), nomeModalIdx(o, 0), k - 1);
      snprintf(nota, sizeof nota, i18n(t.modo == TRAVA_JUNTOS ? "Você vê com %s nesta TV, um episódio por vez." :
               "Você vê com %s, cada um na sua hora. Ninguém passa do outro."), nomes);
    } else if (t.n >= 2) trava_frase(&t, eu, nomeModalIdx, ordem, nota, sizeof nota);
    else snprintf(nota, sizeof nota, "%s", i18n("Escolha com quem travar."));
  }
  const char *fr;
  float frA = fraseViva(nota, &fr), x = TN_X, y = 744 + dy;
  static const char dono;
  for (int k = 0; k < nAcoes(); k++) {
    float f = novo ? focoAnim[R_ACOES][0] : foco_vivo(&dono, k, linha == R_ACOES && coluna == k && !confirmarApagar && !confirmarSair && !pinEstado);
    float w = acaoTrava(x, y, TN_W, rotuloAcao(k), iconeAcao(k), k > 1, f, a);
    alvoTrava((GfxRect){ x, y, w, TU_BOTAO_H }, R_ACOES, k, ptr);
    x += w + 14;
  }
  if (novo && txt_largura(TU_TXT_BODY, fr) <= TN_X + TN_W - x - 12) linhaTrava(TU_TXT_BODY, fr, x + 12, y + TU_BOTAO_H * .5f, 1200, NV_C_GLASS_FG_88, a * frA);
  else if (novo) txt_bloco_corta(TU_TXT_BODY, fr, GFX_TOK_BYTES(NV_C_GLASS_FG), x + 12, y + 4, TN_X + TN_W - x - 12, 28, .88f * a * frA, 2);
  else txt_bloco_corta(TU_TXT_BODY, fr, GFX_TOK_BYTES(NV_C_GLASS_FG), TN_X, y + 92, TN_W, 28, .88f * a * frA, 2);
}

// ---------------------------------------------------------------- desfazer, sair
static void ptrDesfazerFoco(int c, int b) {
  (void)b;
  if ((confirmarApagar || confirmarSair) && tela && c >= 0 && c < 2) coluna = c;
}
static void ptrDesfazerAtivar(int c, int b) {
  (void)b;
  if (sincronizarIdentidade()) { fechar(); return; }
  if ((confirmarApagar || confirmarSair) && tela && c >= 0 && c < 2) { coluna = c; desfazerOk(); }
}

static const char *nomeMembroTrava(void *ctx, int i);

// O primeiro OK conserva a trava. Sair nunca apaga a dos demais.
static void desenhaDesfazer(float a, int interativo) {
  static int sair, col;               // o aviso que apaga guarda o texto dele
  static const char dono;
  if (confirmarApagar || confirmarSair) { sair = confirmarSair; col = coluna; }
  GfxRect r = { TU_DES_X, TU_DES_Y, TU_DES_W, TU_DES_H };
  float x = r.x + 48, w = r.w - 96;
  int ptr = interativo && a > .5f;
  if (ptr) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFechar, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  if (!folhaMorfa) {
    gfx_sombra_caixa_sob(r, 36, 0, 24, 60, NV_C_FLOW00_SHADOW, a);
    tuCorTok(r, 36 / r.h, NV_C_GLASS_SOLID, a);
  }
  const Trava *tv = trava_por_id(idTrava);
  int eu = tv ? trava_membro_do_perfil(tv, trava_perfil_ativo()) : -1, j = 0;
  for (int i = 0; tv && i < tv->n && j < 8; i++)
    if (tv->m[i].estado == TRAVA_DENTRO)
      rostoPerfil((GfxRect){ x + 96.f * (float)j++, r.y + 48, 84, 84 }, tv->m[i].perfil > 0 ? tv->m[i].perfil : refAmigo(&tv->m[i]), a);
  char cab[384], det[512];
  if (sair) snprintf(cab, sizeof cab, i18n("Sair da trava de %s?"), titulo);
  else snprintf(cab, sizeof cab, i18n("Parar de ver %s juntos?"), titulo);
  if (!sair && tv && tv->n == 2 && eu >= 0) {
    const char *nome = nomeMembroTrava((void *)tv, !eu);
    snprintf(det, sizeof det, i18n("Você e %s voltam a assistir cada um no seu ritmo. %s recebe o aviso «Trava desfeita»."), nome, nome);
  } else snprintf(det, sizeof det, "%s", i18n("Cada um assiste no seu ritmo"));
  linhaTrava(TU_TXT_DISPLAY, cab, x, r.y + 190, w, NV_C_GLASS_FG, a);
  txt_bloco_corta(TXT_VOD_23M, det, GFX_TOK_BYTES(NV_C_GLASS_FG), x, r.y + 230, w, 34, .8f * a, 3);
  float y = r.y + r.h - 48 - TU_BOTAO_H;
  float bw = acaoTrava(x, y, w * .45f, i18n("Manter trava"), "aj_lock", 0, foco_vivo(&dono, 0, !col), a);
  if (ptr) ponteiro_alvo(x, y, bw, TU_BOTAO_H, ptrDesfazerFoco, ptrDesfazerAtivar, 0, 0);
  x += bw + 14;
  bw = acaoTrava(x, y, r.x + r.w - 48 - x, i18n(sair ? "Sair desta trava" : "Desfazer trava"), sair ? "aj_log-out" : "aj_lock-open", 1,
                 foco_vivo(&dono, 1, col), a);
  if (ptr) ponteiro_alvo(x, y, bw, TU_BOTAO_H, ptrDesfazerFoco, ptrDesfazerAtivar, 1, 0);
}
